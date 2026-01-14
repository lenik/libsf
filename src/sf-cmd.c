#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>
#include <signal.h>
#include <getopt.h>
#include <sys/stat.h>

#include "sf-base.h"
#include "logging.h"
#include "sf-cmd.h"
#include "prefix_map.h"
#include "args.h"
#include "cli_parser.h"

// ============================================================================
// Global state and common functions (from cmd_common.c)
// ============================================================================

// Global state
DriveCwd drive_cwds[MAX_DRIVES];
int num_drives = 0;
char current_drive[256] = "";
char current_path[MAX_PATH] = "/";
char project_dir[MAX_PATH] = {0};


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

// ============================================================================
// Project directory functions
// ============================================================================

// Function to check if a file exists
static int file_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

// Check if a directory is the project root
static int is_project_dir(const char *dir) {
    char marker_path[MAX_PATH];
    snprintf(marker_path, sizeof(marker_path), "%s/app/meson.build", dir);
    loglog_fmt("sf-cmd: checking if '%s' is project root (looking for '%s')", dir, marker_path);
    int status = file_exists(marker_path);
    if (status) {
        loglog_fmt("sf-cmd: found project root at '%s'", dir);
    } else {
        loglog_fmt("sf-cmd: '%s' is not project root (marker file not found)", dir);
    }
    logdebug_fmt("is_project_dir: check %s -> %d", dir, status);
    return status;
}

// Search ancestor directories for project root
static char* search_ancestors_for_project(const char *start_dir) {
    static char search_path[MAX_PATH];
    strncpy(search_path, start_dir, sizeof(search_path) - 1);
    search_path[sizeof(search_path) - 1] = '\0';
    
    loglog_fmt("sf-cmd: searching for project root starting from '%s'", start_dir);
 
    for (int depth = 0; depth < 10; depth++) {
        loglog_fmt("sf-cmd: checking directory at depth %d: '%s'", depth, search_path);
        if (is_project_dir(search_path)) {
            loglog_fmt("sf-cmd: project root found at depth %d: '%s'", depth, search_path);
            return search_path;
        }
        
        char* last_slash = strrchr(search_path, '/');
        if (last_slash == NULL || last_slash == search_path) {
            loglog_fmt("sf-cmd: reached root directory, stopping search");
            break;
        }
        *last_slash = '\0';
    }
    loglog_fmt("sf-cmd: project root not found in ancestors of '%s'", start_dir);
    return NULL;
}

