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
        logerror_fmt("caw: Last error: %s (%lu, %lXh)", error_name, (unsigned long)error, (unsigned long)error);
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

// Parse fill character: <char>, '<char>', <hex>h, 0x<hex>
static int parse_fill_char(const char* str, uint8_t* fill_char) {
    if (!str || strlen(str) == 0) return -1;
    
    // Check for 0x<hex> format
    if (strncmp(str, "0x", 2) == 0 || strncmp(str, "0X", 2) == 0) {
        char* endptr;
        unsigned long val = strtoul(str + 2, &endptr, 16);
        if (*endptr == '\0' && val <= 255) {
            *fill_char = (uint8_t)val;
            return 0;
        }
        return -1;
    }
    
    // Check for <hex>h format
    size_t len = strlen(str);
    if (len > 1 && tolower(str[len - 1]) == 'h') {
        char* hex_str = strdup(str);
        hex_str[len - 1] = '\0';
        char* endptr;
        unsigned long val = strtoul(hex_str, &endptr, 16);
        free(hex_str);
        if (*endptr == '\0' && val <= 255) {
            *fill_char = (uint8_t)val;
            return 0;
        }
        return -1;
    }
    
    // Check for '<char>' format
    if (len >= 3 && str[0] == '\'' && str[len - 1] == '\'') {
        if (len == 3) {
            *fill_char = (uint8_t)str[1];
            return 0;
        }
        // Handle escape sequences
        if (len == 4 && str[1] == '\\') {
            switch (str[2]) {
                case '0': *fill_char = '\0'; return 0;
                case 'n': *fill_char = '\n'; return 0;
                case 't': *fill_char = '\t'; return 0;
                case 'r': *fill_char = '\r'; return 0;
                case '\\': *fill_char = '\\'; return 0;
                default: return -1;
            }
        }
        return -1;
    }
    
    // Single character
    if (len == 1) {
        *fill_char = (uint8_t)str[0];
        return 0;
    }
    
    return -1;
}

// Unescape string (handle \n, \t, etc.)
static char* unescape_string(const char* str, size_t* out_len) {
    if (!str) return NULL;
    
    size_t len = strlen(str);
    char* result = malloc(len + 1);
    if (!result) return NULL;
    
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == '\\' && i + 1 < len) {
            switch (str[i + 1]) {
                case 'n':
                    result[j++] = '\n';
                    i++;
                    break;
                case 't':
                    result[j++] = '\t';
                    i++;
                    break;
                case 'r':
                    result[j++] = '\r';
                    i++;
                    break;
                case '\\':
                    result[j++] = '\\';
                    i++;
                    break;
                case '0':
                    result[j++] = '\0';
                    i++;
                    break;
                default:
                    result[j++] = str[i];
                    break;
            }
        } else {
            result[j++] = str[i];
        }
    }
    result[j] = '\0';
    
    if (out_len) *out_len = j;
    return result;
}

// Parse hex string (quotes already removed by arg-parse)
// Example: '4f, b2 9 56c19a' -> [0x4f, 0xb2, 0x09, 0x56, 0xc1, 0x9a]
static uint8_t* parse_hex_string(const char* str, size_t str_len, size_t* out_len) {
    if (!str || str_len == 0) return NULL;
    
    // Allocate buffer (worst case: each char is a hex digit, so str_len/2 bytes)
    uint8_t* result = malloc((str_len / 2) + 1);
    if (!result) return NULL;
    
    size_t j = 0;
    size_t i = 0;
    int nibble = -1;  // -1 = waiting for first nibble, 0-15 = have first nibble
    
    while (i < str_len) {
        char c = str[i];
        
        if (c == ' ' || c == ',' || c == '\t') {
            // Skip whitespace and commas
            i++;
            continue;
        }
        
        int digit = -1;
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'F') {
            digit = c - 'A' + 10;
        } else {
            // Invalid hex character
            free(result);
            return NULL;
        }
        
        if (nibble < 0) {
            // First nibble
            nibble = digit;
        } else {
            // Second nibble - complete byte
            result[j++] = (nibble << 4) | digit;
            nibble = -1;
        }
        
        i++;
    }
    
    // Handle trailing single nibble (treat as 0x0N)
    if (nibble >= 0) {
        result[j++] = nibble;
    }
    
    if (out_len) *out_len = j;
    return result;
}

