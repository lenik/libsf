#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

int cmd_password(const char* args) {
    if (args && strlen(args) > 0) {
        logmesg("Setting drive password");
        int result = SFDiskSetPassword(args);
        if (result != 0) {
            fprintf(stderr, "Failed to set drive password (error code: %d, %s)\n", 
                result, getErrorName(result));
            return -1;
        }
        logmesg("Successfully set drive password");
        printf("Drive password set successfully\n");
    } else {
        // Get current password (show length only for security)
        const char* pwd = sfx_getCurrentPassword();
        if (pwd && strlen(pwd) > 0) {
            printf("Password is set (length: %ld)\n", strlen(pwd));
        } else {
            printf("No password is set\n");
        }
    }
    return 0;
}

static const char* password_aliases[] = { NULL };

const CommandDescriptor cmd_password_desc = {
    .name = "password",
    .aliases = password_aliases,
    .min_prefix_len = 2,
    .description = "Get or set drive password",
    .usage = "password [newpassword]",
    .help_text = "Gets or sets the password for the current drive.\n  Example: password secret123 (sets password)\n           password (shows if password is set)",
    .execute = cmd_password
};

