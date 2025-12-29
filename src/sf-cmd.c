#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>

#include "sf-base.h"
#include "logging.h"
#include "sf-cmd.h"

// ============================================================================
// Global state and common functions (from cmd_common.c)
// ============================================================================

// Global state
DriveCwd drive_cwds[MAX_DRIVES];
int num_drives = 0;
char current_drive[256] = "";
char current_path[MAX_PATH] = "/";

// Helper function to build full path (without partition prefix - sfx_ functions will add it)
void build_full_path(char* full_path, size_t size, const char* path) {
    if (path[0] == '/') {
        // Absolute path - use as-is, sfx_ functions will add partition prefix
        strncpy(full_path, path, size - 1);
        full_path[size - 1] = '\0';
    } else {
        // Relative path - combine with current_path
        if (strcmp(current_path, "/") != 0) {
            snprintf(full_path, size, "%s/%s", current_path, path);
        } else {
            snprintf(full_path, size, "/%s", path);
        }
    }
}

// Get or create drive CWD entry
DriveCwd* get_drive_cwd(const char* drive) {
    // Find existing entry
    for (int i = 0; i < num_drives; i++) {
        if (strcmp(drive_cwds[i].drive, drive) == 0) {
            return &drive_cwds[i];
        }
    }
    
    // Create new entry if not found and we have space
    if (num_drives < MAX_DRIVES) {
        strncpy(drive_cwds[num_drives].drive, drive, sizeof(drive_cwds[num_drives].drive) - 1);
        drive_cwds[num_drives].drive[sizeof(drive_cwds[num_drives].drive) - 1] = '\0';
        strncpy(drive_cwds[num_drives].cwd, "/", sizeof(drive_cwds[num_drives].cwd) - 1);
        drive_cwds[num_drives].cwd[sizeof(drive_cwds[num_drives].cwd) - 1] = '\0';
        drive_cwds[num_drives].partition = partition_number;
        return &drive_cwds[num_drives++];
    }
    
    return NULL;
}

// Get current drive's CWD
DriveCwd* get_current_drive_cwd(void) {
    const char* drive = sfx_getCurrentDrive();
    if (!drive || strlen(drive) == 0) {
        return NULL;
    }
    return get_drive_cwd(drive);
}

// Update current path from drive CWD
void update_current_path_from_drive(void) {
    DriveCwd* cwd = get_current_drive_cwd();
    if (cwd) {
        strncpy(current_path, cwd->cwd, sizeof(current_path) - 1);
        current_path[sizeof(current_path) - 1] = '\0';
        partition_number = cwd->partition;
        sfx_setPartition(cwd->partition);
    } else {
        strncpy(current_path, "/", sizeof(current_path) - 1);
        current_path[sizeof(current_path) - 1] = '\0';
    }
}

// Save current path to drive CWD
void save_current_path_to_drive(void) {
    DriveCwd* cwd = get_current_drive_cwd();
    if (cwd) {
        strncpy(cwd->cwd, current_path, sizeof(cwd->cwd) - 1);
        cwd->cwd[sizeof(cwd->cwd) - 1] = '\0';
        cwd->partition = partition_number;
    }
}

// Function to write output to file (for redirection)
int write_output_to_file(const char* filename, const char* output, int append) {
    char full_path[MAX_PATH];
    build_full_path(full_path, sizeof(full_path), filename);
    
    int fd;
    if (append) {
        // Get file size using path-based function
        int64_t size = sfx_getSize(full_path);
        if (size < 0) {
            // File doesn't exist, create it
            fd = sfx_create(full_path);
        } else {
            // File exists, open it
            fd = sfx_open(full_path);
            if (fd >= 0 && size > 0) {
                // Seek to end
                SFSeek(fd, (ssize_t)size, SEEK_SET);
            }
        }
    } else {
        // Create/truncate for write
        fd = sfx_create(full_path);
    }
    
    if (fd < 0) {
        fprintf(stderr, "Failed to open file for writing: %s (error code: %d, %s)\n", 
            filename, fd, getErrorName(fd));
        return -1;
    }
    
    size_t len = strlen(output);
    uint32_t written = SFWrite(fd, (uint8_t*)output, len);
    SFClose(fd);
    
    if (written != len) {
        fprintf(stderr, "Failed to write all data to file: %s\n", filename);
        return -1;
    }
    
    return 0;
}


