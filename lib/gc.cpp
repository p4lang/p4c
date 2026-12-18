// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0
#include "lib/gc.h"

// Some systems (e.g. those with GNU libc) declare posix_memalign with an
// exception specifier. Compilers (clang including) might have special handling
// of this to allow posix_memalign redeclaration with / without exception
// specifier. As we define posix_memalign below in this file we really need to
// ensure the proper include order to workaround this weirdness.
// Some systems (e.g., GCC compiling on arm64) do not have mm_malloc.h. We need to skip it.

#include "config.h"

#if HAVE_MM_MALLOC_H
#include <mm_malloc.h>  // NOLINT(build/include_order)
#endif

#if HAVE_LIBGC
#include <gc/gc.h>
#include <gc/gc_cpp.h>
#include <gc/gc_mark.h>
#endif /* HAVE_LIBGC */
#include <sys/mman.h>

#ifdef __GLIBC__
#include <malloc.h>
#elif defined(__APPLE__)
#include <malloc/malloc.h>
#elif defined(__FreeBSD__)
#include <malloc_np.h>
#endif

#include <cstddef>
#include <cstring>
#include <new>

#include "absl/debugging/stacktrace.h"
#include "backtrace_exception.h"
#include "cstring.h"
#include "log.h"
#include "n4.h"

using namespace P4;

// One can disable the GC, e.g., to run under Valgrind, by editing config.h or toggling
// -DENABLE_GC=OFF in CMake.
#if HAVE_LIBGC
static bool done_init, started_init;

// emergency pool to allow a few extra allocations after a bad_alloc is thrown so we
// can generate reasonable errors, a stack trace, etc
static char emergency_pool[16 * 1024];
static char *emergency_ptr;

static alloc_trace_cb_t trace_cb;
static bool tracing = false;
#define TRACE_ALLOC(size)                                  \
    if (trace_cb.fn && !tracing) {                         \
        void *buffer[ALLOC_TRACE_DEPTH];                   \
        tracing = true;                                    \
        absl::GetStackTrace(buffer, ALLOC_TRACE_DEPTH, 1); \
        trace_cb.fn(trace_cb.arg, buffer, size);           \
        tracing = false;                                   \
    }

static void maybe_initialize_gc() {
    if (!done_init) {
        started_init = true;
        // Allow more allocation between collections at the cost of a larger heap.
        // GC_INIT reads GC_FREE_SPACE_DIVISOR from the environment, overriding this default.
        GC_set_free_space_divisor(2);
        GC_INIT();
        done_init = true;
    }
}

void *operator new(std::size_t size) {
    TRACE_ALLOC(size)

    maybe_initialize_gc();
    auto *rv = ::operator new(size, UseGC, 0, 0);
    if (!rv && emergency_ptr && emergency_ptr + size < emergency_pool + sizeof(emergency_pool)) {
        rv = emergency_ptr;
        size = (size + 15) / 16 * 16;  // align to 16 bytes
        emergency_ptr += size;
    }
    if (!rv) {
        if (!emergency_ptr) emergency_ptr = emergency_pool;
        throw backtrace_exception<std::bad_alloc>();
    }
    return rv;
}

void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    TRACE_ALLOC(size)

    maybe_initialize_gc();
    // FIXME: Call nothrow operator new from libgc with suitable new libgc
    // versions
    auto *rv = ::operator new(size, UseGC, 0, 0);
    if (!rv && emergency_ptr && emergency_ptr + size < emergency_pool + sizeof(emergency_pool)) {
        rv = emergency_ptr;
        size = (size + 15) / 16 * 16;  // align to 16 bytes
        emergency_ptr += size;
    }
    if (!rv && !emergency_ptr) emergency_ptr = emergency_pool;
    return rv;
}

void *operator new(std::size_t size, std::align_val_t alignment) {
    TRACE_ALLOC(size)

    if (static_cast<size_t>(alignment) < sizeof(void *))
        alignment = std::align_val_t(sizeof(void *));

    maybe_initialize_gc();

    void *rv = nullptr;
    if (GC_posix_memalign(&rv, static_cast<size_t>(alignment), size) != 0)
        throw backtrace_exception<std::bad_alloc>();

    return rv;
}