// Initialize project directory (called once)
void init_project_dir(const char* exe) {
    static int initialized = 0;
    
    if (initialized) {
        if (project_dir[0] != '\0') {
            loglog_fmt("sf-cmd: using cached project root: '%s'", project_dir);
        } else {
            loglog_fmt("sf-cmd: cached result: project root not found");
        }
        return;
    }
    
    initialized = 1;
    loglog_fmt("sf-cmd: finding project root (executable: '%s')", exe);
    
    char exe_dir[MAX_PATH];
    if (realpath(exe, exe_dir) == NULL) {
        loglog_fmt("sf-cmd: failed to resolve executable path: '%s'", exe);
        return;
    }
    loglog_fmt("sf-cmd: resolved executable path to: '%s'", exe_dir);
    
    loglog_fmt("sf-cmd: searching from executable directory");
    char *dir = search_ancestors_for_project(exe_dir);
    if (dir) {
        strncpy(project_dir, dir, sizeof(project_dir) - 1);
        project_dir[sizeof(project_dir) - 1] = '\0';
        loglog_fmt("sf-cmd: project root found from executable path: '%s'", project_dir);
        return;
    }

    char current_path_local[MAX_PATH];
    if (getcwd(current_path_local, sizeof(current_path_local)) == NULL) {
        loglog_fmt("sf-cmd: failed to get current working directory");
        logdebug_fmt("init_project_dir: project root not found: exedir %s, cwd (failed)", exe_dir);
        return;
    }
    loglog_fmt("sf-cmd: current working directory: '%s'", current_path_local);
    
    loglog_fmt("sf-cmd: searching from current working directory");
    dir = search_ancestors_for_project(current_path_local);
    if (dir) {
        strncpy(project_dir, dir, sizeof(project_dir) - 1);
        project_dir[sizeof(project_dir) - 1] = '\0';
        loglog_fmt("sf-cmd: project root found from current directory: '%s'", project_dir);
        return;
    }

    loglog_fmt("sf-cmd: project root not found after searching from executable and current directory");
    logdebug_fmt("init_project_dir: project root not found: exedir %s, cwd %s", exe_dir, current_path_local);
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
extern const CommandDescriptor cmd_probe_desc;
extern const CommandDescriptor cmd_fix_desc;
extern const CommandDescriptor cmd_car_desc;
extern const CommandDescriptor cmd_caw_desc;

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
    register_command(&cmd_probe_desc);
    register_command(&cmd_fix_desc);
    register_command(&cmd_car_desc);
    register_command(&cmd_caw_desc);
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

// Indented printf functions
static int indent_level = 0;

void iprintf_ln(const char* format, ...) {
    va_list args;
    va_start(args, format);
    for (int i = 0; i < indent_level; i++) {
        printf("    ");
    }
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void ibegin(void) {
    if (indent_level >= 0) {
        indent_level++;
    }
}

void iend(void) {
    if (indent_level > 0) {
        indent_level--;
    }
}

int run_cmd(const char *type, const CommandDescriptor *cmd_desc, int argc, char** argv) {
    optind = 1;
    opterr = 0;
    optopt = 0;
    loglog_fmt("Executing command (%s): %s, argc=%d", type, cmd_desc->name, argc);
    for (int i = 0; i < argc; i++) {
        loglog_fmt("argv[%d]=%s", i, argv[i]);
    }
    return cmd_desc->execute(argc, argv);
}

// Forward declarations
static void initialize_sf_cmd(void);
static int parse_main_options(int argc, char *argv[]);
static int setup_drive(void);
static int execute_non_interactive(int argc, char *argv[], int cmd_arg_start);
static void run_interactive_loop(void);

// CLI parser handlers
static bool drive_change_handler_can_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv);
static int drive_change_handler_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv, cli_redirection_t* redir);
static bool cmd_handler_can_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv);
static int cmd_handler_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv, cli_redirection_t* redir);

// Global CLI parser instance
static cli_parser_t* g_cli_parser = NULL;

// Get the global CLI parser (for use by alias commands)
cli_parser_t* get_cli_parser(void) {
    return g_cli_parser;
}

// Error callback for CLI parser
static void cli_parser_error_callback(const char* message, void* context) {
    (void)context;
    fprintf(stderr, "%s\n", message);
}

// Initialize sf-cmd: SIGINT handler, completion, commands, aliases
static void initialize_sf_cmd(void) {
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
    
    // Create CLI parser (no external alias resolver - will use internal)
    g_cli_parser = cli_parser_create(NULL, NULL);
    if (!g_cli_parser) {
        fprintf(stderr, "Failed to create CLI parser\n");
        exit(1);
    }
    
    // Set error callback
    cli_parser_set_error_callback(g_cli_parser, cli_parser_error_callback, NULL);
    
    // Set args context for wildcard expansion
    cli_parser_set_args_context(g_cli_parser, (void*)enum_dir_items, (void*)current_path, NULL);
    
    // Register drive change handler (first, so it's tried before cmd_handler)
    cli_handler_t drive_handler = {
        .can_handle = drive_change_handler_can_handle,
        .handle = drive_change_handler_handle,
        .context = NULL
    };
    cli_parser_register_handler(g_cli_parser, &drive_handler);
    
    // Register command handler (second)
    cli_handler_t cmd_handler = {
        .can_handle = cmd_handler_can_handle,
        .handle = cmd_handler_handle,
        .context = NULL
    };
    cli_parser_register_handler(g_cli_parser, &cmd_handler);
    
    // Initialize default aliases using cli_parser
    cli_parser_set_alias(g_cli_parser, "d", "ls -al");
    cli_parser_set_alias(g_cli_parser, "cd..", "cd ..");
}

// Parse main command-line options
// Returns: cmd_arg_start index, or -1 if no command arguments
static int parse_main_options(int argc, char *argv[]) {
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
    int should_show_help = 0;
    int has_error = 0;
    while ((opt = getopt_long(argc, argv, "hb:P:p:vq", long_options, NULL)) != -1) {
        switch (opt) {
            case 'h':
                should_show_help = 1;
                break;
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
                has_error = 1;
                should_show_help = 1;
                break;
            default:
                break;
        }
    }
    
    if (should_show_help) {
        show_help(argv[0]);
        return -2;  // Special return value to indicate help was shown or error
    }
    
    // Command arguments start at optind
    return (optind < argc) ? optind : -1;
}

