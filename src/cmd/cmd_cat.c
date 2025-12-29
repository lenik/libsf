#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>

int cmd_cat(const char* args) {
    if (!args || strlen(args) == 0) {
        printf("Usage: cat <file>\n");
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
    
    uint8_t buffer[BUFFER_SIZE];
    uint32_t bytes_read;
    
    while ((bytes_read = sfx_read(fd, buffer, sizeof(buffer))) > 0) {
        if (check_sigint()) {
            SFClose(fd);
            return -1;  // Interrupted
        }
        fwrite(buffer, 1, bytes_read, stdout);
    }
    
    SFClose(fd);
    printf("\n");
    return 0;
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

