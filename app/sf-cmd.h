#ifndef SF_CMD_H
#define SF_CMD_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "sf-base.h"
#include "sf-api.h"
#include <bas/log/uselog.h>
#include <bas/util/prefix_map.h>
#include <bas/cli/args.h>

#define BUFFER_SIZE 4096
#define OUTPUT_BUFFER_SIZE 65536

// ANSI color codes
#define COLOR_RESET   "\033[0m"
#define COLOR_DIR     "\033[1;34m"  // Blue
#define COLOR_FILE    "\033[0m"      // Default
#define COLOR_EXEC    "\033[1;32m"   // Green


// Global state (defined in sf-cmd.c)
extern char project_dir[MAX_PATH];

// Drive config management functions
drive_config* find_config(const char* drive_name);
drive_config* add_config(const char* drive_name);
bool remove_config(drive_config* config);
bool remove_drive(const char* drive_name);

drive_config* find_active(void);
drive_config* require_config(void);
bool set_active(drive_config *config);
drive_config* set_active_drive(const char* drive_name);

const char *get_workdir(void);
void set_workdir(const char* workdir);

// Helper functions
void build_full_path(char* full_path, size_t size, const char* path);

// Command matching functions
int match_command(const char* cmd, const char* input, int min_len);
int match_command_with_args(const char* cmd, const char* input, int min_len, char** args);

// Command descriptor structure
typedef struct {
    const char* name;           // Primary command name
    const char** aliases;       // NULL-terminated array of aliases
    int min_prefix_len;         // Minimum prefix length for short matching
    const char* description;    // Short description
    const char* usage;          // Usage string
    const char* help_text;     // Detailed help text (can be NULL)
    int (*execute)(int argc, char** argv);  // Command execution function (parsed args)
} CommandDescriptor;

// Command registry functions
void register_command(const CommandDescriptor* cmd);
const CommandDescriptor* find_command(const char* name);
void enumerate_commands(void (*callback)(const CommandDescriptor* cmd, void* user_data), void* user_data);

// Signal handling
int check_sigint(void);  // Check if SIGINT (Ctrl-C) was received

// Indented printf functions
void iprintf_ln(const char* format, ...);
void ibegin(void);
void iend(void);

// Utility functions
int write_output_to_file(const char* filename, const char* output, int append);
void show_command_help(const char* cmd);
void show_help(const char* prog_name);
int read_line_with_completion(char* line, size_t size);

// CLI parser access (for alias commands)
struct cli_parser;
struct cli_parser* get_cli_parser(void);

// Argument parsing helper
// Parses command arguments using args module and returns argc/argv
// Caller must call args_free_parsed() to free the result
int parse_cmd_args(const char* args, int* argc, char*** argv);
void args_free_parsed(char** argv, int argc);

// Completion/rlwrap functions (from cmd/completion.c)
void completion_init(void);
void completion_set_rledit(int value);
void completion_set_rlwrap(int value);
int completion_get_rlwrapped(void);
int completion_get_rledit(void);
int completion_get_rlwrap(void);
void completion_auto_rlwrap(int argc, char *argv[], int is_interactive);
int completion_read_line(char* line, size_t size);

#endif // SF_CMD_H

