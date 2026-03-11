#include "../sf-cmd.h"
#include "fsshellx.h"
#include "sf-api.h"
#include "sf-base.h"
#include <bas/log/uselog.h>
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

static void loglasterror(void) {
    DWORD error = shx_get_last_error();
    if (error != 0) {
        const char *error_name = getErrorName((int)error);
        logerror_fmt("car: Last error: %s (%lu, %lXh)", error_name, (unsigned long)error, (unsigned long)error);
    }
}

// Parse size with unit suffix (b=512, k=1024, m=1048576, s=sector_size)
// sector_len: if 0, 's' unit is not supported; otherwise 's' = sector_len bytes
static int64_t parse_size_with_unit(const char* str, DWORD sector_len) {
    if (!str || strlen(str) == 0) return 0;
    
    char* endptr;
    int64_t value = strtoll(str, &endptr, 0);
    
    if (endptr && *endptr != '\0') {
        char unit = tolower(*endptr);
        switch (unit) {
            case 'b':  // block = 512 bytes
                value *= 512;
                break;
            case 'k':  // 1024 bytes
                value *= 1024;
                break;
            case 'm':  // 1048576 bytes
                value *= 1048576;
                break;
            case 's':  // sector size (common area sector length)
                if (sector_len == 0) {
                    // Sector length not available yet, will be handled later
                    // For now, treat as error or defer
                    return -1;  // Signal that we need sector_len
                }
                value *= sector_len;
                break;
            default:
                // Unknown unit, treat as bytes
                break;
        }
    }
    
    return value;
}

// Parse offset/size argument - can be number, +size, or "end"
// Returns: 0 = size, 1 = end offset, 2 = "end" keyword (to the end)
static int parse_offset_size(const char* arg, int64_t* offset, int64_t* size, int64_t base_offset, DWORD sector_len, int64_t total_size) {
    if (!arg) return -1;
    
    // Check for "end" keyword
    if (strcmp(arg, "end") == 0) {
        return 2;  // "end" keyword
    }
    
    // Check for +size format
    if (arg[0] == '+') {
        *size = parse_size_with_unit(arg + 1, sector_len);
        return 0;  // size only
    }
    
    // Check if it's a number
    int64_t value = parse_size_with_unit(arg, sector_len);
    
    // If value is less than base_offset, it's likely a size
    // Otherwise, it's an end offset
    if (value < base_offset) {
        *size = value;
        return 0;  // size
    } else {
        *offset = value;
        return 1;  // end offset
    }
}

static void hex_dump(const uint8_t* data, size_t len, int64_t start_offset) {
    const int columns = 16;
    int64_t address = start_offset;
    
    for (size_t i = 0; i < len; i += columns) {
        size_t chunk_len = (len - i < columns) ? (len - i) : columns;
        
        // Print address
        printf("%08llx  ", (unsigned long long)address);
        
        // Print hex bytes in groups
        for (size_t j = 0; j < chunk_len; j++) {
            printf("%02x", data[i + j]);
            if ((j + 1) % 8 == 0 && (j + 1) < chunk_len) {
                printf(" ");
            }
            if (j < chunk_len - 1) printf(" ");
        }
        
        // Pad if needed
        if (chunk_len < columns) {
            int padding = (columns - chunk_len) * 3 - 1;
            if (chunk_len < 8) padding++;
            for (int k = 0; k < padding; k++) {
                printf(" ");
            }
        }
        
        printf("  |");
        
        // Print ASCII representation
        for (size_t j = 0; j < chunk_len; j++) {
            char c = data[i + j];
            printf("%c", isprint(c) ? c : '.');
        }
        
        printf("|\n");
        
        address += chunk_len;
    }
}

