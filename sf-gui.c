#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

// External function declarations
typedef int (*SFSetFileListSeparatorsFunc)(const char *szDirHead, const char *szFileHead, 
                                          const char *szHeadNameSeparator, const char *szItemSeparator);
typedef int (*SFGetFileListFunc)(const char *path, char *szList, unsigned int i_len);
typedef unsigned int (*SFGetAttrExFunc)(const char * szFileName);

extern int SFDiskGetCount();
extern int SFDiskOpen(const char * szDrive, const char * szPwd);
extern int SFDiskClose();
extern int SFSetFileListSeparators(const char *szDirHead, const char *szFileHead, 
                                  const char *szHeadNameSeparator, const char *szItemSeparator);
extern int SFGetFileList(const char *path, char *szList, unsigned int i_len);
extern unsigned int SFGetAttrEx(const char * szFileName);
extern int SFDelete(const char * szFileName);
extern int SFRename(const char * szOldName, const char * szNewName);
extern int SFDiskGetDrives(char * szDrives, int nBufferLength);

#define BUFFER_SIZE 4096
#define MAX_PATH 512
#define MAX_DRIVES 256

// Private global variables
static char password[256] = {0};
static int use_password = 0;
static char drive_name[256] = {0};
static int use_specific_drive = 0;
static char current_path[MAX_PATH] = "0:\\";

// Getter and setter functions
void set_password_value(const char *pwd) {
    strncpy(password, pwd, sizeof(password) - 1);
    password[sizeof(password) - 1] = '\0';
    use_password = 1;
}

void set_drive_name(const char *drive) {
    strncpy(drive_name, drive, sizeof(drive_name) - 1);
    drive_name[sizeof(drive_name) - 1] = '\0';
    use_specific_drive = 1;
}

int get_use_password() {
    return use_password;
}

int get_use_specific_drive() {
    return use_specific_drive;
}

const char* get_drive_name() {
    return drive_name;
}

// Function to get the first available drive
int get_first_drive(char* drive, int drive_len) {
    int count = SFDiskGetCount();
    if (count <= 0) {
        printf("No drives available\n");
        return -1;
    }
    
    char drives[MAX_DRIVES] = {0};
    int result = SFDiskGetDrives(drives, sizeof(drives) - 1);
    if (result != 0) {
        printf("Failed to get drive list\n");
        return -1;
    }
    
    // Extract first drive from the list
    char* first_drive = strtok(drives, ";");
    if (first_drive) {
        strncpy(drive, first_drive, drive_len - 1);
        drive[drive_len - 1] = '\0';
        return 0;
    }
    
    printf("No drives found in drive list\n");
    return -1;
}

// Function to read default password from $HOME/.sfpass
void read_default_password() {
    char* home_dir = getenv("HOME");
    if (!home_dir) {
        return;
    }
    
    char sfpass_path[MAX_PATH];
    snprintf(sfpass_path, sizeof(sfpass_path), "%s/.sfpass", home_dir);
    
    FILE* fp = fopen(sfpass_path, "r");
    if (!fp) {
        return;
    }
    
    if (fgets(password, sizeof(password), fp)) {
        // Remove trailing newline if present
        char* newline = strchr(password, '\n');
        if (newline) {
            *newline = '\0';
        }
        use_password = 1;
    }
    
    fclose(fp);
}

// Function to open a drive with optional password
int open_drive(const char* drive) {
    int result;
    
    if (use_password) {
        printf("Opening drive %s with password...\n", drive);
        result = SFDiskOpen(drive, password);
    } else {
        printf("Opening drive %s without password...\n", drive);
        result = SFDiskOpen(drive, NULL);
    }
    
    if (result != 0) {
        printf("Failed to open drive %s (error code: %d)\n", drive, result);
        return -1;
    }
    
    printf("Successfully opened drive %s\n", drive);
    return 0;
}

// Function to print file attributes in long format
void print_file_info(const char* filename, int is_dir) {
    unsigned int attr = SFGetAttrEx(filename);
    
    // Print file type
    if (is_dir) {
        printf("d");
    } else {
        printf("-");
    }
    
    // Print permissions (using default values since we can't get real permissions)
    printf("rwxr-xr-x");
    
    // Print owner, group (using default values)
    printf(" 1 user group");
    
    // Print size (using 0 for directories, would need actual size for files)
    if (is_dir) {
        printf("       0");
    } else {
        printf("     ???");
    }
    
    // Print date (using current date as placeholder)
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char date_str[20];
    strftime(date_str, sizeof(date_str), "%b %d %H:%M", tm_info);
    printf(" %s", date_str);
    
    // Print filename
    printf(" %s\n", filename);
}

// Function to list directory contents
int list_directory(const char* path) {
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        printf("Memory allocation failed\n");
        return -1;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<DIR>", "<FILE>", " ", "\n");
    
    // Get the file list
    int result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        printf("Error accessing directory: %s\n", path);
        free(file_list);
        return -1;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
    printf("Contents of %s:\n", path);
    
    char* line = strtok(file_list, "\n");
    while (line) {
        if (strncmp(line, "<DIR> ", 6) == 0) {
            // Directory
            print_file_info(line + 6, 1);
        } else if (strncmp(line, "<FILE> ", 7) == 0) {
            // File
            print_file_info(line + 7, 0);
        }
        line = strtok(NULL, "\n");
    }
    
    free(file_list);
    return 0;
}

