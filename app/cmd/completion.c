#include "../sf-cmd.h"
#include <bas/base/string_list.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pwd.h>
#include <termios.h>
#include <ctype.h>
#ifdef HAVE_READLINE
#include <readline/readline.h>
#include <readline/history.h>
#endif

// Forward declaration for alias functions
extern const char* alias_get(const char* name);

// Readline options
static int use_rledit = 1;      // --rledit: enable readline editing (default: enabled)
static int use_rlwrap = 0;     // --rlwrap/--no-rlwrap: -1=auto, 0=no (default), 1=yes
static int is_rlwrapped = 0;    // Detected if running under rlwrap

// Getter/setter functions for options
void completion_set_rledit(int value) { use_rledit = value; }
void completion_set_rlwrap(int value) { use_rlwrap = value; }
int completion_get_rlwrapped(void) { return is_rlwrapped; }
int completion_get_rledit(void) { return use_rledit; }
int completion_get_rlwrap(void) { return use_rlwrap; }

// Forward declarations for history functions
static void load_history(void);
static void save_history(void);

// Function to check if parent process is rlwrap or readline-editor
static int check_parent_process(void) {
    // First check environment variable
    const char* rlwrap_parent = getenv("RLWRAP_FATHER_PID");
    if (rlwrap_parent != NULL) {
        return 1;
    }
    
    // Check parent process name
    pid_t ppid = getppid();
    if (ppid <= 1) {
        return 0;  // No parent or init process
    }
    
    // Read parent process command line from /proc
    char proc_path[256];
    snprintf(proc_path, sizeof(proc_path), "/proc/%d/cmdline", (int)ppid);
    
    FILE* f = fopen(proc_path, "r");
    if (f == NULL) {
        return 0;  // Can't read parent process info
    }
    
    char cmdline[512] = {0};
    size_t read_size = fread(cmdline, 1, sizeof(cmdline) - 1, f);
    fclose(f);
    
    if (read_size == 0) {
        return 0;
    }
    
    // cmdline is null-separated, first entry is the program name
    // Extract just the basename
    char* basename_start = strrchr(cmdline, '/');
    if (basename_start) {
        basename_start++;  // Skip the '/'
    } else {
        basename_start = cmdline;
    }
    
    // Check if parent is rlwrap or readline-editor
    if (strncmp(basename_start, "rlwrap", 6) == 0 ||
        strncmp(basename_start, "readline-editor", 15) == 0) {
        return 1;
    }
    
    return 0;
}

// Initialize completion system (detect rlwrap, etc.)
void completion_init(void) {
    is_rlwrapped = check_parent_process();
    
    // Load history from file
    load_history();
    
    // Register save_history to be called on exit
    atexit(save_history);
}

// Auto-exec with rlwrap if needed
void completion_auto_rlwrap(int argc, char *argv[], int is_interactive) {
    if (!is_interactive || use_rlwrap == 0 || is_rlwrapped) {
        return;  // Not interactive, disabled, or already wrapped
    }
    
    // Check if rlwrap is available
    char* rlwrap_path = NULL;
    char* path_env = getenv("PATH");
    if (path_env) {
        char path_copy[4096];
        strncpy(path_copy, path_env, sizeof(path_copy) - 1);
        path_copy[sizeof(path_copy) - 1] = '\0';
        
        char* dir = strtok(path_copy, ":");
        while (dir) {
            char test_path[512];
            snprintf(test_path, sizeof(test_path), "%s/rlwrap", dir);
            if (access(test_path, X_OK) == 0) {
                rlwrap_path = strdup(test_path);
                break;
            }
            dir = strtok(NULL, ":");
        }
    }
    
    // Also try /usr/bin/rlwrap directly
    if (!rlwrap_path && access("/usr/bin/rlwrap", X_OK) == 0) {
        rlwrap_path = strdup("/usr/bin/rlwrap");
    }
    
    if (rlwrap_path) {
        // Re-exec with rlwrap
        // Use --always-readline and --no-children to avoid warnings about single keypresses
        // --no-warnings to silence the warning message
        char** new_argv = malloc((argc + 5) * sizeof(char*));
        int arg_idx = 0;
        new_argv[arg_idx++] = rlwrap_path;
        new_argv[arg_idx++] = "--always-readline";
        new_argv[arg_idx++] = "--no-children";
        new_argv[arg_idx++] = "--no-warnings";
        new_argv[arg_idx++] = argv[0];
        for (int i = 1; i < argc; i++) {
            new_argv[arg_idx++] = argv[i];
        }
        new_argv[arg_idx] = NULL;
        
        execv(rlwrap_path, new_argv);
        // If execv fails, continue without rlwrap
        free(rlwrap_path);
        free(new_argv);
    }
}

// ============================================================================
// TAB completion and line editing support
// ============================================================================

static struct termios old_termios;
static int raw_mode_enabled = 0;
static int insert_mode = 1;  // 1 = insert mode, 0 = replace mode

// Command history
#define MAX_HISTORY 100
static char* history[MAX_HISTORY];
static int history_count = 0;
static int history_index = -1;  // -1 means not browsing history
static char saved_current_line[1024] = {0};  // Save current line when starting history browse
static int last_line_length = 0;  // Track last displayed line length for proper clearing

