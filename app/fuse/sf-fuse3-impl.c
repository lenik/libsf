#define FUSE_USE_VERSION 30

#include <fuse3/fuse.h>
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
#include "sf-fuse3.h"
#include "string_list.h"

#define BUFFER_SIZE 4096

// Global state
struct sf_fuse3_state fs_state;

// Initialize filesystem
void* sf_fuse3_init(struct fuse_conn_info *conn, struct fuse_config *cfg) {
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
void sf_fuse3_destroy(void *data) {
    logmesg("Destroying SF filesystem driver\n");
    SFDiskClose();
}

// Get file attributes
int sf_fuse3_getattr(const char *path, struct stat *stbuf, struct fuse_file_info *fi) {
    // Clear the stat buffer
    memset(stbuf, 0, sizeof(struct stat));
    
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }
    
    // Get file attributes
    unsigned int attr = sfx_getAttrEx(path);
    if (attr == (unsigned int)-1) {
        return -ENOENT;
    }
    
    // Get file size
    int64_t file_size = sfx_getSize(path);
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
int sf_fuse3_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi, enum fuse_readdir_flags flags) {
    // Special case for root directory
    if (strcmp(path, "/") == 0) {
        filler(buf, ".", NULL, 0, 0);
        filler(buf, "..", NULL, 0, 0);
    }
    
    // Set separators for the file list format
    setFileListSeparators(DIR_HEAD, FILE_HEAD, HEAD_SEPARATOR, ITEM_SEPARATOR);
    
    // Get the file list
    int error = 0;
    logmesg_fmt("Requesting file list for SF path: %s", path);
    string_list* list = sfx_readDir(path, &error);
    
    if (list == NULL) {
        logmesg_fmt("Failed to get file list for path: %s (error code: %d, %s)",
            path, error, getErrorName(error));
        return -ENOENT;
    }
    
    logmesg_fmt("Got file list: count=%zu", list->count);
    
    char name[256];
    
    // Process each item in the list
    for (size_t i = 0; i < list->count; i++) {
        const char* item = list->items[i];
        if (!item) continue;
        
        const char* name_start = NULL;
        
        // Parse the item
        if (strncmp(item, DIR_PREFIX, DIR_PREFIX_LEN) == 0) {
            // Directory
            name_start = item + DIR_PREFIX_LEN;
        } else if (strncmp(item, FILE_PREFIX, FILE_PREFIX_LEN) == 0) {
            // File
            name_start = item + FILE_PREFIX_LEN;
        } else {
            continue;
        }
        
        if (name_start) {
            size_t name_len = strlen(name_start);
            if (name_len >= sizeof(name)) {
                name_len = sizeof(name) - 1;
            }
            strncpy(name, name_start, name_len);
            name[name_len] = '\0';
            
            // Add the entry
            filler(buf, name, NULL, 0, 0);
        }
    }
    
    string_list_free(list);
    return 0;
}

// Open file
int sf_fuse3_open(const char *path, struct fuse_file_info *fi) {
    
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
int sf_fuse3_rpease(const char *path, struct fuse_file_info *fi) {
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
int sf_fuse3_read(const char *path, char *buf, size_t size, off_t offset,
               struct fuse_file_info *fi) {
    logmesg_fmt("Reading file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // Open file for reading
    int fd = sfx_openReadOnly(path);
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
int sf_fuse3_write(const char *path, const char *buf, size_t size, off_t offset,
                struct fuse_file_info *fi) {
    logmesg_fmt("Writing file: %s, size: %zu, offset: %ld\n", path, size, offset);
    
    // Open file for writing (try to open existing file first, create if needed)
    int fd = sfx_open(path);
    if (fd == -1) {
        // File doesn't exist, try to create it
        fd = sfx_create(path);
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
int sf_fuse3_mkdir(const char *path, mode_t mode) {
    // Create directory
    int result = sfx_newDir(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove file
int sf_fuse3_unlink(const char *path) {
    // Delete file
    int result = sfx_delete(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Remove directory
int sf_fuse3_rmdir(const char *path) {
    // Delete directory
    int result = sfx_removeDir(path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Rename file or directory
int sf_fuse3_rename(const char *old_path, const char *new_path, unsigned int flags) {
    // Rename file or directory
    int result = sfx_rename(old_path, new_path);
    if (result != 0) {
        return -ENOENT;
    }
    
    return 0;
}

// Truncate file
int sf_fuse3_truncate(const char *path, off_t size, struct fuse_file_info *fi) {
    logmesg_fmt("Truncating file: %s to size: %ld\n", path, size);
    
    // Open file for writing
    int fd = sfx_open(path);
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
int sf_fuse3_utimens(const char *path, const struct timespec ts[2], struct fuse_file_info *fi) {
    logmesg_fmt("Updating timestamps for: %s\n", path);
    
    // Open file for timestamp modification
    int fd = sfx_open(path);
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
int sf_fuse3_statfs(const char *path, struct statvfs *stbuf) {
    logmesg_fmt("Getting filesystem stats for: %s\n", path);
    
    // Get partition size information
    uint64_t total_size = sfx_getPartitionSize(fs_state.drive, 4, fs_state.partition_number);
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
int sf_fuse3_create(const char *path, mode_t mode, struct fuse_file_info *fi) {
    logmesg_fmt("Creating file: %s with mode: %o", path, mode);
    
    // Create the file
    int fd = sfx_create(path);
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
int sf_fuse3_mknod(const char *path, mode_t mode, dev_t rdev) {
    logmesg_fmt("Making node: %s with mode: %o", path, mode);
    
    // Only support regular files
    if (!S_ISREG(mode)) {
        return -EPERM;
    }
    
    // Create the file
    int fd = sfx_create(path);
    if (fd == -1) {
        logmesg_fmt("Failed to create node: %s", path);
        return -EACCES;
    }
    
    // Close immediately since mknod just creates the file
    SFClose(fd);
    
    return 0;
}

// Flush file data
int sf_fuse3_flush(const char *path, struct fuse_file_info *fi) {
    logmesg_fmt("Flushing file: %s", path);
    
    // If we have a file handle, flush it
    if (fi->fh != 0) {
        // For SF files, we don't need explicit flushing as writes are immediate
        // Just return success
        return 0;
    }
    
    return 0;
}