// ============================================================================
// Command registry (from cmd_registry.c)
// ============================================================================

#define MAX_COMMANDS 64

static const CommandDescriptor* registered_commands[MAX_COMMANDS];
static int num_commands = 0;

void register_command(const CommandDescriptor* cmd) {
    if (cmd && num_commands < MAX_COMMANDS) {
        registered_commands[num_commands++] = cmd;
        // Also add to prefix map
        prefix_map_add_command(cmd);
    }
}

const CommandDescriptor* find_command(const char* name) {
    if (!name) return NULL;
    
    // First try exact match
    const CommandDescriptor* cmd = prefix_map_get(name);
    if (cmd) {
        return cmd;
    }
    
    // Then try prefix match
    return prefix_map_find_prefix(name);
}

void enumerate_commands(void (*callback)(const CommandDescriptor* cmd, void* user_data), void* user_data) {
    for (int i = 0; i < num_commands; i++) {
        callback(registered_commands[i], user_data);
    }
}

// ============================================================================
// Command installation (from cmd_install.c)
// ============================================================================

// External command descriptors
extern const CommandDescriptor cmd_ls_desc;
extern const CommandDescriptor cmd_cd_desc;
extern const CommandDescriptor cmd_mkdir_desc;
extern const CommandDescriptor cmd_rm_desc;
extern const CommandDescriptor cmd_rmdir_desc;
extern const CommandDescriptor cmd_mv_desc;
extern const CommandDescriptor cmd_cat_desc;
extern const CommandDescriptor cmd_echo_desc;
extern const CommandDescriptor cmd_sort_desc;
extern const CommandDescriptor cmd_mktemp_desc;
extern const CommandDescriptor cmd_partition_desc;
extern const CommandDescriptor cmd_password_desc;
extern const CommandDescriptor cmd_pwd_desc;
extern const CommandDescriptor cmd_format_desc;
extern const CommandDescriptor cmd_loglevel_desc;
extern const CommandDescriptor cmd_quiet_desc;
extern const CommandDescriptor cmd_verbose_desc;
extern const CommandDescriptor cmd_help_desc;
extern const CommandDescriptor cmd_quit_desc;
extern const CommandDescriptor cmd_df_desc;
extern const CommandDescriptor cmd_tree_desc;
extern const CommandDescriptor cmd_alias_desc;
extern const CommandDescriptor cmd_unalias_desc;

// Alias functions (from cmd_alias.c)
extern const char* alias_get(const char* name);
extern void init_default_aliases(void);

void install_all_commands(void) {
    register_command(&cmd_ls_desc);
    register_command(&cmd_cd_desc);
    register_command(&cmd_mkdir_desc);
    register_command(&cmd_rm_desc);
    register_command(&cmd_rmdir_desc);
    register_command(&cmd_mv_desc);
    register_command(&cmd_cat_desc);
    register_command(&cmd_echo_desc);
    register_command(&cmd_sort_desc);
    register_command(&cmd_mktemp_desc);
    register_command(&cmd_partition_desc);
    register_command(&cmd_password_desc);
    register_command(&cmd_pwd_desc);
    register_command(&cmd_format_desc);
    register_command(&cmd_loglevel_desc);
    register_command(&cmd_quiet_desc);
    register_command(&cmd_verbose_desc);
    register_command(&cmd_help_desc);
    register_command(&cmd_quit_desc);
    register_command(&cmd_df_desc);
    register_command(&cmd_tree_desc);
    register_command(&cmd_alias_desc);
    register_command(&cmd_unalias_desc);
}