// Enable raw mode for terminal input
static void enable_raw_mode(void) {
    if (raw_mode_enabled) return;
    tcgetattr(STDIN_FILENO, &old_termios);
    struct termios new_termios = old_termios;
    new_termios.c_lflag &= ~(ICANON | ECHO);
    new_termios.c_cc[VMIN] = 1;
    new_termios.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
    raw_mode_enabled = 1;
}

// Restore terminal mode
static void disable_raw_mode(void) {
    if (!raw_mode_enabled) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &old_termios);
    raw_mode_enabled = 0;
}

// Expand alias and extract the real command name
// Returns the real command name in real_cmd (must be at least 64 bytes)
// Returns 1 if alias was expanded, 0 otherwise
static int expand_alias_to_real_cmd(const char* alias_name, char* real_cmd, size_t real_cmd_size) {
    if (!alias_name || !real_cmd || real_cmd_size < 64) return 0;
    
    // Get alias value
    const char* alias_value = alias_get(alias_name);
    if (!alias_value) return 0;
    
    // Extract first word from alias value (the real command)
    // Skip leading spaces
    const char* start = alias_value;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    
    // Find end of first word
    const char* end = start;
    while (*end != '\0' && *end != ' ' && *end != '\t') {
        end++;
    }
    
    // Copy the real command name
    size_t len = end - start;
    if (len > 0 && len < real_cmd_size - 1) {
        strncpy(real_cmd, start, len);
        real_cmd[len] = '\0';
        return 1;
    }
    
    return 0;
}

// Commands that accept file/directory arguments
static int command_accepts_path_args(const char* cmd_name) {
    if (!cmd_name) return 0;
    
    const char* path_commands[] = {
        "ls", "cd", "mkdir", "rm", "rmdir", "mv", "cat", "sort", "tree", NULL
    };
    
    for (int i = 0; path_commands[i]; i++) {
        if (strcmp(cmd_name, path_commands[i]) == 0) {
            return 1;
        }
    }
    
    return 0;
}

// Get system variable names for completion
static void get_sysvar_completions(const char* prefix, char completions[][256], int* count) {
    *count = 0;
    
    static const char* sysvars[] = {
        "io_slowdown", "loglevel", "drive", "partition", "password", NULL
    };
    
    // Handle NULL prefix
    size_t prefix_len = prefix ? strlen(prefix) : 0;
    for (int i = 0; sysvars[i] && *count < 16; i++) {
        if (prefix_len == 0 || strncmp(sysvars[i], prefix, prefix_len) == 0) {
            strncpy(completions[*count], sysvars[i], 255);
            completions[*count][255] = '\0';
            (*count)++;
        }
    }
}

// Get path completions
static void get_path_completions(const char* prefix, char completions[][256], int* count) {
    *count = 0;

    // Get current config and path
    drive_config *config = require_config();
    const char* current_path = get_workdir();

    // Parse the prefix to extract directory and filename prefix
    char dir_path[MAX_PATH] = "/";
    char name_prefix[256] = "";
    
    if (prefix && prefix[0] != '\0') {
        // Find last '/' in prefix
        const char* last_slash = strrchr(prefix, '/');
        if (last_slash) {
            // Extract directory path (including the slash)
            size_t dir_len = last_slash - prefix + 1;
            if (dir_len > sizeof(dir_path) - 1) dir_len = sizeof(dir_path) - 1;
            strncpy(dir_path, prefix, dir_len);
            dir_path[dir_len] = '\0';
            
            // Extract filename prefix (after the last slash)
            const char* name_start = last_slash + 1;
            if (*name_start != '\0') {
                strncpy(name_prefix, name_start, sizeof(name_prefix) - 1);
                name_prefix[sizeof(name_prefix) - 1] = '\0';
            }
            
            // If prefix starts with '/', dir_path is absolute
            // Otherwise, it's relative to current_path
            if (prefix[0] != '/') {
                // Relative path - combine with current_path
                char full_dir[MAX_PATH];
                if (strcmp(current_path, "/") != 0) {
                    snprintf(full_dir, sizeof(full_dir), "%s/%s", current_path, dir_path);
                } else {
                    snprintf(full_dir, sizeof(full_dir), "/%s", dir_path);
                }
                strncpy(dir_path, full_dir, sizeof(dir_path) - 1);
                dir_path[sizeof(dir_path) - 1] = '\0';
            }
        } else {
            // No slash, use current directory
            strncpy(name_prefix, prefix, sizeof(name_prefix) - 1);
            name_prefix[sizeof(name_prefix) - 1] = '\0';
            strncpy(dir_path, current_path, sizeof(dir_path) - 1);
            dir_path[sizeof(dir_path) - 1] = '\0';
        }
    } else {
        // Empty prefix, use current directory
        strncpy(dir_path, current_path, sizeof(dir_path) - 1);
        dir_path[sizeof(dir_path) - 1] = '\0';
    }
    
    // Ensure dir_path ends with /
    if (dir_path[strlen(dir_path) - 1] != '/') {
        strncat(dir_path, "/", sizeof(dir_path) - strlen(dir_path) - 1);
    }
    
    // Get file list from directory
    int error = 0;
    fileent_list* list = sfx_readDir(config, dir_path, &error);
    if (!list || error != 0) {
        return;
    }
    
    // Parse file list and find matches
    for (size_t i = 0; i < list->count && *count < 16; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (!ent || !ent->name) continue;
        
        int item_is_dir = ent->is_dir ? 1 : 0;
        const char* name_start = ent->name;
        
        {
            char name[256];
            size_t name_len = strlen(name_start);
            if (name_len > sizeof(name) - 1) name_len = sizeof(name) - 1;
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            // Check if name matches prefix
            if (name_prefix[0] == '\0' || strncmp(name, name_prefix, strlen(name_prefix)) == 0) {
                // Build full completion path
                char completion[256];
                
                if (prefix && prefix[0] != '\0') {
                    // Check if prefix has a directory part
                    const char* last_slash = strrchr(prefix, '/');
                    if (last_slash) {
                        // Preserve the directory part of the prefix
                        size_t dir_part_len = last_slash - prefix + 1;
                        if (dir_part_len > sizeof(completion) - 1) dir_part_len = sizeof(completion) - 1;
                        strncpy(completion, prefix, dir_part_len);
                        completion[dir_part_len] = '\0';
                        strncat(completion, name, sizeof(completion) - strlen(completion) - 1);
                    } else {
                        // No directory in prefix, just use the name
                        strncpy(completion, name, sizeof(completion) - 1);
                        completion[sizeof(completion) - 1] = '\0';
                    }
                } else {
                    // Empty prefix, just use the name
                    strncpy(completion, name, sizeof(completion) - 1);
                    completion[sizeof(completion) - 1] = '\0';
                }
                
                // Add trailing / for directories
                if (item_is_dir) {
                    if (strlen(completion) < sizeof(completion) - 1) {
                        strcat(completion, "/");
                    }
                }
                
                strncpy(completions[*count], completion, 255);
                completions[*count][255] = '\0';
                (*count)++;
            }
        }
    }
    
    fileent_list_free(list);
}

