#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VFS_MAX_FILES 64
#define VFS_MAX_MOUNTS 8
#define VFS_NAME_MAX 255
#define VFS_PATH_MAX 1024

#define VFS_ENOENT (-2)
#define VFS_EIO (-5)
#define VFS_EBADF (-9)
#define VFS_EBUSY (-16)
#define VFS_ENOTDIR (-20)
#define VFS_EINVAL (-22)
#define VFS_EMFILE (-24)
#define VFS_ENOSPC (-28)
#define VFS_ENAMETOOLONG (-36)
#define VFS_ENOSYS (-38)
#define VFS_EOVERFLOW (-75)

#define VFS_O_RDONLY 0
#define VFS_O_WRONLY 1
#define VFS_O_RDWR 2

#define VFS_SEEK_SET 0
#define VFS_SEEK_CUR 1
#define VFS_SEEK_END 2

struct VfsFs; /* opaque */

struct VfsStat {
    uint64_t size;
    bool_t is_dir;
};

void vfsInit(void);
int vfsMount(const char *path, struct VfsFs *fsys);

int vfsOpen(const char *path, int flags);
int vfsClose(int fdesc);
int64_t vfsRead(int fdesc, void *buf, size_t n);
int64_t vfsWrite(int fdesc, const void *buf, size_t n);
int64_t vfsSeek(int fdesc, int64_t off, int whence);
int vfsStat(const char *path, struct VfsStat *out);

#ifdef __cplusplus
} // extern "C"

// Implementable by drivers
struct Vnode {
    virtual int64_t read(uint64_t, void *, size_t) { return VFS_ENOSYS; }
    virtual int64_t write(uint64_t, const void *, size_t) { return VFS_ENOSYS; }
    virtual int lookup(const char *, Vnode **) { return VFS_ENOTDIR; }
    virtual int stat(struct VfsStat *out) = 0;
    virtual void release() {} // Free the Vnode
};

struct VfsFs {
    virtual Vnode *root() = 0;
};

#endif