// Function to delete a file or directory
int delete_file(const char* filename) {
    printf("Deleting %s...\n", filename);
    int result = SFDelete(filename);
    if (result != 0) {
        printf("Failed to delete %s (error code: %d)\n", filename, result);
        return -1;
    }
    
    printf("Successfully deleted %s\n", filename);
    return 0;
}

// Function to rename a file or directory
int rename_file(const char* old_name, const char* new_name) {
    printf("Renaming %s to %s...\n", old_name, new_name);
    int result = SFRename(old_name, new_name);
    if (result != 0) {
        printf("Failed to rename %s to %s (error code: %d)\n", old_name, new_name, result);
        return -1;
    }
    
    printf("Successfully renamed %s to %s\n", old_name, new_name);
    return 0;
}

void show_help(const char* prog_name) {
    printf("Usage: %s [options]\n", prog_name);
    printf("Options:\n");
    printf("  -p <password>    Specify password for the drive\n");
    printf("  -b <drive>       Specify drive to explore\n");
    printf("  -h               Show this help message\n");
    printf("\n");
    printf("Commands:\n");
    printf("  ls               List current directory contents\n");
    printf("  cd <dir>         Change directory\n");
    printf("  delete <file>    Delete a file or directory\n");
    printf("  rename <old> <new> Rename a file or directory\n");
    printf("  pwd              Print current working directory\n");
    printf("  quit             Exit the program\n");
    printf("  help             Show this help message\n");
    printf("\n");
    printf("If -p is not specified, the program will try to read the password from $HOME/.sfpass\n");
    printf("If -b is not specified, the first available drive will be used\n");
}

int main(int argc, char* argv[]) {
    int opt;
    
    // Parse command line options
    while ((opt = getopt(argc, argv, "p:b:h")) != -1) {
        switch (opt) {
            case 'p':
                set_password_value(optarg);
                break;
            case 'b':
                set_drive_name(optarg);
                break;
            case 'h':
                show_help(argv[0]);
                return 0;
            default:
                show_help(argv[0]);
                return 1;
        }
    }
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!get_use_password()) {
        read_default_password();
    }
    
    // Check device availability
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        printf("No drives available\n");
        return 1;
    }
    
    // Get drive name
    char drive[MAX_PATH];
    if (get_use_specific_drive()) {
        strncpy(drive, get_drive_name(), sizeof(drive) - 1);
        drive[sizeof(drive) - 1] = '\0';
    } else {
        if (get_first_drive(drive, sizeof(drive)) != 0) {
            return 1;
        }
    }
    
    // Open the drive
    if (open_drive(drive) != 0) {
        return 1;
    }
    
    // Set current path
    snprintf(current_path, sizeof(current_path), "%s:\\", drive);
    
    // Main command loop
    char command[256];
    printf("SF Storage Explorer. Type 'help' for available commands.\n");
    printf("Current path: %s\n", current_path);
    
    while (1) {
        printf("sf-gui> ");
        if (!fgets(command, sizeof(command), stdin)) {
            break;
        }
        
        // Remove trailing newline
        char* newline = strchr(command, '\n');
        if (newline) {
            *newline = '\0';
        }
        
        // Parse command
        if (strcmp(command, "ls") == 0) {
            list_directory(current_path);
        } else if (strncmp(command, "cd ", 3) == 0) {
            char* dir = command + 3;
            // Simple implementation - in a real GUI we would do more path handling
            printf("Changing directory to %s\n", dir);
        } else if (strncmp(command, "delete ", 7) == 0) {
            char* file = command + 7;
            char full_path[MAX_PATH];
            snprintf(full_path, sizeof(full_path), "%s%s", current_path, file);
            delete_file(full_path);
        } else if (strncmp(command, "rename ", 7) == 0) {
            char* args = command + 7;
            char* old_name = strtok(args, " ");
            char* new_name = strtok(NULL, " ");
            
            if (old_name && new_name) {
                char old_path[MAX_PATH];
                char new_path[MAX_PATH];
                snprintf(old_path, sizeof(old_path), "%s%s", current_path, old_name);
                snprintf(new_path, sizeof(new_path), "%s%s", current_path, new_name);
                rename_file(old_path, new_path);
            } else {
                printf("Usage: rename <old_name> <new_name>\n");
            }
        } else if (strcmp(command, "pwd") == 0) {
            printf("%s\n", current_path);
        } else if (strcmp(command, "quit") == 0) {
            break;
        } else if (strcmp(command, "help") == 0) {
            show_help(argv[0]);
        } else if (strlen(command) == 0) {
            // Empty command, just show prompt again
            continue;
        } else {
            printf("Unknown command: %s. Type 'help' for available commands.\n", command);
        }
    }
    
    // Close the drive
    SFDiskClose();
    printf("Exited SF Storage Explorer\n");
    
    return 0;
}