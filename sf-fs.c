#define FUSE_USE_VERSION 30

#include <fuse.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/time.h>

#include "sf-fs.h"
#include "sf-base.h"
#include "logging.h"

#define BUFFER_SIZE 4096

// Use separators from base (globals)


// Global state
struct sf_fs_state fs_state;

// Initialize filesystem
void* sf_fs_init(struct fuse_conn_info *conn) {
    logmesg("Initializing SF filesystem driver");
    
    // Configure base and open the drive
    if (fs_state.drive[0] != '\0') {
        setDrive(fs_state.drive);
    }
    if (fs_state.use_password) {
        setPassword(fs_state.password);
    }
    setPartition(fs_state.partition_number);

    if (!SFStart()) {
        fprintf(stderr, "Failed to open drive via base\n");
        return NULL;
    }
    
    logmesg("SF filesystem driver initialized successfully");
    return &fs_state;
}

// Clean up filesystem
void sf_fs_destroy(void *data) {
    logmesg("Destroying SF filesystem driver\n");
    SFStop();
}

// Get file attributes
int sf_fs_getattr(const char *path, struct stat *stbuf) {
    // Clear the stat buffer
    memset(stbuf, 0, sizeof(struct stat));
    
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }
    
    // Get file attributes via base wrapper
    unsigned int attr = SFGetAttrExLocal(path);
    if (attr == (unsigned int)-1) {
        return -ENOENT;
    }
    
    // Check if it's a directory
    if ((attr & FILE_ATTR_DIR) == FILE_ATTR_DIR) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    } else {
        stbuf->st_mode = S_IFREG | 0644;
        stbuf->st_nlink = 1;
        // Get actual file size
        stbuf->st_size = SFGetSizeLocal(path);
    }
    
    return 0;
}

// Read directory
int sf_fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        filler(buf, ".", NULL, 0);
        filler(buf, "..", NULL, 0);
    }
    
    // Get directory listing
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        return -ENOMEM;
    }
    
    // Get the file list using base wrapper
    int result = SFGetFileListLocal(path, file_list, BUFFER_SIZE - 1);
    if (result <= 0) {
        logmesg_fmt("Failed to get file list for path: %s (error code: %d, %s)\n", path, result, getErrorName(result));
        free(file_list);
        return -ENOENT;
    }
    
    // Make sure the string is null-terminated
    file_list[result] = '\0';
    
    char* current_pos = file_list;
    char name[256];
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0 && 
            strncmp(current_pos + DIR_PREFIX_LEN, HEAD_SEPARATOR, HEAD_SEPARATOR_LEN) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0 && 
                   strncmp(current_pos + FILE_PREFIX_LEN, HEAD_SEPARATOR, HEAD_SEPARATOR_LEN) == 0) {
            // File
            item_is_dir = 0;
            name_start = current_pos + FILE_PREFIX_LEN;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, ITEM_SEPARATOR);
            if (item_end) {
                name_len = item_end - name_start;
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                name_len = strlen(name_start);
                if (name_len >= sizeof(name)) {
                    name_len = sizeof(name) - 1;
                }
                strncpy(name, name_start, name_len);
                name[name_len] = '\0';
                
                // Move to next item
                current_pos = NULL;
            }
            
            // Add the entry
            filler(buf, name, NULL, 0);
        } else {
            // Move to next item
            char* item_end = strstr(current_pos, ITEM_SEPARATOR);
            if (item_end) {
                current_pos = item_end + ITEM_SEPARATOR_LEN;
            } else {
                break;
            }
        }
    }
    
    free(file_list);
    return 0;
}

// Open file
int sf_fs_open(const char *path, struct fuse_file_info *fi) {
    // Allocate file handle
    struct sf_file_handle *fh = malloc(sizeof(struct sf_file_handle));
    if (!fh) {
        return -ENOMEM;
    }
    
    // Store path and flags
    strncpy(fh->path, path, sizeof(fh->path) - 1);
    fh->path[sizeof(fh->path) - 1] = '\0';
    fh->flags = fi->flags;
    fh->offset = 0;
    
    // Store file handle
    fi->fh = (uint64_t)fh;
    
    return 0;
}

// Release file
int sf_fs_release(const char *path, struct fuse_file_info *fi) {
    logmesg_fmt("Releasing file: %s\n", path);
    
    // In a real implementation, we would clean up any file handle information
    
    return 0;
}

// Read file
int sf_fs_read(const char *path, char *buf, size_t size, off_t offset,
               struct fuse_file_info *fi) {
    logmesg_fmt("Reading file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // In a real implementation, we would read data from the SF storage
    
    // Return 0 bytes read for now
    return 0;
}

// Write file
int sf_fs_write(const char *path, const char *buf, size_t size, off_t offset,
                struct fuse_file_info *fi) {
    logmesg_fmt("Writing file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // In a real implementation, we would write data to the SF storage
    
    // Return number of bytes written for now
    return size;
}

// Create directory
int sf_fs_mkdir(const char *path, mode_t mode) {
    // Create directory via base wrapper
    int result = SFNewDirLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove file
int sf_fs_unlink(const char *path) {
    // Delete file via base wrapper
    int result = SFDeleteLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove directory
int sf_fs_rmdir(const char *path) {
    // Delete directory via base wrapper
    int result = SFDeleteLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Rename file or directory
int sf_fs_rename(const char *old_path, const char *new_path) {
    // Rename file or directory via base wrapper
    int result = SFRenameLocal(old_path, new_path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Truncate file
int sf_fs_truncate(const char *path, off_t size) {
    logmesg_fmt("Truncating file: %s to size: %ld\n", path, size);
    
    // In a real implementation, we would truncate the file in SF storage
    
    return 0;
}

// Update file timestamps
int sf_fs_utimens(const char *path, const struct timespec ts[2]) {
    logmesg_fmt("Updating timestamps for: %s\n", path);
    
    // In a real implementation, we would update the file timestamps in SF storage
    
    return 0;
}
