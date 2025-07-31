#define FUSE_USE_VERSION 31

#include "sf-fs.h"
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

// Global state
static struct sf_fs_state fs_state;

// Initialize filesystem
void* sf_fs_init(struct fuse_conn_info *conn, struct fuse_config *cfg) {
    printf("Initializing SF filesystem driver\n");
    
    // Open the drive
    if (fs_state.use_password) {
        printf("Opening drive %s with password\n", fs_state.drive);
        if (SFDiskOpen(fs_state.drive, fs_state.password) != 0) {
            fprintf(stderr, "Failed to open drive %s with password\n", fs_state.drive);
            return NULL;
        }
    } else {
        printf("Opening drive %s without password\n", fs_state.drive);
        if (SFDiskOpen(fs_state.drive, NULL) != 0) {
            fprintf(stderr, "Failed to open drive %s without password\n", fs_state.drive);
            return NULL;
        }
    }
    
    printf("SF filesystem driver initialized successfully\n");
    return &fs_state;
}

// Clean up filesystem
void sf_fs_destroy(void *data) {
    printf("Destroying SF filesystem driver\n");
    SFDiskClose();
}

// Get file attributes
int sf_fs_getattr(const char *path, struct stat *stbuf, struct fuse_file_info *fi) {
    // Clear the stat buffer
    memset(stbuf, 0, sizeof(struct stat));
    
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }
    
    // Convert FUSE path to SF path
    char sf_path[512];
    snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    
    // Get file attributes from SF storage
    unsigned int attr = SFGetAttrEx(sf_path);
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
        // We don't have actual file size from SFGetAttrEx, so we'll use 0 for now
        stbuf->st_size = 0;
    }
    
    // Set some default timestamps
    stbuf->st_atime = stbuf->st_mtime = stbuf->st_ctime = time(NULL);
    
    return 0;
}

// Read directory
int sf_fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, 
                  struct fuse_file_info *fi, enum fuse_readdir_flags flags) {
    // Unused parameters
    (void) offset;
    (void) fi;
    (void) flags;
    
    // Add standard directory entries
    filler(buf, ".", NULL, 0, 0);
    filler(buf, "..", NULL, 0, 0);
    
    // Convert FUSE path to SF path
    char sf_path[512];
    if (strcmp(path, "/") == 0) {
        snprintf(sf_path, sizeof(sf_path), "%s:\\", fs_state.drive);
    } else {
        snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    }
    
    // Get file list from SF storage
    char *file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        return -ENOMEM;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
    
    // Get the file list
    int result = SFGetFileList(sf_path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        free(file_list);
        return -ENOENT;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
    char* current_pos = file_list;
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, "<0><=>", 6) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + 6;
        } else if (strncmp(current_pos, "<1><=>", 6) == 0) {
            // File
            item_is_dir = 0;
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
            
            // Create a temporary string for the name
            char* name = strndup(name_start, name_len);
            if (name) {
                filler(buf, name, NULL, 0, 0);
                free(name);
            }
        } else {
            // Move to next item
            char* item_end = strstr(current_pos, "<item>");
            if (item_end) {
                current_pos = item_end + strlen("<item>");
            } else {
                current_pos = NULL;
            }
        }
    }
    
    free(file_list);
    return 0;
}

// Open file
int sf_fs_open(const char *path, struct fuse_file_info *fi) {
    // Convert FUSE path to SF path
    char sf_path[512];
    snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    
    // For now, we just check if the file exists
    unsigned int attr = SFGetAttrEx(sf_path);
    if (attr == (unsigned int)-1) {
        return -ENOENT;
    }
    
    // Store file handle information
    struct sf_file_handle *fh = malloc(sizeof(struct sf_file_handle));
    if (!fh) {
        return -ENOMEM;
    }
    
    strncpy(fh->path, sf_path, sizeof(fh->path) - 1);
    fh->path[sizeof(fh->path) - 1] = '\0';
    fh->flags = fi->flags;
    fh->offset = 0;
    
    fi->fh = (uint64_t)fh;
    
    return 0;
}

// Release file
int sf_fs_release(const char *path, struct fuse_file_info *fi) {
    // Free file handle
    if (fi->fh) {
        free((struct sf_file_handle *)(uintptr_t)fi->fh);
        fi->fh = 0;
    }
    
    return 0;
}

// Read file
int sf_fs_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
    // For now, we'll just return zeros since we don't have actual file reading in SF API
    // In a real implementation, we would use SF file reading functions
    
    // Just fill with zeros for demonstration
    memset(buf, 0, size);
    
    return size;
}

// Write file
int sf_fs_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
    // For now, we'll just pretend the write succeeded
    // In a real implementation, we would use SF file writing functions
    
    return size;
}

// Create directory
int sf_fs_mkdir(const char *path, mode_t mode) {
    // Convert FUSE path to SF path
    char sf_path[512];
    snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    
    // In a real implementation, we would use SF directory creation functions
    // For now, we'll just pretend it succeeded
    
    return 0;
}

// Remove file
int sf_fs_unlink(const char *path) {
    // Convert FUSE path to SF path
    char sf_path[512];
    snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    
    // Delete the file using SF API
    int result = SFDelete(sf_path);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Remove directory
int sf_fs_rmdir(const char *path) {
    // Convert FUSE path to SF path
    char sf_path[512];
    snprintf(sf_path, sizeof(sf_path), "%s:%s", fs_state.drive, path);
    
    // Delete the directory using SF API
    int result = SFDelete(sf_path);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Rename file or directory
int sf_fs_rename(const char *oldpath, const char *newpath, unsigned int flags) {
    // Convert FUSE paths to SF paths
    char sf_oldpath[512];
    char sf_newpath[512];
    snprintf(sf_oldpath, sizeof(sf_oldpath), "%s:%s", fs_state.drive, oldpath);
    snprintf(sf_newpath, sizeof(sf_newpath), "%s:%s", fs_state.drive, newpath);
    
    // Rename using SF API
    int result = SFRename(sf_oldpath, sf_newpath);
    if (result != 0) {
        return -EIO;
    }
    
    return 0;
}

// Truncate file
int sf_fs_truncate(const char *path, off_t size, struct fuse_file_info *fi) {
    // For now, we'll just pretend the truncate succeeded
    // In a real implementation, we would use SF file truncation functions
    
    return 0;
}

// Update timestamps
int sf_fs_utimens(const char *path, const struct timespec tv[2], struct fuse_file_info *fi) {
    // For now, we'll just pretend the timestamp update succeeded
    // In a real implementation, we would use SF file timestamp functions
    
    return 0;
}