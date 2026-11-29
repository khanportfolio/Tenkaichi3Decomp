/*
 * (29 Nov 2026) Stall recorder, for "the fps is not constant" on the user's laptop: in real play one tick in about
 * thirty took 50 to 190 ms, every second, while the same fight run by the background tests did not. To see where,
 * a watcher thread looks at the game's thread and the render thread every 2 ms; when one of them is still busy with
 * its tick (its list) past 40 ms (render: 60 ms), the thread is stopped for a moment, its call stack taken, and it
 * is let go again. Afterwards the addresses are written to the log as "stall:" lines with their module and offset
 * (the program's own addresses are looked up in its symbols with tools\pesym.py). On with BT3_STALL_LOG=1 or
 * BT3_GS_VERBOSE; otherwise nothing runs. Windows only.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void Stall_Mark(int which, int busy);

#ifdef _WIN32
#include <windows.h>

#define STALL_DEPTH 16

static struct {
    HANDLE thread;
    volatile LONG64 since; /* QueryPerformanceCounter ticks when the tick began; 0 = not busy */
    volatile LONG tick;    /* counts ticks, so each is sampled on its own */
} sWatch[2];
static LONG64 sFreq;
static int sOn = -1;

static LONG64 qpc(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

static void stall_report(int which, double ms, const DWORD64 *rip, int n) {
    char line[1400];
    int len = snprintf(line, sizeof(line), "stall: %s thread busy %.0f ms in this tick:", which ? "render" : "game", ms);
    for (int i = 0; i < n && len < (int)sizeof(line) - 80; i++) {
        HMODULE m = NULL;
        char name[MAX_PATH] = "?";
        const char *base = name;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(uintptr_t)rip[i], &m) &&
            GetModuleFileNameA(m, name, sizeof(name)) != 0) {
            for (const char *p = name; *p; p++) {
                if (*p == '\\' || *p == '/') {
                    base = p + 1;
                }
            }
        }
        len += snprintf(line + len, sizeof(line) - (size_t)len, " %s+%llx", base,
                        (unsigned long long)(rip[i] - (DWORD64)(uintptr_t)m));
    }
    fprintf(stderr, "%s\n", line);
}

/* The thread's stack while it is stopped: no locks taken here (it may hold the C library's or the loader's). */
static int stall_sample(HANDLE h, DWORD64 *rip) {
    CONTEXT ctx;
    int n = 0;
    if (SuspendThread(h) == (DWORD)-1) {
        return 0;
    }
    ctx.ContextFlags = CONTEXT_FULL;
    if (GetThreadContext(h, &ctx)) {
        for (n = 0; n < STALL_DEPTH && ctx.Rip != 0; n++) {
            DWORD64 imageBase = 0;
            PRUNTIME_FUNCTION fn;
            rip[n] = ctx.Rip;
            fn = RtlLookupFunctionEntry(ctx.Rip, &imageBase, NULL);
            if (fn != NULL) {
                PVOID handlerData;
                DWORD64 establisher;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, ctx.Rip, fn, &ctx, &handlerData, &establisher, NULL);
            } else { /* a leaf function: the return address is at the top of the stack */
                if (ctx.Rsp == 0 || IsBadReadPtr((const void *)(uintptr_t)ctx.Rsp, 8)) {
                    n++;
                    break;
                }
                ctx.Rip = *(const DWORD64 *)(uintptr_t)ctx.Rsp;
                ctx.Rsp += 8;
            }
        }
    }
    ResumeThread(h);
    return n;
}

static DWORD WINAPI stall_watch(LPVOID arg) {
    LONG lastTick[2] = {-1, -1};
    double nextAt[2] = {0, 0};
    unsigned loops = 0;
    (void)arg;
    for (;;) {
        Sleep(2);
        if (++loops % 2500 == 0) {
            /* about every 5 s: the buffered log (plat_mem.c) out to its file in one write. The game can end without
               the C library's end of program (its quit), which left the whole log of a play unwritten. */
            fflush(stderr);
        }
        for (int w = 0; w < 2; w++) {
            LONG64 since = sWatch[w].since;
            LONG tick = sWatch[w].tick;
            double ms, limit = w ? 60.0 : 40.0;
            DWORD64 rip[STALL_DEPTH];
            int n;
            if (since == 0 || sWatch[w].thread == NULL) {
                continue;
            }
            if (tick != lastTick[w]) {
                lastTick[w] = tick;
                nextAt[w] = limit;
            }
            ms = (double)(qpc() - since) * 1000.0 / (double)sFreq;
            if (ms < nextAt[w] || nextAt[w] > limit + 60.0) { /* (at most three samples a tick: 40, 60, 80 ms...) */
                continue;
            }
            nextAt[w] += 20.0;
            n = stall_sample(sWatch[w].thread, rip);
            if (sWatch[w].since == since && n > 0) { /* (still the same tick when it was stopped) */
                stall_report(w, ms, rip, n);
            }
        }
    }
    return 0;
}

/* which: 0 the game's thread (busy from the end of one list's hand-over to the next), 1 the render thread (busy
   while it runs a list). Called by that thread itself. */
void Stall_Mark(int which, int busy) {
    if (sOn < 0) {
        LARGE_INTEGER f;
        sOn = getenv("BT3_STALL_LOG") != NULL ? atoi(getenv("BT3_STALL_LOG")) != 0 : getenv("BT3_GS_VERBOSE") != NULL;
        QueryPerformanceFrequency(&f);
        sFreq = f.QuadPart;
        if (sOn) {
            CreateThread(NULL, 0, stall_watch, NULL, 0, NULL);
            fprintf(stderr, "bt3: stall recorder on (ticks of the game over 40 ms, lists of the render thread over 60 ms)\n");
        }
    }
    if (!sOn || which < 0 || which > 1) {
        return;
    }
    if (sWatch[which].thread == NULL) {
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &sWatch[which].thread,
                        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
    }
    if (busy) {
        InterlockedIncrement(&sWatch[which].tick);
        sWatch[which].since = qpc();
    } else {
        sWatch[which].since = 0;
    }
}
#else
void Stall_Mark(int which, int busy) {
    (void)which;
    (void)busy;
}
#endif