// Structure to pass completion data to callbacks
typedef struct {
    const char* prefix;
    size_t prefix_len;
    char (*completions)[256];
    int* count;
} completion_data_t;

// Command enumeration callback
static void command_callback(const CommandDescriptor* cmd, void* user_data) {
    completion_data_t* data = (completion_data_t*)user_data;
    if (!data) return;
    
    if (*(data->count) >= 16) return;
    
    // Validate cmd and cmd->name
    if (!cmd || !cmd->name) return;
    
    // Check if command name matches prefix
    if (data->prefix_len == 0 || strncmp(cmd->name, data->prefix, data->prefix_len) == 0) {
        size_t name_len = strlen(cmd->name);
        if (name_len > 255) name_len = 255;
        strncpy(data->completions[*(data->count)], cmd->name, name_len);
        data->completions[*(data->count)][name_len] = '\0';
        (*(data->count))++;
    }
    
    // Check aliases
    if (cmd->aliases) {
        for (int i = 0; cmd->aliases[i] && *(data->count) < 16; i++) {
            if (!cmd->aliases[i]) continue;
            if (data->prefix_len == 0 || strncmp(cmd->aliases[i], data->prefix, data->prefix_len) == 0) {
                size_t alias_len = strlen(cmd->aliases[i]);
                if (alias_len > 255) alias_len = 255;
                strncpy(data->completions[*(data->count)], cmd->aliases[i], alias_len);
                data->completions[*(data->count)][alias_len] = '\0';
                (*(data->count))++;
            }
        }
    }
}

// Alias enumeration callback
static void alias_callback(const char* name, const char* value, void* user_data) {
    (void)value;
    completion_data_t* data = (completion_data_t*)user_data;
    if (!data) return;
    
    if (*(data->count) >= 16) return;
    
    // Validate name
    if (!name) return;
    
    if (data->prefix_len == 0 || strncmp(name, data->prefix, data->prefix_len) == 0) {
        size_t name_len = strlen(name);
        if (name_len > 255) name_len = 255;
        strncpy(data->completions[*(data->count)], name, name_len);
        data->completions[*(data->count)][name_len] = '\0';
        (*(data->count))++;
    }
}

// Get command completions
static void get_completions(const char* prefix, char completions[][256], int* count) {
    *count = 0;
    
    // Validate prefix
    if (!prefix) return;
    size_t prefix_len = strlen(prefix);
    
    // Prepare data structure for callbacks
    completion_data_t data = {
        .prefix = prefix,
        .prefix_len = prefix_len,
        .completions = completions,
        .count = count
    };
    
    // Enumerate commands
    enumerate_commands(command_callback, &data);
    
    // Also check user-defined aliases
    extern void alias_enumerate(void (*callback)(const char* name, const char* value, void* user_data), void* user_data);
    alias_enumerate(alias_callback, &data);
}

