#include "../sf-cmd.h"
#include <bas/cli/opt_parser.h>
#include <string.h>
#include <stdio.h>

int cmd_mv(int argc, char** argv) {
    int force = 0;      // -f flag
    int interactive = 0; // -i flag
    int verbose_count = 0;  // -v flag count
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    parser.opterr = 0;  // Don't print errors ourselves
    
    static struct option long_options[] = {
        {"force", no_argument, 0, 'f'},
        {"interactive", no_argument, 0, 'i'},
        {"verbose", no_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int show_help_flag = 0;
    int has_error = 0;
    while ((opt = opt_parse_long(&parser, argc, argv, "fivh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'f':
                force = 1;
                break;
            case 'i':
                interactive = 1;
                break;
            case 'v':
                verbose_count++;
                log_more();
                break;
            case 'h':
                show_help_flag = 1;
                break;
            case '?':
                // Unknown option - getopt_long already printed error message
                has_error = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: mv [OPTION]... SOURCE... DEST\n");
        printf("Rename SOURCE(s) to DEST.\n\n");
        printf("Options:\n");
        printf("  -f, --force         do not prompt before overwriting\n");
        printf("  -i, --interactive   prompt before overwrite\n");
        printf("  -v, --verbose       explain what is being done (can be repeated)\n");
        printf("  -h, --help          display this help and exit\n");
        return 0;
    }
    
    if (has_error) {
        return -1;
    }
    
    if (parser.optind + 2 > argc) {
        printf("Usage: mv [OPTION]... SOURCE... DEST\n");
        printf("Try 'mv --help' for more information.\n");
        return -1;
    }
    
    int source_count = argc - parser.optind - 1;
    char* dest_name = argv[argc - 1];
    
    if (source_count < 1) {
        printf("Usage: mv [OPTION]... SOURCE... DEST\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    char dest_path[MAX_PATH];
    build_full_path(dest_path, sizeof(dest_path), dest_name);
    
    // Check if destination is a directory
    uint32_t dest_attr = sfx_getAttrEx(config, dest_path);
    int dest_is_dir = (dest_attr != FILE_ATTR_INVALID && (dest_attr & FILE_ATTR_DIR) == FILE_ATTR_DIR);
    
    // If multiple sources, destination must be a directory
    if (source_count > 1 && !dest_is_dir) {
        logerror_fmt("Target '%s' is not a directory", dest_name);
        return -1;
    }
    
    int error_count = 0;
    
    // Process each source
    for (int i = 0; i < source_count; i++) {
        char* src_name = argv[parser.optind + i];
        char src_path[MAX_PATH];
        build_full_path(src_path, sizeof(src_path), src_name);
        
        // Build destination path
        char final_dest_path[MAX_PATH];
        if (dest_is_dir) {
            // Destination is a directory, append source filename
            const char* src_filename = strrchr(src_name, '/');
            if (src_filename) {
                src_filename++; // Skip '/'
            } else {
                src_filename = src_name;
            }
            
            if (strcmp(dest_path, "/") == 0) {
                snprintf(final_dest_path, sizeof(final_dest_path), "/%s", src_filename);
            } else {
                snprintf(final_dest_path, sizeof(final_dest_path), "%s/%s", dest_path, src_filename);
            }
        } else {
            // Single source, destination is a file
            strncpy(final_dest_path, dest_path, sizeof(final_dest_path) - 1);
            final_dest_path[sizeof(final_dest_path) - 1] = '\0';
        }
        
        // Check if destination exists
        uint32_t final_dest_attr = sfx_getAttrEx(config, final_dest_path);
        if (final_dest_attr != FILE_ATTR_INVALID && !force) {
            if (interactive) {
                printf("mv: overwrite '%s'? ", final_dest_path);
                fflush(stdout);
                char response[10];
                if (fgets(response, sizeof(response), stdin) == NULL) {
                    error_count++;
                    continue;
                }
                if (response[0] != 'y' && response[0] != 'Y') {
                    continue;
                }
            } else {
                logerror_fmt("Destination file already exists: %s (use -f to force)", final_dest_path);
                error_count++;
                continue;
            }
        }
        
        if (verbose_count > 0) {
            loglog_fmt("Renaming file: %s to %s", src_path, final_dest_path);
            printf("'%s' -> '%s'\n", src_name, final_dest_path);
        }
        
        int result = sfx_rename(config, src_path, final_dest_path);
        if (result != 0) {
            logerror_fmt("Failed to rename file: %s -> %s (error code: %d, %s)", 
                src_name, final_dest_path, result, getErrorName(result));
            error_count++;
        } else {
            loginfo_fmt("Renamed file: %s to %s", src_name, final_dest_path);
        }
    }
    
    return (error_count > 0) ? -1 : 0;
}

static const char* mv_aliases[] = { "rename", NULL };

const CommandDescriptor cmd_mv_desc = {
    .name = "mv",
    .aliases = mv_aliases,
    .min_prefix_len = 2,
    .description = "Rename a file or directory",
    .usage = "mv [OPTION]... SOURCE... DEST",
    .help_text = "Renames file(s) or directory(ies).\n  Example: mv old.txt new.txt or mv file1 file2 dir/",
    .execute = cmd_mv
};

