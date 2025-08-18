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
#include <sys/statvfs.h>

#include "logging.h"
#include "sf-base.h"
#include "sf-fs.h"

#define BUFFER_SIZE 4096

// Global state
struct sf_fs_state fs_state;

// Initialize filesystem
void* sf_fs_init(struct fuse_conn_info *conn) {
    logmesg("Initializing SF filesystem driver");
    
    // Open the drive
    if (fs_state.use_password) {
        logmesg_fmt("Opening drive %s with password", fs_state.drive);
        int result = SFDiskOpen(fs_state.drive, fs_state.password);
        logmesg_fmt("SFDiskOpen result: %d", result);
        if (result != 0) {
            fprintf(stderr, "Failed to open drive %s with password\n", fs_state.drive);
            return NULL;
        }
    } else {
        logmesg_fmt("Opening drive %s without password", fs_state.drive);
        int result = SFDiskOpen(fs_state.drive, NULL);
        logmesg_fmt("SFDiskOpen result: %d", result);
        if (result != 0) {
            fprintf(stderr, "Failed to open drive %s without password\n", fs_state.drive);
            return NULL;
        }
    }
    
    logmesg("SF filesystem driver initialized successfully");
    return &fs_state;
}

// Clean up filesystem
void sf_fs_destroy(void *data) {
    logmesg("Destroying SF filesystem driver\n");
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
    
    // Get file attributes
    unsigned int attr = SFGetAttrExLocal(path);
    if (attr == (unsigned int)-1) {
        return -ENOENT;
    }
    
    // Get file size
    int64_t file_size = SFGetSizeLocal(path);
    if (file_size < 0) {
        file_size = 0;
    }
    
    // Set file attributes based on SF attributes
    if (attr & 0x10) { // Directory attribute
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        stbuf->st_size = 4096; // Standard directory size
    } else {
        stbuf->st_mode = S_IFREG | 0644;
        stbuf->st_nlink = 1;
        stbuf->st_size = file_size;
    }
    
    stbuf->st_uid = getuid();
    stbuf->st_gid = getgid();
    stbuf->st_atime = stbuf->st_mtime = stbuf->st_ctime = time(NULL);
    
    // Set block count for du command - calculate blocks needed (512-byte blocks)
    stbuf->st_blksize = 4096;  // Preferred block size for I/O
    stbuf->st_blocks = (stbuf->st_size + 511) / 512;  // Number of 512-byte blocks
    
    return 0;
}

