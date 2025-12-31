#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>
#include <signal.h>
#include <getopt.h>

#include "sf-base.h"
#include "logging.h"
#include "sf-cmd.h"
#include "prefix_map.h"
#include "args.h"

// ============================================================================
// Global state and common functions (from cmd_common.c)
// ============================================================================

// Global state
DriveCwd drive_cwds[MAX_DRIVES];
int num_drives = 0;
char current_drive[256] = "";
char current_path[MAX_PATH] = "/";


// Helper function to normalize path (remove trailing slash except for root)
static void normalize_path(char* path, size_t size) {
    if (!path || size == 0) return;
    
    size_t len = strlen(path);
    // Remove trailing slashes, but keep "/" as is
    while (len > 1 && path[len - 1] == '/') {
        path[len - 1] = '\0';
        len--;
    }
}

// Helper function to build full path (without partition prefix - sfx_ functions will add it)
void build_full_path(char* full_path, size_t size, const char* path) {
    if (path[0] == '/') {
        // Absolute path - use as-is, sfx_ functions will add partition prefix
        strncpy(full_path, path, size - 1);
        full_path[size - 1] = '\0';
    } else {
        // Relative path - combine with current_path
        if (strcmp(current_path, "/") != 0) {
            // Normalize current_path to remove trailing slash
            char normalized_current[MAX_PATH];
            strncpy(normalized_current, current_path, sizeof(normalized_current) - 1);
            normalized_current[sizeof(normalized_current) - 1] = '\0';
            normalize_path(normalized_current, sizeof(normalized_current));
            snprintf(full_path, size, "%s/%s", normalized_current, path);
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
        // Normalize path (remove trailing slash except for root)
        normalize_path(current_path, sizeof(current_path));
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
// Parse command arguments using args module

// Enumeration function for wildcard expansion using sfx_readDir
// enum_context: directory path (const char*) - passed from args_parse, not modified
// prefix: filename prefix to match (NULL matches all) - must be matched
// pattern: optimization hint (not required to match)
// item_cb: callback function for each matching item
// item_context: context passed to callback
static int enum_dir_items(void *enum_context, const char *prefix, const char *pattern, enum_callback item_cb, void *item_context) {
    if (!item_cb) {
        return -1;
    }
    
    // Use enum_context if provided (directory path from pattern), otherwise use current_path
    const char* dir_path = NULL;
    if (enum_context) {
        dir_path = (const char*)enum_context;
    } else {
        dir_path = current_path;
    }
    
    if (!dir_path || strlen(dir_path) == 0) {
        dir_path = "/";
    }
    
    // Read directory contents
    int error = 0;
    fileent_list* list = sfx_readDir(dir_path, &error);
    if (!list) {
        // Directory read failed, return error
        return -1;
    }
    
    // Enumerate items, filtering by filename prefix
    for (size_t i = 0; i < list->count; i++) {
        const fileent* ent = fileent_list_get(list, i);
        if (!ent || !ent->name) continue;
        
        // Filter by filename prefix (if prefix is provided) - prefix must be matched
        if (prefix && strlen(prefix) > 0) {
            // Check if filename starts with prefix
            if (strncmp(ent->name, prefix, strlen(prefix)) != 0) {
                continue;  // Skip items that don't match prefix
            }
        }
        
        // Build full path
        char full_path[MAX_PATH];
        if (strcmp(dir_path, "/") == 0) {
            // At root, check if name already starts with /
            if (ent->name[0] == '/') {
                // Name already has leading slash, use as-is
                snprintf(full_path, sizeof(full_path), "%s", ent->name);
            } else {
                // At root, use /filename
                snprintf(full_path, sizeof(full_path), "/%s", ent->name);
            }
        } else {
            // Not at root, check if name already starts with /
            if (ent->name[0] == '/') {
                // Name already has leading slash, use as-is (absolute path)
                snprintf(full_path, sizeof(full_path), "%s", ent->name);
            } else {
                // Not at root, use dir/filename
                snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, ent->name);
            }
        }
        
        // Call callback - if it returns false, cancel enumeration
        if (!item_cb(full_path, item_context)) {
            fileent_list_free(list);
            return 0;  // Cancelled by callback, but not an error
        }
    }
    
    fileent_list_free(list);
    return 0;
}

int parse_cmd_args(const char* args, int* argc, char*** argv) {
    if (!args || strlen(args) == 0) {
        *argc = 0;
        *argv = NULL;
        return 0;
    }
    // Pass current_path as enum_context (default directory)
    return args_parse(enum_dir_items, (void*)current_path, NULL, args, argc, argv);
}

// Free parsed command arguments
void args_free_parsed(char** argv, int argc) {
    args_free(argv, argc);
}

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
            if (sfx_is_valid_fd(fd) && size > 0) {
                // Seek to end
                sfx_seek(fd, (ssize_t)size, SEEK_SET);
            }
        }
    } else {
        // Create/truncate for write
        fd = sfx_create(full_path);
    }
    
    if (!sfx_is_valid_fd(fd)) {
        fprintf(stderr, "Failed to open file for writing: %s (error code: %d, %s)\n", 
            filename, fd, getErrorName(fd));
        return -1;
    }
    
    size_t len = strlen(output);
    uint32_t written = sfx_write(fd, (uint8_t*)output, len);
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

