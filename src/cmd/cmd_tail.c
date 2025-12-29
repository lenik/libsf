#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>

static int tail_lines = 10;      // -n, --lines: number of lines (default: 10)
static int tail_bytes = -1;      // -c, --bytes: number of bytes
static int tail_quiet = 0;       // -q, --quiet: don't print headers
static int tail_verbose = 0;     // -v, --verbose: always print headers

int cmd_tail(const char* args) {
    // Parse arguments
    int argc = 1;
    char* argv[64];
    argv[0] = "tail";
    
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
    tail_lines = 10;
    tail_bytes = -1;
    tail_quiet = 0;
    tail_verbose = 0;
    
    static struct option long_options[] = {
        {"lines", required_argument, 0, 'n'},
        {"bytes", required_argument, 0, 'c'},
        {"quiet", no_argument, 0, 'q'},
        {"verbose", no_argument, 0, 'v'},
        {"follow", no_argument, 0, 'f'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int file_start = 1;
    while ((opt = getopt_long(argc, argv, "n:c:qfvh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'n':
                tail_lines = strtol(optarg, NULL, 0);
                if (tail_lines < 0) tail_lines = 10;
                break;
            case 'c':
                tail_bytes = strtol(optarg, NULL, 0);
                if (tail_bytes < 0) tail_bytes = -1;
                break;
            case 'q':
                tail_quiet = 1;
                tail_verbose = 0;
                break;
            case 'v':
                tail_verbose = 1;
                tail_quiet = 0;
                break;
            case 'f':
                // Follow mode not supported in this environment
                logwarn_fmt("tail: --follow option not supported");
                break;
            case 'h':
                printf("Usage: tail [OPTION]... FILE\n");
                printf("Print the last 10 lines (or bytes) of FILE.\n\n");
                printf("Options:\n");
                printf("  -n, --lines=N       print last N lines (default: 10)\n");
                printf("  -c, --bytes=N      print last N bytes\n");
                printf("  -q, --quiet         never print file headers\n");
                printf("  -v, --verbose       always print file headers\n");
                printf("  -f, --follow        follow file (not supported)\n");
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
        logerror_fmt("tail: missing file operand");
        logerror_fmt("Try 'tail --help' for more information.");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), argv[file_start]);
    
    int fd = sfx_openReadOnly(full_path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("tail: cannot open '%s': %s (%d)", 
            argv[file_start], getErrorName(fd), fd);
        return -1;
    }
    
    // Print header if verbose
    if (tail_verbose) {
        printf("==> %s <==\n", argv[file_start]);
    }
    
    if (tail_bytes > 0) {
        // Print last N bytes - need to read entire file and keep last N bytes
        uint8_t buffer[BUFFER_SIZE];
        uint8_t* tail_buffer = NULL;
        int64_t tail_size = tail_bytes;
        int64_t total_read = 0;
        
        // Allocate buffer for tail
        if (tail_size > 1024 * 1024) tail_size = 1024 * 1024; // Limit to 1MB
        tail_buffer = malloc(tail_size);
        if (!tail_buffer) {
            logerror_fmt("tail: out of memory");
            SFClose(fd);
            return -1;
        }
        
        int64_t tail_start = 0;
        
        while (1) {
            uint32_t bytes_read = sfx_read(fd, buffer, sizeof(buffer));
            if (bytes_read == 0) break;
            
            total_read += bytes_read;
            
            // Keep last tail_size bytes in tail_buffer
            if (total_read <= tail_size) {
                // Still filling buffer
                memcpy(tail_buffer + tail_start, buffer, bytes_read);
                tail_start += bytes_read;
            } else {
                // Shift buffer left and add new data
                int64_t shift = total_read - tail_size;
                if (shift > tail_start) shift = tail_start;
                memmove(tail_buffer, tail_buffer + shift, tail_size - shift);
                int64_t copy_len = (bytes_read < tail_size) ? bytes_read : tail_size;
                memcpy(tail_buffer + tail_size - copy_len, buffer + bytes_read - copy_len, copy_len);
                tail_start = tail_size;
            }
        }
        
        // Print tail buffer
        fwrite(tail_buffer, 1, tail_start, stdout);
        printf("\n");
        free(tail_buffer);
    } else {
        // Print last N lines - read entire file into memory (limited size)
        uint8_t buffer[BUFFER_SIZE];
        char* file_content = NULL;
        size_t file_size = 0;
        size_t file_capacity = 1024 * 1024; // 1MB limit
        
        file_content = malloc(file_capacity);
        if (!file_content) {
            logerror_fmt("tail: out of memory");
            SFClose(fd);
            return -1;
        }
        
        while (1) {
            if (check_sigint()) {
                if (file_content) free(file_content);
                SFClose(fd);
                return -1;  // Interrupted
            }
            uint32_t bytes_read = sfx_read(fd, buffer, sizeof(buffer));
            if (bytes_read == 0) break;
            
            if (file_size + bytes_read > file_capacity) {
                // File too large, use simpler approach
                free(file_content);
                file_content = NULL;
                break;
            }
            
            memcpy(file_content + file_size, buffer, bytes_read);
            file_size += bytes_read;
        }
        
        if (file_content) {
            // Find last N lines
            int lines_found = 0;
            int64_t start_pos = file_size - 1;
            
            // Count lines from end
            while (start_pos >= 0 && lines_found < tail_lines) {
                if (file_content[start_pos] == '\n') {
                    lines_found++;
                }
                if (lines_found < tail_lines) {
                    start_pos--;
                }
            }
            
            // If we found enough lines, start_pos points to the newline before the first line
            // Otherwise, start from beginning
            if (start_pos < 0) start_pos = -1;
            
            // Print from start_pos+1 to end
            fwrite(file_content + start_pos + 1, 1, file_size - start_pos - 1, stdout);
            free(file_content);
        } else {
            // File too large - use simpler approach: read backwards (not efficient but works)
            // For large files, we'll just read the last portion
            logwarn_fmt("tail: file too large, using simple approach");
            SFClose(fd);
            fd = sfx_openReadOnly(full_path);
            if (!sfx_is_valid_fd(fd)) {
                logerror_fmt("tail: cannot reopen '%s': %s (%d)", 
                    argv[file_start], getErrorName(fd), fd);
                return -1;
            }
            
            // Estimate: assume average 80 chars per line, read last portion
            int64_t estimate = tail_lines * 200; // Generous estimate
            uint8_t* tail_buf = malloc(estimate);
            if (tail_buf) {
                // Read file and keep last estimate bytes
                int64_t total = 0;
                int64_t tail_start = 0;
                
                while (1) {
                    if (check_sigint()) {
                        free(tail_buf);
                        SFClose(fd);
                        return -1;  // Interrupted
                    }
                    uint32_t bytes_read = sfx_read(fd, buffer, sizeof(buffer));
                    if (bytes_read == 0) break;
            
            total += bytes_read;
                    if (total <= estimate) {
                        memcpy(tail_buf + tail_start, buffer, bytes_read);
                        tail_start += bytes_read;
                    } else {
                        memmove(tail_buf, tail_buf + (total - estimate), estimate - (total - estimate));
                        memcpy(tail_buf + estimate - bytes_read, buffer, bytes_read);
                        tail_start = estimate;
                    }
                }
                
                // Count lines from end
                int lines = 0;
                int64_t pos = tail_start - 1;
                while (pos >= 0 && lines < tail_lines) {
                    if (tail_buf[pos] == '\n') lines++;
                    if (lines < tail_lines) pos--;
                }
                
                if (pos < 0) pos = -1;
                fwrite(tail_buf + pos + 1, 1, tail_start - pos - 1, stdout);
                free(tail_buf);
            }
        }
    }
    
    SFClose(fd);
    return 0;
}

static const char* tail_aliases[] = { NULL };

const CommandDescriptor cmd_tail_desc = {
    .name = "tail",
    .aliases = tail_aliases,
    .min_prefix_len = 2,
    .description = "Print last lines or bytes of file",
    .usage = "tail [OPTION]... FILE",
    .help_text = "Prints the last 10 lines (or specified number of bytes) of a file.\n"
                 "  Options:\n"
                 "    -n, --lines=N       print last N lines (default: 10)\n"
                 "    -c, --bytes=N      print last N bytes\n"
                 "    -q, --quiet         never print file headers\n"
                 "    -v, --verbose       always print file headers\n"
                 "  Example: tail -n 20 file.txt",
    .execute = cmd_tail
};