// Read directory
int sf_fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        filler(buf, ".", NULL, 0);
        filler(buf, "..", NULL, 0);
    }
    
    // Set separators for the file list format
    setFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Get the file list
    int count = 0;
    int error = 0;
    logmesg_fmt("Requesting file list for SF path: %s", path);
    char *file_list = SFGetFileListLocal(path, &count, &error);
    
    if (file_list == NULL) {
        logmesg_fmt("Failed to get file list for path: %s (error code: %d, %s)",
            path, error, getErrorName(error));
        return -ENOENT;
    }
    
    logmesg_fmt("Got file list: count=%d, content='%s'", count, file_list ? file_list : "NULL");
    
    char* current_pos = file_list;
    char name[256];
    
    // Process each item in the list
    while (current_pos && *current_pos) {
        int item_is_dir = 0;
        char* name_start = NULL;
        int name_len = 0;
        
        // Parse the item
        if (strncmp(current_pos, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory
            item_is_dir = 1;
            name_start = current_pos + DIR_PREFIX_LEN;
        } else if (strncmp(current_pos, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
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
    
    // Store path, flags, and initialize fd
    strncpy(fh->path, path, sizeof(fh->path) - 1);
    fh->path[sizeof(fh->path) - 1] = '\0';
    fh->flags = fi->flags;
    fh->offset = 0;
    fh->fd = -1;  // Initialize as closed
    
    // Store file handle
    fi->fh = (uint64_t)fh;
    
    return 0;
}

// Release file
int sf_fs_release(const char *path, struct fuse_file_info *fi) {
    logmesg_fmt("Releasing file: %s\n", path);
    
    // Clean up file handle if allocated
    if (fi->fh) {
        struct sf_file_handle *fh = (struct sf_file_handle *)fi->fh;
        // Close the file descriptor if it's open
        if (fh->fd != -1) {
            SFClose(fh->fd);
        }
        free(fh);
        fi->fh = 0;
    }
    
    return 0;
}

// Read file
int sf_fs_read(const char *path, char *buf, size_t size, off_t offset,
               struct fuse_file_info *fi) {
    logmesg_fmt("Reading file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // Open file for reading
    int fd = SFOpenReadOnlyLocal(path);
    if (fd == -1) {
        logmesg_fmt("Failed to open file for reading: %s\n", path);
        return -ENOENT;
    }
    
    // Seek to offset
    if (SFSeek(fd, offset, SEEK_SET) == -1) {
        SFClose(fd);
        return -EIO;
    }
    
    // Read data
    int bytes_read = SFRead(fd, (uint8_t*)buf, size);
    SFClose(fd);
    
    if (bytes_read < 0) {
        return -EIO;
    }
    
    return bytes_read;
}

// Write file
int sf_fs_write(const char *path, const char *buf, size_t size, off_t offset,
                struct fuse_file_info *fi) {
    logmesg_fmt("Writing file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // Open file for writing (try to open existing file first, create if needed)
    int fd = SFOpenLocal(path);
    if (fd == -1) {
        // File doesn't exist, try to create it
        fd = SFCreateLocal(path);
        if (fd == -1) {
            logmesg_fmt("Failed to create/open file for writing: %s\n", path);
            return -EACCES;
        }
    }
    
    // Seek to offset
    if (SFSeek(fd, offset, SEEK_SET) == -1) {
        SFClose(fd);
        return -EIO;
    }
    
    // Write data
    int bytes_written = SFWrite(fd, (uint8_t*)buf, size);
    SFClose(fd);
    
    if (bytes_written < 0) {
        return -EIO;
    }
    
    return bytes_written;
}

// Create directory
int sf_fs_mkdir(const char *path, mode_t mode) {
    // Create directory
    int result = SFNewDirLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove file
int sf_fs_unlink(const char *path) {
    // Delete file
    int result = SFDeleteLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove directory
int sf_fs_rmdir(const char *path) {
    // Delete directory
    int result = SFRemoveDirLocal(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Rename file or directory
int sf_fs_rename(const char *old_path, const char *new_path) {
    // Rename file or directory
    int result = SFRenameLocal(old_path, new_path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Truncate file
int sf_fs_truncate(const char *path, off_t size) {
    logmesg_fmt("Truncating file: %s to size: %ld\n", path, size);
    
    // Open file for writing
    int fd = SFOpenLocal(path);
    if (fd == -1) {
        logmesg_fmt("Failed to open file for truncation: %s\n", path);
        return -ENOENT;
    }
    
    // Set the file size
    int result = SFSetSize(fd, (int64_t)size);
    SFClose(fd);
    
    if (result != 0) {
        logmesg_fmt("Failed to truncate file: %s (error: %d)\n", path, result);
        return -EACCES;
    }
    
    return 0;
}

// Update file timestamps
int sf_fs_utimens(const char *path, const struct timespec ts[2]) {
    logmesg_fmt("Updating timestamps for: %s\n", path);
    
    // Open file for timestamp modification
    int fd = SFOpenLocal(path);
    if (fd == -1) {
        logmesg_fmt("Failed to open file for timestamp update: %s\n", path);
        return -ENOENT;
    }
    
    // Get current timestamps first
    int64_t create_time, modify_time, access_time;
    int result = SFGetTime(fd, &create_time, &modify_time, &access_time);
    if (result != 0) {
        logmesg_fmt("Failed to get current timestamps for: %s (error: %d)\n", path, result);
        SFClose(fd);
        return -EACCES;
    }
    
    // Convert timespec to int64_t (nanoseconds since epoch)
    if (ts != NULL) {
        if (ts[1].tv_sec != 0 || ts[1].tv_nsec != 0) {
            // Update modification time if specified
            modify_time = (int64_t)ts[1].tv_sec * 1000000000LL + ts[1].tv_nsec;
        }
        if (ts[0].tv_sec != 0 || ts[0].tv_nsec != 0) {
            // Update access time if specified
            access_time = (int64_t)ts[0].tv_sec * 1000000000LL + ts[0].tv_nsec;
        }
    }
    
    // Set the timestamps
    result = SFSetTime(fd, &create_time, &modify_time, &access_time);
    SFClose(fd);
    
    if (result != 0) {
        logmesg_fmt("Failed to set timestamps for: %s (error: %d)\n", path, result);
        return -EACCES;
    }
    
    return 0;
}

// Get filesystem statistics
int sf_fs_statfs(const char *path, struct statvfs *stbuf) {
    logmesg_fmt("Getting filesystem stats for: %s\n", path);
    
    // Get partition size information
    uint64_t total_size = getPartitionSize(fs_state.drive, 4, fs_state.partition_number);
    logmesg_fmt("Partition size query: drive=%s, partition=%d, size=%llu MB", 
                fs_state.drive, fs_state.partition_number, (unsigned long long)total_size / 1024 / 1024);
    
    if (total_size == 0) {
        logwarn("Failed to get partition size, using default");
        // Fallback to default values if we can't get real size
        total_size = 1024 * 1024 * 1024; // 1GB default
    }
    
    // For now, assume 50% free space (in a real implementation, we'd query actual usage)
    uint64_t free_size = total_size / 2;
    
    // Set filesystem statistics
    stbuf->f_bsize = 4096;                    // Block size
    stbuf->f_frsize = 4096;                   // Fragment size
    stbuf->f_blocks = total_size / 4096;      // Total blocks
    stbuf->f_bfree = free_size / 4096;        // Free blocks
    stbuf->f_bavail = free_size / 4096;       // Available blocks
    stbuf->f_files = 1000000;                 // Total inodes (arbitrary)
    stbuf->f_ffree = 500000;                  // Free inodes (arbitrary)
    stbuf->f_favail = 500000;                 // Available inodes
    stbuf->f_fsid = 0;                        // Filesystem ID
    stbuf->f_flag = 0;                        // Mount flags
    stbuf->f_namemax = 255;                   // Maximum filename length
    
    return 0;
}

// Create file
int sf_fs_create(const char *path, mode_t mode, struct fuse_file_info *fi) {
    logmesg_fmt("Creating file: %s with mode: %o", path, mode);
    
    // Create the file
    int fd = SFCreateLocal(path);
    if (fd == -1) {
        logmesg_fmt("Failed to create file: %s", path);
        return -EACCES;
    }
    
    // Allocate file handle structure
    struct sf_file_handle *fh = malloc(sizeof(struct sf_file_handle));
    if (!fh) {
        SFClose(fd);
        return -ENOMEM;
    }
    
    // Store path, flags, and file descriptor
    strncpy(fh->path, path, sizeof(fh->path) - 1);
    fh->path[sizeof(fh->path) - 1] = '\0';
    fh->flags = fi->flags;
    fh->offset = 0;
    fh->fd = fd;  // Keep the file descriptor open
    
    // Store file handle - keep fd open since CREATE implies immediate use
    fi->fh = (uint64_t)fh;
    
    return 0;
}

// Make node (create file or device)
int sf_fs_mknod(const char *path, mode_t mode, dev_t rdev) {
    logmesg_fmt("Making node: %s with mode: %o", path, mode);
    
    // Only support regular files
    if (!S_ISREG(mode)) {
        return -EPERM;
    }
    
    // Create the file
    int fd = SFCreateLocal(path);
    if (fd == -1) {
        logmesg_fmt("Failed to create node: %s", path);
        return -EACCES;
    }
    
    // Close immediately since mknod just creates the file
    SFClose(fd);
    
    return 0;
}

// Flush file data
int sf_fs_flush(const char *path, struct fuse_file_info *fi) {
    logmesg_fmt("Flushing file: %s", path);
    
    // If we have a file handle, flush it
    if (fi->fh != 0) {
        // For SF files, we don't need explicit flushing as writes are immediate
        // Just return success
        return 0;
    }
    
    return 0;
}
