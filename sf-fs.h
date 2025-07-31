#ifndef SF_FS_H
#define SF_FS_H

#define FUSE_USE_VERSION 31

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

#include "sf-api.h"
#include "sf-utils.h"

// File system state structure
struct sf_fs_state {
    char drive[256];
    char password[256];
    int use_password;
    char current_path[512];
};

// File handle structure
struct sf_file_handle {
    char path[512];
    int flags;
    size_t offset;
};

// Directory handle structure
struct sf_dir_handle {
    char path[512];
    char *file_list;
    char *current_entry;
};

// Function prototypes
void* sf_fs_init(struct fuse_conn_info *conn, struct fuse_config *cfg);
void sf_fs_destroy(void *data);

// File system operations
int sf_fs_getattr(const char *path, struct stat *stbuf, struct fuse_file_info *fi);
int sf_fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, 
                  struct fuse_file_info *fi, enum fuse_readdir_flags flags);
int sf_fs_open(const char *path, struct fuse_file_info *fi);
int sf_fs_release(const char *path, struct fuse_file_info *fi);
int sf_fs_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi);
int sf_fs_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi);
int sf_fs_mkdir(const char *path, mode_t mode);
int sf_fs_unlink(const char *path);
int sf_fs_rmdir(const char *path);
int sf_fs_rename(const char *oldpath, const char *newpath, unsigned int flags);
int sf_fs_truncate(const char *path, off_t size, struct fuse_file_info *fi);
int sf_fs_utimens(const char *path, const struct timespec tv[2], struct fuse_file_info *fi);

#endif // SF_FS_H