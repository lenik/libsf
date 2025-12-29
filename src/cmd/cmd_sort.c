#include "sf-cmd.h"
#include "sf-base.h"
#include <stdlib.h>
#include <string.h>

int cmd_sort(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: sort <file>\n");
        return -1;
    }
    
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), args);
    
    int fd = sfx_openReadOnly(full_path);
    if (!sfx_is_valid_fd(fd)) {
        logerror_fmt("Failed to open file: %s (error code: %d, %s)", 
            args, fd, getErrorName(fd));
        return -1;
    }
    
    // Read entire file into memory
    char* content = NULL;
    size_t content_size = 0;
    uint8_t buffer[BUFFER_SIZE];
    uint32_t bytes_read;
    
    while ((bytes_read = sfx_read(fd, buffer, sizeof(buffer))) > 0) {
        if (check_sigint()) {
            if (content) free(content);
            SFClose(fd);
            return -1;  // Interrupted
        }
        content = realloc(content, content_size + bytes_read + 1);
        if (!content) {
            logerror_fmt("Out of memory");
            SFClose(fd);
            return -1;
        }
        memcpy(content + content_size, buffer, bytes_read);
        content_size += bytes_read;
    }
    SFClose(fd);
    
    if (content) {
        content[content_size] = '\0';
        
        // Split into lines and sort
        char** lines = NULL;
        int line_count = 0;
        char* line = strtok(content, "\n");
        while (line) {
            lines = realloc(lines, (line_count + 1) * sizeof(char*));
            lines[line_count] = strdup(line);
            line_count++;
            line = strtok(NULL, "\n");
        }
        
        // Simple bubble sort (could be improved)
        for (int i = 0; i < line_count - 1; i++) {
            if (check_sigint()) {
                // Free lines and content
                for (int j = 0; j < line_count; j++) {
                    free(lines[j]);
                }
                free(lines);
                free(content);
                return -1;  // Interrupted
            }
            for (int j = 0; j < line_count - i - 1; j++) {
                if (strcmp(lines[j], lines[j + 1]) > 0) {
                    char* temp = lines[j];
                    lines[j] = lines[j + 1];
                    lines[j + 1] = temp;
                }
            }
        }
        
        // Print sorted lines
        for (int i = 0; i < line_count; i++) {
            if (check_sigint()) {
                // Free remaining lines
                for (int j = i; j < line_count; j++) {
                    free(lines[j]);
                }
                free(lines);
                free(content);
                return -1;  // Interrupted
            }
            printf("%s\n", lines[i]);
            free(lines[i]);
        }
        free(lines);
        free(content);
    }
    return 0;
}

static const char* sort_aliases[] = { "s", NULL };

const CommandDescriptor cmd_sort_desc = {
    .name = "sort",
    .aliases = sort_aliases,
    .min_prefix_len = 2,
    .description = "Sort file contents",
    .usage = "sort <file>",
    .help_text = "Sorts the lines of a file alphabetically.\n  Example: sort /home/list.txt",
    .execute = cmd_sort
};