void *operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t &) noexcept {
    TRACE_ALLOC(size)

    if (static_cast<size_t>(alignment) < sizeof(void *))
        alignment = std::align_val_t(sizeof(void *));

    maybe_initialize_gc();

    void *rv = nullptr;
    if (GC_posix_memalign(&rv, static_cast<size_t>(alignment), size) != 0) rv = nullptr;

    return rv;
}

alloc_trace_cb_t set_alloc_trace(alloc_trace_cb_t cb) {
    alloc_trace_cb_t old = trace_cb;
    trace_cb = cb;
    return old;
}

alloc_trace_cb_t set_alloc_trace(void (*fn)(void *, void **, size_t), void *arg) {
    alloc_trace_cb_t old = trace_cb;
    trace_cb.fn = fn;
    trace_cb.arg = arg;
    return old;
}

void operator delete(void *p) noexcept {
    if (p >= emergency_pool && p < emergency_pool + sizeof(emergency_pool)) {
        return;
    }
    gc::operator delete(p);
}

void operator delete(void *p, std::size_t /*size*/) noexcept {
    if (p >= emergency_pool && p < emergency_pool + sizeof(emergency_pool)) {
        return;
    }
    gc::operator delete(p);
}

// FIXME: We can get rid of GC_base here with suitable new libgc
// See https://github.com/ivmai/bdwgc/issues/589 for more info
void operator delete(void *p, std::align_val_t) noexcept { gc::operator delete(GC_base(p)); }

void operator delete(void *p, std::size_t, std::align_val_t) noexcept {
    gc::operator delete(GC_base(p));
}

void *operator new[](std::size_t size) { return ::operator new(size); }
void *operator new[](std::size_t size, std::align_val_t alignment) {
    return ::operator new(size, alignment);
}
void *operator new[](std::size_t size, const std::nothrow_t &tag) noexcept {
    return ::operator new(size, tag);
}
void *operator new[](std::size_t size, std::align_val_t alignment,
                     const std::nothrow_t &tag) noexcept {
    return ::operator new(size, alignment, tag);
}

void operator delete[](void *p) noexcept { ::operator delete(p); }
void operator delete[](void *p, std::size_t) noexcept { ::operator delete(p); }
void operator delete[](void *p, std::align_val_t) noexcept { ::operator delete(p); }
void operator delete[](void *p, std::size_t, std::align_val_t) noexcept { ::operator delete(p); }

