// Cấp phát bộ nhớ cho bản chạy trên trình duyệt (WebAssembly không có sẵn new và delete).
//
// Bộ nhớ được chia thành các khối 2^k byte. Khối đã trả lại được nối vào danh sách trống của cỡ đó
// để dùng cho lần sau, nên cấp phát và trả lại đều là O(1).
#pragma once
#include <stddef.h>

extern unsigned char __heap_base;  // nơi bắt đầu vùng nhớ trống, do trình liên kết cung cấp

struct FreeBlock {
    FreeBlock* next;
};
static FreeBlock* freeBlocks[32];  // freeBlocks[k]: các khối 2^k byte đang trống
static size_t heapTop = 0;
static const size_t HEADER = 8;    // 8 byte đầu mỗi khối ghi k

static void* allocate(size_t size) {
    size_t k = 4;
    while (((size_t)1 << k) < size + HEADER) ++k;
    unsigned char* block = (unsigned char*)freeBlocks[k];
    if (block) {
        freeBlocks[k] = freeBlocks[k]->next;
    } else {
        if (heapTop == 0) heapTop = ((size_t)&__heap_base + 15) & ~(size_t)15;
        block = (unsigned char*)heapTop;
        heapTop += (size_t)1 << k;
        size_t pages = __builtin_wasm_memory_size(0), need = (heapTop + 65535) >> 16;
        // Hết chỗ thì xin thêm; không xin được nữa thì dừng chương trình
        if (need > pages && __builtin_wasm_memory_grow(0, need - pages) == (size_t)-1) __builtin_trap();
    }
    *(size_t*)block = k;
    return block + HEADER;
}
static void release(void* p) {
    if (!p) return;
    FreeBlock* block = (FreeBlock*)((unsigned char*)p - HEADER);
    size_t k = *(size_t*)block;
    block->next = freeBlocks[k];
    freeBlocks[k] = block;
}

void* operator new(size_t n) { return allocate(n); }
void* operator new[](size_t n) { return allocate(n); }
void operator delete(void* p) noexcept { release(p); }
void operator delete[](void* p) noexcept { release(p); }
void operator delete(void* p, size_t) noexcept { release(p); }
void operator delete[](void* p, size_t) noexcept { release(p); }

// Trình biên dịch có thể tự gọi hai hàm này khi chép hoặc xóa một vùng nhớ
extern "C" {
__attribute__((no_builtin("memcpy"))) void* memcpy(void* to, const void* from, size_t n) {
    for (size_t i = 0; i < n; ++i) ((char*)to)[i] = ((const char*)from)[i];
    return to;
}
__attribute__((no_builtin("memset"))) void* memset(void* to, int value, size_t n) {
    for (size_t i = 0; i < n; ++i) ((char*)to)[i] = (char)value;
    return to;
}
}
