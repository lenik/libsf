#include "sf-cmd.h"
#include <stdlib.h>
#include <string.h>

// Hash table entry for prefix map
typedef struct PrefixMapEntry {
    char* key;
    const CommandDescriptor* cmd;
    struct PrefixMapEntry* next;  // For collision chaining
} PrefixMapEntry;

#define PREFIX_MAP_SIZE 128  // Hash table size

static PrefixMapEntry* prefix_map[PREFIX_MAP_SIZE] = {0};

// Simple hash function for strings
static unsigned int hash_string(const char* str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash % PREFIX_MAP_SIZE;
}

// Add a key-value pair to the prefix map
// If key already exists, prefer the command with shorter name (more specific)
void prefix_map_add(const char* key, const CommandDescriptor* cmd) {
    if (!key || !cmd) return;
    
    unsigned int hash = hash_string(key);
    
    // Check if key already exists
    PrefixMapEntry* existing = prefix_map[hash];
    while (existing) {
        if (strcmp(existing->key, key) == 0) {
            // Key exists - prefer shorter command name (more specific)
            int existing_len = strlen(existing->cmd->name);
            int new_len = strlen(cmd->name);
            if (new_len < existing_len) {
                // Replace with shorter command
                existing->cmd = cmd;
            }
            return;  // Key already in map
        }
        existing = existing->next;
    }
    
    // Key doesn't exist, add it
    PrefixMapEntry* entry = malloc(sizeof(PrefixMapEntry));
    if (!entry) return;
    
    entry->key = strdup(key);
    entry->cmd = cmd;
    entry->next = prefix_map[hash];
    prefix_map[hash] = entry;
}

// Find a command by exact key match
const CommandDescriptor* prefix_map_get(const char* key) {
    if (!key) return NULL;
    
    unsigned int hash = hash_string(key);
    PrefixMapEntry* entry = prefix_map[hash];
    
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            return entry->cmd;
        }
        entry = entry->next;
    }
    
    return NULL;
}

// Find a command by prefix match
// Since we pre-compute all prefixes, we can use the hash lookup
// This is a fallback for cases where the exact prefix isn't in the map
const CommandDescriptor* prefix_map_find_prefix(const char* prefix) {
    if (!prefix) return NULL;
    
    // First try exact lookup (should work since we pre-compute prefixes)
    const CommandDescriptor* cmd = prefix_map_get(prefix);
    if (cmd) {
        return cmd;
    }
    
    // Fallback: search for prefix matches (shouldn't be needed normally)
    int prefix_len = strlen(prefix);
    const CommandDescriptor* best_match = NULL;
    int best_match_len = 0;
    
    for (int i = 0; i < PREFIX_MAP_SIZE; i++) {
        PrefixMapEntry* entry = prefix_map[i];
        while (entry) {
            int key_len = strlen(entry->key);
            // Check if prefix matches and meets minimum length requirement
            if (prefix_len >= entry->cmd->min_prefix_len && 
                prefix_len <= key_len &&
                strncmp(entry->key, prefix, prefix_len) == 0) {
                // Prefer exact matches, then shorter command names
                if (!best_match || 
                    (key_len == prefix_len) ||  // Exact match
                    (best_match_len > key_len && key_len >= prefix_len)) {
                    best_match = entry->cmd;
                    best_match_len = key_len;
                }
            }
            entry = entry->next;
        }
    }
    
    return best_match;
}

// Clear the prefix map (free all entries)
void prefix_map_clear(void) {
    for (int i = 0; i < PREFIX_MAP_SIZE; i++) {
        PrefixMapEntry* entry = prefix_map[i];
        while (entry) {
            PrefixMapEntry* next = entry->next;
            free(entry->key);
            free(entry);
            entry = next;
        }
        prefix_map[i] = NULL;
    }
}

// Build prefix map from a command descriptor
void prefix_map_add_command(const CommandDescriptor* cmd) {
    if (!cmd) return;
    
    // Add primary name
    prefix_map_add(cmd->name, cmd);
    
    // Add all prefixes of the primary name (if they meet min_prefix_len)
    int name_len = strlen(cmd->name);
    for (int len = cmd->min_prefix_len; len < name_len; len++) {
        char* prefix = malloc(len + 1);
        if (prefix) {
            strncpy(prefix, cmd->name, len);
            prefix[len] = '\0';
            prefix_map_add(prefix, cmd);
            free(prefix);
        }
    }
    
    // Add aliases
    if (cmd->aliases) {
        for (int i = 0; cmd->aliases[i]; i++) {
            const char* alias = cmd->aliases[i];
            prefix_map_add(alias, cmd);
            
            // Add prefixes of aliases too
            int alias_len = strlen(alias);
            for (int len = cmd->min_prefix_len; len < alias_len; len++) {
                char* prefix = malloc(len + 1);
                if (prefix) {
                    strncpy(prefix, alias, len);
                    prefix[len] = '\0';
                    prefix_map_add(prefix, cmd);
                    free(prefix);
                }
            }
        }
    }
}