namespace {

constexpr size_t headerSize = 16;
using max_align_t = std::max_align_t;
static_assert(headerSize >= alignof(max_align_t), "mmap header size not large enough");
static_assert(headerSize >= sizeof(size_t), "mmap header size not large enough");

void *data_to_header(void *ptr) { return static_cast<char *>(ptr) - headerSize; }

void *header_to_data(void *ptr) { return static_cast<char *>(ptr) + headerSize; }

size_t raw_size(void *ptr) {
    size_t size;
    memcpy(static_cast<void *>(&size), data_to_header(ptr), sizeof(size));
    return size;
}

void *raw_alloc(size_t size) {
    void *ptr =
        mmap(0, size + headerSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    memcpy(ptr, static_cast<void *>(&size), sizeof(size));
    return header_to_data(ptr);
}

void raw_free(void *ptr) {
    size_t size = raw_size(ptr);
    munmap(data_to_header(ptr), size + headerSize);
}

}  // namespace

void *realloc(void *ptr, size_t size) {
    if (!done_init) {
        if (started_init) {
            // called from within GC_INIT, so we can't call it again.  Fall back to using
            // mmap.
            void *rv = raw_alloc(size);
            if (ptr) {
                size_t max = raw_size(ptr);
                memcpy(rv, ptr, max < size ? max : size);
                raw_free(ptr);
            }
            return rv;
        }
        maybe_initialize_gc();
    }
    TRACE_ALLOC(size)
    if (ptr) {
        if (GC_is_heap_ptr(ptr)) return GC_realloc(ptr, size);
        size_t max = raw_size(ptr);
        void *rv = GC_malloc(size);
        memcpy(rv, ptr, max < size ? max : size);
        raw_free(ptr);
        return rv;
    } else {
        return GC_malloc(size);
    }
}
// IMPORTANT: do not simplify this to realloc(nullptr, size)
// As it could be optimized to malloc(size) call causing
// infinite loops
void *malloc(size_t size) {
    if (!done_init) return realloc(nullptr, size);

    TRACE_ALLOC(size)
    return GC_malloc(size);
}

#if defined(__GLIBC__) || defined(__APPLE__) || defined(__FreeBSD__)
namespace {

// P4C replaces malloc with garbage-collected allocation. Replace the size query
// too: system allocators use metadata that GC memory does not have. Libraries
// call these functions to track memory use.
size_t gc_allocation_size(void *ptr) {
    if (ptr == nullptr) return 0;
    if (done_init) {
        if (auto *base = GC_base(ptr)) {
            // The returned pointer may follow padding at the start of the block.
            auto size = GC_size(base) - (static_cast<char *>(ptr) - static_cast<char *>(base));
            // With ALL_INTERIOR_POINTERS enabled (the default), BDWGC reserves one byte at the end.
            // It does not scan for pointers in the last pointer-sized slot containing that byte.
            // Exclude the reserved byte to prevent storing a pointer the collector could miss,
            // which in turn could free an object that is still in use.
            if (GC_get_all_interior_pointers()) --size;
            return size;
        }
    }
    // malloc uses mmap while GC_INIT is running. Those allocations store their
    // size in our own header and can remain alive after GC initialization.
    return raw_size(ptr);
}

}  // namespace

#ifdef __GLIBC__
size_t malloc_usable_size(void *ptr) noexcept { return gc_allocation_size(ptr); }
#elif defined(__APPLE__)
size_t malloc_size(const void *ptr) { return gc_allocation_size(const_cast<void *>(ptr)); }
#elif defined(__FreeBSD__)
size_t malloc_usable_size(const void *ptr) { return gc_allocation_size(const_cast<void *>(ptr)); }
#endif
#endif

void free(void *ptr) {
    if (done_init && GC_is_heap_ptr(ptr)) GC_free(ptr);
}
void *calloc(size_t size, size_t elsize) {
    size *= elsize;
    void *rv = malloc(size);
    if (rv) memset(rv, 0, size);
    return rv;
}
int posix_memalign(void **memptr, size_t alignment, size_t size)
#ifdef __GLIBC__
    __THROW
#endif
{
    maybe_initialize_gc();

    TRACE_ALLOC(size)
    return GC_posix_memalign(memptr, alignment, size);
}

#if HAVE_GC_PRINT_STATS
/* GC_print_stats is not exported as an API symbol and cannot be used on some systems */
extern "C" int GC_print_stats;
#endif /* HAVE_GC_PRINT_STATS */

static int gc_logging_level;

static void gc_callback() {
    if (gc_logging_level >= 1) {
        std::clog << "****** GC called ****** (heap size " << n4(GC_get_heap_size()) << ")";
        size_t count, size = cstring::cache_size(count);
        std::clog << " cstring cache size " << n4(size) << " (count " << n4(count) << ")"
                  << std::endl;
    }
}

// Starting with minor version 3 'GC_set_warn_proc' requires a const pointer.
#if (GC_VERSION_MAJOR == 8 && GC_VERSION_MINOR >= 3) || GC_VERSION_MAJOR > 8
void silent(const char * /*unused*/, GC_word /*unused*/) {}
#else
void silent(char * /*unused*/, GC_word /*unused*/) {}
#endif

void reset_gc_logging() {
    gc_logging_level = Log::Detail::fileLogLevel(__FILE__);
#if HAVE_GC_PRINT_STATS
    GC_print_stats = gc_logging_level >= 2;  // unfortunately goes directly to stderr!
#endif                                       /* HAVE_GC_PRINT_STATS */
}

#endif /* HAVE_LIBGC */

void setup_gc_logging() {
#if HAVE_LIBGC
    GC_set_start_callback(gc_callback);
    reset_gc_logging();
    Log::Detail::addInvalidateCallback(reset_gc_logging);
    GC_set_warn_proc(&silent);
#endif /* HAVE_LIBGC */
}

size_t gc_mem_inuse(size_t *max) {
#if HAVE_LIBGC
    GC_word heapsize, heapfree;
    GC_gcollect();
    GC_get_heap_usage_safe(&heapsize, &heapfree, 0, 0, 0);
    if (max) *max = heapsize;
    return heapsize - heapfree;
#else
    if (max) *max = 0;
    return 0;
#endif
}
