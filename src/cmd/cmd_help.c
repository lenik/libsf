#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>

static void print_command_info(const CommandDescriptor* cmd, void* user_data) {
    (void)user_data;
    printf("  %-20s - %s\n", cmd->usage, cmd->description);
}

void show_help(const char* prog_name) {
    (void)prog_name;
    printf("SF Storage Explorer (Text Mode)\n");
    printf("Available commands:\n");
    enumerate_commands(print_command_info, NULL);
    printf("\n");
    printf("Output redirection:\n");
    printf("  command > file        - Redirect output to file (overwrite)\n");
    printf("  command >> file       - Redirect output to file (append)\n");
    printf("\n");
    printf("Drive switching:\n");
    printf("  <drive>:              - Switch to specified drive\n");
    printf("  Example: /dev/sdb:\n");
    printf("\n");
    printf("Commands support short prefixes when unambiguous (e.g., 'l' for 'ls', 'h' for 'help')\n");
    printf("Each drive maintains its own current working directory (cwd).\n");
    printf("Multiple commands can be separated by ';' on the same line.\n");
}

void show_command_help(const char* cmd) {
    if (!cmd || strlen(cmd) == 0) {
        show_help(NULL);
        return;
    }
    
    // Normalize command (remove leading/trailing spaces)
    char normalized[256];
    strncpy(normalized, cmd, sizeof(normalized) - 1);
    normalized[sizeof(normalized) - 1] = '\0';
    char* p = normalized;
    while (*p == ' ') p++;
    int len = strlen(p);
    while (len > 0 && p[len - 1] == ' ') {
        p[len - 1] = '\0';
        len--;
    }
    
    // Find command in registry
    const CommandDescriptor* cmd_desc = find_command(p);
    if (cmd_desc) {
        // Print command name and aliases
        printf("%s", cmd_desc->name);
        if (cmd_desc->aliases && cmd_desc->aliases[0]) {
            for (int i = 0; cmd_desc->aliases[i]; i++) {
                printf(", %s", cmd_desc->aliases[i]);
            }
        }
        printf(" - %s\n", cmd_desc->description);
        printf("  %s\n", cmd_desc->usage);
        if (cmd_desc->help_text) {
            printf("  %s\n", cmd_desc->help_text);
        }
    } else {
        printf("Unknown command: %s\n", p);
        printf("Type 'help' to see all available commands.\n");
    }
}

int cmd_help(int argc, char** argv) {
    const char* cmd = (argc > 1 && argv[1]) ? argv[1] : NULL;
    show_command_help(cmd);
    return 0;
}

int cmd_quit(int argc, char** argv) {
    (void)argc;
    (void)argv;
    return 1; // Signal to exit
}

static const char* help_aliases[] = { "h", NULL };

const CommandDescriptor cmd_help_desc = {
    .name = "help",
    .aliases = help_aliases,
    .min_prefix_len = 1,
    .description = "Show help for a command",
    .usage = "help [command]",
    .help_text = "Shows help for a specific command or lists all commands if no command is specified.",
    .execute = cmd_help
};

static const char* quit_aliases[] = { "exit", "q", NULL };

const CommandDescriptor cmd_quit_desc = {
    .name = "quit",
    .aliases = quit_aliases,
    .min_prefix_len = 1,
    .description = "Exit the program",
    .usage = "quit or exit",
    .help_text = "Exits the SF Storage Explorer.",
    .execute = cmd_quit
};

