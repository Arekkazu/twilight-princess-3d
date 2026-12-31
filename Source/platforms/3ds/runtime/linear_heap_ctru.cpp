// One thread at a time in libctru's linear heap.
//
// linearAlloc, linearMemAlign, linearFree and linearSpaceFree walk and change
// one list of free blocks and one tree of the blocks in use, and have no lock
// (libctru 2.7.0, allocator/linear.cpp and mem_pool.cpp). Two of our threads
// use them: the game thread, for models and images whenever it needs one, and
// the draw worker of core 2, which makes the bloom's scratch image at its
// first pass and the intermediate chain's at the first chain. Two of them at
// once can hand out the same bytes twice, or follow a block that the other one
// has just given back to malloc.
//
// The image links every caller to these functions, Citro3D's too (-Wl,--wrap,
// CMakeLists.txt). Two rules keep the lock from closing a circle:
// - Nothing is called under it but the SDK's function, which takes malloc's
//   lock for its nodes. The memory census looks up blocks with malloc's lock
//   held, so linearGetSize stays out: the census runs between two pictures,
//   with nothing queued for the worker.
// - A wait sleeps between its tries. The kernel gives a core to the most
//   urgent thread that is ready, so one that spins keeps a less urgent owner
//   of the same core out for good.
// A walk passes the free blocks, 22 to 36 of them in five console dumps
// (2026-12-21): a few microseconds. An owner that is not back after a second
// will not come back; the call then goes on without the lock, as every build
// did before.
#include <3ds.h>

extern "C" {
void* __real_linearAlloc(size_t size);
void* __real_linearMemAlign(size_t size, size_t alignment);
void __real_linearFree(void* memory);
u32 __real_linearSpaceFree(void);
}

namespace {
LightLock heapLock = 1;
struct Turn {
    bool mine;
    Turn() {
        mine = !LightLock_TryLock(&heapLock);
        for (unsigned tries = 0; !mine && tries < 20000; ++tries) {
            svcSleepThread(50000);
            mine = !LightLock_TryLock(&heapLock);
        }
    }
    ~Turn() { if (mine) LightLock_Unlock(&heapLock); }
};
}

#if defined(DUSK_OLD3DS)
#include "two_ended_pool.hpp"
extern "C" { extern u32 __ctru_linear_heap, __ctru_linear_heap_size; }
namespace {
dusk::native::TwoEndedPool<2048> pool; // Under the lock.
void* take(size_t size, size_t alignment) {
    if (!pool.ready()) pool.start(__ctru_linear_heap_size);
    const auto at = pool.take(__ctru_linear_heap, size, alignment);
    return at == pool.none ? nullptr : reinterpret_cast<void*>(__ctru_linear_heap + at);
}
u32 offsetOf(void* memory) { return reinterpret_cast<u32>(memory) - __ctru_linear_heap; }
}
extern "C" {
void* __wrap_linearAlloc(size_t size) { const Turn turn; return take(size, 0x80); }
void* __wrap_linearMemAlign(size_t size, size_t alignment) { const Turn turn; return take(size, alignment); }
void __wrap_linearFree(void* memory) { const Turn turn; if (memory) pool.give(offsetOf(memory)); }
u32 __wrap_linearSpaceFree(void) { const Turn turn; return pool.ready() ? pool.free() : __ctru_linear_heap_size; }
size_t __wrap_linearGetSize(void* memory) { return pool.size(offsetOf(memory)); } // The census holds malloc's lock: no wait.
}
#else
extern "C" {
void* __wrap_linearAlloc(size_t size) { const Turn turn; return __real_linearAlloc(size); }
void* __wrap_linearMemAlign(size_t size, size_t alignment) { const Turn turn; return __real_linearMemAlign(size, alignment); }
void __wrap_linearFree(void* memory) { const Turn turn; __real_linearFree(memory); }
u32 __wrap_linearSpaceFree(void) { const Turn turn; return __real_linearSpaceFree(); }
}
#endif
