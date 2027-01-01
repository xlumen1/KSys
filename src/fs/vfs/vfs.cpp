#include "fs/vfs.h"

namespace {

struct Mount {
    char *path; // Caller must keep alive or copy
    VfsFs *fs;
};

struct File {
    Vnode *node;
    uint64_t offset;
    int flags;
};

Mount mounts[VFS_MAX_MOUNTS];
File files[VFS_MAX_FILES];

File *getFile(int fdesc) {
    if (fdesc < 0 || fdesc >= VFS_MAX_FILES || files[fdesc].node == nullptr) {
        return nullptr;
    }
    return &files[fdesc];
}

int normalize(const char *in, char *out) {
    if (in == nullptr || in[0] != '/') {
        return VFS_EINVAL;
    }
    size_t len = 0;

    while (*in != 0) {
        while (*in == '/') {
            in++;
        }
        size_t n = 0;
        while (in[n] != 0 && in[n] != '/') {
            n++;
        }

        if (n == 2 && in[0] == '.' && in[1] == '.') {
            bool ok = len > 0;
            while (ok && out[--len] != '/') {
            } // Pop one component
        } else if (n > 0 && (n != 1 || in[0] != '.')) {
            if (n > VFS_NAME_MAX || len + n + 2 > VFS_PATH_MAX) {
                return VFS_ENAMETOOLONG;
            }
            out[len++] = '/';
            for (size_t i = 0; i < n; i++) {
                out[len++] = in[i];
            }
        }
        in += n;
    }
    if (len == 0) {
        out[len++] = '/';
    }
    out[len] = '\0';
    return 0;
}

int match(const char *mnt, const char *path) {
    if (mnt[0] == '/' && mnt[1] == 0) {
        return 0;
    }
    int i = 0;
    while (mnt[i] != 0 && mnt[i] == path[i]) {
        i++;
    }
    if (mnt[i] != 0 || (path[i] != 0 && path[i] != '/')) {
        return -1;
    }
    return i;
}

// Must take an absolute path
int resolve(const char *path, Vnode **out) {
    char clean[VFS_PATH_MAX];
    int err = normalize(path, clean);
    if (err < 0) {
        return err;
    }

    Mount *best = nullptr;
    int best_len = -1;
    for (auto &mount : mounts) {
        if (mount.fs == nullptr) {
            continue;
        }

        int len = match(mount.path, clean);
        if (len > best_len) {
            best = &mount;
            best_len = len;
        }
    }
    if (best == 0) {
        return VFS_ENOENT;
    }

    Vnode *cur = best->fs->root();
    if (cur == nullptr) {
        return VFS_EIO;
    }

    const char *p = clean + best_len;

    while (*p != 0) {
        if (*p == '/') {
            p++;
            continue;
        }

        char name[VFS_NAME_MAX + 1];
        size_t n = 0;
        while (*p != 0 && *p != '/') {
            name[n++] = *p++;
        }
        name[n] = '\0';

        Vnode *next = nullptr;
        err = cur->lookup(name, &next);
        cur->release();
        if (err < 0) {
            return err;
        }
        cur = next;
    }
    *out = cur;

    return 0;
}

} // namespace

extern "C" {

void vfsInit() {
    for (auto &mount : mounts) {
        mount = {};
    }
    for (auto &file : files) {
        file = {};
    }
}

int vfsMount(const char *path, struct VfsFs *fsys) {
    if (path == nullptr || fsys == nullptr) {
        return VFS_EINVAL;
    }

    char clean[VFS_PATH_MAX];
    int err = normalize(path, clean);
    if (err < 0) {
        return err;
    }

    Mount *slot = nullptr;
    for (auto &mount : mounts) {
        if (mount.fs == nullptr && slot == nullptr) {
            slot = &mount;
        }

        int i = 0;
        while ((clean[i] != 0) && clean[i] == mount.path[i]) {
            i++;
        }
        if (clean[i] == mount.path[i]) {
            return VFS_EBUSY;
        }
    }
    if (slot == nullptr) {
        return VFS_ENOSPC;
    }

    if (clean[1]) {
        VfsStat st;
        err = vfsStat(clean, &st);
        if (err < 0) {
            return err;
        }
        if (!st.is_dir) {
            return VFS_ENOTDIR;
        }
    }

    int i = 0;
    do {
        slot->path[i] = clean[i];
    } while (clean[i++] != 0);
    slot->fs = fsys;
    return 0;
}

int vfsOpen(const char *path, int flags) {
    for (int fd = 0; fd < VFS_MAX_FILES; fd++) {
        if (files[fd].node != nullptr) {
            continue;
        }

        Vnode *node = nullptr;
        int err = resolve(path, &node);
        if (err < 0) {
            return err;
        }

        files[fd] = {node, 0, flags};
        return fd;
    }
    return VFS_EMFILE;
}

int vfsClose(int fdesc) {
    File *file = getFile(fdesc);
    if (file == nullptr) {
        return VFS_EBADF;
    }

    file->node->release();
    *file = {};
    return 0;
}

int64_t vfsRead(int fdesc, void *buf, size_t n) {
    File *file = getFile(fdesc);
    if (file == nullptr || file->flags == VFS_O_WRONLY) {
        return VFS_EBADF;
    }
    int64_t got = file->node->read(file->offset, buf, n);
    if (got > 0) {
        file->offset += got;
    }
    return got;
}

int64_t vfsWrite(int fdesc, const void *buf, size_t n) {
    File *file = getFile(fdesc);
    if (file == nullptr || file->flags == VFS_O_RDONLY) {
        return VFS_EBADF;
    }

    int64_t wrote = file->node->write(file->offset, buf, n);
    if (wrote > 0) {
        file->offset += wrote;
    }
    return wrote;
}

int64_t vfsSeek(int fdesc, int64_t off, int whence) {
    File *file = getFile(fdesc);
    if (file == nullptr) {
        return VFS_EBADF;
    }
    int64_t base;

    if (whence == VFS_SEEK_SET) {
        base = 0;
    } else if (whence == VFS_SEEK_CUR) {
        base = (int64_t)file->offset;
    } else if (whence == VFS_SEEK_END) {
        VfsStat stat = {};
        file->node->stat(&stat);
        base = (int64_t)stat.size;
    }

    if (off > 0 && base > INT64_MAX - off) {
        return VFS_EOVERFLOW;
    }

    int64_t result = base + off;
    if (result < 0) {
        return VFS_EINVAL;
    }

    file->offset = result;
    return result;
}

int vfsStat(const char *path, struct VfsStat *out) {
    if (path == nullptr || out == nullptr) {
        return VFS_EINVAL;
    }

    Vnode *node = nullptr;
    int err = resolve(path, &node);
    if (err < 0) {
        return err;
    }

    err = node->stat(out);
    node->release();
    return err;
}
}
