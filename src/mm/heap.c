#include "mm/heap.h"
#include "mm/common.h"
#include "mm/phys.h"
#include "mm/vmm.h"
#include "types.h"

#define HEAP_BASE 0xFFFFC00000000000ULL
#define HEAP_MAX (256ULL << 20U) // 256 MiB
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((uint64_t)(a) - 1))

struct Block {
    size_t size;
    struct Block *prev, *next;
    uint64_t free;
};

static struct Block *head, *tail;
static vaddr_t heap_end = HEAP_BASE;
static paddr_t heap_pml4;

static bool_t grow(size_t bytes) {
    bytes = ALIGN_UP(bytes, PAGE_SIZE);
    if (bytes > HEAP_BASE + HEAP_MAX - heap_end) {
        return FALSE;
    }

    for (size_t off = 0; off < bytes; off += PAGE_SIZE) {
        paddr_t frame = physAllocFrame();
        if (frame && vmmMapPage(heap_pml4, heap_end + off, frame, PTE_W | PTE_NX)) {
            continue;
        }

        physFreeFrame(frame);

        while (off) {
            off -= PAGE_SIZE;
            paddr_t old;
            if (vmmUnmapPage(heap_pml4, heap_end, &old)) {
                physFreeFrame(old);
            }
        }
        return FALSE;
    }

    if (tail && tail->free) {
        tail->size += bytes;
    } else {
        struct Block *block = (struct Block *)heap_end;
        *block = (struct Block){
            .size = bytes - sizeof(struct Block),
            .prev = tail,
            .next = nullptr,
            .free = 1,
        };
    }

    heap_end += bytes;
    return TRUE;
}

static void mergeNext(struct Block *block) {
    struct Block *next = block->next;
    if (!next || !next->free) {
        return;
    }

    block->size += sizeof(struct Block) + next->size;
    block->next = next->next;
    if (block->next) {
        block->next->prev = block;
    } else {
        tail = block;
    }
}

// External functions

void heapInit(paddr_t pml4) { heap_pml4 = pml4; }

void *kmalloc(size_t size) {
    if (!size || size > HEAP_MAX) {
        return nullptr;
    }
    size = ALIGN_UP(size, 16);

    struct Block *block = head;
    while (block && !(block->free && block->size >= size)) {
        block = block->next;
    }

    if (!block) {
        if (!grow(size + sizeof(struct Block))) {
            return nullptr;
        }
        block = tail;
    }

    if (block->size >= size + sizeof(struct Block) + 16) {
        struct Block *rest = (struct Block *)((uint8_t *)(block + 1) + size);
        *rest = (struct Block){
            .size = block->size - size - sizeof(struct Block),
            .prev = block,
            .next = block->next,
            .free = 1,
        };

        if (rest->next) {
            rest->next->prev = rest;
        } else {
            tail = rest;
        }
        block->next = rest;
        block->size = size;
    }

    block->free = 0;
    return block + 1;
}

void kfree(void *ptr) {
    if (!ptr) {
        return;
    }

    struct Block *block = (struct Block *)ptr - 1;
    if (block->free) {
        return;
    }

    block->free = 1;
    mergeNext(block);
    if (block->prev && block->prev->free) {
        mergeNext(block->prev);
    }
}