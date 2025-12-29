#include "sf-cmd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cmd_loglevel(const char* args) {
    if (args && strlen(args) > 0) {
        // Set log level
        int level = atoi(args);
        set_loglevel(level);
        printf("Log level set to: %d\n", level);
    } else {
        // Get current log level
        printf("Current log level: %d\n", get_loglevel());
    }
    return 0;
}

int cmd_quiet(const char* args) {
    (void)args;
    log_less();
    printf("Quiet mode enabled (log level: %d)\n", get_loglevel());
    return 0;
}

int cmd_verbose(const char* args) {
    (void)args;
    log_more();
    printf("Verbose mode enabled (log level: %d)\n", get_loglevel());
    return 0;
}

static const char* loglevel_aliases[] = { NULL };

const CommandDescriptor cmd_loglevel_desc = {
    .name = "loglevel",
    .aliases = loglevel_aliases,
    .min_prefix_len = 2,
    .description = "Get or set logging level",
    .usage = "loglevel [level]",
    .help_text = "Gets or sets the current logging verbosity level.\n  Levels: 0=quiet, 1=normal, 2=info, 3=log, 4=debug\n  Example: loglevel 3 (set to log level)\n           loglevel (show current level)",
    .execute = cmd_loglevel
};

static const char* quiet_aliases[] = { "-q", "--quiet", NULL };

const CommandDescriptor cmd_quiet_desc = {
    .name = "quiet",
    .aliases = quiet_aliases,
    .min_prefix_len = 1,
    .description = "Enable quiet mode",
    .usage = "quiet or -q or --quiet",
    .help_text = "Enables quiet mode (reduces logging verbosity).",
    .execute = cmd_quiet
};

static const char* verbose_aliases[] = { "-v", "--verbose", NULL };

const CommandDescriptor cmd_verbose_desc = {
    .name = "verbose",
    .aliases = verbose_aliases,
    .min_prefix_len = 1,
    .description = "Enable verbose mode",
    .usage = "verbose or -v or --verbose",
    .help_text = "Enables verbose mode (increases logging verbosity).",
    .execute = cmd_verbose
};

