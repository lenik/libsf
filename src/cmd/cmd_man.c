/*
 * SF-SDK - Secure File System SDK
 * Copyright (C) 2025-2026 Lenik <libsf@bodz.net>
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

#include "sf-cmd.h"
#include "sf-base.h"
#include "opt_parser.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

// Default paths if config.h is not available
#ifndef PREFIX
#define PREFIX "/usr/local"
#endif
#ifndef SF_MANDIR
#define SF_MANDIR PREFIX "/share/man/sf-cmd"
#endif

// Function to check if a file exists
static int file_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

// Function to get project directory
static char* get_project_dir(void) {
    static char project_dir[MAX_PATH] = {0};
    static int initialized = 0;
    
    if (initialized) {
        return project_dir[0] != '\0' ? project_dir : NULL;
    }
    
    initialized = 1;
    
    // Try to find project root by looking for common markers
    // Check current directory and parent directories
    char current_path[MAX_PATH];
    if (getcwd(current_path, sizeof(current_path)) == NULL) {
        return NULL;
    }
    
    char search_path[MAX_PATH];
    strncpy(search_path, current_path, sizeof(search_path) - 1);
    search_path[sizeof(search_path) - 1] = '\0';
    
    // Walk up the directory tree looking for project markers
    for (int depth = 0; depth < 10; depth++) {
        char marker_path[MAX_PATH];
        
        // Check for meson.build (project root marker)
        snprintf(marker_path, sizeof(marker_path), "%s/meson.build", search_path);
        if (file_exists(marker_path)) {
            strncpy(project_dir, search_path, sizeof(project_dir) - 1);
            project_dir[sizeof(project_dir) - 1] = '\0';
            logdebug_fmt("get_project_dir: found project root at: %s (meson.build)", project_dir);
            return project_dir;
        }
        
        // Check for Makefile in root
        snprintf(marker_path, sizeof(marker_path), "%s/Makefile", search_path);
        if (file_exists(marker_path)) {
            // Also check if src/cmd directory exists
            char src_cmd_path[MAX_PATH];
            snprintf(src_cmd_path, sizeof(src_cmd_path), "%s/src/cmd", search_path);
            struct stat st;
            if (stat(src_cmd_path, &st) == 0 && S_ISDIR(st.st_mode)) {
                strncpy(project_dir, search_path, sizeof(project_dir) - 1);
                project_dir[sizeof(project_dir) - 1] = '\0';
                logdebug_fmt("get_project_dir: found project root at: %s (Makefile + src/cmd)", project_dir);
                return project_dir;
            }
        }
        
        // Go up one level
        char* last_slash = strrchr(search_path, '/');
        if (last_slash == NULL || last_slash == search_path) {
            break;  // Reached root or can't go up
        }
        *last_slash = '\0';
    }
    
    logdebug_fmt("get_project_dir: project root not found, using current directory: %s", current_path);
    return NULL;
}

// Function to find man page in search order
static char* find_man_page(const char* cmd_name) {
    static char path_buffer[MAX_PATH];
    
    // Search order:
    // 1. project dir/src/cmd/<cmd>.[1-9] (new location)
    // 2. <prefix>/share/man/sf-cmd/<cmd>.[1-9]
    
    char project_src_cmd[MAX_PATH] = {0};
    const char* project_dir = get_project_dir();
    if (project_dir) {
        snprintf(project_src_cmd, sizeof(project_src_cmd), "%s/src/cmd", project_dir);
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
static void list_man_pages(void) {
    printf("Available man pages:\n\n");
    
    char project_src_cmd[MAX_PATH] = {0};
    const char* project_dir = get_project_dir();
    if (project_dir) {
        snprintf(project_src_cmd, sizeof(project_src_cmd), "%s/src/cmd", project_dir);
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
        
        char command[MAX_PATH];
        snprintf(command, sizeof(command), 
                "ls '%s'/*.* 2>/dev/null | sed 's|.*/||' | sed 's|\\.[0-9]\\(\\.gz\\)\\?$||' | sort -u", 
                search_dirs[i]);
        
        FILE* fp = popen(command, "r");
        if (fp != NULL) {
            char line[256];
            while (fgets(line, sizeof(line), fp) != NULL) {
                // Remove newline
                line[strcspn(line, "\n")] = 0;
                if (strlen(line) > 0) {
                    printf("  %s\n", line);
                }
            }
            pclose(fp);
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
