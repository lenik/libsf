#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

int cmd_wc(int argc, char** argv) {
    int count_lines = 0;  // -l flag
    int count_words = 0;  // -w flag
    int count_bytes = 0;  // -c flag
    int count_chars = 0;  // -m flag
    
    static struct option long_options[] = {
        {"lines", no_argument, 0, 'l'},
        {"words", no_argument, 0, 'w'},
        {"bytes", no_argument, 0, 'c'},
        {"chars", no_argument, 0, 'm'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    while ((opt = opt_parse_long(&parser, argc, argv, "lwcmh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'l':
                count_lines = 1;
                break;
            case 'w':
                count_words = 1;
                break;
            case 'c':
                count_bytes = 1;
                break;
            case 'm':
                count_chars = 1;
                break;
            case 'h':
                show_help_flag = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: wc [OPTION]... [FILE]...\n");
        printf("Print newline, word, and byte counts for each FILE.\n\n");
        printf("Options:\n");
        printf("  -l, --lines         print the newline counts\n");
        printf("  -w, --words         print the word counts\n");
        printf("  -c, --bytes         print the byte counts\n");
        printf("  -m, --chars         print the character counts\n");
        printf("  -h, --help          display this help and exit\n");
        printf("\n");
        printf("If no option is specified, -lwc is assumed.\n");
        return 0;
    }
    
    // If no specific option, count all
    if (!count_lines && !count_words && !count_bytes && !count_chars) {
        count_lines = 1;
        count_words = 1;
        count_bytes = 1;
    }
    
    // If no files specified, read from stdin (not supported in this environment)
    if (parser.optind >= argc) {
        printf("Usage: wc [OPTION]... [FILE]...\n");
        printf("Try 'wc --help' for more information.\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    uint64_t total_lines = 0;
    uint64_t total_words = 0;
    uint64_t total_bytes = 0;
    uint64_t total_chars = 0;
    int file_count = 0;
    int error_count = 0;
    
    for (int i = parser.optind; i < argc; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        
        int fd = sfx_openReadOnly(config, full_path);
        if (!is_valid_fd( fd)) {
            logerror_fmt("wc: %s: %s (error code: %d)", 
                argv[i], getErrorName(fd), fd);
            error_count++;
            continue;
        }
        
        uint64_t lines = 0;
        uint64_t words = 0;
        uint64_t bytes = 0;
        uint64_t chars = 0;
        int in_word = 0;
        
        uint8_t buffer[BUFFER_SIZE];
        uint32_t bytes_read;
        
        while ((bytes_read = sfx_read(config, fd, buffer, sizeof(buffer))) > 0) {
            if (check_sigint()) {
                sfx_close(config, fd);
                return -1;
            }
            
            bytes += bytes_read;
            chars += bytes_read;  // For now, assume 1 byte = 1 char
            
            for (uint32_t j = 0; j < bytes_read; j++) {
                uint8_t c = buffer[j];
                
                if (c == '\n') {
                    lines++;
                }
                
                if (isspace(c)) {
                    if (in_word) {
                        words++;
                        in_word = 0;
                    }
                } else {
                    in_word = 1;
                }
            }
        }
        
        // Count last word if file doesn't end with whitespace
        if (in_word) {
            words++;
        }
        
        sfx_close(config, fd);
        
        // Print counts for this file
        if (count_lines) printf("%8lu ", (unsigned long)lines);
        if (count_words) printf("%8lu ", (unsigned long)words);
        if (count_bytes) printf("%8lu ", (unsigned long)bytes);
        if (count_chars) printf("%8lu ", (unsigned long)chars);
        printf("%s\n", argv[i]);
        
        total_lines += lines;
        total_words += words;
        total_bytes += bytes;
        total_chars += chars;
        file_count++;
    }
    
    // Print totals if multiple files
    if (file_count > 1) {
        if (count_lines) printf("%8lu ", (unsigned long)total_lines);
        if (count_words) printf("%8lu ", (unsigned long)total_words);
        if (count_bytes) printf("%8lu ", (unsigned long)total_bytes);
        if (count_chars) printf("%8lu ", (unsigned long)total_chars);
        printf("total\n");
    }
    
    return (error_count > 0) ? -1 : 0;
}

static const char* wc_aliases[] = { NULL };

const CommandDescriptor cmd_wc_desc = {
    .name = "wc",
    .aliases = wc_aliases,
    .min_prefix_len = 2,
    .description = "Print line, word, and byte counts",
    .usage = "wc [OPTION]... [FILE]...",
    .help_text = "Prints line, word, and byte counts for files.\n  Example: wc -l file.txt",
    .execute = cmd_wc
};

