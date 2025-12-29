#include "sf-cmd.h"
#include "string_list.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void print_tree_recursive(const char* path, const char* prefix, int is_last) {
    // Get file list
    int error = 0;
    string_list* list = sfx_readDir(path, &error);
    if (!list || error != 0) {
        return;
    }
    
    // Parse and sort entries
    char* entries[256];
    int entry_count = 0;
    
    for (size_t i = 0; i < list->count && entry_count < 256; i++) {
        if (check_sigint()) {
            // Free already allocated entries
            for (int j = 0; j < entry_count; j++) {
                free(entries[j]);
            }
            string_list_free(list);
            return;
        }
        
        const char* item = list->items[i];
        if (!item) continue;
        
        int is_dir = 0;
        const char* name_start = NULL;
        
        if (strncmp(item, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            is_dir = 1;
            name_start = item + DIR_PREFIX_LEN;
        } else if (strncmp(item, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            is_dir = 0;
            name_start = item + FILE_PREFIX_LEN;
        } else {
            continue;
        }
        
        int name_len = strlen(name_start);
        entries[entry_count] = malloc(name_len + 2);
        if (entries[entry_count]) {
            strncpy(entries[entry_count], name_start, name_len);
            entries[entry_count][name_len] = is_dir ? 'D' : 'F';
            entries[entry_count][name_len + 1] = '\0';
            entry_count++;
        }
    }
    
    // Sort entries (directories first, then files)
    for (int i = 0; i < entry_count - 1; i++) {
        for (int j = i + 1; j < entry_count; j++) {
            int i_is_dir = (entries[i][strlen(entries[i])] == 'D');
            int j_is_dir = (entries[j][strlen(entries[j])] == 'D');
            
            if ((!i_is_dir && j_is_dir) || 
                ((i_is_dir == j_is_dir) && strcmp(entries[i], entries[j]) > 0)) {
                char* temp = entries[i];
                entries[i] = entries[j];
                entries[j] = temp;
            }
        }
    }
    
    // Print entries
    for (int i = 0; i < entry_count; i++) {
        int name_len = strlen(entries[i]);
        int is_dir = (name_len > 0 && entries[i][name_len - 1] == 'D');
        char* name = entries[i];
        if (name_len > 0 && (name[name_len - 1] == 'D' || name[name_len - 1] == 'F')) {
            name[name_len - 1] = '\0';  // Remove type marker
        }
        
        // Print prefix and entry
        printf("%s", prefix);
        printf("%s", (i == entry_count - 1) ? "└── " : "├── ");
        
        if (is_dir) {
            printf("%s%s%s\n", COLOR_DIR, name, COLOR_RESET);
        } else {
            printf("%s%s%s\n", COLOR_FILE, name, COLOR_RESET);
        }
        
        // Recursively print subdirectories
        if (is_dir) {
            if (check_sigint()) {
                // Free remaining entries
                for (int j = i; j < entry_count; j++) {
                    free(entries[j]);
                }
                string_list_free(list);
                return;
            }
            
            char new_path[MAX_PATH];
            if (strcmp(path, "/") == 0) {
                snprintf(new_path, sizeof(new_path), "/%s", name);
            } else {
                snprintf(new_path, sizeof(new_path), "%s/%s", path, name);
            }
            
            char new_prefix[512];
            snprintf(new_prefix, sizeof(new_prefix), "%s%s    ", 
                    prefix, (i == entry_count - 1) ? " " : "│");
            
            print_tree_recursive(new_path, new_prefix, (i == entry_count - 1));
        }
        
        free(entries[i]);
    }
    
    string_list_free(list);
}

int cmd_tree(const char* args) {
    const char* path = args && strlen(args) > 0 ? args : current_path;
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), path);
    
    // Check if it's a directory
    uint32_t attr = sfx_getAttrEx(full_path);
    if (attr == FILE_ATTR_INVALID) {
        logerror_fmt("Directory does not exist: %s", path);
        return -1;
    }
    if ((attr & FILE_ATTR_DIR) != FILE_ATTR_DIR) {
        logerror_fmt("Not a directory: %s", path);
        return -1;
    }
    
    printf("%s\n", path);
    print_tree_recursive(full_path, "", 1);
    
    return 0;
}

static const char* tree_aliases[] = { NULL };

const CommandDescriptor cmd_tree_desc = {
    .name = "tree",
    .aliases = tree_aliases,
    .min_prefix_len = 2,
    .description = "List directory recursively in tree style",
    .usage = "tree [path]",
    .help_text = "Lists directory contents recursively in a tree format.\n  Example: tree or tree /home",
    .execute = cmd_tree
};

