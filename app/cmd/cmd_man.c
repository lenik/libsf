/*
 * SF-SDK - Secure File System SDK
 * Copyright (C) 2025-2026 Lenik <sfsdk@bodz.net>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

// Default paths if config.h is not available
#ifndef PREFIX
#define PREFIX "/usr"
#endif
#ifndef SF_MANDIR
#define SF_MANDIR PREFIX "/share/man/sf-cmd"
#endif

// Function to check if a file exists
static int file_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

// Function to find man page in search order
static char* find_man_page(const char* cmd_name) {
    static char path_buffer[MAX_PATH];
    
    // Search order:
    // 1. project dir/src/cmd/<cmd>.[1-9] (new location)
    // 2. <prefix>/share/man/sf-cmd/<cmd>.[1-9]
    
    char project_src_cmd[MAX_PATH] = {0};
    const char* proj_dir = project_dir;
    if (proj_dir) {
        snprintf(project_src_cmd, sizeof(project_src_cmd), "%s/src/cmd", proj_dir);
    }
    
    const char* search_dirs[] = {
        project_src_cmd[0] != '\0' ? project_src_cmd : NULL,
        SF_MANDIR,
        NULL
    };
    
    const char* extensions[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", NULL };
    
    for (int i = 0; search_dirs[i] != NULL; i++) {
        if (strlen(search_dirs[i]) == 0) {
            continue;  // Skip empty entries
        }
        for (int j = 0; extensions[j] != NULL; j++) {
            snprintf(path_buffer, sizeof(path_buffer), "%s/%s.%s", 
                    search_dirs[i], cmd_name, extensions[j]);
            
            if (file_exists(path_buffer)) {
                return path_buffer;
            }
            
            // Also try with .gz extension
            snprintf(path_buffer, sizeof(path_buffer), "%s/%s.%s.gz", 
                    search_dirs[i], cmd_name, extensions[j]);
            
            if (file_exists(path_buffer)) {
                return path_buffer;
            }
        }
    }
    
    return NULL;
}

// Function to display man page
static int display_man_page(const char* man_path) {
    if (!man_path || strlen(man_path) == 0) {
        return -1;
    }
    
    // Check if file exists before trying to display it
    struct stat st;
    if (stat(man_path, &st) != 0 || !S_ISREG(st.st_mode)) {
        printf("man: cannot open manual page: %s\n", man_path);
        return -1;
    }
    
    char command[MAX_PATH * 2];
    
    // Check if it's a compressed file
    if (strstr(man_path, ".gz") != NULL) {
        snprintf(command, sizeof(command), "zcat '%s' | man -l - 2>/dev/null", man_path);
    } else {
        snprintf(command, sizeof(command), "man -l '%s' 2>/dev/null", man_path);
    }
    
    int result = system(command);
    if (result != 0) {
        // Fallback: try to display as plain text
        FILE* fp = fopen(man_path, "r");
        if (fp) {
            char line[1024];
            while (fgets(line, sizeof(line), fp)) {
                printf("%s", line);
            }
            fclose(fp);
            return 0;
        }
    }
    
    return result;
}

// Function to list available man pages
static void list_man_pages() {
    printf("Available man pages:\n\n");
    
    char project_src_cmd[MAX_PATH] = {0};
    const char* proj_dir = project_dir;
    if (proj_dir) {
        snprintf(project_src_cmd, sizeof(project_src_cmd), "%s/src/cmd", proj_dir);
    }
    
    const char* search_dirs[] = {
        project_src_cmd[0] != '\0' ? project_src_cmd : NULL,
        SF_MANDIR,
        NULL
    };
    
    for (int i = 0; search_dirs[i] != NULL; i++) {
        if (strlen(search_dirs[i]) == 0) {
            continue;  // Skip empty entries
        }
        printf("In %s:\n", search_dirs[i]);
        
        // Use readdir to find man pages matching *.[0-9] or *.[0-9].gz
        DIR* dir = opendir(search_dirs[i]);
        if (dir == NULL) {
            continue;  // Skip if directory cannot be opened
        }
        
        // Store unique command names (without extension)
        char* commands[256];
        int command_count = 0;
        
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL && command_count < 256) {
            const char* name = entry->d_name;
            
            // Skip . and ..
            if (name[0] == '.' && (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'))) {
                continue;
            }
            
            // Check if it's a regular file
            if (entry->d_type != DT_REG && entry->d_type != DT_UNKNOWN) {
                continue;
            }
            
            // Check if filename matches pattern *.[0-9] or *.[0-9].gz
            size_t name_len = strlen(name);
            if (name_len < 3) {  // At least "x.1" or "x.1.gz"
                continue;
            }
            
            // Check for .gz extension first
            if (name_len >= 6 && strcmp(name + name_len - 3, ".gz") == 0) {
                name_len -= 3;  // Remove .gz for further processing
            }
            
            // Check if it ends with .[0-9]
            if (name_len >= 2 && name[name_len - 2] == '.' && 
                name[name_len - 1] >= '1' && name[name_len - 1] <= '9') {
                
                // Extract base name (without .[0-9] or .[0-9].gz)
                char base_name[256];
                strncpy(base_name, name, name_len - 2);
                base_name[name_len - 2] = '\0';
                
                // Check if we already have this command name
                int found = 0;
                for (int j = 0; j < command_count; j++) {
                    if (strcmp(commands[j], base_name) == 0) {
                        found = 1;
                        break;
                    }
                }
                
                // Add if not found
                if (!found && strlen(base_name) > 0) {
                    commands[command_count] = malloc(strlen(base_name) + 1);
                    if (commands[command_count]) {
                        strcpy(commands[command_count], base_name);
                        command_count++;
                    }
                }
            }
        }
        closedir(dir);
        
        // Sort command names
        for (int j = 0; j < command_count - 1; j++) {
            for (int k = j + 1; k < command_count; k++) {
                if (strcmp(commands[j], commands[k]) > 0) {
                    char* temp = commands[j];
                    commands[j] = commands[k];
                    commands[k] = temp;
                }
            }
        }
        
        // Print sorted command names
        for (int j = 0; j < command_count; j++) {
            printf("  %s\n", commands[j]);
            free(commands[j]);
        }
        
        printf("\n");
    }
}

int cmd_man(int argc, char** argv) {
    int show_help = 0;
    int list_pages = 0;
    
    static struct option long_options[] = {
        {"list", no_argument, 0, 'l'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    opt_parser_t parser;
    opt_parser_init(&parser);
    
    int opt;
    while ((opt = opt_parse_long(&parser, argc, argv, "lh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'l':
                list_pages = 1;
                break;
            case 'h':
                show_help = 1;
                break;
            default:
                break;
        }
    }
    
    if (show_help) {
        printf("Usage: man [OPTION]... [COMMAND]\n");
        printf("Display manual pages for SF-CMD commands.\n\n");
        printf("Options:\n");
        printf("  -l, --list         list available man pages\n");
        printf("  -h, --help         display this help and exit\n");
        printf("\nExamples:\n");
        printf("  man ls             show manual for ls command\n");
        printf("  man -l             list all available man pages\n");
        printf("\nSearch order:\n");
        printf("  1. src/cmd/<command>.[1-9]\n");
        printf("  2. %s/<command>.[1-9]\n", SF_MANDIR);
        return 0;
    }

    if (list_pages) {
        list_man_pages();
        return 0;
    }
    
    if (parser.optind >= argc) {
        printf("man: missing command name\n");
        printf("Try 'man --help' for more information.\n");
        return -1;
    }

    const char* cmd_name = argv[parser.optind];
    char* man_path = find_man_page(cmd_name);
    
    if (man_path == NULL) {
        printf("man: no manual entry for '%s'\n", cmd_name);
        printf("Use 'man -l' to see available man pages.\n");
        return -1;
    }
    
    printf("Displaying manual for '%s' from: %s\n", cmd_name, man_path);
    return display_man_page(man_path);
}

static const char* man_aliases[] = { NULL };

const CommandDescriptor cmd_man_desc = {
    .name = "man",
    .aliases = man_aliases,
    .min_prefix_len = 3,
    .description = "Display manual pages for commands",
    .usage = "man [OPTION]... [COMMAND]",
    .help_text = "Displays manual pages for SF-CMD commands.\n  Example: man ls",
    .execute = cmd_man
};
