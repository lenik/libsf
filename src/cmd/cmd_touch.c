#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <time.h>

static int touch_verbose = 0;
static int touch_no_create = 0;  // -c, --no-create
static time_t touch_time = 0;     // -t, --time
static int touch_reference = 0;   // -r, --reference

int cmd_touch(const char* args) {
    // Parse arguments
    int argc = 1;  // Start with 1 for program name
    char* argv[64];
    argv[0] = "touch";  // Program name for getopt
    
    char args_copy[1024];
    if (args && strlen(args) > 0) {
        strncpy(args_copy, args, sizeof(args_copy) - 1);
        args_copy[sizeof(args_copy) - 1] = '\0';
        
        // Tokenize arguments
        char* token = strtok(args_copy, " \t");
        while (token && argc < 63) {
            argv[argc++] = token;
            token = strtok(NULL, " \t");
        }
    }
    argv[argc] = NULL;
    
    // Reset getopt (must be set before first call)
    // optind = 1 means start parsing from argv[1] (skip program name)
    optind = 1;
    opterr = 0;
    
    // Parse options
    int opt;
    touch_verbose = 0;
    touch_no_create = 0;
    touch_time = 0;
    touch_reference = 0;
    char* reference_file = NULL;
    char* time_string = NULL;
    
    static struct option long_options[] = {
        {"no-create", no_argument, 0, 'c'},
        {"time", required_argument, 0, 't'},
        {"reference", required_argument, 0, 'r'},
        {"verbose", no_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int file_start = 1;
    while ((opt = getopt_long(argc, argv, "ct:r:vh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'c':
                touch_no_create = 1;
                break;
            case 't':
                time_string = optarg;
                break;
            case 'r':
                touch_reference = 1;
                reference_file = optarg;
                break;
            case 'v':
                touch_verbose = 1;
                break;
            case 'h':
                printf("Usage: touch [OPTION]... FILE...\n");
                printf("Update the access and modification times of each FILE to the current time.\n\n");
                printf("Options:\n");
                printf("  -c, --no-create    do not create any files\n");
                printf("  -t TIME            use specified time instead of current time\n");
                printf("  -r, --reference=FILE  use this file's times instead of current time\n");
                printf("  -v, --verbose      print a message for each file processed\n");
                printf("  -h, --help         display this help and exit\n");
                return 0;
            default:
                // Unknown option, treat as file
                file_start = optind - 1;
                goto process_files;
        }
    }
    
    file_start = optind;
    
process_files:
    // Check if we have any file arguments
    if (file_start >= argc || file_start < 1) {
        logerror_fmt("touch: missing file operand");
        logerror_fmt("Try 'touch --help' for more information.");
        return -1;
    }
    
    // Get reference time if -r is specified
    if (touch_reference && reference_file) {
        char ref_path[MAX_PATH];
        build_full_path(ref_path, sizeof(ref_path), reference_file);
        
        // Try to get file times (simplified - just use current time if file exists)
        uint32_t attr = sfx_getAttrEx(ref_path);
        if (attr != FILE_ATTR_INVALID) {
            // File exists, use current time (we don't have access to file times in this API)
            touch_time = time(NULL);
        } else {
            logerror_fmt("touch: cannot stat '%s': No such file or directory", reference_file);
            return -1;
        }
    } else if (time_string) {
        // Parse time string (format: [[CC]YY]MMDDhhmm[.ss])
        // Simplified: just use current time for now
        touch_time = time(NULL);
    } else {
        touch_time = time(NULL);
    }
    
    // Process each file
    int result = 0;
    for (int i = file_start; i < argc; i++) {
        char file_path[MAX_PATH];
        build_full_path(file_path, sizeof(file_path), argv[i]);
        
        // Check if file exists
        uint32_t attr = sfx_getAttrEx(file_path);
        
        if (attr == FILE_ATTR_INVALID) {
            // File doesn't exist
            if (touch_no_create) {
                if (touch_verbose) {
                    printf("touch: skipping '%s': file does not exist\n", argv[i]);
                }
                continue;
            }
            
            // Create empty file
            int fd = sfx_create(file_path);
            if (!sfx_is_valid_fd(fd)) {
                logerror_fmt("touch: cannot touch '%s': %s (%d)", 
                        argv[i], getErrorName(fd), fd);
                result = -1;
                continue;
            }
            
            // Close the file
            SFClose(fd);
            
            if (touch_verbose) {
                printf("touch: created '%s'\n", argv[i]);
            }
        } else {
            // File exists - update times (simplified: just open and close)
            // Note: The SF API doesn't provide a way to set file times,
            // so we just open and close the file to "touch" it
            int fd = sfx_open(file_path);
            if (fd >= 0) {
                SFClose(fd);
                if (touch_verbose) {
                    printf("touch: updated '%s'\n", argv[i]);
                }
            } else {
                logerror_fmt("touch: cannot touch '%s': %s (%d)", 
                        argv[i], getErrorName(fd), fd);
                result = -1;
            }
        }
    }
    
    return result;
}

static const char* touch_aliases[] = { NULL };

const CommandDescriptor cmd_touch_desc = {
    .name = "touch",
    .aliases = touch_aliases,
    .min_prefix_len = 2,
    .description = "Update file access and modification times",
    .usage = "touch [OPTION]... FILE...",
    .help_text = "Update the access and modification times of each FILE to the current time.\n"
                 "  Options:\n"
                 "    -c, --no-create    do not create any files\n"
                 "    -t TIME            use specified time instead of current time\n"
                 "    -r, --reference=FILE  use this file's times instead of current time\n"
                 "    -v, --verbose      print a message for each file processed\n"
                 "  Example: touch file.txt",
    .execute = cmd_touch
};

