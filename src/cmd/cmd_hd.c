#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <ctype.h>

static int hd_offset = 0;        // -s, --skip: skip bytes
static int hd_length = -1;       // -n, --length: number of bytes to read
static int hd_canonical = 0;      // -C, --canonical: canonical hex+ASCII display
static int hd_plain = 0;          // -p, --plain: plain hex dump
static int hd_columns = 16;       // -c, --columns: bytes per line (default 16)

int cmd_hd(const char* args) {
    // Parse arguments
    int argc = 1;
    char* argv[64];
    argv[0] = "hd";
    
    char args_copy[1024];
    if (args && strlen(args) > 0) {
        strncpy(args_copy, args, sizeof(args_copy) - 1);
        args_copy[sizeof(args_copy) - 1] = '\0';
        
        char* token = strtok(args_copy, " \t");
        while (token && argc < 63) {
            argv[argc++] = token;
            token = strtok(NULL, " \t");
        }
    }
    argv[argc] = NULL;
    
    // Reset getopt
    optind = 1;
    opterr = 0;
    
    // Reset options
    hd_offset = 0;
    hd_length = -1;
    hd_canonical = 0;
    hd_plain = 0;
    hd_columns = 16;
    
    static struct option long_options[] = {
        {"skip", required_argument, 0, 's'},
        {"length", required_argument, 0, 'n'},
        {"canonical", no_argument, 0, 'C'},
        {"plain", no_argument, 0, 'p'},
        {"columns", required_argument, 0, 'c'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int file_start = 1;
    while ((opt = getopt_long(argc, argv, "s:n:Cpc:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 's':
                hd_offset = strtol(optarg, NULL, 0);
                break;
            case 'n':
                hd_length = strtol(optarg, NULL, 0);
                break;
            case 'C':
                hd_canonical = 1;
                break;
            case 'p':
                hd_plain = 1;
                break;
            case 'c':
                hd_columns = strtol(optarg, NULL, 0);
                if (hd_columns < 1) hd_columns = 16;
                if (hd_columns > 256) hd_columns = 256;
                break;
            case 'h':
                printf("Usage: hd [OPTION]... FILE\n");
                printf("Display file contents in hexadecimal format.\n\n");
                printf("Options:\n");
                printf("  -s, --skip=N        skip N bytes from start\n");
                printf("  -n, --length=N      read only N bytes\n");
                printf("  -C, --canonical     canonical hex+ASCII display\n");
                printf("  -p, --plain         plain hex dump\n");
                printf("  -c, --columns=N     bytes per line (default: 16)\n");
                printf("  -h, --help          display this help and exit\n");
                return 0;
            default:
                file_start = optind - 1;
                goto process_file;
        }
    }
    
    file_start = optind;
    
process_file:
    if (file_start >= argc || file_start < 1) {
        logerror_fmt("hd: missing file operand");
        logerror_fmt("Try 'hd --help' for more information.");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), argv[file_start]);
    
    int fd = sfx_openReadOnly(full_path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("hd: cannot open '%s': %s (%d)", 
            argv[file_start], getErrorName(fd), fd);
        return -1;
    }
    
    // Skip bytes if requested
    if (hd_offset > 0) {
        uint8_t skip_buffer[4096];
        int64_t remaining = hd_offset;
        while (remaining > 0) {
            uint32_t to_skip = (remaining > sizeof(skip_buffer)) ? sizeof(skip_buffer) : remaining;
            uint32_t skipped = sfx_read(fd, skip_buffer, to_skip);
            if (skipped == 0) break;
            remaining -= skipped;
        }
    }
    
    uint8_t buffer[256];
    int64_t total_read = 0;
    int64_t address = hd_offset;
    
    while (1) {
        if (check_sigint()) {
            SFClose(fd);
            return -1;  // Interrupted
        }
        uint32_t to_read = (hd_length > 0 && (total_read + hd_columns) > hd_length) 
                          ? (hd_length - total_read) 
                          : hd_columns;
        if (to_read <= 0) break;
        if (to_read > sizeof(buffer)) to_read = sizeof(buffer);
        
        uint32_t bytes_read = sfx_read(fd, buffer, to_read);
        if (bytes_read == 0) break;
        
        if (hd_plain) {
            // Plain hex dump - just hex bytes
            for (uint32_t i = 0; i < bytes_read; i++) {
                printf("%02x", buffer[i]);
            }
            printf("\n");
        } else if (hd_canonical) {
            // Canonical format: address | hex bytes | ASCII
            printf("%08lx | ", (unsigned long)address);
            
            // Print hex bytes
            for (uint32_t i = 0; i < hd_columns; i++) {
                if (i < bytes_read) {
                    printf("%02x", buffer[i]);
                } else {
                    printf("  ");
                }
                if (i == 7) printf(" ");
                if (i < hd_columns - 1) printf(" ");
            }
            
            printf(" | ");
            
            // Print ASCII representation
            for (uint32_t i = 0; i < bytes_read && i < hd_columns; i++) {
                char c = buffer[i];
                printf("%c", isprint(c) ? c : '.');
            }
            printf("\n");
        } else {
            // Default format: address | hex bytes | ASCII
            printf("%08lx  ", (unsigned long)address);
            
            // Print hex bytes in groups
            for (uint32_t i = 0; i < bytes_read; i++) {
                printf("%02x", buffer[i]);
                if ((i + 1) % 8 == 0 && (i + 1) < bytes_read) {
                    printf(" ");
                }
                if (i < bytes_read - 1) printf(" ");
            }
            
            // Pad if needed
            if (bytes_read < hd_columns) {
                int padding = (hd_columns - bytes_read) * 3 - 1;
                if (bytes_read < 8) padding++;
                for (int i = 0; i < padding; i++) {
                    printf(" ");
                }
            }
            
            printf("  |");
            
            // Print ASCII representation
            for (uint32_t i = 0; i < bytes_read; i++) {
                char c = buffer[i];
                printf("%c", isprint(c) ? c : '.');
            }
            
            printf("|\n");
        }
        
        address += bytes_read;
        total_read += bytes_read;
        
        if (hd_length > 0 && total_read >= hd_length) {
            break;
        }
    }
    
    SFClose(fd);
    return 0;
}

static const char* hd_aliases[] = { "hexdump", "hex", NULL };

const CommandDescriptor cmd_hd_desc = {
    .name = "hd",
    .aliases = hd_aliases,
    .min_prefix_len = 2,
    .description = "Display file contents in hexadecimal format",
    .usage = "hd [OPTION]... FILE",
    .help_text = "Displays the contents of a file in hexadecimal format.\n"
                 "  Options:\n"
                 "    -s, --skip=N        skip N bytes from start\n"
                 "    -n, --length=N      read only N bytes\n"
                 "    -C, --canonical     canonical hex+ASCII display\n"
                 "    -p, --plain         plain hex dump\n"
                 "    -c, --columns=N     bytes per line (default: 16)\n"
                 "  Example: hd file.bin",
    .execute = cmd_hd
};

