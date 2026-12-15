/* Process startup, PPC dynamic dispatch and import routing. */
#include <stdio.h>
#include "runtime.h"
#include "images.h"

CPU cpu;          /* legacy 68k register scratch used by the Toolbox trap layer */
PPC ppc;          /* statically recompiled PowerPC CPU state */
uint8_t *mem;
int rt_trace_traps;
int screen_w = 640, screen_h = 480;
bool screen_fixed;

static TrapFn tb_traps[1024];
static TrapFn os_traps[256];

void ppc_import_impl(unsigned idx);

void rt_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    fflush(stderr);
}

void rt_fatal(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "FATAL: ");
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    fprintf(stderr, "  PPC r0=%08X r1=%08X r2=%08X r3=%08X r4=%08X lr=%08X\n",
            ppc.r[0], ppc.r[1], ppc.r[2], ppc.r[3], ppc.r[4], ppc.lr);
    fflush(stderr);
    plat_shutdown();
    exit(3);
}

void rt_fatal_at(uint32_t pc, const char *msg) { rt_fatal("%s at PPC pc %06X", msg, pc); }

typedef struct { char key[64]; } WarnKey;
static WarnKey warned[256];
static int nwarned;
void rt_warn_once(const char *key, const char *fmt, ...) {
    for (int i = 0; i < nwarned; i++)
        if (!strcmp(warned[i].key, key)) return;
    if (nwarned < 256) snprintf(warned[nwarned++].key, 64, "%s", key);
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "warning: ");
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

void ppc_call_code(uint32_t addr) {
    uint32_t off = addr - rt_code_base;
    int lo = 0, hi = rt_function_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (rt_functions[mid].offset == off) {
            rt_functions[mid].fn();
            return;
        }
        if (rt_functions[mid].offset < off) lo = mid + 1; else hi = mid - 1;
    }
    rt_fatal("call to unknown PPC code address %08X", addr);
}

/* Calls through a transition vector pointed to by r12 (the code generator's
 * generic TVector-call helper). */
void ppc_call_tvector(void) {
    uint32_t tv = ppc.r[12];
    if (!tv) rt_fatal("call through null TVector");
    uint32_t target = RD32(tv);
    uint32_t toc = RD32(tv + 4);
    WR32(ppc.r[1] + 20, ppc.r[2]);
    ppc.r[2] = toc;
    ppc_call_code(target);
}

/* Calls a ProcPtr (a transition vector pointer: [code, TOC]) from runtime code. */
uint32_t ppc_call_proc(uint32_t proc) {
    if (!proc) rt_fatal("callback with null ProcPtr");
    uint32_t target = RD32(proc);
    uint32_t toc = RD32(proc + 4);
    uint32_t saved_r2 = ppc.r[2];
    uint32_t saved_lr = ppc.lr;
    ppc.r[2] = toc;
    ppc_call_code(target);
    ppc.r[2] = saved_r2;
    ppc.lr = saved_lr;
    return ppc.r[3];
}

/* Call a PPC ProcPtr (transition vector) with arguments in r3, r4 and r5. */
uint32_t ppc_call_proc_args(uint32_t proc, uint32_t a0, uint32_t a1, uint32_t a2) {
    ppc.r[3] = a0;
    ppc.r[4] = a1;
    ppc.r[5] = a2;
    return ppc_call_proc(proc);
}

/* Legacy callback hook used by the Toolbox runtime modules. */
void call68k(uint32_t addr) {
    ppc_call_proc(addr);
}

void ppc_call_import(unsigned idx) {
    ticks_update();
    if (rt_trace_traps) {
        const char *name = idx < (unsigned)rt_import_count ? rt_import_names[idx] : "?";
        rt_log("import %u %s lr=%08X r3=%08X r4=%08X r5=%08X r6=%08X", idx, name, ppc.lr,
               ppc.r[3], ppc.r[4], ppc.r[5], ppc.r[6]);
    }
    ppc_import_impl(idx);
}

void trap_register(uint32_t op, TrapFn fn) {
    if (op & 0x0800) tb_traps[op & 0x3FF] = fn;
    else os_traps[op & 0xFF] = fn;
}

int trap_is_registered(uint32_t op) {
    return (op & 0x0800) ? tb_traps[op & 0x3FF] != NULL : os_traps[op & 0xFF] != NULL;
}

const char *trap_name(unsigned op) {
    (void)op;
    return "?";
}

/* Legacy trap dispatcher (unused by the PPC runtime, kept so shared modules link). */
void TRAP(uint32_t op) {
    if (op & 0x0800) {
        TrapFn fn = tb_traps[op & 0x3FF];
        if (fn) fn(op);
    } else {
        TrapFn fn = os_traps[op & 0xFF];
        if (fn) fn(op);
    }
}

/* ---- Pascal string helpers ------------------------------------------------------- */
void pstr_to_c(uint32_t p, char *out, int max) {
    int n = p ? RD8(p) : 0;
    if (n > max - 1) n = max - 1;
    for (int i = 0; i < n; i++) out[i] = (char)RD8(p + 1 + i);
    out[n] = 0;
}

