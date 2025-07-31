#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function declarations for the SH* functions exported by the library
extern int SHFindFirstFileA(const char* pattern, void* find_data);
extern int SHFindNextFileA(void* find_data);
extern int SHFindClose(void* find_data);
extern unsigned int SHGetFileAttributesA(const char* path);

// Structure to hold file information (simplified version)
typedef struct {
    unsigned int attributes;
    char file_name[260];
} FindData;

// Constants for file attributes
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010

#define MAX_PATH_DEPTH 100

// Function to print the directory tree with proper indentation
void print_tree(const char* path, int depth, int is_last[]) {
    char search_pattern[512];
    FindData find_data;
    int result;
    int item_count = 0;
    int current_item = 0;
    int i;
    
    // Create search pattern
    snprintf(search_pattern, sizeof(search_pattern), "%s/*", path);
    
    // Find first file
    result = SHFindFirstFileA(search_pattern, &find_data);
    if (result == 0) {
        // No files found
        return;
    }
    
    // Count items first
    FindData count_data;
    char count_pattern[512];
    snprintf(count_pattern, sizeof(count_pattern), "%s/*", path);
    int count_result = SHFindFirstFileA(count_pattern, &count_data);
    if (count_result != 0) {
        do {
            // Skip "." and ".." entries
            if (strcmp(count_data.file_name, ".") != 0 && strcmp(count_data.file_name, "..") != 0) {
                item_count++;
            }
        } while (SHFindNextFileA(&count_data));
        SHFindClose(&count_data);
    }
    
    // Process entries
    current_item = 0;
    do {
        // Skip "." and ".." entries
        if (strcmp(find_data.file_name, ".") == 0 || strcmp(find_data.file_name, "..") == 0) {
            continue;
        }
        
        current_item++;
        int is_last_entry = (current_item == item_count);
        int is_dir = (find_data.attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        
        // Print indentation
        for (i = 0; i < depth; i++) {
            if (i == depth - 1) {
                printf("%s", is_last_entry ? "`-- " : "|-- ");
            } else {
                printf("%s", is_last[i] ? "    " : "|   ");
            }
        }
        
        // Print the name
        printf("%s\n", find_data.file_name);
        
        // If it's a directory, recurse into it
        if (is_dir) {
            // Build full path
            char full_path[512];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, find_data.file_name);
            
            // Update is_last array for the next recursion level
            is_last[depth] = is_last_entry;
            
            // Recurse
            print_tree(full_path, depth + 1, is_last);
        }
    } while (SHFindNextFileA(&find_data));
    
    SHFindClose(&find_data);
}

int main(int argc, char* argv[]) {
    char* root_path;
    int is_last[MAX_PATH_DEPTH] = {0};
    
    if (argc < 2) {
        printf("Usage: %s <path>\n", argv[0]);
        printf("Example: %s /\n", argv[0]);
        return 1;
    }
    
    root_path = argv[1];
    
    printf("%s\n", root_path);
    print_tree(root_path, 0, is_last);
    
    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fsshellc_lib.h"

#define MAX_PATH_DEPTH 100

// Function to print the directory tree with proper indentation
void print_tree(const char* path, int depth, int is_last[]) {
    char* file_list = NULL;
    int32_t count = 0;
    int32_t result;
    char* current_pos;
    char* next_item;
    char full_path[512];
    int item_count = 0;
    int i;
    int current_item = 0;

    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    result = SFGetFileListEx(path, &file_list, &count);
    if (result != 0) {
        // Just silently return if we can't get the file list
        if (file_list) free(file_list);
        return;
    }

    if (count <= 0) {
        if (file_list) free(file_list);
        return;
    }

    current_pos = file_list;
    
    // Count items first
    char* temp_pos = current_pos;
    while (temp_pos && *temp_pos) {
        item_count++;
        temp_pos = strstr(temp_pos, "<item>");
        if (temp_pos) temp_pos += strlen("<item>");
    }

    while (current_pos && *current_pos) {
        current_item++;
        int is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            is_dir = 1;
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            is_dir = 0;
            name_start = current_pos + 6;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, "<item>");
            if (item_end) {
                name_len = item_end - name_start;
                next_item = item_end + strlen("<item>");
            } else {
                name_len = strlen(name_start);
                next_item = NULL;
            }
            
            // Print indentation
            for (i = 0; i < depth; i++) {
                if (i == depth - 1) {
                    printf("%s", (current_item == item_count) ? "`-- " : "|-- ");
                } else {
                    printf("%s", is_last[i] ? "    " : "|   ");
                }
            }
            
            // Print the name
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            printf("%s\n", name);
            
            // If it's a directory, recurse into it
            if (is_dir) {
                // Build full path
                snprintf(full_path, sizeof(full_path), "%s%s%s", 
                        path, 
                        (path[strlen(path)-1] == '\\' || path[strlen(path)-1] == '/') ? "" : "/", 
                        name);
                
                // Update is_last array for the next recursion level
                is_last[depth] = (current_item == item_count);
                
                // Recurse
                print_tree(full_path, depth + 1, is_last);
            }
        }
        
        current_pos = next_item;
    }
    
    if (file_list) free(file_list);
}

int main(int argc, char* argv[]) {
    char* root_path;
    int is_last[MAX_PATH_DEPTH] = {0};
    
    if (argc < 2) {
        printf("Usage: %s <path>\n", argv[0]);
        printf("Example: %s 0:\\\n", argv[0]);
        return 1;
    }
    
    root_path = argv[1];
    
    printf("%s\n", root_path);
    print_tree(root_path, 0, is_last);
    
    return 0;
}