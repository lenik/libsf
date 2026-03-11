#include <bas/cli/args.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Example filename array for testing
static const char* example_files[] = {
    "file1.txt",
    "file2.txt",
    "file3.log",
    "document.pdf",
    "image.png",
    "image.jpg",
    "data.csv",
    "readme.md",
    "config.ini",
    "script.sh",
    NULL  // Sentinel
};

// Enumeration function that filters example_files by prefix
static int enum_names(void *enum_context, const char *prefix, const char *pattern, enum_callback item_cb, void *item_context) {
    if (!item_cb) {
        return -1;
    }
    
    // Get directory path from enum_context (or use current directory)
    const char* dir_path = enum_context ? (const char*)enum_context : ".";
    
    // Enumerate files, filtering by prefix
    for (int i = 0; example_files[i] != NULL; i++) {
        const char* filename = example_files[i];
        
        // Filter by filename prefix (if prefix is provided) - prefix must be matched
        if (prefix && strlen(prefix) > 0) {
            // Check if filename starts with prefix
            if (strncmp(filename, prefix, strlen(prefix)) != 0) {
                continue;  // Skip items that don't match prefix
            }
        }
        
        // Build full path
        char full_path[256];
        if (strcmp(dir_path, "/") == 0 || strcmp(dir_path, ".") == 0) {
            snprintf(full_path, sizeof(full_path), "%s", filename);
        } else {
            snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, filename);
        }
        
        // Call callback - if it returns false, cancel enumeration
        if (!item_cb(full_path, item_context)) {
            return 0;  // Cancelled by callback, but not an error
        }
    }
    
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command_line>\n", argv[0]);
        fprintf(stderr, "\nExample files available:\n");
        for (int i = 0; example_files[i] != NULL; i++) {
            fprintf(stderr, "  %s\n", example_files[i]);
        }
        return 1;
    }
    
    const char* line = argv[1];
    int parsed_argc = 0;
    char** parsed_argv = NULL;
    
    printf("Parsing: '%s'\n", line);
    
    // Parse with wildcard expansion using enum_names
    if (args_parse(enum_names, (void*)".", NULL, line, &parsed_argc, &parsed_argv) != 0) {
        fprintf(stderr, "Error: Failed to parse command line (unmatched quotes?)\n");
        return 1;
    }
    
    printf("Parsed %d arguments:\n", parsed_argc);
    for (int i = 0; i < parsed_argc; i++) {
        printf("  [%d] '%s'\n", i, parsed_argv[i]);
    }
    
    // Test string_list version (with wildcard expansion)
    string_list* list = args_parse_to_list(enum_names, (void*)".", NULL, line);
    if (list) {
        printf("\nString list version (%zu items):\n", string_list_size(list));
        for (size_t i = 0; i < string_list_size(list); i++) {
            printf("  [%zu] '%s'\n", i, string_list_get(list, i));
        }
        string_list_free(list);
    }
    
    args_free(parsed_argv, parsed_argc);
    
    return 0;
}