void c_to_pstr(const char *s, uint32_t p) {
    int n = (int)strlen(s);
    if (n > 255) n = 255;
    WR8(p, n);
    for (int i = 0; i < n; i++) WR8(p + 1 + i, (uint8_t)s[i]);
}

int pstr_eq_ci(uint32_t p, const char *s) {
    int n = RD8(p);
    if (n != (int)strlen(s)) return 0;
    for (int i = 0; i < n; i++) {
        int a = RD8(p + 1 + i), b = (uint8_t)s[i];
        if (a >= 'A' && a <= 'Z') a += 32;
        if (b >= 'A' && b <= 'Z') b += 32;
        if (a != b) return 0;
    }
    return 1;
}

/* ---- SYS area bump allocator ----------------------------------------------------- */
static uint32_t sys_next = LAYOUT_SYS_BASE;
uint32_t sys_alloc(uint32_t size) {
    uint32_t p = sys_next;
    sys_next = (sys_next + size + 15) & ~15u;
    if (sys_next > LAYOUT_SYS_END) rt_fatal("SYS area exhausted");
    memset(mem + p, 0, size);
    return p;
}

/* ---- startup ---------------------------------------------------------------------- */
static void init_lowmem(void) {
    uint32_t a5 = LAYOUT_A5;
    WR32(LM_CurrentA5, a5);
    WR32(LM_CurStackBase, LAYOUT_STACK_TOP);
    WR32(LM_ApplLimit, LAYOUT_HEAP_END);
    WR32(LM_HeapEnd, LAYOUT_HEAP_END);
    WR32(LM_MemTop, LAYOUT_MEM_SIZE);
    WR32(LM_BufPtr, 0);
    WR32(LM_Lo3Bytes, 0x00FFFFFF);
    WR8(LM_CPUFlag, 2);
    WR16(LM_ROM85, 0x3FFF);
    WR8(LM_MMU32Bit, 0);
    WR16(LM_ScrVRes, 72);
    WR16(LM_ScrHRes, 72);
    WR32(LM_ScrnBase, LAYOUT_SCREEN_BASE);
    WR16(LM_MBarHeight, MBAR_H);
    WR8(LM_ResLoad, 1);
    WR16(LM_CurApRefNum, 1);
    WR16(LM_CurMap, 1);
    c_to_pstr("GopherGolf", LM_CurApName);
    c_to_pstr("Finder", LM_FinderName);
    WR16(LM_SysFontFam, 0);
    WR16(LM_SysFontSize, 12);
    WR16(LM_ApFontID, 1);
    WR32(LM_RndSeed, 1);
    WR16(LM_FSFCBLen, 94);
    WR16(LM_SysEvtMask, 0xFFEF);
    WR32(LM_ROMBase, 0x00F80000);
}

void rt_init(bool headless, int scale, const char *script) {
    mem = (uint8_t *)calloc(LAYOUT_PIXELS_END + 64, 1);
    if (!mem) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    memcpy(mem + LAYOUT_CODE_BASE, rt_code_image, GO_CODE_SIZE);
    memcpy(mem + LAYOUT_DATA_BASE, rt_data_image, GO_DATA_SIZE);
    init_lowmem();
    memset(&ppc, 0, sizeof ppc);
    memset(&cpu, 0, sizeof cpu);
    plat_init(headless, scale);
    if (script) {
        script_load(script);
        script_exit_when_done = true;
    }
    mm_init();
    rsrc_init();
    traps_register_all();
    cpu.a[5] = LAYOUT_A5;
    cpu.a[7] = LAYOUT_A5 - 0x1000;
    ppc.r[1] = LAYOUT_STACK_TOP;
    ppc.r[2] = rt_toc_base;
}

int rt_main(int argc, char **argv) {
    plat_attach_console();
    bool headless = false;
    int scale = 2;
    const char *script = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--headless")) headless = true;
        else if (!strcmp(argv[i], "--trace-traps")) rt_trace_traps = 1;
        else if (!strcmp(argv[i], "--trace-all")) rt_trace_traps = 2;
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--data-dir") && i + 1 < argc) plat_set_data_dir(argv[++i]);
        else if (!strcmp(argv[i], "--screen") && i + 1 < argc) {
            if (sscanf(argv[++i], "%dx%d", &screen_w, &screen_h) != 2 || screen_w < 640 || screen_h < 480) {
                fprintf(stderr, "--screen needs WIDTHxHEIGHT, at least 640x480\n");
                return 2;
            }
            screen_fixed = true;
        }
    }
    rt_init(headless, scale, script);
    ppc_call_code(rt_entry_point);
    plat_shutdown();
    return 0;
}

void traps_register_all(void) {
    os_register();
    mmtraps_register();
    rsrc_register();
    qd_register();
    text_register();
    wm_register();
    menu_register();
    event_register();
    dialog_register();
    ctl_register();
    te_register();
    list_register();
    sound_register();
    file_register();
    sane_register();
    misc_register();
}

/* No-emulation polling hook: runtime traps pump events where needed. */
int rt_poll_counter = 4096;
uint32_t rt_poll_pc;
void rt_poll(void) {}
