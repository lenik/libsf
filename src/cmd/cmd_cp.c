#include "sf-cmd.h"
#include "sf-base.h"
#include <stdio.h>
#include <string.h>
#include <getopt.h>

static int copy_file(const char* src, const char* dst, int force, int interactive) {
    char src_path[MAX_PATH];
    char dst_path[MAX_PATH];
    build_full_path(src_path, sizeof(src_path), src);
    build_full_path(dst_path, sizeof(dst_path), dst);
    
    // Check if destination exists
    uint32_t dst_attr = sfx_getAttrEx(dst_path);
    if (dst_attr != FILE_ATTR_INVALID && !force) {
        if (interactive) {
            printf("cp: overwrite '%s'? ", dst);
            fflush(stdout);
            char response[10];
            if (fgets(response, sizeof(response), stdin) == NULL) {
                return -1;
            }
            if (response[0] != 'y' && response[0] != 'Y') {
                return 0;
            }
        } else {
            logerror_fmt("Destination file already exists: %s (use -f to force)", dst);
            return -1;
        }
    }
    
    // Open source file
    int src_fd = sfx_openReadOnly(src_path);
    if (!sfx_is_valid_fd(src_fd)) {
        logerror_fmt("Failed to open source file: %s (error code: %d, %s)", 
            src, src_fd, getErrorName(src_fd));
        return -1;
    }
    
    // Create destination file
    int dst_fd = sfx_create(dst_path);
    if (!sfx_is_valid_fd(dst_fd)) {
        sfx_close(src_fd);
        logerror_fmt("Failed to create destination file: %s (error code: %d, %s)", 
            dst, dst_fd, getErrorName(dst_fd));
        return -1;
    }
    
    // Copy data
    uint8_t buffer[BUFFER_SIZE];
    uint32_t bytes_read;
    uint32_t total_written = 0;
    
    loglog_fmt("Copying file: %s to %s", src_path, dst_path);
    
    while ((bytes_read = sfx_read(src_fd, buffer, sizeof(buffer))) > 0) {
        if (check_sigint()) {
            sfx_close(src_fd);
            sfx_close(dst_fd);
            return -1;
        }
        
        uint32_t bytes_written = sfx_write(dst_fd, buffer, bytes_read);
        if (bytes_written != bytes_read) {
            sfx_close(src_fd);
            sfx_close(dst_fd);
            logerror_fmt("Failed to write to destination file: %s", dst);
            return -1;
        }
        total_written += bytes_written;
    }
    
    sfx_close(src_fd);
    sfx_close(dst_fd);
    
    loginfo_fmt("Copied file: %s to %s (%u bytes)", src, dst, total_written);
    printf("'%s' -> '%s'\n", src, dst);
    
    return 0;
}

