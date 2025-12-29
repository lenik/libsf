#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <ctype.h>

static int strings_min_len = 4;   // -n, --bytes: minimum string length
static int strings_all = 0;       // -a, --all: scan entire file
static int strings_print_offset = 0; // -t, --radix: print offset
static int strings_radix = 0;     // radix format: 0=octal, 1=hex, 2=decimal

int cmd_strings(const char* args) {
    // Parse arguments
    int argc = 1;
    char* argv[64];
    argv[0] = "strings";
    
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
    
    int opt;
    int file_start = 1;
    while ((opt = getopt_long(argc, argv, "n:af:t:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'n':
                strings_min_len = strtol(optarg, NULL, 0);
                if (strings_min_len < 1) strings_min_len = 4;
                break;
            case 'a':
                strings_all = 1;
                break;
            case 'f':
                strings_print_offset = 1;
                break;
            case 't':
                if (strcmp(optarg, "o") == 0 || strcmp(optarg, "octal") == 0) {
                    strings_radix = 0;
                    strings_print_offset = 1;
                } else if (strcmp(optarg, "x") == 0 || strcmp(optarg, "hex") == 0) {
                    strings_radix = 1;
                    strings_print_offset = 1;
                } else if (strcmp(optarg, "d") == 0 || strcmp(optarg, "decimal") == 0) {
                    strings_radix = 2;
                    strings_print_offset = 1;
                }
                break;
            case 'h':
                printf("Usage: strings [OPTION]... FILE\n");
                printf("Print the sequences of printable characters in files.\n\n");
                printf("Options:\n");
                printf("  -n, --bytes=N       print sequences of at least N characters (default: 4)\n");
                printf("  -a, --all          scan entire file (default: scan data sections)\n");
                printf("  -f, --print-file-name  print file name before each string\n");
                printf("  -t, --radix={o|x|d}  print offset before each string (o=octal, x=hex, d=decimal)\n");
                printf("  -h, --help         display this help and exit\n");
                return 0;
            default:
                file_start = optind - 1;
                goto process_file;
        }
    }
    
    file_start = optind;
    
process_file:
    if (file_start >= argc || file_start < 1) {
        logerror_fmt("strings: missing file operand");
        logerror_fmt("Try 'strings --help' for more information.");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), argv[file_start]);
    
    int fd = sfx_openReadOnly(full_path);
    if (!sfx_is_valid_fd(fd)) {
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
            SFClose(fd);
            return -1;  // Interrupted
        }
        uint32_t bytes_read = sfx_read(fd, buffer, sizeof(buffer));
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
    
    SFClose(fd);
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

