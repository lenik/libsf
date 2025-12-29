#include "args.h"
#include "string_list.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ARGS_INITIAL_CAPACITY 16

// Internal helper: skip whitespace
static const char* skip_whitespace(const char* p) {
    while (*p && isspace((unsigned char)*p)) {
        p++;
    }
    return p;
}

// Internal helper: parse a single argument
static char* parse_arg(const char** line_ptr, int* error) {
    const char* line = *line_ptr;
    char quote_char = 0;
    int escaped = 0;
    size_t len = 0;
    size_t capacity = 64;
    char* result = malloc(capacity);
    if (!result) {
        *error = -1;
        return NULL;
    }
    
    // Skip leading whitespace
    line = skip_whitespace(line);
    if (!*line) {
        free(result);
        *line_ptr = line;
        return NULL;
    }
    
    while (*line) {
        if (escaped) {
            // Handle escaped character
            if (len + 1 >= capacity) {
                capacity *= 2;
                char* new_result = realloc(result, capacity);
                if (!new_result) {
                    free(result);
                    *error = -1;
                    return NULL;
                }
                result = new_result;
            }
            result[len++] = *line;
            escaped = 0;
            line++;
        } else if (*line == '\\') {
            // Escape character
            escaped = 1;
            line++;
        } else if (quote_char) {
            // Inside quotes
            if (*line == quote_char) {
                // End of quoted string
                quote_char = 0;
                line++;
            } else {
                // Regular character inside quotes
                if (len + 1 >= capacity) {
                    capacity *= 2;
                    char* new_result = realloc(result, capacity);
                    if (!new_result) {
                        free(result);
                        *error = -1;
                        return NULL;
                    }
                    result = new_result;
                }
                result[len++] = *line;
                line++;
            }
        } else if (*line == '\'' || *line == '"') {
            // Start of quoted string (quote is not included in result)
            quote_char = *line;
            line++;
        } else if (isspace((unsigned char)*line)) {
            // End of argument
            break;
        } else {
            // Regular character
            if (len + 1 >= capacity) {
                capacity *= 2;
                char* new_result = realloc(result, capacity);
                if (!new_result) {
                    free(result);
                    *error = -1;
                    return NULL;
                }
                result = new_result;
            }
            result[len++] = *line;
            line++;
        }
    }
    
    // Check for unmatched quote
    if (quote_char) {
        free(result);
        *error = -1;
        return NULL;
    }
    
    // Null-terminate
    result[len] = '\0';
    
    // Update line pointer
    *line_ptr = line;
    
    return result;
}

int args_parse(const char* line, int* argc, char*** argv) {
    if (!line || !argc || !argv) {
        return -1;
    }
    
    *argc = 0;
    *argv = NULL;
    
    char** args = NULL;
    size_t capacity = ARGS_INITIAL_CAPACITY;
    size_t count = 0;
    int error = 0;
    const char* p = line;
    
    args = malloc(capacity * sizeof(char*));
    if (!args) {
        return -1;
    }
    
    while (*p) {
        p = skip_whitespace(p);
        if (!*p) {
            break;
        }
        
        char* arg = parse_arg(&p, &error);
        if (error) {
            // Free already parsed arguments
            for (size_t i = 0; i < count; i++) {
                free(args[i]);
            }
            free(args);
            return -1;
        }
        
        if (!arg) {
            break;
        }
        
        // Add argument to array
        if (count >= capacity) {
            capacity *= 2;
            char** new_args = realloc(args, capacity * sizeof(char*));
            if (!new_args) {
                free(arg);
                for (size_t i = 0; i < count; i++) {
                    free(args[i]);
                }
                free(args);
                return -1;
            }
            args = new_args;
        }
        
        args[count++] = arg;
    }
    
    // Add null terminator after last argument (required for functions like getopt_long)
    // Ensure we have space for the null terminator
    if (count >= capacity) {
        capacity += 1;
        char** new_args = realloc(args, capacity * sizeof(char*));
        if (!new_args) {
            for (size_t i = 0; i < count; i++) {
                free(args[i]);
            }
            free(args);
            return -1;
        }
        args = new_args;
    }
    args[count] = NULL;  // Null terminator
    
    *argc = (int)count;
    *argv = args;
    
    return 0;
}

void args_free(char** argv, int argc) {
    if (!argv) {
        return;
    }
    
    for (int i = 0; i < argc; i++) {
        free(argv[i]);
    }
    free(argv);
}

string_list* args_parse_to_list(const char* line) {
    int argc = 0;
    char** argv = NULL;
    
    if (args_parse(line, &argc, &argv) != 0) {
        return NULL;
    }
    
    string_list* list = string_list_create(argc);
    if (!list) {
        args_free(argv, argc);
        return NULL;
    }
    
    for (int i = 0; i < argc; i++) {
        if (!string_list_add(list, argv[i])) {
            string_list_free(list);
            args_free(argv, argc);
            return NULL;
        }
    }
    
    // Free argv (but not the strings, as they're now owned by string_list)
    // Actually, we need to free the strings since string_list_add duplicates them
    args_free(argv, argc);
    
    return list;
}

