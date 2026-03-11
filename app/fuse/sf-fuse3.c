#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#define FUSE_USE_VERSION 30
#include <fuse3/fuse.h>

#include <bas/log/uselog.h>
#include "sf-fuse3.h"

// External state from sf-fuse3-impl.c
extern drive_config *fs_config;

// Try to read password from $HOME/.sfpass
void read_default_password(char *password, int *use_password) {
    char* home_dir = getenv("HOME");
    if (!home_dir) {
        return;
    }

    char sfpass_path[256];
    snprintf(sfpass_path, sizeof(sfpass_path), "%s/.sfpass", home_dir);

    FILE* f = fopen(sfpass_path, "r");
    if (!f) {
        return;
    }

    // Read password into provided buffer
    if (fgets(password, 256, f)) {
        // Remove trailing newline if present
        char* newline = strchr(password, '\n');
        if (newline) {
            *newline = '\0';
        }
        *use_password = 1;
    }

    fclose(f);
}

// FUSE operations structure
static struct fuse_operations sf_fuse3_ops = {
    .init = sf_fuse3_init,
    .destroy = sf_fuse3_destroy,
    .getattr = sf_fuse3_getattr,
    .readdir = sf_fuse3_readdir,
    .open = sf_fuse3_open,
    .release = sf_fuse3_rpease,
    .read = sf_fuse3_read,
    .write = sf_fuse3_write,
    .mkdir = sf_fuse3_mkdir,
    .unlink = sf_fuse3_unlink,
    .rmdir = sf_fuse3_rmdir,
    .rename = sf_fuse3_rename,
    .truncate = sf_fuse3_truncate,
    .utimens = sf_fuse3_utimens,
    .statfs = sf_fuse3_statfs,
    .create = sf_fuse3_create,
    .mknod = sf_fuse3_mknod,
    .flush = sf_fuse3_flush,
};

// Print usage information
void print_usage(const char *prog_name) {
    fprintf(stderr, "Usage: %s [options] <mountpoint>\n", prog_name);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -h, --help     Print this help message\n");
    fprintf(stderr, "  -b <drive>     Specify drive to mount (default: A)\n");
    fprintf(stderr, "  -P <password>  Specify password for the drive\n");
    fprintf(stderr, "  -p <partition> Specify partition number (default: 0)\n");
    fprintf(stderr, "  -f             Run in foreground (don't daemonize)\n");
    fprintf(stderr, "  -d             Enable debug output\n");
    fprintf(stderr, "  -o <options>   FUSE mount options (e.g., -o debug,allow_other)\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "If -P is not specified, the program will try to read the password from $HOME/.sfpass\n");
}

int main(int argc, char *argv[]) {
    // Parse command line options
    int i;
    char drive[256] = "A"; // Default drive
    char password[256] = {0};
    int use_password = 0;
    int partition_number = 0; // Default partition
    int foreground = 0; // Run in foreground
    int debug = 0; // Enable debug output
    char fuse_options[1024] = {0}; // FUSE mount options
    
    // Process command line arguments
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            strncpy(drive, argv[++i], sizeof(drive) - 1);
            drive[sizeof(drive) - 1] = '\0';
        } else if (strcmp(argv[i], "-P") == 0 && i + 1 < argc) {
            strncpy(password, argv[++i], sizeof(password) - 1);
            password[sizeof(password) - 1] = '\0';
            use_password = 1;
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            partition_number = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-f") == 0) {
            foreground = 1;
        } else if (strcmp(argv[i], "-d") == 0) {
            debug = 1;
            log_more(); // Increase logging level for debug
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            strncpy(fuse_options, argv[++i], sizeof(fuse_options) - 1);
            fuse_options[sizeof(fuse_options) - 1] = '\0';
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
            print_usage(argv[0]);
            return 1;
        } else {
            // This should be the mountpoint, let FUSE handle it
            break;
        }
    }
    
    // Check if we have enough arguments
    if (i >= argc) {
        fprintf(stderr, "Error: Mountpoint not specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // If no password specified, try to read from $HOME/.sfpass
    if (!use_password) {
        read_default_password(password, &use_password);
        if (use_password) {
            logmesg("Using default password from $HOME/.sfpass");
        }
    }
    
    int error = SFDiskSetDriverMode(DRIVER_USB_SCSI);
    if (error != 0) {
        fprintf(stderr, "Failed to set driver mode, error %d: %s\n", error, getErrorName(error));
        return 1;
    }

    // Check device availability
    int count = SFDiskGetCount();
    printf("Available drives: %d\n", count);
    
    if (count <= 0) {
        fprintf(stderr, "No drives available\n");
        return 1;
    }
    
    // Create drive configuration
    fs_config = drive_config_new("", use_password ? password : "", drive, partition_number);
    if (fs_config == NULL) {
        fprintf(stderr, "Failed to create drive configuration\n");
        return 1;
    }

    // Open the drive
    if (use_password) {
        logmesg_fmt("Opening drive %s with password", drive);
        int result = SFDiskOpen(drive, password);
        if (result != 0) {
            fprintf(stderr, "Failed to open drive %s with password\n", drive);
            drive_config_destroy(fs_config);
            fs_config = NULL;
            return 1;
        }
    } else {
        logmesg_fmt("Opening drive %s without password", drive);
        int result = SFDiskOpen(drive, NULL);
        if (result != 0) {
            fprintf(stderr, "Failed to open drive %s without password\n", drive);
            drive_config_destroy(fs_config);
            fs_config = NULL;
            return 1;
        }
    }
    
    // Prepare FUSE arguments
    // We need to rebuild argv to include only FUSE-related arguments
    char **fuse_argv = malloc((argc - i + 10) * sizeof(char*));
    if (!fuse_argv) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    
    int fuse_argc = 0;
    fuse_argv[fuse_argc++] = argv[0]; // Program name
    
    // Add foreground option if specified
    if (foreground) {
        fuse_argv[fuse_argc++] = "-f";
    }
    
    // Add debug option if specified
    if (debug) {
        fuse_argv[fuse_argc++] = "-d";
    }
    
    // Add FUSE options if specified
    if (strlen(fuse_options) > 0) {
        fuse_argv[fuse_argc++] = "-o";
        fuse_argv[fuse_argc++] = fuse_options;
    }
    
    // Add remaining arguments (starting with mountpoint)
    for (; i < argc; i++) {
        fuse_argv[fuse_argc++] = argv[i];
    }
    
    // Add NULL terminator
    fuse_argv[fuse_argc] = NULL;
    
    printf("Mounting SF filesystem on %s\n", argv[argc-1]);
    printf("Using drive: %s\n", drive);
    printf("Using password: %s\n", use_password ? "yes" : "no");
    
    // Run FUSE event loop
    int result = fuse_main(fuse_argc, fuse_argv, &sf_fuse3_ops, NULL);
    
    free(fuse_argv);
    return result;
}