// Separate maps for different lookup types
static prefix_map* cmdname_map = NULL;      // Command names -> CommandDescriptor
static prefix_map* cmdalias_map = NULL;    // Aliases -> CommandDescriptor

// Initialize command maps
static void init_command_maps(void) {
    if (!cmdname_map) {
        // Use NULL destroy function since CommandDescriptor pointers are static and shouldn't be freed
        cmdname_map = prefix_map_create_ex(NULL);
        cmdalias_map = prefix_map_create_ex(NULL);
    }
}

// Cleanup command maps (currently unused, but may be needed for cleanup in future)
__attribute__((unused)) static void cleanup_command_maps(void) {
    if (cmdname_map) {
        prefix_map_free(cmdname_map);
        cmdname_map = NULL;
    }
    if (cmdalias_map) {
        prefix_map_free(cmdalias_map);
        cmdalias_map = NULL;
    }
}

void register_command(const CommandDescriptor* cmd) {
    if (!cmd) return;
    
    init_command_maps();
    
    if (num_commands < MAX_COMMANDS) {
        registered_commands[num_commands++] = cmd;
    }
    
    // Add primary name to cmdname_map
    prefix_map_add(cmdname_map, cmd->name, (void*)cmd);
    
    // Add aliases to cmdalias_map
    if (cmd->aliases) {
        for (int i = 0; cmd->aliases[i]; i++) {
            const char* alias = cmd->aliases[i];
            prefix_map_add(cmdalias_map, alias, (void*)cmd);
        }
    }
}

const CommandDescriptor* find_command(const char* name) {
    if (!name) return NULL;
    
    init_command_maps();
    
    // First try exact match in cmdname_map
    const CommandDescriptor* cmd = (const CommandDescriptor*)prefix_map_get(cmdname_map, name);
    if (cmd) {
        return cmd;
    }
    
    // Then try exact match in cmdalias_map
    cmd = (const CommandDescriptor*)prefix_map_get(cmdalias_map, name);
    if (cmd) {
        return cmd;
    }
    
    // Finally try prefix match in cmdname_map (can match command name prefixes)
    cmd = (const CommandDescriptor*)prefix_map_find_prefix(cmdname_map, name);
    if (cmd) {
        return cmd;
    }
    
    // Also try prefix match in cmdalias_map (can match alias prefixes)
    return (const CommandDescriptor*)prefix_map_find_prefix(cmdalias_map, name);
}

// Comparison function for sorting commands by name
static int compare_commands(const void* a, const void* b) {
    const CommandDescriptor* cmd_a = *(const CommandDescriptor**)a;
    const CommandDescriptor* cmd_b = *(const CommandDescriptor**)b;
    
    // Handle NULL pointers
    if (!cmd_a && !cmd_b) return 0;
    if (!cmd_a) return -1;
    if (!cmd_b) return 1;
    
    // Handle NULL names
    if (!cmd_a->name && !cmd_b->name) return 0;
    if (!cmd_a->name) return -1;
    if (!cmd_b->name) return 1;
    
    return strcmp(cmd_a->name, cmd_b->name);
}