// Handle TAB completion
static int handle_tab_completion(char* line, int* cursor_pos, int max_len) {
    // Find the start of the current word
    int word_start = *cursor_pos;
    while (word_start > 0 && line[word_start - 1] != ' ') {
        word_start--;
    }
    
    // Extract prefix
    char prefix[256] = {0};
    int prefix_len = *cursor_pos - word_start;
    if (prefix_len > 255) prefix_len = 255;
    strncpy(prefix, line + word_start, prefix_len);
    prefix[prefix_len] = '\0';
    
    // Determine if we're completing a command or a path argument
    int is_path_completion = 0;
    
    // Find the first word (command name)
    int cmd_start = 0;
    while (cmd_start < (int)strlen(line) && line[cmd_start] == ' ') {
        cmd_start++;
    }
    
    char cmd_name[64] = {0};
    if (cmd_start < word_start) {
        // We're after the command, might be completing a path
        int cmd_end = cmd_start;
        while (cmd_end < (int)strlen(line) && cmd_end < word_start && line[cmd_end] != ' ') {
            cmd_end++;
        }
        if (cmd_end - cmd_start < (int)sizeof(cmd_name)) {
            strncpy(cmd_name, line + cmd_start, cmd_end - cmd_start);
            cmd_name[cmd_end - cmd_start] = '\0';
            
            // Check if cmd_name is an alias and expand it to get the real command
            char real_cmd[64] = {0};
            const char* cmd_to_check = cmd_name;
            if (expand_alias_to_real_cmd(cmd_name, real_cmd, sizeof(real_cmd))) {
                cmd_to_check = real_cmd;
            }
            
            // Check if this command accepts path arguments
            if (command_accepts_path_args(cmd_to_check)) {
                is_path_completion = 1;
            }
        }
    }
    
    // Get completions
    char completions[16][256];
    int count = 0;
    
    if (is_path_completion) {
        get_path_completions(prefix, completions, &count);
    } else if (cmd_name[0] != '\0' && (strcmp(cmd_name, "get") == 0 || strcmp(cmd_name, "set") == 0)) {
        // For get/set commands, complete variable names
        get_sysvar_completions(prefix, completions, &count);
    } else {
        get_completions(prefix, completions, &count);
    }
    
    if (count == 0) {
        // No completions
        return 0;
    } else if (count == 1) {
        // Single completion - complete it
        const char* completion = completions[0];
        int completion_len = strlen(completion);
        int current_line_len = strlen(line);
        
        // Calculate the new line length after completion
        int chars_to_insert = completion_len - prefix_len;
        int new_line_len = current_line_len + chars_to_insert;
        
        // Check bounds: ensure we don't exceed buffer and have room for null terminator
        if (completion_len > prefix_len && 
            word_start + completion_len < max_len &&
            new_line_len < max_len) {
            // Calculate how many characters need to be moved
            int chars_after_cursor = current_line_len - *cursor_pos;
            
            // Move the text after cursor to make room for completion (including null terminator)
            memmove(line + word_start + completion_len, 
                   line + *cursor_pos, 
                   chars_after_cursor + 1);  // +1 for null terminator
            
            // Insert the completion
            memcpy(line + word_start, completion, completion_len);
            
            *cursor_pos = word_start + completion_len;
            return 1;
        }
    } else {
        // Multiple completions - show them and complete common prefix
        printf("\n");
        for (int i = 0; i < count; i++) {
            printf("%s  ", completions[i]);
        }
        printf("\n");
        
        // Find common prefix
        int common_len = strlen(completions[0]);
        for (int i = 1; i < count; i++) {
            int j = 0;
            while (j < common_len && j < (int)strlen(completions[i]) && 
                   completions[0][j] == completions[i][j]) {
                j++;
            }
            common_len = j;
        }
        
        if (common_len > prefix_len) {
            int current_line_len = strlen(line);
            int chars_to_insert = common_len - prefix_len;
            int new_line_len = current_line_len + chars_to_insert;
            
            // Check bounds: ensure we don't exceed buffer and have room for null terminator
            if (word_start + common_len < max_len &&
                new_line_len < max_len) {
                // Calculate how many characters need to be moved
                int chars_after_cursor = current_line_len - *cursor_pos;
                
                // Move the text after cursor to make room for common prefix (including null terminator)
                memmove(line + word_start + common_len,
                       line + *cursor_pos,
                       chars_after_cursor + 1);  // +1 for null terminator
                
                // Insert the common prefix
                memcpy(line + word_start, completions[0], common_len);
                
                *cursor_pos = word_start + common_len;
                return 1;
            }
        }
    }
    
    return 0;
}

