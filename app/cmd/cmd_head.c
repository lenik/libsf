#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int head_lines = 10;      // -n, --lines: number of lines (default: 10)
static int head_bytes = -1;      // -c, --bytes: number of bytes
static int head_quiet = 0;       // -q, --quiet: don't print headers
static int head_verbose = 0;     // -v, --verbose: always print headers

int cmd_head(int argc, char** argv) {
    // Reset options
    head_lines = 10;
    head_bytes = -1;
    head_quiet = 0;
    head_verbose = 0;
    
    static struct option long_options[] = {
        {"lines", required_argument, 0, 'n'},
        {"bytes", required_argument, 0, 'c'},
        {"quiet", no_argument, 0, 'q'},
        {"verbose", no_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int file_start = 1;
    int show_help_flag = 0;
    while ((opt = opt_parse_long(&parser, argc, argv, "n:c:qvh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'n':
                head_lines = strtol(parser.optarg, NULL, 0);
                if (head_lines < 0) head_lines = 10;
                break;
            case 'c':
                head_bytes = strtol(parser.optarg, NULL, 0);
                if (head_bytes < 0) head_bytes = -1;
                break;
            case 'q':
                head_quiet = 1;
                head_verbose = 0;
                break;
            case 'v':
                head_verbose = 1;
                head_quiet = 0;
                break;
            case 'h':
                show_help_flag = 1;
                break;
            default:
                file_start = parser.optind - 1;
                goto process_file;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: head [OPTION]... FILE\n");
        printf("Print the first 10 lines (or bytes) of FILE.\n\n");
        printf("Options:\n");
        printf("  -n, --lines=N       print first N lines (default: 10)\n");
        printf("  -c, --bytes=N      print first N bytes\n");
        printf("  -q, --quiet         never print file headers\n");
        printf("  -v, --verbose       always print file headers\n");
        printf("  -h, --help          display this help and exit\n");
        return 0;
    }
    
    file_start = parser.optind;
    
process_file:
    if (file_start >= argc || file_start < 1) {
        logerror_fmt("head: missing file operand");
        logerror_fmt("Try 'head --help' for more information.");
        return -1;
    }
    
    drive_config *config = require_config();
    
    // Process each file
    int error_count = 0;
    for (int i = file_start; i < argc; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        
        int fd = sfx_openReadOnly(config, full_path);
        if (!is_valid_fd( fd)) {
            logerror_fmt("head: cannot open '%s': %s (%d)", 
                argv[i], getErrorName(fd), fd);
            error_count++;
            continue;
        }
        
        // Print header if verbose or multiple files
        if (head_verbose || (argc - file_start > 1)) {
            printf("==> %s <==\n", argv[i]);
        }
    
    if (head_bytes > 0) {
        // Print first N bytes
        uint8_t buffer[BUFFER_SIZE];
        int64_t remaining = head_bytes;
        
        while (remaining > 0) {
            if (check_sigint()) {
                sfx_close(config, fd);
                return -1;  // Interrupted
            }
            uint32_t to_read = (remaining > sizeof(buffer)) ? sizeof(buffer) : remaining;
            uint32_t bytes_read = sfx_read(config, fd, buffer, to_read);
            if (bytes_read == 0) break;
            
            fwrite(buffer, 1, bytes_read, stdout);
            remaining -= bytes_read;
        }
        printf("\n");
    } else {
        // Print first N lines
        uint8_t buffer[BUFFER_SIZE];
        int lines_printed = 0;
        
        while (lines_printed < head_lines) {
            if (check_sigint()) {
                sfx_close(config, fd);
                return -1;  // Interrupted
            }
            uint32_t bytes_read = sfx_read(config, fd, buffer, sizeof(buffer));
            if (bytes_read == 0) break;
            
            for (uint32_t i = 0; i < bytes_read && lines_printed < head_lines; i++) {
                char c = buffer[i];
                putchar(c);
                
                if (c == '\n') {
                    lines_printed++;
                    if (lines_printed >= head_lines) {
                        // Read remaining bytes in this buffer but don't process them
                        break;
                    }
                }
            }
        }
        }
        
        sfx_close(config, fd);
        
        // Add separator between files if multiple
        if (i < argc - 1) {
            printf("\n");
        }
    }
    
    return (error_count > 0) ? -1 : 0;
}

static const char* head_aliases[] = { NULL };

const CommandDescriptor cmd_head_desc = {
    .name = "head",
    .aliases = head_aliases,
    .min_prefix_len = 2,
    .description = "Print first lines or bytes of file",
    .usage = "head [OPTION]... FILE",
    .help_text = "Prints the first 10 lines (or specified number of bytes) of a file.\n"
                 "  Options:\n"
                 "    -n, --lines=N       print first N lines (default: 10)\n"
                 "    -c, --bytes=N      print first N bytes\n"
                 "    -q, --quiet         never print file headers\n"
                 "    -v, --verbose       always print file headers\n"
                 "  Example: head -n 20 file.txt",
    .execute = cmd_head
};

