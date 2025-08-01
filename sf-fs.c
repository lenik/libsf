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
#include "logging.h"

#define BUFFER_SIZE 4096

// Global state
struct sf_fs_state fs_state;

// Initialize filesystem
void* sf_fs_init(struct fuse_conn_info *conn) {
    logmesg_fmt("Initializing SF filesystem driver\n");
    
    // Open the drive
    if (fs_state.use_password) {
        logmesg_fmt("Opening drive %s with password\n", fs_state.drive);
        if (SFDiskOpen(fs_state.drive, fs_state.password) != 0) {
            fprintf(stderr, "Failed to open drive %s with password\n", fs_state.drive);
            return NULL;
        }
    } else {
        logmesg_fmt("Opening drive %s without password\n", fs_state.drive);
        if (SFDiskOpen(fs_state.drive, NULL) != 0) {
            fprintf(stderr, "Failed to open drive %s without password\n", fs_state.drive);
            return NULL;
        }
    }
    
    logmesg_fmt("SF filesystem driver initialized successfully\n");
    return &fs_state;
}

// Clean up filesystem
void sf_fs_destroy(void *data) {
    logmesg_fmt("Destroying SF filesystem driver\n");
    SFDiskClose();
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
    
    // For other paths, we would need to query the SF storage
    // This is a simplified implementation
    unsigned int attr = SFGetAttrEx(path);
    if (attr == (unsigned int)-1) {
        return -ENOENT;
    }
    
    // Check if it's a directory
    int is_dir = (attr & 0x00000010) == 0x00000010; // FILE_ATTR_DIR
    
    if (is_dir) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    } else {
        stbuf->st_mode = S_IFREG | 0644;
        stbuf->st_nlink = 1;
        stbuf->st_size = 0; // Would need to get actual file size
    }
    
    return 0;
}

// Read directory contents
int sf_fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
                  off_t offset, struct fuse_file_info *fi) {
    // Add standard entries
    if (filler(buf, ".", NULL, 0)) {
        return -ENOMEM;
    }
    
    if (filler(buf, "..", NULL, 0)) {
        return -ENOMEM;
    }
    
    // Get file list from SF storage
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        return -ENOMEM;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    int result = SFGetFileList(path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        free(file_list);
        return -ENOENT;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            name_start = current_pos + 6;
        }
        
        if (name_start) {
            // Find the end of the name (either <item> or end of string)
            char* item_end = strstr(name_start, "<item>");
            if (item_end) {
                name_len = item_end - name_start;
                current_pos = item_end + strlen("<item>");
            } else {
                name_len = strlen(name_start);
                current_pos = NULL;
            }
            
            // Add the name to the directory listing
            char name[256];
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            if (filler(buf, name, NULL, 0)) {
                free(file_list);
                return -ENOMEM;
            }
        } else {
            // Move to next item
            char* item_end = strstr(current_pos, "<item>");
            if (item_end) {
                current_pos = item_end + strlen("<item>");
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
    logmesg_fmt("Opening file: %s\n", path);
    
    // In a real implementation, we would check if the file exists
    // and initialize any file handle information
    
    // For now, we just allow the open operation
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

// Remove file
int sf_fs_unlink(const char *path) {
    logmesg_fmt("Removing file: %s\n", path);
    
    int result = SFDelete(path);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Remove directory
int sf_fs_rmdir(const char *path) {
    logmesg_fmt("Removing directory: %s\n", path);
    
    int result = SFDelete(path);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Create directory
int sf_fs_mkdir(const char *path, mode_t mode) {
    logmesg_fmt("Creating directory: %s\n", path);
    
    int result = SFMkDir(path);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Rename file or directory
int sf_fs_rename(const char *old_path, const char *new_path) {
    logmesg_fmt("Renaming: %s to %s\n", old_path, new_path);
    
    int result = SFRename(old_path, new_path);
    if (result != 0) {
        return -EIO;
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
