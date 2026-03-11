#include "../sf-cmd.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int cmd_format(int argc, char** argv) {
    drive_config *config = require_config();
    int skip_confirmation = 0;

    // Parse options
    static struct option long_options[] = {
        {"yes", no_argument, 0, 'y'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    opt_parser_t parser;
    opt_parser_init(&parser);

    int show_help = 0;
    int opt;

    while ((opt = opt_parse_long(&parser, argc, argv, "yh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'y':
                skip_confirmation = 1;
                break;
            case 'h':
                show_help = 1;
                break;
            default:
                return -1;
        }
    }

    if (show_help) {
        printf("Usage: format [OPTION]\n");
        printf("Format the current drive partition.\n");
        printf("\n");
        printf("Options:\n");
        printf("  -y, --yes     Skip confirmation prompt\n");
        printf("  -h, --help    Show this help message\n");
        printf("\n");
        printf("WARNING: This will erase all data on the partition!\n");
        printf("The current drive label will be displayed and you will be asked\n");
        printf("to re-type it for confirmation, unless -y or --yes is specified.\n");
        return 0;
    }

    const char* current_path = get_workdir();

    // Get current label for confirmation
    char* current_label = sfx_get_label(config);

    // Confirmation process
    if (!skip_confirmation) {
        if (current_label && strlen(current_label) > 0) {
            printf("Current drive label: %s\n", current_label);
            printf("Please re-type the label to confirm formatting: ");

            char confirmation[256];
            if (!fgets(confirmation, sizeof(confirmation), stdin)) {
                logerror_fmt("format: failed to read confirmation");
                free(current_label);
                return -1;
            }

            // Remove trailing newline
            size_t len = strlen(confirmation);
            if (len > 0 && confirmation[len-1] == '\n') {
                confirmation[len-1] = '\0';
            }

            if (strcmp(current_label, confirmation) != 0) {
                logerror_fmt("format: confirmation failed - labels do not match");
                free(current_label);
                return -1;
            }
        } else {
            printf("No label set for current drive.\n");
            printf("Type 'CONFIRM' to proceed with formatting: ");

            char confirmation[256];
            if (!fgets(confirmation, sizeof(confirmation), stdin)) {
                logerror_fmt("format: failed to read confirmation");
                free(current_label);
                return -1;
            }

            // Remove trailing newline
            size_t len = strlen(confirmation);
            if (len > 0 && confirmation[len-1] == '\n') {
                confirmation[len-1] = '\0';
            }

            if (strcmp("CONFIRM", confirmation) != 0) {
                logerror_fmt("format: confirmation failed - did not type 'CONFIRM'");
                free(current_label);
                return -1;
            }
        }
    }

    free(current_label);

    loglog_fmt("Formatting drive: %s", current_path);
    printf("Formatting drive %s...\n", current_path);
    int result = sfx_format(config, current_path);
    if (result != 0) {
        logerror_fmt("Failed to format drive: %s (error code: %d, %s)",
            current_path, result, getErrorName(result));
        return -1;
    }
    loginfo_fmt("Formatted drive: %s", current_path);
    printf("Drive formatted successfully\n");
    return 0;
}

static const char* format_aliases[] = { NULL };

const CommandDescriptor cmd_format_desc = {
    .name = "format",
    .aliases = format_aliases,
    .min_prefix_len = 6,
    .description = "Format the drive",
    .usage = "format [OPTION]",
    .help_text = "Formats the current drive partition.\n"
                 "  -y, --yes     Skip confirmation prompt\n"
                 "  -h, --help    Show help message\n"
                 "  WARNING: This will erase all data on the partition!\n"
                 "  The current drive label will be displayed and you will be asked\n"
                 "  to re-type it for confirmation, unless -y or --yes is specified.",
    .execute = cmd_format
};