// Redraw the current line with prompt
static void redraw_line(const char* line, int cursor_pos) {
    drive_config *config = require_config();
    const char* drive_name = config->drive;
    int part = config->partition;
    const char* current_path = get_workdir();

    // Calculate prompt length
    char prompt[256];
    snprintf(prompt, sizeof(prompt), "%s:%d:%s> ", drive_name ? drive_name : "?", part, current_path);
    int prompt_len = strlen(prompt);
    
    int line_len = strlen(line);
    int total_display_len = prompt_len + line_len;
    
    // Move to beginning of line
    printf("\r");
    
    // If previous line was longer, we need to clear extra characters
    int prev_total_len = prompt_len + last_line_length;
    if (prev_total_len > total_display_len) {
        // Print prompt and new line
        printf("%s%s", prompt, line);
        // Clear remaining characters from previous longer line
        int extra_chars = prev_total_len - total_display_len;
        for (int i = 0; i < extra_chars; i++) {
            printf(" ");
        }
        // Move back to end of new line
        for (int i = 0; i < extra_chars; i++) {
            printf("\b");
        }
    } else {
        // Print prompt and line, then clear to end of line
        printf("%s%s", prompt, line);
        printf("\033[K");  // Clear from cursor to end of line
    }
    
    // Update last line length
    last_line_length = line_len;
    
    // Move cursor to correct position
    int target_pos = cursor_pos;
    if (target_pos > line_len) target_pos = line_len;
    
    // Calculate how many characters to move back
    int chars_to_move_back = line_len - target_pos;
    if (chars_to_move_back > 0) {
        for (int i = 0; i < chars_to_move_back; i++) {
            printf("\b");
        }
    }
    
    fflush(stdout);
}

// Get history file path
static const char* get_history_file_path(void) {
    static char history_path[512] = {0};
    if (history_path[0] != '\0') {
        return history_path;
    }
    
    const char* home = getenv("HOME");
    if (!home) {
        struct passwd* pw = getpwuid(getuid());
        if (pw && pw->pw_dir) {
            home = pw->pw_dir;
        }
    }
    
    if (home) {
        snprintf(history_path, sizeof(history_path), "%s/.sf-cmd-history", home);
    } else {
        // Fallback to current directory if HOME is not available
        snprintf(history_path, sizeof(history_path), ".sf-cmd-history");
    }
    
    return history_path;
}

// Load history from file
static void load_history(void) {
    const char* history_file = get_history_file_path();
    FILE* f = fopen(history_file, "r");
    if (!f) {
        return;  // No history file exists yet, that's okay
    }
    
    char line[1024];
    while (fgets(line, sizeof(line), f) && history_count < MAX_HISTORY) {
        // Remove trailing newline
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        if (len > 0 && line[len - 1] == '\r') {
            line[len - 1] = '\0';
        }
        
        // Skip empty lines
        if (strlen(line) == 0) {
            continue;
        }
        
        // Don't add duplicate consecutive entries
        if (history_count > 0 && history[history_count - 1] && 
            strcmp(history[history_count - 1], line) == 0) {
            continue;
        }
        
        history[history_count] = strdup(line);
        if (history[history_count]) {
            history_count++;
        }
    }
    
    fclose(f);
}

// Save history to file
static void save_history(void) {
    if (history_count == 0) {
        return;  // Nothing to save
    }
    
    const char* history_file = get_history_file_path();
    FILE* f = fopen(history_file, "w");
    if (!f) {
        return;  // Can't write history file, that's okay
    }
    
    // Write history entries (oldest first)
    for (int i = 0; i < history_count; i++) {
        if (history[i]) {
            fprintf(f, "%s\n", history[i]);
        }
    }
    
    fclose(f);
}

// Add command to history
static void add_to_history(const char* line) {
    if (!line || strlen(line) == 0) return;
    
    // Don't add duplicate consecutive entries
    if (history_count > 0 && history[history_count - 1] && 
        strcmp(history[history_count - 1], line) == 0) {
        return;
    }
    
    // Free old entry if history is full
    if (history_count >= MAX_HISTORY) {
        free(history[0]);
        // Shift history up
        for (int i = 0; i < MAX_HISTORY - 1; i++) {
            history[i] = history[i + 1];
        }
        history_count = MAX_HISTORY - 1;
    }
    
    // Add new entry
    history[history_count] = strdup(line);
    history_count++;
    history_index = -1;  // Reset history browsing
}

// Find start of word (backward from cursor)
static int find_word_start(const char* line, int cursor_pos) {
    if (cursor_pos <= 0) return 0;
    
    // Skip trailing spaces
    int pos = cursor_pos;
    while (pos > 0 && line[pos - 1] == ' ') {
        pos--;
    }
    
    // Find start of word
    while (pos > 0 && line[pos - 1] != ' ') {
        pos--;
    }
    
    return pos;
}

// Find end of word (forward from cursor)
static int find_word_end(const char* line, int cursor_pos, int line_len) {
    if (cursor_pos >= line_len) return line_len;
    
    // Skip current word if we're in the middle
    int pos = cursor_pos;
    while (pos < line_len && line[pos] != ' ') {
        pos++;
    }
    
    // Skip spaces
    while (pos < line_len && line[pos] == ' ') {
        pos++;
    }
    
    return pos;
}

// Delete word backward
static void delete_word_backward(char* line, int* cursor_pos, int* pos) {
    if (*cursor_pos <= 0) return;
    
    int word_start = find_word_start(line, *cursor_pos);
    int remaining = *pos - *cursor_pos;
    
    // Shift characters left
    for (int i = 0; i < remaining; i++) {
        line[word_start + i] = line[*cursor_pos + i];
    }
    
    *pos = word_start + remaining;
    *cursor_pos = word_start;
    line[*pos] = '\0';
}