static int car_drive(char drive, int64_t offset, int64_t size, const char* output_file) {
    // Drive is already loaded, just get sector length and count
    DWORD sector_len = shx_get_sector_len_common_area();
    if (sector_len == 0) {
        logerror_fmt("car: Failed to get sector length");
        loglasterror();
        return -1;
    }
    
    DWORD sector_count = shx_get_sector_count_common_area();
    int64_t total_size = (int64_t)sector_len * sector_count;
    
    // If size is -1, it means "to the end"
    if (size < 0) {
        size = total_size - offset;
        if (size < 0) size = 0;
    }
    
    // Convert byte offset/size to LBA
    DWORD start_lba = (DWORD)(offset / sector_len);
    DWORD end_lba = (DWORD)((offset + size + sector_len - 1) / sector_len);
    DWORD num_sectors = end_lba - start_lba;
    
    loglog_fmt("car: Reading offset %lld, size %lld bytes (LBA %lu, %lu sectors)", 
               (long long)offset, (long long)size, (unsigned long)start_lba, (unsigned long)num_sectors);
    
    // Allocate buffer for sectors
    uint8_t* sector_buf = malloc(num_sectors * sector_len);
    if (!sector_buf) {
        logerror_fmt("car: Failed to allocate buffer");
        shx_unload_drive();
        return -1;
    }
    
    // Read sectors
    if (!shx_read_sectors_common_area(start_lba, num_sectors, sector_buf)) {
        logerror_fmt("car: Failed to read sectors");
        loglasterror();
        free(sector_buf);
        shx_unload_drive();
        return -1;
    }
    
    // Calculate actual data offset within first sector
    size_t sector_offset = offset % sector_len;
    size_t actual_size = size;
    if (sector_offset + actual_size > num_sectors * sector_len) {
        actual_size = num_sectors * sector_len - sector_offset;
    }
    
    if (output_file) {
        // Write to file
        FILE* f = fopen(output_file, "wb");
        if (!f) {
            logerror_fmt("car: Cannot open file for writing: %s", output_file);
            free(sector_buf);
            shx_unload_drive();
            return -1;
        }
        
        size_t written = fwrite(sector_buf + sector_offset, 1, actual_size, f);
        fclose(f);
        
        if (written != actual_size) {
            logerror_fmt("car: Failed to write all data to file (wrote %zu of %zu bytes)", written, actual_size);
            free(sector_buf);
            shx_unload_drive();
            return -1;
        }
        
        loglog_fmt("car: Successfully wrote %zu bytes to %s", actual_size, output_file);
        iprintf_ln("[Write Result]");
        ibegin();
        iprintf_ln("Wrote %zu bytes from offset %lld to %s", actual_size, (long long)offset, output_file);
        iend();
    } else {
        // Dump hex
        iprintf_ln("[Common Area Dump]");
        ibegin();
        iprintf_ln("Offset: %lld, Size: %lld bytes", (long long)offset, (long long)actual_size);
        iend();
        printf("\n");
        hex_dump(sector_buf + sector_offset, actual_size, offset);
    }
    
    // Cleanup
    free(sector_buf);
    loglog_fmt("car: Unloading drive %c", drive);
    shx_unload_drive();
    
    return 0;
}