// ============================================================================
// TAB completion and line editing support
// ============================================================================

#include <termios.h>

static struct termios old_termios;
static int raw_mode_enabled = 0;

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

// Get path completions
static void get_path_completions(const char* prefix, char completions[][256], int* count) {
    *count = 0;
    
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
    int file_count = 0, error = 0;
    char* file_list = sfx_getFileList(dir_path, &file_count, &error);
    if (!file_list || error != 0) {
        return;
    }
    
    // Parse file list and find matches
    char* current_pos = file_list;
    while (current_pos && *current_pos && *count < 16) {
        int item_is_dir = 0;
        char* name_start = NULL;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            item_is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            item_is_dir = 0;
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        
        if (name_start) {
            char name[256];
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                size_t name_len = item_end - name_start;
                if (name_len > sizeof(name) - 1) name_len = sizeof(name) - 1;
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                strncpy(name, name_start, sizeof(name) - 1);
                name[sizeof(name) - 1] = '\0';
                current_pos = NULL;
            }
            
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
        } else {
            // Skip unknown format
            char* item_end = strstr(current_pos, ITEM_SEPARATOR);
            if (item_end) {
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
    }
    
    free(file_list);
}

// Get command completions
static void get_completions(const char* prefix, char completions[][256], int* count) {
    *count = 0;
    
    // Enumerate commands and find matches
    void callback(const CommandDescriptor* cmd, void* user_data) {
        (void)user_data;
        if (*count >= 16) return;
        
        // Check if command name matches prefix
        if (strncmp(cmd->name, prefix, strlen(prefix)) == 0) {
            strncpy(completions[*count], cmd->name, 255);
            completions[*count][255] = '\0';
            (*count)++;
        }
        
        // Check aliases
        if (cmd->aliases) {
            for (int i = 0; cmd->aliases[i] && *count < 16; i++) {
                if (strncmp(cmd->aliases[i], prefix, strlen(prefix)) == 0) {
                    strncpy(completions[*count], cmd->aliases[i], 255);
                    completions[*count][255] = '\0';
                    (*count)++;
                }
            }
        }
    }
    
    enumerate_commands(callback, NULL);
    
    // Also check user-defined aliases
    extern void alias_enumerate(void (*callback)(const char* name, const char* value, void* user_data), void* user_data);
    void alias_callback(const char* name, const char* value, void* user_data) {
        (void)value;
        (void)user_data;
        if (*count >= 16) return;
        
        if (strncmp(name, prefix, strlen(prefix)) == 0) {
            strncpy(completions[*count], name, 255);
            completions[*count][255] = '\0';
            (*count)++;
        }
    }
    
    alias_enumerate(alias_callback, NULL);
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
    
    if (cmd_start < word_start) {
        // We're after the command, might be completing a path
        char cmd_name[64] = {0};
        int cmd_end = cmd_start;
        while (cmd_end < (int)strlen(line) && cmd_end < word_start && line[cmd_end] != ' ') {
            cmd_end++;
        }
        if (cmd_end - cmd_start < (int)sizeof(cmd_name)) {
            strncpy(cmd_name, line + cmd_start, cmd_end - cmd_start);
            cmd_name[cmd_end - cmd_start] = '\0';
            
            // Check if this command accepts path arguments
            if (command_accepts_path_args(cmd_name)) {
                is_path_completion = 1;
            }
        }
    }
    
    // Get completions
    char completions[16][256];
    int count = 0;
    
    if (is_path_completion) {
        get_path_completions(prefix, completions, &count);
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
        int remaining = max_len - *cursor_pos;
        
        if (completion_len > prefix_len && remaining >= (completion_len - prefix_len)) {
            // Insert the rest of the completion
            memmove(line + word_start + completion_len, 
                   line + *cursor_pos, 
                   strlen(line + *cursor_pos) + 1);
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
            int remaining = max_len - *cursor_pos;
            if (remaining >= (common_len - prefix_len)) {
                memmove(line + word_start + common_len,
                       line + *cursor_pos,
                       strlen(line + *cursor_pos) + 1);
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
    const char* drive_name = sfx_getCurrentDrive();
    int part = sfx_getCurrentPartition();
    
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

// Read escape sequence (for arrow keys)
static int read_escape_sequence(void) {
    int c1 = getchar();
    if (c1 == '[' || c1 == 'O') {
        int c2 = getchar();
        if (c2 == 'A') return 1;  // Up arrow
        if (c2 == 'B') return 2;  // Down arrow
        if (c2 == 'C') return 3;  // Right arrow
        if (c2 == 'D') return 4;  // Left arrow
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
            current_line[cursor_pos] = '\0';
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
        } else if (c == 27) {  // ESC - might be arrow key
            int arrow = read_escape_sequence();
            if (arrow == 1) {  // Up arrow - previous history
                if (history_count > 0) {
                    if (history_index == -1) {
                        // Save current line if we're starting history browsing
                        current_line[cursor_pos] = '\0';
                        strncpy(saved_current_line, current_line, sizeof(saved_current_line) - 1);
                        saved_current_line[sizeof(saved_current_line) - 1] = '\0';
                    }
                    history_index++;
                    if (history_index >= history_count) {
                        history_index = history_count - 1;
                    }
                    if (history_index >= 0 && history[history_index]) {
                        strncpy(current_line, history[history_index], size - 1);
                        current_line[size - 1] = '\0';
                        cursor_pos = strlen(current_line);
                        pos = cursor_pos;
                        redraw_line(current_line, cursor_pos);
                    }
                }
            } else if (arrow == 2) {  // Down arrow - next history
                if (history_index >= 0) {
                    history_index--;
                    if (history_index < 0) {
                        // Back to saved current line
                        strncpy(current_line, saved_current_line, size - 1);
                        current_line[size - 1] = '\0';
                        cursor_pos = strlen(current_line);
                        pos = cursor_pos;
                        history_index = -1;
                        redraw_line(current_line, cursor_pos);
                    } else if (history[history_index]) {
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
            }
        } else if (c == 127 || c == 8) { // Backspace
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
        } else if (c >= 32 && c < 127) { // Printable character
            // Insert character at cursor position
            if (pos < (int)(size - 1)) {
                // Shift characters right
                for (int i = pos; i >= cursor_pos; i--) {
                    current_line[i + 1] = current_line[i];
                }
                current_line[cursor_pos] = c;
                cursor_pos++;
                pos++;
                current_line[pos] = '\0';
                redraw_line(current_line, cursor_pos);
            }
        } else if (c == 3) { // Ctrl-C
            printf("\n");
            disable_raw_mode();
            return -1;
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

// ============================================================================
// Helper functions for compatibility with existing code
// ============================================================================
void set_password_value(const char *pwd) { sfx_setPassword(pwd); }
void set_drive_name(const char *drive) { sfx_setDrive(drive); }
const char* get_password() { return sfx_getCurrentPassword(); }
int get_use_password() { return use_password; }
const char* get_drive_name() { return sfx_getCurrentDrive(); }
int get_use_specific_drive() { return use_specific_drive; }
void read_default_password() { if (sfx_loadDefaultPassword()) use_password = 1; }
int get_first_drive(char* drive, size_t drive_size) { 
    if (!sfx_loadDefaultDrive()) return -1; 
    strncpy(drive, sfx_getCurrentDrive(), drive_size-1); 
    drive[drive_size-1]='\0'; 
    return 0; 
}
int open_drive(const char* drive) { sfx_setDrive(drive); return SFStart() ? 0 : -1; }

int main(int argc, char *argv[]) {
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Install all commands
    install_all_commands();
    
    // Initialize default aliases
    init_default_aliases();
    
    // Parse command line options and collect command arguments
    int i;
    int cmd_arg_start = -1;  // Index where command arguments start
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            show_help(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            set_drive_name(argv[++i]);
        } else if (strcmp(argv[i], "-P") == 0 && i + 1 < argc) {
            set_password_value(argv[++i]);
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            partition_number = atoi(argv[++i]);
            use_specific_partition = 1;
        } else if (strcmp(argv[i], "-v") == 0) {
            log_more();
        } else if (strcmp(argv[i], "-q") == 0) {
            log_less();
        } else if (strncmp(argv[i], "-q", 2) == 0) {
            // Handle multiple q's like -qqq
            char *qq = argv[i];
            while (*qq == '-') qq++;
            while (*qq == 'q') {
                log_less();
                qq++;
            }
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            show_help(argv[0]);
            return 1;
        } else {
            // Non-option argument - this is the start of command arguments
            cmd_arg_start = i;
            break;
        }
    }

    logmesg("Starting sf-cmd utility");
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        logmesg("No password specified, checking for default password");
        read_default_password();
    }
    
    // Get drive to use
    char drive[256];
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
        logmesg_fmt("Using specified drive: %s\n", drive);
    } else {
        logmesg("No specific drive specified, finding first available drive");
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            fprintf(stderr, "Failed to find available drive\n");
            return 1;
        }
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        fprintf(stderr, "Failed to open drive\n");
        return 1;
    }
    
    // Initialize drive CWD
    strncpy(current_drive, drive, sizeof(current_drive) - 1);
    current_drive[sizeof(current_drive) - 1] = '\0';
    DriveCwd* cwd = get_drive_cwd(drive);
    if (cwd) {
        strncpy(current_path, cwd->cwd, sizeof(current_path) - 1);
        current_path[sizeof(current_path) - 1] = '\0';
        partition_number = cwd->partition;
        sfx_setPartition(cwd->partition);
    } else {
        strncpy(current_path, "/", sizeof(current_path) - 1);
        current_path[sizeof(current_path) - 1] = '\0';
    }
    logmesg_fmt("Current path set to: %s\n", current_path);
    
    // If command arguments provided, execute and exit
    if (cmd_arg_start >= 0) {
        // Build command string from remaining arguments
        char cmd_line[1024] = {0};
        int cmd_len = 0;
        for (i = cmd_arg_start; i < argc && cmd_len < sizeof(cmd_line) - 1; i++) {
            int arg_len = strlen(argv[i]);
            if (cmd_len > 0 && cmd_len + 1 < sizeof(cmd_line) - 1) {
                cmd_line[cmd_len++] = ' ';
            }
            int copy_len = sizeof(cmd_line) - cmd_len - 1;
            if (arg_len < copy_len) copy_len = arg_len;
            strncpy(cmd_line + cmd_len, argv[i], copy_len);
            cmd_len += copy_len;
        }
        cmd_line[cmd_len] = '\0';
        
        // Execute the command (reuse logic from interactive loop)
        // Trim leading/trailing spaces
        char* cmd_trim = cmd_line;
        while (*cmd_trim == ' ' || *cmd_trim == '\t') cmd_trim++;
        int trim_len = strlen(cmd_trim);
        while (trim_len > 0 && (cmd_trim[trim_len - 1] == ' ' || cmd_trim[trim_len - 1] == '\t')) {
            cmd_trim[trim_len - 1] = '\0';
            trim_len--;
        }
        
        if (strlen(cmd_trim) > 0) {
            // Extract command name and arguments
            char cmd_name[256];
            char* args = NULL;
            const char* cmd_start = cmd_trim;
            while (*cmd_start == ' ') cmd_start++;
            const char* cmd_end = cmd_start;
            while (*cmd_end && *cmd_end != ' ') cmd_end++;
            int cmd_name_len = cmd_end - cmd_start;
            if (cmd_name_len >= sizeof(cmd_name)) {
                cmd_name_len = sizeof(cmd_name) - 1;
            }
            strncpy(cmd_name, cmd_start, cmd_name_len);
            cmd_name[cmd_name_len] = '\0';
            
            if (*cmd_end == ' ') {
                args = (char*)(cmd_end + 1);
                while (*args == ' ') args++;
                if (*args == '\0') args = NULL;
            }
            
            // Check for alias expansion (for non-interactive mode)
            const char* alias_value = alias_get(cmd_name);
            if (alias_value) {
                // Expand alias
                char expanded_cmd[1024];
                if (args && strlen(args) > 0) {
                    snprintf(expanded_cmd, sizeof(expanded_cmd), "%s %s", alias_value, args);
                } else {
                    strncpy(expanded_cmd, alias_value, sizeof(expanded_cmd) - 1);
                    expanded_cmd[sizeof(expanded_cmd) - 1] = '\0';
                }
                
                // Re-extract from expanded command
                cmd_start = expanded_cmd;
                while (*cmd_start == ' ') cmd_start++;
                cmd_end = cmd_start;
                while (*cmd_end && *cmd_end != ' ') cmd_end++;
                cmd_name_len = cmd_end - cmd_start;
                if (cmd_name_len >= sizeof(cmd_name)) {
                    cmd_name_len = sizeof(cmd_name) - 1;
                }
                strncpy(cmd_name, cmd_start, cmd_name_len);
                cmd_name[cmd_name_len] = '\0';
                
                if (*cmd_end == ' ') {
                    args = (char*)(cmd_end + 1);
                    while (*args == ' ') args++;
                    if (*args == '\0') args = NULL;
                } else {
                    args = NULL;
                }
            }
            
            // Find and execute command
            const CommandDescriptor* cmd_desc = find_command(cmd_name);
            if (cmd_desc) {
                if (strcmp(cmd_desc->name, "partition") == 0) {
                    save_current_path_to_drive();
                    cmd_desc->execute(args);
                    update_current_path_from_drive();
                } else {
                    cmd_desc->execute(args);
                }
            } else {
                fprintf(stderr, "Unknown command: %s\n", cmd_name);
                SFDiskClose();
                return 1;
            }
        }
        
        // Close drive and exit
        SFDiskClose();
        return 0;
    }
    
    // Main command loop
    char command[512];
    printf("SF Storage Explorer (Text Mode). Type 'help' for available commands.\n");
    
    while (1) {
        // Update current path from drive CWD (in case drive/partition changed)
        update_current_path_from_drive();
        const char* drive_name = sfx_getCurrentDrive();
        int part = sfx_getCurrentPartition();
        
        // Print prompt: drive:partition:cwd>
        printf("%s:%d:%s> ", drive_name ? drive_name : "?", part, current_path);
        fflush(stdout);
        
        // Read line with TAB completion support
        if (read_line_with_completion(command, sizeof(command)) < 0) {
            break;
        }
        
        if (strlen(command) == 0) {
            // Empty command, just show prompt again
            continue;
        }
        
        // Split commands by semicolon and execute each
        char* cmd_start = command;
        char* cmd_end;
        int should_exit = 0;
        
        do {
            // Find next semicolon or end of string
            cmd_end = strchr(cmd_start, ';');
            char single_cmd[512];
            
            if (cmd_end) {
                // Found semicolon - extract command up to semicolon
                int cmd_len = cmd_end - cmd_start;
                if (cmd_len >= sizeof(single_cmd)) {
                    cmd_len = sizeof(single_cmd) - 1;
                }
                strncpy(single_cmd, cmd_start, cmd_len);
                single_cmd[cmd_len] = '\0';
                cmd_start = cmd_end + 1;
            } else {
                // No more semicolons - use rest of command
                strncpy(single_cmd, cmd_start, sizeof(single_cmd) - 1);
                single_cmd[sizeof(single_cmd) - 1] = '\0';
                cmd_start = NULL;
            }
            
        // Trim leading/trailing spaces from command
        char* cmd_trim = single_cmd;
        while (*cmd_trim == ' ' || *cmd_trim == '\t') cmd_trim++;
        int cmd_len = strlen(cmd_trim);
        while (cmd_len > 0 && (cmd_trim[cmd_len - 1] == ' ' || cmd_trim[cmd_len - 1] == '\t')) {
            cmd_trim[cmd_len - 1] = '\0';
            cmd_len--;
        }
        
        if (strlen(cmd_trim) == 0) {
            // Empty command after trimming, skip
            continue;
        }
            
            // Check for drive switch command: <drive>:
            char* colon_pos = strchr(cmd_trim, ':');
            if (colon_pos && colon_pos == cmd_trim + strlen(cmd_trim) - 1) {
                // Command ends with ':', treat as drive switch
                *colon_pos = '\0';
                char* drive_switch = cmd_trim;
                while (*drive_switch == ' ') drive_switch++;
                
                if (strlen(drive_switch) > 0) {
                    // Save current CWD before switching
                    save_current_path_to_drive();
                    
                    // Try to switch drive (don't change if invalid)
                    const char* old_drive = sfx_getCurrentDrive();
                    sfx_setDrive(drive_switch);
                    if (open_drive(drive_switch) == 0) {
                        strncpy(current_drive, drive_switch, sizeof(current_drive) - 1);
                        current_drive[sizeof(current_drive) - 1] = '\0';
                        update_current_path_from_drive();
                        printf("Switched to drive: %s\n", drive_switch);
                    } else {
                        // Restore old drive if switch failed
                        if (old_drive) {
                            sfx_setDrive(old_drive);
                        }
                        fprintf(stderr, "Failed to open drive: %s\n", drive_switch);
                    }
                }
                continue;
            }
            
            // Extract command name (first word) for alias expansion BEFORE redirection parsing
            char cmd_name[256];
            int cmd_name_len = 0;
            const char* cmd_start = cmd_trim;
            while (*cmd_start == ' ') cmd_start++;
            const char* cmd_end = cmd_start;
            while (*cmd_end && *cmd_end != ' ' && *cmd_end != '>' && *cmd_end != ':') cmd_end++;
            cmd_name_len = cmd_end - cmd_start;
            if (cmd_name_len >= sizeof(cmd_name)) {
                cmd_name_len = sizeof(cmd_name) - 1;
            }
            strncpy(cmd_name, cmd_start, cmd_name_len);
            cmd_name[cmd_name_len] = '\0';
            
            // Check for alias expansion BEFORE parsing redirection
            const char* alias_value = alias_get(cmd_name);
            if (alias_value) {
                // Save the part after the command (args + redirection)
                const char* after_cmd = cmd_end;
                while (*after_cmd == ' ') after_cmd++;
                
                // Expand alias: replace command with alias value, preserve everything after
                char expanded_cmd[1024];
                if (*after_cmd != '\0') {
                    snprintf(expanded_cmd, sizeof(expanded_cmd), "%s %s", alias_value, after_cmd);
                } else {
                    strncpy(expanded_cmd, alias_value, sizeof(expanded_cmd) - 1);
                    expanded_cmd[sizeof(expanded_cmd) - 1] = '\0';
                }
                
                // Replace the command with expanded version
                strncpy(single_cmd, expanded_cmd, sizeof(single_cmd) - 1);
                single_cmd[sizeof(single_cmd) - 1] = '\0';
                
                // Re-trim
                cmd_trim = single_cmd;
                while (*cmd_trim == ' ' || *cmd_trim == '\t') cmd_trim++;
                cmd_len = strlen(cmd_trim);
                while (cmd_len > 0 && (cmd_trim[cmd_len - 1] == ' ' || cmd_trim[cmd_len - 1] == '\t')) {
                    cmd_trim[cmd_len - 1] = '\0';
                    cmd_len--;
                }
                
                if (strlen(cmd_trim) == 0) {
                    continue;
                }
            }
            
            // Check for output redirection (after alias expansion)
            char* redirect_file = NULL;
            int append_mode = 0;
            
            // Look for > or >>
            char* gt_pos = strstr(cmd_trim, " >> ");
            if (gt_pos) {
                append_mode = 1;
                *gt_pos = '\0';
                redirect_file = gt_pos + 4;
                // Skip leading spaces
                while (*redirect_file == ' ') redirect_file++;
            } else {
                gt_pos = strstr(cmd_trim, " > ");
                if (gt_pos) {
                    append_mode = 0;
                    *gt_pos = '\0';
                    redirect_file = gt_pos + 3;
                    // Skip leading spaces
                    while (*redirect_file == ' ') redirect_file++;
                }
            }
            
            // Allocate output buffer if redirection is needed
            char* output_buffer = NULL;
            size_t output_size = 0;
            FILE* output_file = NULL;
            int saved_stdout = -1;
            
            if (redirect_file && strlen(redirect_file) > 0) {
                output_buffer = malloc(OUTPUT_BUFFER_SIZE);
                if (output_buffer) {
                    output_size = OUTPUT_BUFFER_SIZE;
                    output_buffer[0] = '\0';
                    // Use a temporary file to capture output
                    output_file = tmpfile();
                    if (output_file) {
                        // Redirect stdout to temp file
                        fflush(stdout);
                        saved_stdout = dup(fileno(stdout));
                        dup2(fileno(output_file), fileno(stdout));
                    }
                }
            }
            
            // Parse command using registry
            char* args = NULL;
            int cmd_result = 0;
            
            // Extract command name (first word) - re-extract after alias expansion
            cmd_start = cmd_trim;
            while (*cmd_start == ' ') cmd_start++;
            cmd_end = cmd_start;
            while (*cmd_end && *cmd_end != ' ') cmd_end++;
            cmd_name_len = cmd_end - cmd_start;
            if (cmd_name_len >= sizeof(cmd_name)) {
                cmd_name_len = sizeof(cmd_name) - 1;
            }
            strncpy(cmd_name, cmd_start, cmd_name_len);
            cmd_name[cmd_name_len] = '\0';
            
            // Extract arguments if any
            if (*cmd_end == ' ') {
                args = (char*)(cmd_end + 1);
                while (*args == ' ') args++;
                if (*args == '\0') args = NULL;
            }
            
            // Find command in registry
            const CommandDescriptor* cmd_desc = find_command(cmd_name);
            if (cmd_desc) {
                // Special handling for partition command (needs to save/restore CWD)
                if (strcmp(cmd_desc->name, "partition") == 0) {
                    save_current_path_to_drive();
                    cmd_result = cmd_desc->execute(args);
                    update_current_path_from_drive();
                } else {
                    cmd_result = cmd_desc->execute(args);
                }
                
                // Check if command signals exit
                if (cmd_result == 1 && (strcmp(cmd_desc->name, "quit") == 0 || 
                                        strcmp(cmd_desc->name, "exit") == 0)) {
                    should_exit = 1;
                }
            } else {
                printf("Unknown command: %s. Type 'help' for available commands.\n", cmd_trim);
            }
            
            // Handle output redirection for this command
            if (redirect_file && strlen(redirect_file) > 0 && output_file) {
                // Restore stdout
                fflush(stdout);
                dup2(saved_stdout, fileno(stdout));
                close(saved_stdout);
                
                // Read from temp file
                rewind(output_file);
                size_t read_size = fread(output_buffer, 1, output_size - 1, output_file);
                output_buffer[read_size] = '\0';
                fclose(output_file);
                
                // Write to destination file
                if (read_size > 0) {
                    write_output_to_file(redirect_file, output_buffer, append_mode);
                }
                
                free(output_buffer);
                output_file = NULL;
                output_buffer = NULL;
            }
            
        } while (cmd_start != NULL && !should_exit);  // Continue processing commands separated by ;
        
        if (should_exit) {
            break;  // Exit main loop
        }
    }
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    printf("Exited SF Storage Explorer\n");
    
    return 0;
}