// Delete word forward
static void delete_word_forward(char* line, int* cursor_pos, int* pos) {
    if (*cursor_pos >= *pos) return;
    
    int word_end = find_word_end(line, *cursor_pos, *pos);
    int remaining = *pos - word_end;
    
    // Shift characters left
    for (int i = 0; i < remaining; i++) {
        line[*cursor_pos + i] = line[word_end + i];
    }
    
    *pos = *cursor_pos + remaining;
    line[*pos] = '\0';
}

// Read escape sequence (for arrow keys and other sequences)
static int read_escape_sequence(void) {
    int c1 = getchar();
    if (c1 == '[' || c1 == 'O') {
        int c2 = getchar();
        if (c2 == 'A') return 1;  // Up arrow
        if (c2 == 'B') return 2;  // Down arrow
        if (c2 == 'C') return 3;  // Right arrow
        if (c2 == 'D') return 4;  // Left arrow
        if (c2 == 'H') return 21;  // Home (ESC[H)
        if (c2 == 'F') return 22;  // End (ESC[F)
        if (c2 == '1' || c2 == '2' || c2 == '3' || c2 == '4' || c2 == '5') {
            // Extended sequence like [1;5C (Ctrl-Right) or [3~ (Delete)
            int c3 = getchar();
            if (c3 == ';') {
                int c4 = getchar();  // Modifier (5 = Ctrl, 3 = Alt)
                int c5 = getchar();  // Final key
                if (c4 == '5') {
                    if (c5 == 'C') return 13;  // Ctrl-Right
                    if (c5 == 'D') return 14;  // Ctrl-Left
                } else if (c4 == '3') {
                    if (c5 == 'C') return 17;  // Alt-Right
                    if (c5 == 'D') return 18;  // Alt-Left
                    // Check for Alt-Delete: [3;3~ (Delete key with Alt modifier)
                    if (c2 == '3' && c5 == '~') {
                        return 19;  // Alt-Delete
                    }
                }
            } else if (c3 == '~') {
                if (c2 == '1') return 21;  // Home (ESC[1~)
                if (c2 == '2') return 15;  // Insert
                if (c2 == '3') return 16;  // Delete
                if (c2 == '4') return 22;  // End (ESC[4~)
                if (c2 == '7') return 21;  // Home (ESC[7~)
                if (c2 == '8') return 22;  // End (ESC[8~)
            }
        }
    } else if (c1 >= 'a' && c1 <= 'z') {
        // Alt key sequence (ESC followed by lowercase letter)
        return 100 + (c1 - 'a');  // Return 100+ for Alt keys
    } else if (c1 >= 'A' && c1 <= 'Z') {
        // Alt key sequence (ESC followed by uppercase letter)
        return 100 + (c1 - 'A');  // Return 100+ for Alt keys
    } else if (c1 == 127 || c1 == 8) {
        // Alt-Backspace (ESC followed by backspace/DEL)
        // Many terminals send ESC (27) followed by DEL (127) for Alt-Backspace
        return 20;  // Special code for Alt-Backspace
    }
    return 0;  // Unknown sequence
}