// Setup drive: get drive, open it, initialize CWD
static int setup_drive(void) {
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
            return -1;
        }
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        fprintf(stderr, "Failed to open drive\n");
        return -1;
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
    
    return 0;
}


// Execute commands from command line arguments (non-interactive mode)
// Returns 0 on success, -1 on error
static int execute_non_interactive(int argc, char *argv[], int cmd_arg_start) {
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
    
    // Update args context with current path (for wildcard expansion)
    cli_parser_set_args_context(g_cli_parser, (void*)enum_dir_items, (void*)current_path, NULL);
    
    // Parse and execute using cli_parser
    int result = cli_parser_parse_line(g_cli_parser, cmd_line);
    
    return (result == 0) ? 0 : -1;
}

int main(int argc, char *argv[]) {
    // Initialize project directory using absolute path of executable
    init_project_dir(argv[0]);
    
    // Initialize sf-cmd
    initialize_sf_cmd();
    
    // Parse command line options
    int cmd_arg_start = parse_main_options(argc, argv);
    if (cmd_arg_start == -2) {
        // Help was shown or error occurred
        return 1;
    }
    
    // Auto-exec with rlwrap if needed (only in interactive mode, before opening drive)
    completion_auto_rlwrap(argc, argv, (cmd_arg_start < 0));
    
    // Setup drive: get drive, open it, initialize CWD
    if (setup_drive() != 0) {
        return 1;
    }
    
    // If command arguments provided, execute and exit
    if (cmd_arg_start >= 0) {
        if (execute_non_interactive(argc, argv, cmd_arg_start) != 0) {
            return 1;
        }
        // Close drive and exit
        SFDiskClose();
        return 0;
    }
    
    // Run interactive command loop
    run_interactive_loop();
    
    // Clean up temporary files before closing the drive
    // (atexit handler will also try to clean up, but drive will be closed by then)
    sfx_cleanupTempFiles();
    
    // Close the drive
    SFDiskClose();
    logmesg("Closed drive connection");
    printf("Exited SF Shell\n");
    
    return 0;
}

// Run the interactive command loop
static void run_interactive_loop(void) {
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
        
        // Update args context with current path (for wildcard expansion)
        cli_parser_set_args_context(g_cli_parser, (void*)enum_dir_items, (void*)current_path, NULL);
        
        // Parse and execute using cli_parser
        int result = cli_parser_parse_line(g_cli_parser, command);
        
        // Check if command signals exit (quit/exit commands return 1)
        if (result == 1) {
            break;  // Exit main loop
        }
        
        // Check for Ctrl-C
        if (sigint_received) {
            sigint_received = 0;
            continue;
        }
        
        // Continue loop (result == 0 means success, -1 means error but continue)
    }
}

// CLI parser handler implementations

// Drive change handler: handles syntax like "A:" (drive letter + colon)
static bool drive_change_handler_can_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv) {
    (void)handler;
    (void)argc;
    (void)argv;
    
    if (!cmd_name || strlen(cmd_name) == 0) {
        return false;
    }
    
    // Check if command ends with ':' and is a single drive letter
    size_t len = strlen(cmd_name);
    if (len >= 2 && cmd_name[len - 1] == ':') {
        // Check if it's a single letter (A-Z or a-z) followed by colon
        if (len == 2 && ((cmd_name[0] >= 'A' && cmd_name[0] <= 'Z') || 
                         (cmd_name[0] >= 'a' && cmd_name[0] <= 'z'))) {
            return true;
        }
    }
    
    return false;
}

