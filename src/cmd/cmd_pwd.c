#include "sf-cmd.h"
#include <stdio.h>

int cmd_pwd(const char* args) {
    (void)args;
    logmesg("Executing 'pwd' command");
    printf("%s\n", current_path);
    return 0;
}

static const char* pwd_aliases[] = { NULL };

const CommandDescriptor cmd_pwd_desc = {
    .name = "pwd",
    .aliases = pwd_aliases,
    .min_prefix_len = 3,
    .description = "Print current path",
    .usage = "pwd",
    .help_text = "Prints the current working directory.",
    .execute = cmd_pwd
};

