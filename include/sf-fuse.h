#ifndef SF_FUSE_H
#define SF_FUSE_H

#include <fuse.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "sf-api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Filesystem state structure
struct sf_fuse_state {
    char drive[256];
    char password[256];
    int use_password;
    int partition_number;  // Partition number (default: 0)
};

// File handle structure
struct sf_file_handle {
    char path[512];
    int flags;
    size_t offset;
    int fd;  // SF file descriptor
};

// Directory handle structure
struct sf_dir_handle {
    char path[512];
    char *file_list;
    char *current_entry;
};

// Function declarations for FUSE operations
void* sf_fuse_init(struct fuse_conn_info *conn);
void sf_fuse_destroy(void *data);
int sf_fuse_getattr(const char *path, struct stat *stbuf);
int sf_fuse_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
                  off_t offset, struct fuse_file_info *fi);
int sf_fuse_open(const char *path, struct fuse_file_info *fi);
int sf_fuse_rpease(const char *path, struct fuse_file_info *fi);
int sf_fuse_read(const char *path, char *buf, size_t size, off_t offset,
               struct fuse_file_info *fi);
int sf_fuse_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi);
int sf_fuse_unlink(const char *path);
int sf_fuse_rmdir(const char *path);
int sf_fuse_mkdir(const char *path, mode_t mode);
int sf_fuse_rename(const char *from, const char *to);
int sf_fuse_truncate(const char *path, off_t size);
int sf_fuse_utimens(const char *path, struct utimbuf *ut);
int sf_fuse_statfs(const char *path, struct statvfs *stbuf);
int sf_fuse_create(const char *path, mode_t mode, struct fuse_file_info *fi);
int sf_fuse_mknod(const char *path, mode_t mode, dev_t rdev);
int sf_fuse_flush(const char *path, struct fuse_file_info *fi);

#ifdef __cplusplus
}
#endif

#endif // SF_FUSE_H