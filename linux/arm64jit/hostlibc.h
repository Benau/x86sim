// libarm64jit: what the host's C library may lack. glibc has all of it; musl (Alpine) has none of it.
#pragma once
#include <signal.h>

#ifndef sigev_notify_thread_id  // glibc's <signal.h> doesn't name the member, musl's does
#define sigev_notify_thread_id _sigev_un._tid
#endif

#ifdef __GLIBC__
#include <execinfo.h>
#include <malloc.h>
// initial-exec: a fixed offset in the thread's static TLS, no __tls_get_addr. The library is dlopen'ed, so this takes
// bytes of glibc's static TLS surplus.
#define X86SIM_TLS_IE __attribute__((tls_model("initial-exec")))
#else
#include <stddef.h>
#include <unwind.h>
// musl has no surplus and refuses to dlopen a library with initial-exec TLS of its own. Its __tls_get_addr never
// allocates (dlopen sets up every thread's block), so the default model is as safe in a signal handler.
#define X86SIM_TLS_IE

// backtrace() with the unwinder of libgcc, which is linked in
inline int backtrace(void **frames, int size) {
    struct State { void **frames; int n, size; } s{frames, 0, size};
    _Unwind_Backtrace([](_Unwind_Context *c, void *p) {
        auto *s = (State *)p;
        if (s->n >= s->size) return _URC_END_OF_STACK;
        if (void *ip = (void *)_Unwind_GetIP(c)) s->frames[s->n++] = ip;
        return _URC_NO_REASON;
    }, &s);
    return s.n;
}

// malloc's own figures, for log lines only: musl keeps none
struct mallinfo2 { size_t arena, hblks, hblkhd, uordblks, fordblks; };
inline struct mallinfo2 mallinfo2() { return {}; }
#endif