void enumerate_commands(void (*callback)(const CommandDescriptor* cmd, void* user_data), void* user_data) {
    // Create a sorted copy of commands for enumeration
    const CommandDescriptor* sorted_commands[MAX_COMMANDS];
    for (int i = 0; i < num_commands; i++) {
        sorted_commands[i] = registered_commands[i];
    }
    qsort(sorted_commands, num_commands, sizeof(CommandDescriptor*), compare_commands);
    
    for (int i = 0; i < num_commands; i++) {
        callback(sorted_commands[i], user_data);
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
extern const CommandDescriptor cmd_printf_desc;
extern const CommandDescriptor cmd_println_desc;
extern const CommandDescriptor cmd_echoli_desc;
extern const CommandDescriptor cmd_echoln_desc;
extern const CommandDescriptor cmd_sort_desc;
extern const CommandDescriptor cmd_mktemp_desc;
extern const CommandDescriptor cmd_pwd_desc;
extern const CommandDescriptor cmd_format_desc;
extern const CommandDescriptor cmd_get_desc;
extern const CommandDescriptor cmd_set_desc;
extern const CommandDescriptor cmd_help_desc;
extern const CommandDescriptor cmd_quit_desc;
extern const CommandDescriptor cmd_status_desc;
extern const CommandDescriptor cmd_df_desc;
extern const CommandDescriptor cmd_tree_desc;
extern const CommandDescriptor cmd_du_desc;
extern const CommandDescriptor cmd_find_desc;
extern const CommandDescriptor cmd_alias_desc;
extern const CommandDescriptor cmd_unalias_desc;
extern const CommandDescriptor cmd_touch_desc;
extern const CommandDescriptor cmd_hd_desc;
extern const CommandDescriptor cmd_strings_desc;
extern const CommandDescriptor cmd_head_desc;
extern const CommandDescriptor cmd_tail_desc;
extern const CommandDescriptor cmd_cp_desc;
extern const CommandDescriptor cmd_file_desc;
extern const CommandDescriptor cmd_wc_desc;
extern const CommandDescriptor cmd_perf_desc;
extern const CommandDescriptor cmd_stat_desc;
extern const CommandDescriptor cmd_man_desc;
extern const CommandDescriptor cmd_sn_desc;
extern const CommandDescriptor cmd_cdinfo_desc;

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
    register_command(&cmd_printf_desc);
    register_command(&cmd_println_desc);
    register_command(&cmd_echoli_desc);
    register_command(&cmd_echoln_desc);
    register_command(&cmd_sort_desc);
    register_command(&cmd_mktemp_desc);
    register_command(&cmd_pwd_desc);
    register_command(&cmd_format_desc);
    register_command(&cmd_get_desc);
    register_command(&cmd_set_desc);
    register_command(&cmd_help_desc);
    register_command(&cmd_quit_desc);
    register_command(&cmd_status_desc);
    register_command(&cmd_df_desc);
    register_command(&cmd_tree_desc);
    register_command(&cmd_du_desc);
    register_command(&cmd_find_desc);
    register_command(&cmd_alias_desc);
    register_command(&cmd_unalias_desc);
    register_command(&cmd_touch_desc);
    register_command(&cmd_hd_desc);
    register_command(&cmd_strings_desc);
    register_command(&cmd_head_desc);
    register_command(&cmd_tail_desc);
    register_command(&cmd_cp_desc);
    register_command(&cmd_file_desc);
    register_command(&cmd_wc_desc);
    register_command(&cmd_perf_desc);
    register_command(&cmd_stat_desc);
    register_command(&cmd_man_desc);
    register_command(&cmd_sn_desc);
    register_command(&cmd_cdinfo_desc);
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
int open_drive(const char* drive) { sfx_setDrive(drive); return sfx_start() ? 0 : -1; }

// Global flag for Ctrl-C handling
volatile int sigint_received = 0;

// Signal handler for Ctrl-C
static void sigint_handler(int sig) {
    (void)sig;
    sigint_received = 1;
    // Write newline to make output cleaner
    write(STDERR_FILENO, "^C\n", 3);
}

// Function to check if SIGINT was received (for commands to check)
int check_sigint(void) {
    if (sigint_received) {
        sigint_received = 0;  // Reset flag when checked
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    // Install SIGINT handler to catch Ctrl-C
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    
    // Initialize completion system (detect rlwrap, etc.)
    completion_init();
    
    // Set driver mode to USB_SCSI at startup
    SFDiskSetDriverMode(DRIVER_USB_SCSI);
    
    // Install all commands
    install_all_commands();
    
    // Initialize default aliases
    init_default_aliases();
    
    // Parse command line options using getopt
    optind = 1;  // Reset getopt
    opterr = 0;  // Don't print errors ourselves
    
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"drive", required_argument, 0, 'b'},
        {"password", required_argument, 0, 'P'},
        {"partition", required_argument, 0, 'p'},
        {"rledit", no_argument, 0, 1000},
        {"rlwrap", no_argument, 0, 1001},
        {"no-rlwrap", no_argument, 0, 1002},
        {0, 0, 0, 0}
    };
    
    int opt;
    int cmd_arg_start = -1;
    
    while ((opt = getopt_long(argc, argv, "hb:P:p:vq", long_options, NULL)) != -1) {
        switch (opt) {
            case 'h':
                show_help(argv[0]);
                return 0;
            case 'b':
                set_drive_name(optarg);
                break;
            case 'P':
                set_password_value(optarg);
                break;
            case 'p':
                partition_number = atoi(optarg);
                use_specific_partition = 1;
                break;
            case 'v':
                log_more();
                break;
            case 'q':
                log_less();
                break;
            case 1000:  // --rledit
                completion_set_rledit(1);
                break;
            case 1001:  // --rlwrap
                completion_set_rlwrap(1);
                break;
            case 1002:  // --no-rlwrap
                completion_set_rlwrap(0);
                break;
            case '?':
                // Unknown option
                if (optopt != 0) {
                    fprintf(stderr, "Unknown option: -%c\n", optopt);
                } else {
                    fprintf(stderr, "Unknown option: %s\n", argv[optind - 1]);
                }
                show_help(argv[0]);
                return 1;
            default:
                break;
        }
    }
    
    // Command arguments start at optind
    cmd_arg_start = (optind < argc) ? optind : -1;

    // Auto-exec with rlwrap if needed (only in interactive mode, before opening drive)
    completion_auto_rlwrap(argc, argv, (cmd_arg_start < 0));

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
    logmesg_fmt("Current path set to: %s", current_path);
    
    // If command arguments provided, execute and exit
    if (cmd_arg_start >= 0) {
        // Build command string from remaining arguments
        char cmd_line[1024] = {0};
        int cmd_len = 0;
        for (int i = cmd_arg_start; i < argc && cmd_len < sizeof(cmd_line) - 1; i++) {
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
        
        // Split commands by semicolon and execute each (similar to interactive loop)
        char* cmd_start = cmd_line;
        char* cmd_end;
        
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
            int trim_len = strlen(cmd_trim);
            while (trim_len > 0 && (cmd_trim[trim_len - 1] == ' ' || cmd_trim[trim_len - 1] == '\t')) {
                cmd_trim[trim_len - 1] = '\0';
                trim_len--;
            }
            
            if (strlen(cmd_trim) == 0) {
                // Empty command after trimming, skip
                continue;
            }
            
            // Extract command name and arguments
            char cmd_name[256];
            char* args = NULL;
            const char* cmd_name_start = cmd_trim;
            while (*cmd_name_start == ' ') cmd_name_start++;
            const char* cmd_name_end = cmd_name_start;
            while (*cmd_name_end && *cmd_name_end != ' ') cmd_name_end++;
            int cmd_name_len = cmd_name_end - cmd_name_start;
            if (cmd_name_len >= sizeof(cmd_name)) {
                cmd_name_len = sizeof(cmd_name) - 1;
            }
            strncpy(cmd_name, cmd_name_start, cmd_name_len);
            cmd_name[cmd_name_len] = '\0';
            
            if (*cmd_name_end == ' ') {
                args = (char*)(cmd_name_end + 1);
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
                cmd_name_start = expanded_cmd;
                while (*cmd_name_start == ' ') cmd_name_start++;
                cmd_name_end = cmd_name_start;
                while (*cmd_name_end && *cmd_name_end != ' ') cmd_name_end++;
                cmd_name_len = cmd_name_end - cmd_name_start;
                if (cmd_name_len >= sizeof(cmd_name)) {
                    cmd_name_len = sizeof(cmd_name) - 1;
                }
                strncpy(cmd_name, cmd_name_start, cmd_name_len);
                cmd_name[cmd_name_len] = '\0';
                
                if (*cmd_name_end == ' ') {
                    args = (char*)(cmd_name_end + 1);
                    while (*args == ' ') args++;
                    if (*args == '\0') args = NULL;
                } else {
                    args = NULL;
                }
            }
            
            // Parse arguments using args module
            int parsed_argc = 0;
            char** parsed_argv = NULL;
            if (args && strlen(args) > 0) {
                if (parse_cmd_args(args, &parsed_argc, &parsed_argv) != 0) {
                    fprintf(stderr, "Failed to parse command arguments\n");
                    SFDiskClose();
                    return 1;
                }
            }
            
            // Build argv array with command name prepended (argv[0] = command name)
            int cmd_argc = parsed_argc + 1;
            char* cmd_argv[65];  // Max 64 args + command name
            cmd_argv[0] = (char*)cmd_name;  // argv[0] is command name
            
            for (int i = 0; i < parsed_argc; i++) {
                cmd_argv[i + 1] = parsed_argv[i];
            }
            cmd_argv[cmd_argc] = NULL;
            
            // Reset getopt state before executing command
            // This ensures each command starts with clean getopt state
            optind = 1;
            opterr = 0;
            optopt = 0;
            
            // Find and execute command
            const CommandDescriptor* cmd_desc = find_command(cmd_name);
            if (cmd_desc) {
                if (strcmp(cmd_desc->name, "partition") == 0) {
                    save_current_path_to_drive();
                    cmd_desc->execute(cmd_argc, cmd_argv);
                    update_current_path_from_drive();
                } else {
                    cmd_desc->execute(cmd_argc, cmd_argv);
                }
            } else {
                fprintf(stderr, "Unknown command: %s\n", cmd_name);
                if (parsed_argv) {
                    args_free_parsed(parsed_argv, parsed_argc);
                }
                SFDiskClose();
                return 1;
            }
            
            // Free parsed arguments (but not cmd_argv array itself, as it's on stack)
            if (parsed_argv != NULL) {
                args_free_parsed(parsed_argv, parsed_argc);
            }
        } while (cmd_start != NULL);
        
        // Close drive and exit
        SFDiskClose();
        return 0;
    }
    
    // Main command loop
    char command[512];
    printf("SF Shell (Text Mode). Type 'help' for available commands.\n");
    
    while (1) {
        // Update current path from drive CWD (in case drive/partition changed)
        update_current_path_from_drive();
        const char* drive_name = sfx_getCurrentDrive();
        int part = sfx_getCurrentPartition();
        
        // Print prompt: drive:partition:cwd>
        printf("%s:%d:%s> ", drive_name ? drive_name : "?", part, current_path);
        fflush(stdout);
        
        // Read line with completion/rlwrap support
        if (completion_read_line(command, sizeof(command)) < 0) {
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
                    
                    // Close current drive before opening new one
                    if (old_drive && strlen(old_drive) > 0) {
                        // Check if we're switching to a different drive
                        if (strcmp(old_drive, drive_switch) != 0) {
                            logmesg_fmt("Closing current drive: %s", old_drive);
                            sfx_stop();  // Close current drive connection
                        } else {
                            // Same drive, no need to switch
                            continue;
                        }
                    }
                    
                    // Set new drive and open it
                    sfx_setDrive(drive_switch);
                    if (open_drive(drive_switch) == 0) {
                        strncpy(current_drive, drive_switch, sizeof(current_drive) - 1);
                        current_drive[sizeof(current_drive) - 1] = '\0';
                        update_current_path_from_drive();
                        printf("Switched to drive: %s\n", drive_switch);
                    } else {
                        // Restore old drive if switch failed
                        if (old_drive && strlen(old_drive) > 0) {
                            sfx_setDrive(old_drive);
                            // Try to reopen old drive
                            if (open_drive(old_drive) != 0) {
                                logerror_fmt("Failed to reopen old drive: %s", old_drive);
                            }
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
                
                // Re-extract command name from expanded command immediately
                cmd_start = cmd_trim;
                while (*cmd_start == ' ') cmd_start++;
                cmd_end = cmd_start;
                while (*cmd_end && *cmd_end != ' ' && *cmd_end != '>' && *cmd_end != ':') cmd_end++;
                cmd_name_len = cmd_end - cmd_start;
                if (cmd_name_len >= sizeof(cmd_name)) {
                    cmd_name_len = sizeof(cmd_name) - 1;
                }
                strncpy(cmd_name, cmd_start, cmd_name_len);
                cmd_name[cmd_name_len] = '\0';
            }
            
            // Check for output redirection (after alias expansion)
            char* redirect_file = NULL;
            int append_mode = 0;
            
            // Look for > or >> - try with spaces first, then without
            char* gt_pos = NULL;
            
            // Try " >> " (with spaces)
            gt_pos = strstr(cmd_trim, " >> ");
            if (gt_pos) {
                append_mode = 1;
                *gt_pos = '\0';
                redirect_file = gt_pos + 4;
            } else {
                // Try ">> " (space after)
                gt_pos = strstr(cmd_trim, ">> ");
                if (gt_pos) {
                    append_mode = 1;
                    *gt_pos = '\0';
                    redirect_file = gt_pos + 3;
                } else {
                    // Try " >>" (space before)
                    gt_pos = strstr(cmd_trim, " >>");
                    if (gt_pos) {
                        append_mode = 1;
                        *gt_pos = '\0';
                        redirect_file = gt_pos + 3;
                    } else {
                        // Try ">>" (no spaces)
                        gt_pos = strstr(cmd_trim, ">>");
                        if (gt_pos) {
                            append_mode = 1;
                            *gt_pos = '\0';
                            redirect_file = gt_pos + 2;
                        }
                    }
                }
            }
            
            // If not found, try single >
            if (!gt_pos) {
                // Try " > " (with spaces)
                gt_pos = strstr(cmd_trim, " > ");
                if (gt_pos) {
                    append_mode = 0;
                    *gt_pos = '\0';
                    redirect_file = gt_pos + 3;
                } else {
                    // Try "> " (space after)
                    gt_pos = strstr(cmd_trim, "> ");
                    if (gt_pos) {
                        append_mode = 0;
                        *gt_pos = '\0';
                        redirect_file = gt_pos + 2;
                    } else {
                        // Try " >" (space before)
                        gt_pos = strstr(cmd_trim, " >");
                        if (gt_pos) {
                            append_mode = 0;
                            *gt_pos = '\0';
                            redirect_file = gt_pos + 2;
                        } else {
                            // Try ">" (no spaces) - search from end to find last occurrence
                            // This handles cases like "echo j>k"
                            char* last_gt = strrchr(cmd_trim, '>');
                            if (last_gt) {
                                // Check if it's not part of a >> sequence
                                if (last_gt == cmd_trim || *(last_gt - 1) != '>') {
                                    append_mode = 0;
                                    *last_gt = '\0';
                                    redirect_file = last_gt + 1;
                                }
                            }
                        }
                    }
                }
            }
            
            // Trim leading/trailing spaces from redirect_file
            if (redirect_file) {
                while (*redirect_file == ' ' || *redirect_file == '\t') redirect_file++;
                // Trim trailing spaces from command
                char* cmd_end = cmd_trim + strlen(cmd_trim) - 1;
                while (cmd_end >= cmd_trim && (*cmd_end == ' ' || *cmd_end == '\t')) {
                    *cmd_end = '\0';
                    cmd_end--;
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
            
            // Check for Ctrl-C before executing command
            if (sigint_received) {
                sigint_received = 0;
                // Skip this command, continue to next
                if (redirect_file && output_file) {
                    fflush(stdout);
                    dup2(saved_stdout, fileno(stdout));
                    close(saved_stdout);
                    fclose(output_file);
                    free(output_buffer);
                }
            continue;
            }
            
            // Parse arguments using args module
            int parsed_argc = 0;
            char** parsed_argv = NULL;
            if (args && strlen(args) > 0) {
                if (parse_cmd_args(args, &parsed_argc, &parsed_argv) != 0) {
                    logerror_fmt("Failed to parse command arguments");
                    cmd_result = -1;
                    continue;
                }
            }
            
            // Build argv array with command name prepended (argv[0] = command name)
            int cmd_argc = parsed_argc + 1;
            char* cmd_argv[65];  // Max 64 args + command name
            cmd_argv[0] = (char*)cmd_name;  // argv[0] is command name
            
            for (int i = 0; i < parsed_argc; i++) {
                cmd_argv[i + 1] = parsed_argv[i];
            }
            cmd_argv[cmd_argc] = NULL;
            
            // Handle syntax sugar shortcuts before command lookup
            // -v for set loglevel +1
            if (strcmp(cmd_name, "-v") == 0) {
                int current_level = get_loglevel();
                if (current_level < 4) {
                    set_loglevel(current_level + 1);
                    printf("loglevel = %d\n", current_level + 1);
                } else {
                    printf("loglevel already at maximum (4)\n");
                }
                cmd_result = 0;
            }
            // -q for set loglevel -1
            else if (strcmp(cmd_name, "-q") == 0) {
                int current_level = get_loglevel();
                if (current_level > 0) {
                    set_loglevel(current_level - 1);
                    printf("loglevel = %d\n", current_level - 1);
                } else {
                    printf("loglevel already at minimum (0)\n");
                }
                cmd_result = 0;
            }
            // variable=value for set variable=value
            else if (strchr(cmd_name, '=') != NULL) {
                // This is a variable assignment - parse it as "set variable=value"
                char* set_cmd = malloc(strlen(cmd_name) + 5);
                if (set_cmd) {
                    snprintf(set_cmd, strlen(cmd_name) + 5, "set %s", cmd_name);
                    const CommandDescriptor* set_desc = find_command("set");
                    if (set_desc) {
                        // Reset getopt state before executing command
                        optind = 1;
                        opterr = 0;
                        optopt = 0;
                        
                        // Parse the "set variable=value" string
                        int set_argc = 0;
                        char** set_argv = NULL;
                        if (parse_cmd_args(set_cmd + 4, &set_argc, &set_argv) == 0) {
                            cmd_result = set_desc->execute(set_argc, set_argv);
                            args_free_parsed(set_argv, set_argc);
                        } else {
                            logerror_fmt("Failed to parse set arguments");
                            cmd_result = -1;
                        }
                    } else {
                        logerror_fmt("set command not found");
                        cmd_result = -1;
                    }
                    free(set_cmd);
                } else {
                    logerror_fmt("Out of memory");
                    cmd_result = -1;
                }
            }
            // Find command in registry
            else {
                // Reset getopt state before executing command
                // This ensures each command starts with clean getopt state
                optind = 1;
                opterr = 0;
                optopt = 0;
                
#ifdef __GLIBC__
// On glibc systems, we might need to reset optreset if available
// But optreset is not standard, so we just ensure optind is correct
#endif

                const CommandDescriptor* cmd_desc = find_command(cmd_name);
                if (cmd_desc) {
                    // Special handling for partition command (needs to save/restore CWD)
                    if (strcmp(cmd_desc->name, "partition") == 0) {
                        save_current_path_to_drive();
                        cmd_result = cmd_desc->execute(cmd_argc, cmd_argv);
                        update_current_path_from_drive();
                    } else {
                        cmd_result = cmd_desc->execute(cmd_argc, cmd_argv);
                    }
                } else {
                    printf("Unknown command: %s. Type 'help' for available commands.\n", cmd_trim);
                    cmd_result = -1;
                }
            }
            
            // Free parsed arguments (but not cmd_argv array itself, as it's on stack)
            if (parsed_argv != NULL) {
                args_free_parsed(parsed_argv, parsed_argc);
            }
            
            if (cmd_result != -1) {
                // Check for Ctrl-C after command execution
                if (sigint_received) {
                    sigint_received = 0;
                    // Cancel output redirection if active
                    if (redirect_file && output_file) {
                        fflush(stdout);
                        dup2(saved_stdout, fileno(stdout));
                        close(saved_stdout);
                        fclose(output_file);
                        free(output_buffer);
                    }
                    continue;
                }
                
                // Check if command signals exit
                const CommandDescriptor* cmd_desc = find_command(cmd_name);
                if (cmd_desc && cmd_result == 1 && (strcmp(cmd_desc->name, "quit") == 0 || 
                                        strcmp(cmd_desc->name, "exit") == 0)) {
                    should_exit = 1;
                }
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
    
    // Clean up temporary files before closing the drive
    // (atexit handler will also try to clean up, but drive will be closed by then)
    sfx_cleanupTempFiles();
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    printf("Exited SF Shell\n");
    
    return 0;
}
