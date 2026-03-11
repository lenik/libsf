#include "../sf-cmd.h"
#include <bas/cli/cli_parser.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Get alias value by name (exported, for backward compatibility)
// Now uses cli_parser internally
const char* alias_get(const char* name) {
    struct cli_parser* parser = get_cli_parser();
    if (!parser) {
        return NULL;
    }
    return cli_parser_get_alias(parser, name);
}

// Callback for listing aliases
static void list_alias_callback(const char* name, const char* value, void* user_data) {
    (void)user_data;
    printf("alias %s='%s'\n", name, value);
}

int cmd_alias(int argc, char** argv) {
    struct cli_parser* parser = get_cli_parser();
    if (!parser) {
        logerror_fmt("alias: CLI parser not initialized");
        return -1;
    }
    
    if (argc < 2) {
        // List all aliases
        cli_parser_enumerate_aliases(parser, list_alias_callback, NULL);
        return 0;
    }
    
    // Parse alias definition: NAME=value (from argv[1])
    char args_copy[1024];
    strncpy(args_copy, argv[1], sizeof(args_copy) - 1);
    args_copy[sizeof(args_copy) - 1] = '\0';
    
    char* equals = strchr(args_copy, '=');
    if (!equals) {
        logerror_fmt("alias: invalid syntax. Use: alias NAME=value");
        return -1;
    }
    
    *equals = '\0';
    char* name = args_copy;
    char* value = equals + 1;
    
    // Trim name
    while (*name == ' ' || *name == '\t') name++;
    int name_len = strlen(name);
    while (name_len > 0 && (name[name_len - 1] == ' ' || name[name_len - 1] == '\t')) {
        name[name_len - 1] = '\0';
        name_len--;
    }
    
    // Trim value
    while (*value == ' ' || *value == '\t') value++;
    int value_len = strlen(value);
    while (value_len > 0 && (value[value_len - 1] == ' ' || value[value_len - 1] == '\t')) {
        value[value_len - 1] = '\0';
        value_len--;
    }
    
    if (name_len == 0) {
        logerror_fmt("alias: alias name cannot be empty");
        return -1;
    }
    
    if (value_len == 0) {
        // Remove alias if value is empty
        if (cli_parser_remove_alias(parser, name) != 0) {
            logerror_fmt("alias: alias '%s' not found", name);
            return -1;
        }
    } else {
        // Set alias
        if (cli_parser_set_alias(parser, name, value) != 0) {
            logerror_fmt("alias: failed to set alias");
            return -1;
        }
    }
    
    return 0;
}

int cmd_unalias(int argc, char** argv) {
    struct cli_parser* parser = get_cli_parser();
    if (!parser) {
        logerror_fmt("unalias: CLI parser not initialized");
        return -1;
    }
    
    if (argc < 2) {
        logerror_fmt("unalias: usage: unalias NAME");
        return -1;
    }
    
    const char* name = argv[1];
    
    if (!name || strlen(name) == 0) {
        logerror_fmt("unalias: alias name cannot be empty");
        return -1;
    }
    
    // Check if alias exists
    if (!cli_parser_get_alias(parser, name)) {
        logerror_fmt("unalias: alias '%s' not found", name);
        return -1;
    }
    
    if (cli_parser_remove_alias(parser, name) != 0) {
        logerror_fmt("unalias: failed to remove alias '%s'", name);
        return -1;
    }
    
    return 0;
}

// Initialize default aliases (now a no-op, handled by cli_parser initialization)
void init_default_aliases(void) {
    // Aliases are now initialized in initialize_sf_cmd() using cli_parser
    // This function is kept for backward compatibility
}

// Get all aliases for completion (exported)
void alias_enumerate(void (*callback)(const char* name, const char* value, void* user_data), void* user_data) {
    struct cli_parser* parser = get_cli_parser();
    if (!parser) {
        return;
    }
    cli_parser_enumerate_aliases(parser, callback, user_data);
}

static const char* alias_aliases[] = { NULL };

const CommandDescriptor cmd_alias_desc = {
    .name = "alias",
    .aliases = alias_aliases,
    .min_prefix_len = 2,
    .description = "Define or list aliases",
    .usage = "alias [NAME=value]",
    .help_text = "Define an alias or list all aliases.\n"
                 "  alias              - List all aliases\n"
                 "  alias NAME=value   - Define an alias",
    .execute = cmd_alias
};

static const char* unalias_aliases[] = { NULL };

const CommandDescriptor cmd_unalias_desc = {
    .name = "unalias",
    .aliases = unalias_aliases,
    .min_prefix_len = 3,
    .description = "Remove an alias",
    .usage = "unalias NAME",
    .help_text = "Removes the specified alias.",
    .execute = cmd_unalias
};

