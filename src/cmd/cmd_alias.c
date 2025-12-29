#include "sf-cmd.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Alias storage structure
typedef struct AliasEntry {
    char name[64];
    char value[512];
    struct AliasEntry* next;
} AliasEntry;

static AliasEntry* alias_list = NULL;

// Get alias value by name (exported)
const char* alias_get(const char* name) {
    AliasEntry* entry = alias_list;
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            return entry->value;
        }
        entry = entry->next;
    }
    return NULL;
}

// Set alias
static void set_alias(const char* name, const char* value) {
    // Check if alias already exists
    AliasEntry* entry = alias_list;
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            // Update existing alias
            strncpy(entry->value, value, sizeof(entry->value) - 1);
            entry->value[sizeof(entry->value) - 1] = '\0';
            return;
        }
        entry = entry->next;
    }
    
    // Create new alias
    entry = malloc(sizeof(AliasEntry));
    if (!entry) {
        fprintf(stderr, "alias: failed to allocate memory\n");
        return;
    }
    
    strncpy(entry->name, name, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';
    strncpy(entry->value, value, sizeof(entry->value) - 1);
    entry->value[sizeof(entry->value) - 1] = '\0';
    entry->next = alias_list;
    alias_list = entry;
}

// Remove alias
static void remove_alias(const char* name) {
    AliasEntry* prev = NULL;
    AliasEntry* entry = alias_list;
    
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            if (prev) {
                prev->next = entry->next;
            } else {
                alias_list = entry->next;
            }
            free(entry);
            return;
        }
        prev = entry;
        entry = entry->next;
    }
}

// List all aliases
static void list_aliases(void) {
    AliasEntry* entry = alias_list;
    if (!entry) {
        return;
    }
    
    while (entry) {
        printf("alias %s='%s'\n", entry->name, entry->value);
        entry = entry->next;
    }
}

int cmd_alias(const char* args) {
    if (!args || strlen(args) == 0) {
        // List all aliases
        list_aliases();
        return 0;
    }
    
    // Parse alias definition: NAME=value
    char args_copy[1024];
    strncpy(args_copy, args, sizeof(args_copy) - 1);
    args_copy[sizeof(args_copy) - 1] = '\0';
    
    char* equals = strchr(args_copy, '=');
    if (!equals) {
        fprintf(stderr, "alias: invalid syntax. Use: alias NAME=value\n");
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
        fprintf(stderr, "alias: alias name cannot be empty\n");
        return -1;
    }
    
    if (value_len == 0) {
        // Remove alias if value is empty
        remove_alias(name);
    } else {
        // Set alias
        set_alias(name, value);
    }
    
    return 0;
}

int cmd_unalias(const char* args) {
    if (!args || strlen(args) == 0) {
        fprintf(stderr, "unalias: usage: unalias NAME\n");
        return -1;
    }
    
    // Trim arguments
    char name[64];
    strncpy(name, args, sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';
    
    char* p = name;
    while (*p == ' ' || *p == '\t') p++;
    int len = strlen(p);
    while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t')) {
        p[len - 1] = '\0';
        len--;
    }
    
    if (len == 0) {
        fprintf(stderr, "unalias: alias name cannot be empty\n");
        return -1;
    }
    
    // Check if alias exists
    if (!alias_get(p)) {
        fprintf(stderr, "unalias: alias '%s' not found\n", p);
        return -1;
    }
    
    remove_alias(p);
    return 0;
}

// Initialize default aliases
void init_default_aliases(void) {
    set_alias("d", "ls -al");
}

// Get all aliases for completion (exported)
void alias_enumerate(void (*callback)(const char* name, const char* value, void* user_data), void* user_data) {
    AliasEntry* entry = alias_list;
    while (entry) {
        callback(entry->name, entry->value, user_data);
        entry = entry->next;
    }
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

