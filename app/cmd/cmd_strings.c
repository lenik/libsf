#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static int strings_min_len = 4;   // -n, --bytes: minimum string length
static int strings_all = 0;       // -a, --all: scan entire file
static int strings_print_offset = 0; // -t, --radix: print offset
static int strings_radix = 0;     // radix format: 0=octal, 1=hex, 2=decimal

int cmd_strings(int argc, char** argv) {
    // Reset options
    strings_min_len = 4;
    strings_all = 0;
    strings_print_offset = 0;
    strings_radix = 0;
    
    static struct option long_options[] = {
        {"bytes", required_argument, 0, 'n'},
        {"all", no_argument, 0, 'a'},
        {"print-file-name", no_argument, 0, 'f'},
        {"radix", required_argument, 0, 't'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int file_start = 1;
    int show_help_flag = 0;
    while ((opt = opt_parse_long(&parser, argc, argv, "n:af:t:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'n':
                strings_min_len = strtol(parser.optarg, NULL, 0);
                if (strings_min_len < 1) strings_min_len = 4;
                break;
            case 'a':
                strings_all = 1;
                break;
            case 'f':
                strings_print_offset = 1;
                break;
            case 't':
                if (strcmp(parser.optarg, "o") == 0 || strcmp(parser.optarg, "octal") == 0) {
                    strings_radix = 0;
                    strings_print_offset = 1;
                } else if (strcmp(parser.optarg, "x") == 0 || strcmp(parser.optarg, "hex") == 0) {
                    strings_radix = 1;
                    strings_print_offset = 1;
                } else if (strcmp(parser.optarg, "d") == 0 || strcmp(parser.optarg, "decimal") == 0) {
                    strings_radix = 2;
                    strings_print_offset = 1;
                }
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
        printf("Usage: strings [OPTION]... FILE\n");
        printf("Print the sequences of printable characters in files.\n\n");
        printf("Options:\n");
        printf("  -n, --bytes=N       print sequences of at least N characters (default: 4)\n");
        printf("  -a, --all          scan entire file (default: scan data sections)\n");
        printf("  -f, --print-file-name  print file name before each string\n");
        printf("  -t, --radix={o|x|d}  print offset before each string (o=octal, x=hex, d=decimal)\n");
        printf("  -h, --help         display this help and exit\n");
        return 0;
    }
    
    file_start = parser.optind;
    
    drive_config *config = require_config();
    
process_file:
    if (file_start >= argc || file_start < 1) {
        logerror_fmt("strings: missing file operand");
        logerror_fmt("Try 'strings --help' for more information.");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), argv[file_start]);
    
    int fd = sfx_openReadOnly(config, full_path);
    if (!is_valid_fd( fd)) {
        logerror_fmt("strings: cannot open '%s': %s (%d)", 
            argv[file_start], getErrorName(fd), fd);
        return -1;
    }
    
    uint8_t buffer[BUFFER_SIZE];
    char current_string[1024] = {0};
    int string_len = 0;
    int64_t file_offset = 0;
    int64_t string_start_offset = 0;
    
    while (1) {
        if (check_sigint()) {
            sfx_close(config, fd);
            return -1;  // Interrupted
        }
        uint32_t bytes_read = sfx_read(config, fd, buffer, sizeof(buffer));
        if (bytes_read == 0) break;
        
        for (uint32_t i = 0; i < bytes_read; i++) {
            uint8_t c = buffer[i];
            
            if (isprint(c) && c != '\0') {
                // Printable character - add to current string
                if (string_len == 0) {
                    string_start_offset = file_offset + i;
                }
                if (string_len < (int)(sizeof(current_string) - 1)) {
                    current_string[string_len++] = c;
                }
            } else {
                // Non-printable character - end of string
                if (string_len >= strings_min_len) {
                    current_string[string_len] = '\0';
                    
                    if (strings_print_offset) {
                        if (strings_radix == 0) {
                            printf("%07lo ", (unsigned long)string_start_offset);
                        } else if (strings_radix == 1) {
                            printf("%08lx ", (unsigned long)string_start_offset);
                        } else {
                            printf("%8ld ", (long)string_start_offset);
                        }
                    }
                    
                    printf("%s\n", current_string);
                }
                string_len = 0;
            }
        }
        
        file_offset += bytes_read;
    }
    
    // Print any remaining string at end of file
    if (string_len >= strings_min_len) {
        current_string[string_len] = '\0';
        
        if (strings_print_offset) {
            if (strings_radix == 0) {
                printf("%07lo ", (unsigned long)string_start_offset);
            } else if (strings_radix == 1) {
                printf("%08lx ", (unsigned long)string_start_offset);
            } else {
                printf("%8ld ", (long)string_start_offset);
            }
        }
        
        printf("%s\n", current_string);
    }
    
    sfx_close(config, fd);
    return 0;
}

static const char* strings_aliases[] = { NULL };

const CommandDescriptor cmd_strings_desc = {
    .name = "strings",
    .aliases = strings_aliases,
    .min_prefix_len = 2,
    .description = "Print printable strings from file",
    .usage = "strings [OPTION]... FILE",
    .help_text = "Prints sequences of printable characters from a file.\n"
                 "  Options:\n"
                 "    -n, --bytes=N       minimum string length (default: 4)\n"
                 "    -a, --all           scan entire file\n"
                 "    -t, --radix={o|x|d} print offset (o=octal, x=hex, d=decimal)\n"
                 "  Example: strings file.bin",
    .execute = cmd_strings
};