int cmd_cp(int argc, char** argv) {
    int recursive = 0;  // -r flag
    int force = 0;       // -f flag
    int interactive = 0; // -i flag
    int verbose_count = 0;  // -v flag count
    
    // Reset getopt - must reset before each use to avoid interference from previous commands
    // CRITICAL: optind must be reset to 1 (not 0) because argv[0] is the command name
    // and we want to start parsing from argv[1]
    optind = 1;
    opterr = 0;
    optopt = 0;
#ifdef __GLIBC__
    // On glibc systems, we might need to reset optreset if available
    // But optreset is not standard, so we just ensure optind is correct
#endif
    
    static struct option long_options[] = {
        {"recursive", no_argument, 0, 'r'},
        {"force", no_argument, 0, 'f'},
        {"interactive", no_argument, 0, 'i'},
        {"verbose", no_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    // Only parse options if there are arguments (argc > 1, since argv[0] is command name)
    // Note: getopt_long expects argv[0] to be program name, but we pass command name.
    // We set optind=1 to start parsing from argv[1] (first option/argument).
    while (argc > 1 && (opt = getopt_long(argc, argv, "rfivh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'r':
                recursive = 1;
                break;
            case 'f':
                force = 1;
                break;
            case 'i':
                interactive = 1;
                break;
            case 'v':
                verbose_count++;
                log_more();
                break;
            case 'h':
                printf("Usage: cp [OPTION]... SOURCE... DEST\n");
                printf("Copy SOURCE(s) to DEST.\n\n");
                printf("Options:\n");
                printf("  -r, --recursive    copy directories recursively\n");
                printf("  -f, --force         do not prompt before overwriting\n");
                printf("  -i, --interactive   prompt before overwrite\n");
                printf("  -v, --verbose       explain what is being done (can be repeated)\n");
                printf("  -h, --help          display this help and exit\n");
                return 0;
            default:
                break;
        }
    }
    
    // Need at least 2 arguments: source and destination (optind points to first non-option arg)
    // After getopt, optind points to first non-option argument
    // We need: optind (source) and at least one more (dest), so optind + 1 < argc
    if (optind + 1 >= argc) {
        printf("Usage: cp [OPTION]... SOURCE... DEST\n");
        printf("Try 'cp --help' for more information.\n");
        return -1;
    }
    
    int source_count = argc - optind - 1;
    char* dest_name = argv[argc - 1];
    
    if (source_count < 1) {
        printf("Usage: cp [OPTION]... SOURCE... DEST\n");
        return -1;
    }
    
    char dest_path[MAX_PATH];
    build_full_path(dest_path, sizeof(dest_path), dest_name);
    
    // Check if destination is a directory
    uint32_t dest_attr = sfx_getAttrEx(dest_path);
    int dest_is_dir = (dest_attr != FILE_ATTR_INVALID && (dest_attr & FILE_ATTR_DIR) == FILE_ATTR_DIR);
    
    // If multiple sources, destination must be a directory
    if (source_count > 1 && !dest_is_dir) {
        logerror_fmt("Target '%s' is not a directory", dest_name);
        return -1;
    }
    
    int error_count = 0;
    
    // Process each source
    for (int i = 0; i < source_count; i++) {
        char* src_name = argv[optind + i];
        char src_path[MAX_PATH];
        build_full_path(src_path, sizeof(src_path), src_name);
        
        // Check if source exists
        uint32_t src_attr = sfx_getAttrEx(src_path);
        if (src_attr == FILE_ATTR_INVALID) {
            logerror_fmt("Source file does not exist: %s", src_name);
            error_count++;
            continue;
        }
        
        // Check if source is a directory
        if ((src_attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
            if (!recursive) {
                logerror_fmt("Source is a directory: %s (use -r to copy recursively)", src_name);
                error_count++;
                continue;
            }
            // TODO: Implement recursive directory copy
            logerror_fmt("Recursive directory copy not yet implemented");
            error_count++;
            continue;
        }
        
        // Build destination path
        char final_dest_path[MAX_PATH];
        if (dest_is_dir) {
            // Destination is a directory, append source filename
            const char* src_filename = strrchr(src_name, '/');
            if (src_filename) {
                src_filename++; // Skip '/'
            } else {
                src_filename = src_name;
            }
            
            if (strcmp(dest_path, "/") == 0) {
                snprintf(final_dest_path, sizeof(final_dest_path), "/%s", src_filename);
            } else {
                snprintf(final_dest_path, sizeof(final_dest_path), "%s/%s", dest_path, src_filename);
            }
        } else {
            // Single source, destination is a file
            strncpy(final_dest_path, dest_path, sizeof(final_dest_path) - 1);
            final_dest_path[sizeof(final_dest_path) - 1] = '\0';
        }
        
        int result = copy_file(src_name, final_dest_path, force, interactive);
        if (result != 0) {
            error_count++;
        }
    }
    
    return (error_count > 0) ? -1 : 0;
}

static const char* cp_aliases[] = { "copy", NULL };

const CommandDescriptor cmd_cp_desc = {
    .name = "cp",
    .aliases = cp_aliases,
    .min_prefix_len = 2,
    .description = "Copy file",
    .usage = "cp [OPTION]... SOURCE... DEST",
    .help_text = "Copies file(s) from SOURCE(s) to DEST.\n  Example: cp file.txt backup.txt or cp file1 file2 dir/",
    .execute = cmd_cp
};

