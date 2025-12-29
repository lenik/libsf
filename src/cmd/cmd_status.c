#include "sf-cmd.h"
#include "sf-base.h"
#include "logging.h"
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
    
    // File list separators
    printf("File List Separators:\n");
    printf("  DIR_PREFIX: \"%s\" (length: %d)\n", DIR_PREFIX, DIR_PREFIX_LEN);
    printf("  FILE_PREFIX: \"%s\" (length: %d)\n", FILE_PREFIX, FILE_PREFIX_LEN);
    printf("  ITEM_SEPARATOR: \"%s\" (length: %d)\n", ITEM_SEPARATOR, ITEM_SEPARATOR_LEN);
    printf("  DIR_HEAD: \"%s\" (length: %d)\n", DIR_HEAD, DIR_HEAD_LEN);
    printf("  FILE_HEAD: \"%s\" (length: %d)\n", FILE_HEAD, FILE_HEAD_LEN);
    printf("  HEAD_SEPARATOR: \"%s\" (length: %d)\n", HEAD_SEPARATOR, HEAD_SEPARATOR_LEN);
    printf("\n");
    
    // Current path and drive
    printf("Current State:\n");
    printf("  current_path: %s\n", current_path);
    printf("  current_drive: %s\n", current_drive[0] ? current_drive : "(none)");
    printf("  partition_number: %d\n", partition_number);
    printf("  use_specific_partition: %s\n", use_specific_partition ? "yes" : "no");
    printf("\n");
    
    // Drive info
    const char* drive = sfx_getCurrentDrive();
    if (drive) {
        printf("Active Drive:\n");
        printf("  drive: %s\n", drive);
        printf("  partition: %d\n", sfx_getCurrentPartition());
        printf("  num_drives: %d\n", num_drives);
        printf("\n");
    }
    
    // Logging
    printf("Logging:\n");
    printf("  log_level: %d\n", get_loglevel());
    printf("\n");
    
    // Password
    const char* pwd = sfx_getCurrentPassword();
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

