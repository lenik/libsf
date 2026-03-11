#include "../sf-cmd.h"
#include <bas/cli/opt_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int cmd_label(int argc, char** argv) {
    drive_config *config = NULL;

    // Parse options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    opt_parser_t parser;
    opt_parser_init(&parser);

    int show_help = 0;
    int opt;

    while ((opt = opt_parse_long(&parser, argc, argv, "h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'h':
                show_help = 1;
                break;
            default:
                return -1;
        }
    }

    if (show_help) {
        printf("Usage: label [OPTION] [DRIVE:] [TEXT]\n");
        printf("Get or set the drive label stored in /.rc/label.txt\n");
        printf("\n");
        printf("Options:\n");
        printf("  -h, --help    Show this help message\n");
        printf("\n");
        printf("Arguments:\n");
        printf("  DRIVE:        Optional drive specification (e.g., A:)\n");
        printf("  TEXT          Label text to set (if omitted, displays current label)\n");
        return 0;
    }

    // Check for drive specification and text
    const char* drive_spec = NULL;
    const char* label_text = NULL;

    if (parser.optind < argc) {
        char* arg = argv[parser.optind];

        // Check if this looks like a drive specification (ends with ':')
        if (strlen(arg) >= 2 && arg[strlen(arg) - 1] == ':') {
            drive_spec = arg;
            parser.optind++;

            // Check if there's text after the drive spec
            if (parser.optind < argc) {
                label_text = argv[parser.optind];
            }
        } else {
            // Not a drive spec, treat as label text
            label_text = arg;
        }
    }

    // Handle drive specification
    if (drive_spec) {
        // Convert drive spec to config (e.g., "A:" -> find config for "A:")
        char drive_name[4] = {0};
        drive_name[0] = drive_spec[0];
        drive_name[1] = ':';
        drive_name[2] = '\0';

        config = find_config(drive_name);
        if (!config) {
            logerror_fmt("label: drive %s not found", drive_name);
            return -1;
        }
    } else {
        // Use current/default config
        config = require_config();
    }

    // If no text provided, get the label
    if (!label_text) {
        char* label = sfx_get_label(config);
        if (!label) {
            if (drive_spec) {
                printf("No label set for drive %s\n", drive_spec);
            } else {
                printf("No label set\n");
            }
            return 0;
        }

        if (drive_spec) {
            printf("%s: %s\n", drive_spec, label);
        } else {
            printf("%s\n", label);
        }
        free(label);
        return 0;
    }

    // Set the label
    // Validate label (basic checks)
    if (strlen(label_text) == 0) {
        logerror_fmt("label: label cannot be empty");
        return -1;
    }

    if (strlen(label_text) > 255) {
        logerror_fmt("label: label too long (maximum 255 characters)");
        return -1;
    }

    // Set the label
    int result = sfx_set_label(config, label_text);
    if (result != 0) {
        if (drive_spec) {
            logerror_fmt("Failed to set label for drive %s: %s", drive_spec, getErrorName(result));
        } else {
            logerror_fmt("Failed to set label: %s", getErrorName(result));
        }
        return -1;
    }

    if (drive_spec) {
        printf("Label set successfully for drive %s\n", drive_spec);
    } else {
        printf("Label set successfully\n");
    }
    return 0;
}

static const char* label_aliases[] = { NULL };

const CommandDescriptor cmd_label_desc = {
    .name = "label",
    .aliases = label_aliases,
    .min_prefix_len = 3,
    .description = "Get or set the drive label",
    .usage = "label [OPTION] [DRIVE:] [TEXT]",
    .help_text = "Get or set the drive label stored in /.rc/label.txt.\n"
                 "  -h, --help    Show help message\n"
                 "  DRIVE:        Optional drive specification (e.g., A:)\n"
                 "  TEXT          Label text to set (if omitted, displays current label)\n"
                 "Without TEXT, displays the current label.\n"
                 "With TEXT, sets the label.",
    .execute = cmd_label
};