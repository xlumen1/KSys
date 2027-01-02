#include "driver/fs/resfs.h"
#include "fs/vfs.h"
#include "types.h"
#include "util.h"

// ResFS
// A primative single file FS for testing purposes

namespace {

constexpr size_t CAPACITY = 4096;

struct ResFile : Vnode {
    uint8_t data[CAPACITY] = {};
    size_t size = 0;

    int64_t read(uint64_t off, void *buf, size_t n) override {
        if (off >= size) {
            return 0;
        }
        if (n > size - off) {
            n = size - off;
        }
        auto *dst = static_cast<uint8_t *>(buf);
        memcpy(dst, data + off, n);
        return static_cast<int64_t>(n);
    }

    int64_t write(uint64_t off, const void *buf, size_t n) {
        if (n == 0) {
            return 0;
        }
        if (off >= CAPACITY) {
            return VFS_ENOSPC;
        }
        if (n > CAPACITY - off) {
            n = CAPACITY - off;
        }
        auto *src = static_cast<const uint8_t *>(buf);
        memcpy(data + off, src, n);
        if (off + n > size) {
            size = off + n;
        }
        return static_cast<int64_t>(n);
    }

    int stat(VfsStat *out) override {
        out->size = size;
        out->is_dir = FALSE;
        return 0;
    }
};

ResFile file;

struct ResRoot : Vnode {
    int lookup(const char *name, Vnode **out) override {
        const char *want = "res";
        while (*want != 0 && *name == *want) {
            name++;
            want++;
        }
        if (*name != *want) {
            return VFS_ENOENT;
        }
        *out = &file;
        return 0;
    }

    int stat(VfsStat *out) override {
        out->size = 0;
        out->is_dir = 1;
        return 0;
    }
};

ResRoot root_node;

struct ResFs : VfsFs {
    Vnode *root() override { return &root_node; }
};

ResFs resfs;

} // namespace

extern "C" struct VfsFs *resfsGet(void) { return &resfs; }
