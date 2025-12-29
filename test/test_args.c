#include "args.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command_line>\n", argv[0]);
        return 1;
    }
    
    const char* line = argv[1];
    int parsed_argc = 0;
    char** parsed_argv = NULL;
    
    printf("Parsing: '%s'\n", line);
    
    if (args_parse(line, &parsed_argc, &parsed_argv) != 0) {
        fprintf(stderr, "Error: Failed to parse command line (unmatched quotes?)\n");
        return 1;
    }
    
    printf("Parsed %d arguments:\n", parsed_argc);
    for (int i = 0; i < parsed_argc; i++) {
        printf("  [%d] '%s'\n", i, parsed_argv[i]);
    }
    
    // Test string_list version
    string_list* list = args_parse_to_list(line);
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

