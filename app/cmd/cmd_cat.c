#include "../sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>

int cmd_cat(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: cat <file> [file2] [file3] ...\n");
        return -1;
    }
    
    drive_config *config = require_config();
    
    int error_count = 0;
    
    // Process each file (argv[0] is command name, start from argv[1])
    for (int i = 1; i < argc; i++) {
        if (check_sigint()) {
            return -1;  // Interrupted
        }
        
        char full_path[MAX_PATH];
        build_full_path(full_path, sizeof(full_path), argv[i]);
        
        int fd = sfx_openReadOnly(config, full_path);
        if (!is_valid_fd( fd)) {
            logerror_fmt("cat: %s: %s (error code: %d)", 
                argv[i], getErrorName(fd), fd);
            error_count++;
            continue;
        }
        
        // If multiple files, print filename header
        if (argc > 2) {
            printf("==> %s <==\n", argv[i]);
        }
        
        uint8_t buffer[BUFFER_SIZE];
        uint32_t bytes_read;
        
        while ((bytes_read = sfx_read(config, fd, buffer, sizeof(buffer))) > 0) {
            if (check_sigint()) {
                sfx_close(config, fd);
                return -1;  // Interrupted
            }
            fwrite(buffer, 1, bytes_read, stdout);
        }
        
        sfx_close(config, fd);
        
        // Add separator between files if multiple
        if (i < argc - 1 && argc > 2) {
            printf("\n");
        }
    }
    
    printf("\n");
    
    return (error_count > 0) ? -1 : 0;
}

static const char* cat_aliases[] = { NULL };

const CommandDescriptor cmd_cat_desc = {
    .name = "cat",
    .aliases = cat_aliases,
    .min_prefix_len = 2,
    .description = "Display file contents",
    .usage = "cat <file>",
    .help_text = "Displays the contents of a file.\n  Example: cat /home/file.txt",
    .execute = cmd_cat
};

