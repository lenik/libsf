#include "../sf-cmd.h"
#include "sf-base.h"
#include <bas/log/uselog.h>
#include <stdio.h>
#include <string.h>

int cmd_status(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    printf("=== SF-CMD Internal Status ===\n\n");
    
    // Completion/rlwrap status
    printf("Completion/Readline:\n");
    printf("  is_rlwrapped: %s\n", completion_get_rlwrapped() ? "yes" : "no");
    printf("  use_rledit: %s\n", completion_get_rledit() ? "enabled" : "disabled");
    int rlwrap = completion_get_rlwrap();
    const char* rlwrap_str = (rlwrap == -1) ? "auto" : (rlwrap == 1) ? "enabled" : "disabled";
    printf("  use_rlwrap: %s\n", rlwrap_str);
    printf("\n");

    drive_config *config = require_config();

    // File list separators
    printf("File List Separators:\n");
    printf("  DIR_PREFIX: \"%s\" (length: %d)\n", config->dir_prefix, config->dir_prefix_len);
    printf("  FILE_PREFIX: \"%s\" (length: %d)\n", config->file_prefix, config->file_prefix_len);
    printf("  ITEM_SEPARATOR: \"%s\" (length: %d)\n", config->item_separator, config->item_separator_len);
    printf("  DIR_HEAD: \"%s\" (length: %d)\n", config->dir_head, config->dir_head_len);
    printf("  FILE_HEAD: \"%s\" (length: %d)\n", config->file_head, config->file_head_len);
    printf("  HEAD_SEPARATOR: \"%s\" (length: %d)\n", config->head_separator, config->head_separator_len);
    printf("\n");
    
    // Current path and drive
    printf("Current State:\n");
    const char* current_path = get_workdir();
    printf("  current_path: %s\n", current_path);
    printf("  current_drive: %s\n", config->drive);
    printf("\n");
    
    // Drive info
    const char* drive = config->drive;
    if (drive && strlen(drive) > 0) {
        printf("Active Drive:\n");
        printf("  drive: %s\n", drive);
        printf("  partition: %d\n", config->partition);
        printf("  workdir: %s\n", config->workdir);
        printf("\n");
    }
    
    // Logging
    printf("Logging:\n");
    printf("  log_level: %d\n", get_loglevel());
    printf("\n");
    
    // Password
    const char* pwd = config->password;
    printf("Password:\n");
    printf("  is_set: %s\n", (pwd && strlen(pwd) > 0) ? "yes" : "no");
    if (pwd && strlen(pwd) > 0) {
        printf("  length: %ld\n", strlen(pwd));
    }
    printf("\n");
    
    return 0;
}

static const char* status_aliases[] = { "\\s", NULL };

const CommandDescriptor cmd_status_desc = {
    .name = "status",
    .aliases = status_aliases,
    .min_prefix_len = 2,
    .description = "Show internal status and variables",
    .usage = "status or \\s",
    .help_text = "Displays internal status variables including completion settings, separators, current path, and logging level.",
    .execute = cmd_status
};