int cmd_car(int argc, char** argv) {
    char target_drive = 0;
    int64_t offset = 0;
    int64_t size = 256;  // default 256 bytes
    int64_t end_offset = -1;
    const char* output_file = NULL;

    drive_config *config = require_config();

    static struct option long_options[] = {
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "b:vqf:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'b':
                if (parser.optarg && strlen(parser.optarg) >= 1) {
                    target_drive = toupper(parser.optarg[0]);
                    if (target_drive < 'A' || target_drive > 'Z') {
                        fprintf(stderr, "car: Invalid drive letter: %c\n", target_drive);
                        return -1;
                    }
                } else {
                    fprintf(stderr, "car: -b requires a drive letter\n");
                    return -1;
                }
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'f':
                if (parser.optarg) {
                    output_file = parser.optarg;
                } else {
                    fprintf(stderr, "car: -f requires a file path argument\n");
                    return -1;
                }
                break;
            case 'h':
                show_help_flag = 1;
                break;
            case '?':
                return -1;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: car [-b DRIVE] [-f FILE] [offset] [end/[+]size] [-v|--verbose] [-q|--quiet]\n");
        printf("Read and dump common area in hexadecimal format.\n\n");
        printf("Options:\n");
        printf("  -b DRIVE        specify drive letter (default: first available drive)\n");
        printf("  -f FILE         save selected range to local file (instead of hex dump)\n");
        printf("  -v, --verbose   increase verbose level\n");
        printf("  -q, --quiet     decrease verbose level\n");
        printf("  -h, --help      show this help message\n");
        printf("\n");
        printf("Arguments:\n");
        printf("  offset          byte offset to start reading (default: 0)\n");
        printf("  end/[+]size     end offset or size with + prefix (default: 256 bytes)\n");
        printf("                  Units: b=512 (block), k=1024, m=1048576, s=sector_size\n");
        printf("\n");
        printf("Examples:\n");
        printf("  car                    # dump 0..256\n");
        printf("  car 1024               # dump 1024..1280\n");
        printf("  car 1024 +1k           # dump 1024..2048\n");
        printf("  car 1024 2048         # dump 1024..2048\n");
        printf("  car -f data.bin 0 +1k  # save 1k bytes from offset 0 to data.bin\n");
        return 0;
    }
    
    // Parse positional arguments (first pass, without sector_len)
    int arg_idx = parser.optind;
    const char* offset_str = NULL;
    const char* size_str = NULL;
    int has_size = 0;
    
    if (arg_idx < argc) {
        offset_str = argv[arg_idx++];
        offset = parse_size_with_unit(offset_str, 0);
        if (offset == -1 && strchr(offset_str, 's') != NULL) {
            fprintf(stderr, "car: 's' unit requires drive to be loaded first\n");
            return -1;
        }
    }
    if (arg_idx < argc) {
        size_str = argv[arg_idx];
        has_size = 1;
    }
    
    sfx_stop(config);
    
    /* Initialize SH (shx_* functions will auto-initialize, but we do it explicitly here) */
    TFSHandle handle = shx_init();
    if (handle == 0) {
        logerror("car: Failed to initialize FSShell library.");
        sfx_start(config);
        return -1;
    }
    
    // Get drive
    if (target_drive == 0) {
        char drives[256] = {0};
        if (!shx_get_drive_list(drives)) {
            logerror_fmt("car: Failed to get drive list");
            fprintf(stderr, "car: Failed to get drive list\n");
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        
        for (int i = 0; i < 256 && drives[i] != '\0'; i++) {
            if (drives[i] != ' ') {
                target_drive = drives[i];
                break;
            }
        }
        
        if (target_drive == 0) {
            fprintf(stderr, "car: No drives available\n");
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        loglog_fmt("car: Using first available drive: %c", target_drive);
    }
    
    // Load drive to get sector length
    loglog_fmt("car: Loading drive %c", target_drive);
    if (!shx_load_drive(target_drive)) {
        logerror_fmt("car: Failed to load drive %c", target_drive);
        loglasterror();
        shx_uninit();
        sfx_start(config);
        return -1;
    }
    
    // Get sector length for 's' unit parsing
    DWORD sector_len = shx_get_sector_len_common_area();
    if (sector_len == 0) {
        logerror_fmt("car: Failed to get sector length");
        loglasterror();
        shx_unload_drive();
        shx_uninit();
        sfx_start(config);
        return -1;
    }
    
    // Re-parse arguments with sector_len if needed
    if (offset_str && strchr(offset_str, 's') != NULL) {
        offset = parse_size_with_unit(offset_str, sector_len);
        if (offset < 0) {
            fprintf(stderr, "car: Invalid offset with 's' unit\n");
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
    }
    
    // Get sector count to calculate total size
    DWORD sector_count = shx_get_sector_count_common_area();
    int64_t total_size = (int64_t)sector_len * sector_count;
    
    if (has_size) {
        int result = parse_offset_size(size_str, &end_offset, &size, offset, sector_len, total_size);
        if (result == 2) {
            // "end" keyword - read to the end
            size = total_size - offset;
            if (size < 0) size = 0;
        } else if (result == 1) {
            // It's an end offset
            end_offset = parse_size_with_unit(size_str, sector_len);
            if (end_offset < 0 && strchr(size_str, 's') != NULL) {
                fprintf(stderr, "car: Invalid end offset with 's' unit\n");
                shx_unload_drive();
                shx_uninit();
                sfx_start(config);
                return -1;
            }
            size = end_offset - offset;
        } else {
            // It's a size
            size = parse_size_with_unit(size_str, sector_len);
            if (size < 0 && strchr(size_str, 's') != NULL) {
                fprintf(stderr, "car: Invalid size with 's' unit\n");
                shx_unload_drive();
                shx_uninit();
                sfx_start(config);
                return -1;
            }
        }
    }
    
    // If end_offset == offset, nothing to dump
    if (end_offset >= 0 && end_offset == offset) {
        loglog_fmt("car: offset == end, nothing to dump");
        shx_unload_drive();
        shx_uninit();
        sfx_start(config);
        return 0;
    }
    
    int result = car_drive(target_drive, offset, size, output_file);
    
    shx_uninit();
    sfx_start(config);
    
    return result;
}

static const char* car_aliases[] = { NULL };

const CommandDescriptor cmd_car_desc = {
    .name = "car",
    .aliases = car_aliases,
    .min_prefix_len = 3,
    .description = "Read and dump common area in hexadecimal format",
    .usage = "car [-b DRIVE] [-f FILE] [offset] [end/[+]size] [-v|--verbose] [-q|--quiet]",
    .help_text = "Reads and displays common area data in hexadecimal format.\n"
                 "  - offset: byte offset to start (default: 0)\n"
                 "  - size: number of bytes to read (default: 256)\n"
                 "  - Use \"end\" to read to the end of common area\n"
                 "  - Units: b=512 (block), k=1024, m=1048576, s=sector_size\n"
                 "  - Use +size for relative size, or end offset\n"
                 "\n"
                 "Options:\n"
                 "  -b DRIVE        specify drive letter (default: first available drive)\n"
                 "  -f FILE         save selected range to local file (instead of hex dump)\n"
                 "  -v, --verbose   increase verbose level\n"
                 "  -q, --quiet     decrease verbose level\n"
                 "\n"
                 "Examples:\n"
                 "  car                    # dump 0..256\n"
                 "  car 1024               # dump 1024..1280\n"
                 "  car 1024 +1k           # dump 1024..2048\n"
                 "  car -f data.bin 0 +1k   # save 1k bytes from offset 0 to data.bin",
    .execute = cmd_car
};