// Read line with TAB completion, history, and cursor movement support
int read_line_with_completion(char* line, size_t size) {
    int pos = 0;
    int cursor_pos = 0;  // Cursor position (can be different from pos when editing)
    line[0] = '\0';
    char current_line[1024] = {0};  // Working buffer for editing
    history_index = -1;  // Reset history browsing
    
    enable_raw_mode();
    
    while (cursor_pos < (int)(size - 1)) {
        int c = getchar();
        
        if (c == '\n' || c == '\r') {
            // Return the full line, not truncated at cursor position
            // Ensure the line is null-terminated at pos (actual end of line)
            current_line[pos] = '\0';
            strncpy(line, current_line, size - 1);
            line[size - 1] = '\0';
            printf("\n");
            
            // Add to history if not empty
            if (strlen(line) > 0) {
                add_to_history(line);
            }
            
            disable_raw_mode();
            return strlen(line);
        } else if (c == '\t') {
            // TAB completion
            current_line[cursor_pos] = '\0';
            if (handle_tab_completion(current_line, &cursor_pos, size - 1)) {
                // Update pos to match cursor_pos after completion
                pos = cursor_pos;
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 27) {  // ESC - might be arrow key or Alt key
            // Peek at next character to determine if it's Alt key or escape sequence
            // We need to read it and potentially unget it, but we can't unget in raw mode
            // So we'll read it and handle it in read_escape_sequence
            int arrow = read_escape_sequence();
            if (arrow == 1) {  // Up arrow - previous history (go to older commands)
                if (history_count > 0) {
                    if (history_index == -1) {
                        // Save current line if we're starting history browsing
                        current_line[cursor_pos] = '\0';
                        strncpy(saved_current_line, current_line, sizeof(saved_current_line) - 1);
                        saved_current_line[sizeof(saved_current_line) - 1] = '\0';
                        // Start from most recent command (history_count - 1)
                        history_index = history_count - 1;
                    } else {
                        // Go to older command (decrement index)
                        history_index--;
                        if (history_index < 0) {
                            history_index = 0;  // Stay at oldest command
                        }
                    }
                    if (history_index >= 0 && history_index < history_count && history[history_index]) {
                        // Clear the buffer first to remove any leftover characters
                        memset(current_line, 0, sizeof(current_line));
                        strncpy(current_line, history[history_index], size - 1);
                        current_line[size - 1] = '\0';
                        cursor_pos = strlen(current_line);
                        pos = cursor_pos;
                        redraw_line(current_line, cursor_pos);
                    }
                }
            } else if (arrow == 2) {  // Down arrow - next history (go to newer commands)
                if (history_index >= 0) {
                    history_index++;
                    if (history_index >= history_count) {
                        // Back to saved current line (beyond most recent)
                        memset(current_line, 0, sizeof(current_line));
                        strncpy(current_line, saved_current_line, size - 1);
                        current_line[size - 1] = '\0';
                        cursor_pos = strlen(current_line);
                        pos = cursor_pos;
                        history_index = -1;
                        redraw_line(current_line, cursor_pos);
                    } else if (history[history_index]) {
                        // Clear the buffer first to remove any leftover characters
                        memset(current_line, 0, sizeof(current_line));
                        strncpy(current_line, history[history_index], size - 1);
                        current_line[size - 1] = '\0';
                        cursor_pos = strlen(current_line);
                        pos = cursor_pos;
                        redraw_line(current_line, cursor_pos);
                    }
                }
            } else if (arrow == 3) {  // Right arrow
                if (cursor_pos < pos) {
                    cursor_pos++;
                    redraw_line(current_line, cursor_pos);
                }
            } else if (arrow == 4) {  // Left arrow
                if (cursor_pos > 0) {
                    cursor_pos--;
                    redraw_line(current_line, cursor_pos);
                }
            } else if (arrow == 13) {  // Ctrl-Right - jump word forward
                int word_end = find_word_end(current_line, cursor_pos, pos);
                cursor_pos = word_end;
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 14) {  // Ctrl-Left - jump word backward
                int word_start = find_word_start(current_line, cursor_pos);
                cursor_pos = word_start;
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 17) {  // Alt-Right - jump word forward
                int word_end = find_word_end(current_line, cursor_pos, pos);
                cursor_pos = word_end;
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 18) {  // Alt-Left - jump word backward
                int word_start = find_word_start(current_line, cursor_pos);
                cursor_pos = word_start;
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 15) {  // Insert - toggle insert/replace mode
                insert_mode = !insert_mode;
                // Could show mode indicator, but for now just toggle silently
            } else if (arrow == 16) {  // Delete key - delete word forward
                delete_word_forward(current_line, &cursor_pos, &pos);
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 19) {  // Alt-Delete - delete word forward
                delete_word_forward(current_line, &cursor_pos, &pos);
                redraw_line(current_line, cursor_pos);
            } else if (arrow >= 100) {  // Alt key sequences (ESC followed by letter)
                int alt_key = arrow - 100;
                if (alt_key == ('d' - 'a')) {  // Alt-D - delete word forward
                    delete_word_forward(current_line, &cursor_pos, &pos);
                    redraw_line(current_line, cursor_pos);
                } else if (alt_key == ('b' - 'a')) {  // Alt-B - jump word backward
                    int word_start = find_word_start(current_line, cursor_pos);
                    cursor_pos = word_start;
                    redraw_line(current_line, cursor_pos);
                } else if (alt_key == ('f' - 'a')) {  // Alt-F - jump word forward
                    int word_end = find_word_end(current_line, cursor_pos, pos);
                    cursor_pos = word_end;
                    redraw_line(current_line, cursor_pos);
                }
            } else if (arrow == 20) {  // Alt-Backspace - delete word backward
                delete_word_backward(current_line, &cursor_pos, &pos);
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 21) {  // Home - move to beginning of line
                cursor_pos = 0;
                redraw_line(current_line, cursor_pos);
            } else if (arrow == 22) {  // End - move to end of line
                cursor_pos = pos;
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 127 || c == 8) { // Backspace or Ctrl-Backspace (same behavior)
            if (cursor_pos > 0) {
                // Shift characters left
                for (int i = cursor_pos - 1; i < pos; i++) {
                    current_line[i] = current_line[i + 1];
                }
                cursor_pos--;
                pos--;
                current_line[pos] = '\0';
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 1) { // Ctrl-A - move to beginning of line
            cursor_pos = 0;
            redraw_line(current_line, cursor_pos);
        } else if (c == 5) { // Ctrl-E - move to end of line
            cursor_pos = pos;
            redraw_line(current_line, cursor_pos);
        } else if (c == 2) { // Ctrl-B - move cursor left (backward)
            if (cursor_pos > 0) {
                cursor_pos--;
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 6) { // Ctrl-F - move cursor right (forward)
            if (cursor_pos < pos) {
                cursor_pos++;
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 16) { // Ctrl-P - previous history (UP - go to older commands)
            if (history_count > 0) {
                if (history_index == -1) {
                    // Save current line if we're starting history browsing
                    current_line[cursor_pos] = '\0';
                    strncpy(saved_current_line, current_line, sizeof(saved_current_line) - 1);
                    saved_current_line[sizeof(saved_current_line) - 1] = '\0';
                    // Start from most recent command (history_count - 1)
                    history_index = history_count - 1;
                } else {
                    // Go to older command (decrement index)
                    history_index--;
                    if (history_index < 0) {
                        history_index = 0;  // Stay at oldest command
                    }
                }
                if (history_index >= 0 && history_index < history_count && history[history_index]) {
                    memset(current_line, 0, sizeof(current_line));
                    strncpy(current_line, history[history_index], size - 1);
                    current_line[size - 1] = '\0';
                    cursor_pos = strlen(current_line);
                    pos = cursor_pos;
                    redraw_line(current_line, cursor_pos);
                }
            }
        } else if (c == 14) { // Ctrl-N - next history (DOWN - go to newer commands)
            if (history_index >= 0) {
                history_index++;
                if (history_index >= history_count) {
                    // Back to saved current line (beyond most recent)
                    memset(current_line, 0, sizeof(current_line));
                    strncpy(current_line, saved_current_line, size - 1);
                    current_line[size - 1] = '\0';
                    cursor_pos = strlen(current_line);
                    pos = cursor_pos;
                    history_index = -1;
                    redraw_line(current_line, cursor_pos);
                } else if (history[history_index]) {
                    memset(current_line, 0, sizeof(current_line));
                    strncpy(current_line, history[history_index], size - 1);
                    current_line[size - 1] = '\0';
                    cursor_pos = strlen(current_line);
                    pos = cursor_pos;
                    redraw_line(current_line, cursor_pos);
                }
            }
        } else if (c == 11) { // Ctrl-K - kill to end of line
            if (cursor_pos < pos) {
                pos = cursor_pos;
                current_line[pos] = '\0';
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 21) { // Ctrl-U - kill to beginning of line
            if (cursor_pos > 0) {
                // Shift remaining characters to beginning
                int remaining = pos - cursor_pos;
                for (int i = 0; i < remaining; i++) {
                    current_line[i] = current_line[cursor_pos + i];
                }
                pos = remaining;
                cursor_pos = 0;
                current_line[pos] = '\0';
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 23) { // Ctrl-W - kill word backward
            if (cursor_pos > 0) {
                // Find start of word
                int word_start = cursor_pos;
                // Skip trailing spaces
                while (word_start > 0 && current_line[word_start - 1] == ' ') {
                    word_start--;
                }
                // Find start of word
                while (word_start > 0 && current_line[word_start - 1] != ' ') {
                    word_start--;
                }
                // Remove word
                int remaining = pos - cursor_pos;
                for (int i = 0; i < remaining; i++) {
                    current_line[word_start + i] = current_line[cursor_pos + i];
                }
                pos = word_start + remaining;
                cursor_pos = word_start;
                current_line[pos] = '\0';
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 12) { // Ctrl-L - clear screen
            printf("\033[2J\033[H");  // Clear screen and move cursor to top-left
            fflush(stdout);
            redraw_line(current_line, cursor_pos);
        } else if (c >= 32 && c < 127) { // Printable character
            // Insert or replace character at cursor position
            if (pos < (int)(size - 1)) {
                if (insert_mode) {
                    // Insert mode: shift characters right
                    for (int i = pos; i >= cursor_pos; i--) {
                        current_line[i + 1] = current_line[i];
                    }
                    current_line[cursor_pos] = c;
                    cursor_pos++;
                    pos++;
                    current_line[pos] = '\0';
                } else {
                    // Replace mode: overwrite character
                    if (cursor_pos < pos) {
                        // Overwrite existing character
                        current_line[cursor_pos] = c;
                        cursor_pos++;
                    } else {
                        // Append at end
                        current_line[cursor_pos] = c;
                        cursor_pos++;
                        pos++;
                        current_line[pos] = '\0';
                    }
                }
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 3) { // Ctrl-C - cancel current input (clear line)
            printf("^C\n");
            disable_raw_mode();
            // Clear the line and return empty
            line[0] = '\0';
            return 0;
        } else if (c == 4) { // Ctrl-D (EOF)
            disable_raw_mode();
            return -1;
        }
    }
    
    disable_raw_mode();
    current_line[cursor_pos] = '\0';
    strncpy(line, current_line, size - 1);
    line[size - 1] = '\0';
    return strlen(line);
}

// Read line with readline or completion support
int completion_read_line(char* line, size_t size) {
    if (use_rledit) {
#ifdef HAVE_READLINE
        char* rl_line = readline("");
        if (rl_line == NULL) {
            return -1;  // EOF
        }
        if (strlen(rl_line) > 0) {
            add_history(rl_line);
        }
        strncpy(line, rl_line, size - 1);
        line[size - 1] = '\0';
        free(rl_line);
        return strlen(line);
#else
        // Fallback to regular read if readline not available
        return read_line_with_completion(line, size);
#endif
    } else {
        // Read line with TAB completion support
        return read_line_with_completion(line, size);
    }
}

