#include "../sf-cmd.h"
#include <bas/cli/opt_parser.h>
#include <bas/io/fileent_list.h>
#include <stdio.h>
#include <string.h>

// Recursively delete a directory and its contents
static int delete_recursive(const char* path, int force, int interactive, int verbose) {
    drive_config *config = require_config();
    // Get directory contents
    int error = 0;
    fileent_list* list = sfx_readDir(config, path, &error);
    if (!list) {
        if (error == 600) {
            // Empty directory - can delete directly
            // Continue to delete the directory itself below
        } else {
            if (!force) {
                logerror_fmt("Cannot access directory: %s (error code: %d, %s)", path, error, getErrorName(error));
            }
            return -1;
        }
    }
    
    // Delete all contents first (if directory is not empty)
    if (list) {
        for (size_t i = 0; i < list->count; i++) {
            if (check_sigint()) {
                fileent_list_free(list);
                return -1;
            }
            
            const fileent* ent = fileent_list_get(list, i);
            if (!ent || !ent->name) continue;
            
            // Build full path for the entry
            char item_path[MAX_PATH];
            if (strcmp(path, "/") == 0) {
                snprintf(item_path, sizeof(item_path), "/%s", ent->name);
            } else {
                snprintf(item_path, sizeof(item_path), "%s/%s", path, ent->name);
            }
            
            if (ent->is_dir) {
                // Recursively delete subdirectory
                if (delete_recursive(item_path, force, interactive, verbose) != 0 && !force) {
                    fileent_list_free(list);
                    return -1;
                }
            } else {
                // Delete file
                if (interactive) {
                    printf("rm: remove file '%s'? ", item_path);
                    fflush(stdout);
                    char response[10];
                    if (fgets(response, sizeof(response), stdin) == NULL) {
                        continue;
                    }
                    if (response[0] != 'y' && response[0] != 'Y') {
                        continue;
                    }
                }
                
                if (verbose) {
                    loglog_fmt("Removing file: %s", item_path);
                }
                
                int result = sfx_delete(config, item_path);
                if (result != 0) {
                    if (!force) {
                        logerror_fmt("Failed to remove file: %s (error code: %d, %s)", 
                            item_path, result, getErrorName(result));
                        fileent_list_free(list);
                        return -1;
                    }
                } else if (verbose) {
                    loginfo_fmt("Removed file: %s", item_path);
                    printf("removed '%s'\n", item_path);
                }
            }
        }
        
        fileent_list_free(list);
    }
    
    // Now delete the directory itself
    if (interactive) {
        printf("rm: remove directory '%s'? ", path);
        fflush(stdout);
        char response[10];
        if (fgets(response, sizeof(response), stdin) == NULL) {
            return -1;
        }
        if (response[0] != 'y' && response[0] != 'Y') {
            return -1;
        }
    }
    
    if (verbose) {
        loglog_fmt("Removing directory: %s", path);
    }
    
    int result = sfx_removeDir(config, path);
    if (result != 0) {
        if (!force) {
            logerror_fmt("Failed to remove directory: %s (error code: %d, %s)", 
                path, result, getErrorName(result));
            return -1;
        }
    } else if (verbose) {
        loginfo_fmt("Removed directory: %s", path);
        printf("removed '%s'\n", path);
    }
    
    return 0;
}

int cmd_rm(int argc, char** argv) {
    int force = 0;      // -f flag
    int interactive = 0; // -i flag
    int verbose = 0;    // -v flag
    int recursive = 0;  // -r flag
    
    static struct option long_options[] = {
        {"force", no_argument, 0, 'f'},
        {"interactive", no_argument, 0, 'i'},
        {"verbose", no_argument, 0, 'v'},
        {"recursive", no_argument, 0, 'r'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    int show_help_flag = 0;
    while ((opt = opt_parse_long(&parser, argc, argv, "fivrh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'f':
                force = 1;
                break;
            case 'i':
                interactive = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            case 'r':
                recursive = 1;
                break;
            case 'h':
                show_help_flag = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help_flag) {
        printf("Usage: rm [OPTION]... FILE...\n");
        printf("Remove files or directories.\n\n");
        printf("Options:\n");
        printf("  -f, --force         ignore nonexistent files, never prompt\n");
        printf("  -i, --interactive   prompt before every removal\n");
        printf("  -v, --verbose       explain what is being done\n");
        printf("  -r, --recursive     remove directories and their contents recursively\n");
        printf("  -h, --help          display this help and exit\n");
        return 0;
    }
    
    if (parser.optind >= argc) {
        printf("Usage: rm [OPTION]... FILE...\n");
        printf("Try 'rm --help' for more information.\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    int error_count = 0;
    for (int i = parser.optind; i < argc; i++) {
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        
        // Check if it's a file
        uint32_t attr = sfx_getAttrEx(config, full_path);
        if (attr == FILE_ATTR_INVALID) {
            if (!force) {
                logerror_fmt("File does not exist: %s", argv[i]);
                error_count++;
            }
            continue;
        }
        
        if ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
            if (recursive) {
                // Recursively delete directory
                if (delete_recursive(full_path, force, interactive, verbose) != 0) {
                    if (!force) {
                        error_count++;
                    }
                }
            } else {
                if (!force) {
                    logerror_fmt("Is a directory: %s (use -r to remove recursively or rmdir)", argv[i]);
                    error_count++;
                }
            }
            continue;
        }
        
        // Interactive prompt
        if (interactive) {
            printf("rm: remove file '%s'? ", argv[i]);
            fflush(stdout);
            char response[10];
            if (fgets(response, sizeof(response), stdin) == NULL) {
                continue;
            }
            if (response[0] != 'y' && response[0] != 'Y') {
                continue;
            }
        }
        
        if (verbose) {
            loglog_fmt("Removing file: %s", full_path);
        }
        int result = sfx_delete(config, full_path);
        
        if (result != 0) {
            if (!force) {
                logerror_fmt("Failed to remove file: %s (error code: %d, %s)", 
                    argv[i], result, getErrorName(result));
                error_count++;
            }
        } else {
            if (verbose) {
                loginfo_fmt("Removed file: %s", argv[i]);
                printf("removed '%s'\n", argv[i]);
            } else {
                loginfo_fmt("Removed file: %s", argv[i]);
            }
        }
    }
    return (error_count > 0) ? -1 : 0;
}

static const char* rm_aliases[] = { "delete", NULL };

const CommandDescriptor cmd_rm_desc = {
    .name = "rm",
    .aliases = rm_aliases,
    .min_prefix_len = 2,
    .description = "Remove file",
    .usage = "rm <path> or delete <path>",
    .help_text = "Removes a file.\n  Example: rm file.txt or delete /home/oldfile",
    .execute = cmd_rm
};