// Parse hex literal: h"..." or h'...' with optional spaces/commas
// Example: h'4f, b2 9 56c19a' -> [0x4f, 0xb2, 0x09, 0x56, 0xc1, 0x9a]
static uint8_t* parse_hex_literal(const char* str, size_t* out_len) {
    if (!str || strlen(str) < 3) return NULL;
    
    // Check for h"..." or h'...'
    if (tolower(str[0]) != 'h') return NULL;
    if (str[1] != '"' && str[1] != '\'') return NULL;
    
    char quote_char = str[1];
    size_t len = strlen(str);
    if (str[len - 1] != quote_char) return NULL;
    
    // Extract content between quotes
    const char* content = str + 2;
    size_t content_len = len - 3;
    
    return parse_hex_string(content, content_len, out_len);
}

static int caw_drive(char drive, const uint8_t* data, size_t data_len, int64_t offset) {
    // Drive is already loaded, just get sector length
    DWORD sector_len = shx_get_sector_len_common_area();
    if (sector_len == 0) {
        logerror_fmt("caw: Failed to get sector length");
        loglasterror();
        return -1;
    }
    
    // If data_len is 0, nothing to write
    if (data_len == 0) {
        loglog_fmt("caw: No data to write");
        return 0;
    }
    
    // Convert byte offset/size to LBA
    DWORD start_lba = (DWORD)(offset / sector_len);
    DWORD end_lba = (DWORD)((offset + data_len + sector_len - 1) / sector_len);
    DWORD num_sectors = end_lba - start_lba;
    
    loglog_fmt("caw: Writing offset %lld, size %zu bytes (LBA %lu, %lu sectors)", 
               (long long)offset, data_len, (unsigned long)start_lba, (unsigned long)num_sectors);
    
    // Allocate buffer for sectors (we need to read-modify-write if not sector-aligned)
    uint8_t* sector_buf = malloc(num_sectors * sector_len);
    if (!sector_buf) {
        logerror_fmt("caw: Failed to allocate buffer");
        shx_unload_drive();
        return -1;
    }
    
    // If not sector-aligned, read existing sectors first
    size_t sector_offset = offset % sector_len;
    if (sector_offset != 0 || data_len < num_sectors * sector_len) {
        if (!shx_read_sectors_common_area(start_lba, num_sectors, sector_buf)) {
            logerror_fmt("caw: Failed to read existing sectors");
            loglasterror();
            free(sector_buf);
            shx_unload_drive();
            return -1;
        }
    } else {
        memset(sector_buf, 0, num_sectors * sector_len);
    }
    
    // Copy data into sector buffer
    memcpy(sector_buf + sector_offset, data, data_len);
    
    // Write sectors
    if (!shx_write_sectors_common_area(start_lba, num_sectors, sector_buf)) {
        logerror_fmt("caw: Failed to write sectors");
        loglasterror();
        free(sector_buf);
        shx_unload_drive();
        return -1;
    }
    
    loglog_fmt("caw: Successfully wrote %zu bytes at offset %lld", data_len, (long long)offset);
    iprintf_ln("[Write Result]");
    ibegin();
    iprintf_ln("Wrote %zu bytes at offset %lld", data_len, (long long)offset);
    iend();
    
    // Cleanup
    free(sector_buf);
    loglog_fmt("caw: Unloading drive %c", drive);
    shx_unload_drive();
    
    return 0;
}

