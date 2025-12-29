#ifndef SF_FUSE3_H
#define SF_FUSE3_H

#define FUSE_USE_VERSION 30

#include <fuse3/fuse.h>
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
struct sf_fuse3_state {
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
void* sf_fuse3_init(struct fuse_conn_info *conn, struct fuse_config *cfg);
void sf_fuse3_destroy(void *data);
int sf_fuse3_getattr(const char *path, struct stat *stbuf, struct fuse_file_info *fi);
int sf_fuse3_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
                  off_t offset, struct fuse_file_info *fi, enum fuse_readdir_flags flags);
int sf_fuse3_open(const char *path, struct fuse_file_info *fi);
int sf_fuse3_rpease(const char *path, struct fuse_file_info *fi);
int sf_fuse3_read(const char *path, char *buf, size_t size, off_t offset,
               struct fuse_file_info *fi);
int sf_fuse3_write(const char *path, const char *buf, size_t size, off_t offset,
                struct fuse_file_info *fi);
int sf_fuse3_unlink(const char *path);
int sf_fuse3_rmdir(const char *path);
int sf_fuse3_mkdir(const char *path, mode_t mode);
int sf_fuse3_rename(const char *from, const char *to, unsigned int flags);
int sf_fuse3_truncate(const char *path, off_t size, struct fuse_file_info *fi);
int sf_fuse3_utimens(const char *path, const struct timespec ts[2], struct fuse_file_info *fi);
int sf_fuse3_statfs(const char *path, struct statvfs *stbuf);
int sf_fuse3_create(const char *path, mode_t mode, struct fuse_file_info *fi);
int sf_fuse3_mknod(const char *path, mode_t mode, dev_t rdev);
int sf_fuse3_flush(const char *path, struct fuse_file_info *fi);

#ifdef __cplusplus
}
#endif

#endif // SF_FUSE_H