static int drive_change_handler_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv, cli_redirection_t* redir) {
    (void)handler;
    (void)argc;
    (void)argv;
    (void)redir;
    
    if (!cmd_name) {
        return -1;
    }
    
    // Extract drive letter (remove colon)
    char drive_switch[4] = {0};
    drive_switch[0] = cmd_name[0];
    // drive_switch[1] = ':';
    drive_switch[1] = '\0';
    
    // Convert to uppercase if needed
    if (drive_switch[0] >= 'a' && drive_switch[0] <= 'z') {
        drive_switch[0] = drive_switch[0] - 'a' + 'A';
    }
    
    // Save current CWD before switching
    save_current_path_to_drive();
    
    // Try to switch drive
    const char* old_drive = sfx_getCurrentDrive();
    
    // Close current drive before opening new one
    if (old_drive && strlen(old_drive) > 0) {
        // Check if we're switching to a different drive
        if (strcmp(old_drive, drive_switch) != 0) {
            logmesg_fmt("Closing current drive: %s", old_drive);
            sfx_stop();  // Close current drive connection
        } else {
            // Same drive, no need to switch
            return 0;
        }
    }
    
    // Set new drive and open it
    sfx_setDrive(drive_switch);
    if (open_drive(drive_switch) == 0) {
        strncpy(current_drive, drive_switch, sizeof(current_drive) - 1);
        current_drive[sizeof(current_drive) - 1] = '\0';
        update_current_path_from_drive();
        printf("Switched to drive: %s\n", drive_switch);
        return 0;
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
        return -1;
    }
}

// Command handler: handles regular commands
static bool cmd_handler_can_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv) {
    (void)handler;
    (void)argc;
    (void)argv;
    
    if (!cmd_name) {
        return false;
    }
    
    // Check if it's a registered command
    const CommandDescriptor* cmd_desc = find_command(cmd_name);
    if (cmd_desc) {
        return true;
    }
    
    // Check for syntax sugar shortcuts: -v, -q, variable=value
    if (strcmp(cmd_name, "-v") == 0 || strcmp(cmd_name, "-q") == 0) {
        return true;
    }
    
    if (strchr(cmd_name, '=') != NULL) {
        return true;  // Variable assignment
    }
    
    return false;
}

static int cmd_handler_handle(cli_handler_t* handler, const char* cmd_name, int argc, char** argv, cli_redirection_t* redir) {
    (void)handler;
    (void)redir;  // Redirection handling will be added later
    
    if (!cmd_name) {
        return -1;
    }
    
    // Handle syntax sugar shortcuts
    if (strcmp(cmd_name, "-v") == 0) {
        int current_level = get_loglevel();
        if (current_level < 4) {
            set_loglevel(current_level + 1);
            printf("loglevel = %d\n", current_level + 1);
        } else {
            printf("loglevel already at maximum (4)\n");
        }
        return 0;
    }
    
    if (strcmp(cmd_name, "-q") == 0) {
        int current_level = get_loglevel();
        if (current_level > 0) {
            set_loglevel(current_level - 1);
            printf("loglevel = %d\n", current_level - 1);
        } else {
            printf("loglevel already at minimum (0)\n");
        }
        return 0;
    }
    
    // Handle variable assignment: variable=value
    if (strchr(cmd_name, '=') != NULL) {
        // This is a variable assignment - parse it as "set variable=value"
        char* set_cmd = malloc(strlen(cmd_name) + 5);
        if (set_cmd) {
            snprintf(set_cmd, strlen(cmd_name) + 5, "set %s", cmd_name);
            const CommandDescriptor* set_desc = find_command("set");
            if (set_desc) {
                // Parse the "set variable=value" string
                int set_argc = 0;
                char** set_argv = NULL;
                if (parse_cmd_args(set_cmd + 4, &set_argc, &set_argv) == 0) {
                    int result = run_cmd("set", set_desc, set_argc, set_argv);
                    args_free_parsed(set_argv, set_argc);
                    free(set_cmd);
                    return result;
                } else {
                    logerror_fmt("Failed to parse set arguments");
                    free(set_cmd);
                    return -1;
                }
            } else {
                logerror_fmt("set command not found");
                free(set_cmd);
                return -1;
            }
        } else {
            logerror_fmt("Out of memory");
            return -1;
        }
    }
    
    // Handle regular commands
    const CommandDescriptor* cmd_desc = find_command(cmd_name);
    if (cmd_desc) {
        // Special handling for partition command (needs to save/restore CWD)
        if (strcmp(cmd_desc->name, "partition") == 0) {
            save_current_path_to_drive();
            int result = run_cmd("partition", cmd_desc, argc, argv);
            update_current_path_from_drive();
            return result;
        } else {
            return run_cmd("found", cmd_desc, argc, argv);
        }
    }
    
    return -1;
}