int cmd_caw(int argc, char** argv) {
    char target_drive = 0;
    int64_t offset = 0;
    int64_t size = 0;
    int64_t end_offset = -1;
    const char* data_string = NULL;
    const char* data_file = NULL;
    const char* data_hex = NULL;
    int fill_zero = 0;
    uint8_t fill_char = 0;
    int fill_char_set = 0;
    const char* loop_data = NULL;

    drive_config *config = require_config();

    static struct option long_options[] = {
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"zero", no_argument, 0, 'z'},
        {"loop", required_argument, 0, 'l'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    while (argc > 1 && (opt = opt_parse_long(&parser, argc, argv, "b:vqzc:l:s:f:x:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'b':
                if (parser.optarg && strlen(parser.optarg) >= 1) {
                    target_drive = toupper(parser.optarg[0]);
                    if (target_drive < 'A' || target_drive > 'Z') {
                        fprintf(stderr, "caw: Invalid drive letter: %c\n", target_drive);
                        return -1;
                    }
                } else {
                    fprintf(stderr, "caw: -b requires a drive letter\n");
                    return -1;
                }
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 'z':
                fill_zero = 1;
                break;
            case 'c':
                if (parser.optarg) {
                    if (parse_fill_char(parser.optarg, &fill_char) != 0) {
                        fprintf(stderr, "caw: Invalid fill character: %s\n", parser.optarg);
                        fprintf(stderr, "  Format: <char>, '<char>', <hex>h, or 0x<hex>\n");
                        return -1;
                    }
                    fill_char_set = 1;
                } else {
                    fprintf(stderr, "caw: -c requires a character argument\n");
                    return -1;
                }
                break;
            case 'l':
                loop_data = parser.optarg;
                break;
            case 's':
                if (parser.optarg) {
                    data_string = parser.optarg;
                } else {
                    fprintf(stderr, "caw: -s requires a string argument\n");
                    return -1;
                }
                break;
            case 'f':
                if (parser.optarg) {
                    data_file = parser.optarg;
                } else {
                    fprintf(stderr, "caw: -f requires a file path argument\n");
                    return -1;
                }
                break;
            case 'x':
                if (parser.optarg) {
                    data_hex = parser.optarg;
                } else {
                    fprintf(stderr, "caw: -x requires hex data argument\n");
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
    
    // Validate options
    if (fill_zero && fill_char_set) {
        fprintf(stderr, "caw: Cannot specify both -z/--zero and -c CHAR\n");
        return -1;
    }
    int data_source_count = 0;
    if (data_string) data_source_count++;
    if (data_file) data_source_count++;
    if (data_hex) data_source_count++;
    if (fill_zero) data_source_count++;
    if (fill_char_set) data_source_count++;
    if (loop_data) data_source_count++;
    
    if (data_source_count > 1) {
        fprintf(stderr, "caw: Cannot specify multiple data sources (-s, -f, -x, -z, -c, -l)\n");
        return -1;
    }
    if (data_source_count == 0) {
        fprintf(stderr, "caw: Must specify a data source (-s, -f, -x, -z, -c, or -l)\n");
        fprintf(stderr, "Try 'caw --help' for more information.\n");
        return -1;
    }
    if ((fill_zero || fill_char_set) && loop_data) {
        fprintf(stderr, "caw: Cannot specify fill options (-z/-c) with -l/--loop\n");
        return -1;
    }
    
    if (show_help_flag) {
        printf("Usage: caw [-b DRIVE] [-s STRING | -f FILE | -x HEX] [offset] [end/[+]size] [-z|--zero] [-c CHAR] [-l|--loop DATA] [-v|--verbose] [-q|--quiet]\n");
        printf("Write data to common area.\n\n");
        printf("Data source options (one required):\n");
        printf("  -s STRING       string literal (arg-parse will auto remove quotes)\n");
        printf("  -f FILE         file data from local path\n");
        printf("  -x HEX          hex data (quotes removed by arg-parse, format: '4f, b2 9 56c19a')\n");
        printf("  -z, --zero      fill with zeros\n");
        printf("  -c CHAR         fill with character CHAR (format: <char>, '<char>', <hex>h, 0x<hex>)\n");
        printf("  -l, --loop DATA loop DATA when smaller than range (exclude trailing \\0 for literal strings)\n");
        printf("\n");
        printf("Other options:\n");
        printf("  -b DRIVE        specify drive letter (default: first available drive)\n");
        printf("  -v, --verbose   increase verbose level\n");
        printf("  -q, --quiet     decrease verbose level\n");
        printf("  -h, --help      show this help message\n");
        printf("\n");
        printf("Arguments:\n");
        printf("  offset          byte offset to start writing (default: 0)\n");
        printf("  end/[+]size     end offset, \"end\" (to end), or size with + prefix\n");
        printf("                  Units: b=512 (block), k=1024, m=1048576, s=sector_size\n");
        printf("\n");
        printf("Examples:\n");
        printf("  caw -s \"Hello\\n\" 1024          # write string at offset 1024\n");
        printf("  caw -f file.bin 0 +1k          # write file from offset 0, size 1k\n");
        printf("  caw -x '4f, b2 9 56c19a' 0    # write hex bytes at offset 0\n");
        printf("  caw -z 0 end                   # fill zeros for entire common area\n");
        printf("  caw -c x 0 end                 # fill 'x' for entire common area\n");
        printf("  caw -c 0x41 0 end              # fill 'A' (0x41) for entire common area\n");
        printf("  caw -l 'magic' 0 end           # loop 'magic' (exclude \\0)\n");
        printf("  caw -l 'magic\\0' 0 end         # loop 'magic\\0' (include \\0)\n");
        return 0;
    }
    
    // Parse positional arguments (offset and size)
    int arg_idx = parser.optind;
    
    // Parse offset/size (first pass, without sector_len)
    const char* offset_str = NULL;
    const char* size_str = NULL;
    int has_size = 0;
    
    if (arg_idx < argc) {
        offset_str = argv[arg_idx++];
        offset = parse_size_with_unit(offset_str, 0);
        if (offset == -1 && strchr(offset_str, 's') != NULL) {
            fprintf(stderr, "caw: 's' unit requires drive to be loaded first\n");
            return -1;
        }
    }
    if (arg_idx < argc) {
        size_str = argv[arg_idx];
        has_size = 1;
    }
    
    // Prepare data based on options
    uint8_t* data = NULL;
    size_t data_len = 0;
    int is_loop = 0;
    
    if (loop_data) {
        // Loop data - parse it first
        is_loop = 1;
        const char* loop_str = loop_data;
        
        // Check for hex literal
        if (tolower(loop_str[0]) == 'h' && (loop_str[1] == '"' || loop_str[1] == '\'')) {
            data = parse_hex_literal(loop_str, &data_len);
            if (!data) {
                logerror_fmt("caw: Invalid hex literal in -l: %s", loop_str);
                return -1;
            }
        } else if ((loop_str[0] == '"' && loop_str[strlen(loop_str) - 1] == '"') ||
                   (loop_str[0] == '\'' && loop_str[strlen(loop_str) - 1] == '\'')) {
            // String literal - check if it ends with \0
            char* unquoted = strdup(loop_str + 1);
            unquoted[strlen(unquoted) - 1] = '\0';
            size_t unquoted_len = strlen(unquoted);
            
            // Check if it ends with \0 (unescaped)
            if (unquoted_len >= 2 && unquoted[unquoted_len - 2] == '\\' && unquoted[unquoted_len - 1] == '0') {
                // Has explicit \0, include it
                data = (uint8_t*)unescape_string(unquoted, &data_len);
            } else {
                // No explicit \0, exclude trailing null if present (for literal strings)
                data = (uint8_t*)unescape_string(unquoted, &data_len);
                // Remove trailing null if it exists (from unescape_string)
                if (data_len > 0 && data[data_len - 1] == '\0') {
                    data_len--;
                }
            }
            free(unquoted);
        } else {
            // Treat as filename
            FILE* f = fopen(loop_str, "rb");
            if (!f) {
                logerror_fmt("caw: Cannot open file for -l: %s", loop_str);
                return -1;
            }
            fseek(f, 0, SEEK_END);
            long file_size = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (file_size < 0) {
                fclose(f);
                logerror_fmt("caw: Cannot determine file size");
                return -1;
            }
            data_len = (size_t)file_size;
            data = malloc(data_len);
            if (!data) {
                fclose(f);
                logerror_fmt("caw: Failed to allocate buffer");
                return -1;
            }
            size_t read = fread(data, 1, data_len, f);
            fclose(f);
            if (read != data_len) {
                free(data);
                logerror_fmt("caw: Failed to read file completely");
                return -1;
            }
        }
        
        if (!data) {
            logerror_fmt("caw: Failed to process loop data");
            return -1;
        }
    } else if (data_string) {
        // String literal (arg-parse already removed quotes)
        // Include the terminating null byte in the data
        data = (uint8_t*)unescape_string(data_string, &data_len);
        if (!data) {
            logerror_fmt("caw: Failed to process string");
            return -1;
        }
        // Include the null terminator in the data length
        data_len++;
    } else if (data_file) {
        // Read from file
        FILE* f = fopen(data_file, "rb");
        if (!f) {
            logerror_fmt("caw: Cannot open file: %s", data_file);
            return -1;
        }
        
        fseek(f, 0, SEEK_END);
        long file_size = ftell(f);
        fseek(f, 0, SEEK_SET);
        
        if (file_size < 0) {
            fclose(f);
            logerror_fmt("caw: Cannot determine file size");
            return -1;
        }
        
        data_len = (size_t)file_size;
        data = malloc(data_len);
        if (!data) {
            fclose(f);
            logerror_fmt("caw: Failed to allocate buffer");
            return -1;
        }
        
        size_t read = fread(data, 1, data_len, f);
        fclose(f);
        
        if (read != data_len) {
            free(data);
            logerror_fmt("caw: Failed to read file completely");
            return -1;
        }
    } else if (data_hex) {
        // Parse hex string (quotes already removed by arg-parse)
        // Format: '4f, b2 9 56c19a' -> just hex digits with optional spaces/commas
        size_t hex_str_len = strlen(data_hex);
        data = parse_hex_string(data_hex, hex_str_len, &data_len);
        if (!data) {
            logerror_fmt("caw: Invalid hex data: %s", data_hex);
            fprintf(stderr, "caw: Invalid hex data format. Expected hex digits with optional spaces/commas\n");
            return -1;
        }
    }
    
    sfx_stop(config);
    
    /* Initialize SH (shx_* functions will auto-initialize, but we do it explicitly here) */
    TFSHandle handle = shx_init();
    if (handle == 0) {
        logerror("caw: Failed to initialize FSShell library.");
        free(data);
        sfx_start(config);
        return -1;
    }
    
    // Get drive
    if (target_drive == 0) {
        char drives[256] = {0};
        if (!shx_get_drive_list(drives)) {
            logerror_fmt("caw: Failed to get drive list");
            fprintf(stderr, "caw: Failed to get drive list\n");
            free(data);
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
            fprintf(stderr, "caw: No drives available\n");
            free(data);
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        loglog_fmt("caw: Using first available drive: %c", target_drive);
    }
    
    // Load drive to get sector length
    loglog_fmt("caw: Loading drive %c", target_drive);
    if (!shx_load_drive(target_drive)) {
        logerror_fmt("caw: Failed to load drive %c", target_drive);
        loglasterror();
        free(data);
        shx_uninit();
        sfx_start(config);
        return -1;
    }
    
    // Get sector length for 's' unit parsing
    DWORD sector_len = shx_get_sector_len_common_area();
    if (sector_len == 0) {
        logerror_fmt("caw: Failed to get sector length");
        loglasterror();
        if (data) free(data);
        shx_unload_drive();
        shx_uninit();
        sfx_start(config);
        return -1;
    }
    
    // Get sector count to calculate total size
    DWORD sector_count = shx_get_sector_count_common_area();
    int64_t total_size = (int64_t)sector_len * sector_count;
    
    // Re-parse offset/size with sector_len if needed
    if (offset_str && strchr(offset_str, 's') != NULL) {
        offset = parse_size_with_unit(offset_str, sector_len);
        if (offset < 0) {
            fprintf(stderr, "caw: Invalid offset with 's' unit\n");
            if (data) free(data);
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
    }
    
    if (has_size) {
        int result = parse_offset_size(size_str, &end_offset, &size, offset, sector_len, total_size);
        if (result == 2) {
            // "end" keyword - write to the end
            size = total_size - offset;
            if (size < 0) size = 0;
        } else if (result == 1) {
            // It's an end offset
            end_offset = parse_size_with_unit(size_str, sector_len);
            if (end_offset < 0 && strchr(size_str, 's') != NULL) {
                fprintf(stderr, "caw: Invalid end offset with 's' unit\n");
                if (data) free(data);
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
                fprintf(stderr, "caw: Invalid size with 's' unit\n");
                if (data) free(data);
                shx_unload_drive();
                shx_uninit();
                sfx_start(config);
                return -1;
            }
        }
    }
    
    // Handle fill/loop options
    if (fill_zero || fill_char_set) {
        // Fill mode - require size argument
        if (!has_size) {
            fprintf(stderr, "caw: Size or \"end\" required for fill operations\n");
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        
        // Size should already be calculated if "end" was used
        if (size <= 0) {
            fprintf(stderr, "caw: Invalid size for fill operations\n");
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        
        data_len = (size_t)size;
        data = malloc(data_len);
        if (!data) {
            logerror_fmt("caw: Failed to allocate fill buffer");
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        if (fill_zero) {
            memset(data, 0, data_len);
        } else {
            memset(data, fill_char, data_len);
        }
    } else if (is_loop && data) {
        // Loop mode - require size argument
        if (!has_size) {
            fprintf(stderr, "caw: Size or \"end\" required for loop operations\n");
            free(data);
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        
        // Size should already be calculated if "end" was used
        if (size <= 0) {
            fprintf(stderr, "caw: Invalid size for loop operations\n");
            free(data);
            shx_unload_drive();
            shx_uninit();
            sfx_start(config);
            return -1;
        }
        
        if (data_len > 0) {
            size_t target_len = (size_t)size;
            uint8_t* expanded = malloc(target_len);
            if (!expanded) {
                logerror_fmt("caw: Failed to allocate loop buffer");
                free(data);
                shx_unload_drive();
                shx_uninit();
                sfx_start(config);
                return -1;
            }
            
            for (size_t i = 0; i < target_len; i++) {
                expanded[i] = data[i % data_len];
            }
            
            free(data);
            data = expanded;
            data_len = target_len;
        }
    } else if (data) {
        // Normal mode - adjust size if specified
        if (size > 0) {
            if (data_len > (size_t)size) {
                data_len = (size_t)size;
            } else if (data_len < (size_t)size) {
                data = realloc(data, size);
                if (!data) {
                    logerror_fmt("caw: Failed to reallocate buffer");
                    shx_unload_drive();
                    shx_uninit();
                    sfx_start(config);
                    return -1;
                }
                memset(data + data_len, 0, size - data_len);
                data_len = size;
            }
        }
    } else {
        fprintf(stderr, "caw: No data specified\n");
        shx_unload_drive();
        shx_uninit();
        sfx_start(config);
        return -1;
    }
    
    int result = caw_drive(target_drive, data, data_len, offset);
    
    free(data);
    shx_unload_drive();
    shx_uninit();
    sfx_start(config);
    
    return result;
}

static const char* caw_aliases[] = { NULL };

const CommandDescriptor cmd_caw_desc = {
    .name = "caw",
    .aliases = caw_aliases,
    .min_prefix_len = 3,
    .description = "Write data to common area",
    .usage = "caw [-b DRIVE] [-s STRING | -f FILE | -x HEX] [offset] [end/[+]size] [-v|--verbose] [-q|--quiet]",
    .help_text = "Writes data to the common area.\n"
                 "Data source options (one required):\n"
                 "  -s STRING       string literal (arg-parse will auto remove quotes)\n"
                 "  -f FILE         file data from local path\n"
                 "  -x HEX          hex data (quotes removed by arg-parse, format: '4f, b2 9 56c19a')\n"
                 "  -z, --zero      fill with zeros\n"
                 "  -c CHAR         fill with character\n"
                 "  -l, --loop DATA loop DATA when smaller than range\n"
                 "\n"
                 "Arguments:\n"
                 "  offset          byte offset to start (default: 0)\n"
                 "  size            number of bytes to write\n"
                 "  Units: b=512 (block), k=1024, m=1048576, s=sector_size\n"
                 "\n"
                 "Options:\n"
                 "  -b DRIVE        specify drive letter (default: first available drive)\n"
                 "  -v, --verbose   increase verbose level\n"
                 "  -q, --quiet     decrease verbose level\n"
                 "\n"
                 "Examples:\n"
                 "  caw -s \"Hello\\n\" 1024        # write string at offset 1024\n"
                 "  caw -f file.bin 0 +1k         # write file from offset 0, size 1k\n"
                 "  caw -x '4f, b2 9 56c19a' 0    # write hex bytes at offset 0",
    .execute = cmd_caw
};
