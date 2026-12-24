/* TYPED_TEST: which component goes where, and which descriptor or instruction field decides it, for
 * typed (MTBUF) and untyped (MUBUF) formatted buffer loads and stores, vertex fetch and images.
 * Results: ShadCube4 typed.log in the trace log's folder (the first of trace_init's folders that
 * takes a file).
 *
 * A case is one point-list draw of 4 vertices (32 in H); every vertex is outside the clip volume.
 * typed_vs_load reads the V# of the case three times: "fetch" through a fetch shader, "typed" with
 * its own tbuffer_load_format, "untyped" with its own buffer_load_format. Registers start as
 * 0xA5A5A5A5. One letter per component:
 *   X Y Z W  the value of that component of the format (for its own components as the case's
 *            baseline read them: buffer_load_format, V# of the format, DST_SEL X Y Z W)
 *   0        zero        1  1.0 as a float        i  integer 1        .  register not written
 *   ?        anything else (raw values follow)    !  not the same letter for every vertex
 *
 * Steps (one state entry each):
 *   L_<format>   typed loads, one tbuffer format. V#s: SAME (the instruction's format, DST_SEL
 *                XYZW), S0000 / S1111 / SWZYX / SX123 (DST_SEL constants 0; 1; reversed; X and the
 *                selectors 1, 2, 3), INVALID (word 3 0x20000000: format 0, DST_SEL 0, MTYPE 4),
 *                OTHER (8_8_8_8 UNORM), FMT0 (format 0, DST_SEL XYZW), MTYPE4 (SAME with MTYPE 4).
 *                Models: MANUAL (Sea Islands ISA, table 8.4: DST_SEL identity, X000 / XY00 /
 *                XYZ0 / XYZW) and REPEAT (component c is c modulo the format's component count, as
 *                buffer_load_format does). The untyped column is the DST_SEL control.
 *   N            tbuffer_load_format_x / xy / xyz / xyzw: registers past the count stay unwritten
 *   M            fetch shaders with v_mov_b32 v7, 1.0 before and after the load
 *   O            vertex index past NUM_RECORDS, per DST_SEL
 *   I            instruction offsets 16, 256 and 0xFF0 (past the stride), and past NUM_RECORDS
 *   R            buffer_load_dword / buffer_store_dword next to tbuffer ones, V#s as in L
 *   A_<format>   V# base 1..3 bytes past a dword
 *   S_<format>   tbuffer_store_format and buffer_store_format, 1..4 components, per DST_SEL.
 *                Memory starts as 0xCC. Letters per stored element: the source component; c = 0xCC.
 *   G_<format>   image_load, image_sample_lz and image_gather4_lz (one DMASK bit each), per DST_SEL
 *   T_<format>   image_store with DMASK 1, 3 and 15, per DST_SEL (memory and letters as in S)
 *   GH_<format>  image_load of one set bit walked through a 16-bit or 32-bit texel
 *   H_<format>   buffer loads of one set bit walked through a dword: the packed formats' layout
 *   Z_0, Z_15    tbuffer data format 0 and 15 with a valid V# (32_32_32_32 FLOAT)
 *   LX_*         L for the number formats the format tables leave out (not judged)
 *   NZ           V# format 0 with number format 6
 *   SX, HX       S (UINT) and H (UINT, SNORM) of 10_11_11 and 11_11_10
 *   the rest     typed_edge.h, and typed_probe.h: the only steps run while TYPED_ALL is 0
 *
 * After a crash or a GPU hang close the app and launch it again: the step that was running is
 * logged and skipped. A new TYPED_BUILD starts over; a finished run repeats after typed.state is
 * deleted. shadPS4 needs the buffer and linear image readbacks (the CPU reads GPU results). */
#include "vs_typed.h"

#define TYPED_BUILD "typed-4"
#define TYPED_ALL 0                      /* 0: only the steps of typed_probe.h, 1: every step */
#define TYPED_FIRST (TYPED_ALL ? 0 : 125) /* TYPED_PROBE */
#define TYPED_TIMEOUT_US 2000000u
#define TYPED_DCB_DW 0x8000u
#define TYPED_LOG_BUF 0x10000u
#define TYPED_UNWRITTEN 0xA5A5A5A5u
#define TYPED_UNSTORED 0xCCCCCCCCu
#define TYPED_CODE_SLOT 0x200u
#define TYPED_CODE_SLOTS 2048u
#define TYPED_DRAWS 320u
#define TYPED_TAB_DW 64u
#define TYPED_OUT_DW 512u

/* ---- log ---- */
static int g_typed_fd = -1;
static char g_typed_buf[TYPED_LOG_BUF];
static unsigned g_typed_len;
static void typed_flush(void) {
    if (g_typed_fd >= 0 && g_typed_len) {
        sceKernelWrite(g_typed_fd, g_typed_buf, g_typed_len);
        sceKernelFsync(g_typed_fd);
    }
    g_typed_len = 0;
}
static void typed_s(const char* s) {
    while (*s) {
        if (g_typed_len >= TYPED_LOG_BUF - 1)
            typed_flush();
        g_typed_buf[g_typed_len++] = *s++;
    }
}
static void typed_u(unsigned long long v) {
    char t[24];
    t[lg_u64(t, v)] = 0;
    typed_s(t);
}
static void typed_x(uint32_t v) {
    static const char h[] = "0123456789abcdef";
    char t[9];
    for (int i = 0; i < 8; i++)
        t[i] = h[(v >> (28 - 4 * i)) & 0xf];
    t[8] = 0;
    typed_s(t);
}
static void typed_raw(const uint32_t* v, int n) {
    for (int i = 0; i < n; i++) {
        typed_s(" ");
        typed_x(v[i]);
    }
}
static void typed_c(char c) {
    char t[2] = {c, 0};
    typed_s(t);
}

/* ---- files and state ---- */
struct TypedState {
    char build[32];
    int32_t next, inflight;
    uint32_t judged, manual, repeat; /* typed and fetched results with past-format components */
};
static struct TypedState g_typed_st;
static char g_typed_log_path[96], g_typed_state_path[96];
static void typed_join(char* out, const char* dir, const char* name) {
    int n = 0;
    while (*dir && n < 94)
        out[n++] = *dir++;
    while (*name && n < 95)
        out[n++] = *name++;
    out[n] = 0;
}
static int typed_paths(void) {
    static const char* const dirs[] = {"/user/data/ShadCube4/", DATA_DIR_NEW, DATA_DIR_OLD, "",
                                       "/mnt/sandbox/SHAD00004/data/"};
    for (int i = 0; i < (int)(sizeof(dirs) / sizeof(dirs[0])); i++) {
        char probe[96];
        typed_join(probe, dirs[i], "typed.dir");
        int fd = sceKernelOpen(probe, 0x601, 0x1FF);
        if (fd < 0)
            continue;
        sceKernelClose(fd);
        typed_join(g_typed_log_path, dirs[i], "ShadCube4 typed.log");
        typed_join(g_typed_state_path, dirs[i], "typed.state");
        return 1;
    }
    return 0;
}
static void typed_state_save(void) {
    int fd = sceKernelOpen(g_typed_state_path, 0x601, 0x1FF);
    if (fd < 0)
        return;
    sceKernelWrite(fd, &g_typed_st, sizeof(g_typed_st));
    sceKernelFsync(fd);
    sceKernelClose(fd);
}
static void typed_state_load(void) {
    struct TypedState* st = &g_typed_st;
    my_memset(st, 0, sizeof(*st));
    int fd = sceKernelOpen(g_typed_state_path, 0, 0);
    long n = -1;
    if (fd >= 0) {
        n = sceKernelRead(fd, st, sizeof(*st));
        sceKernelClose(fd);
    }
    int same = n == (long)sizeof(*st);
    for (unsigned i = 0; same && i < sizeof(TYPED_BUILD); i++)
        same = st->build[i] == TYPED_BUILD[i];
    if (!same) {
        my_memset(st, 0, sizeof(*st));
        my_memcpy(st->build, TYPED_BUILD, sizeof(TYPED_BUILD));
        st->inflight = -1;
        st->next = TYPED_FIRST;
    }
}

/* ---- GPU memory ---- */
struct TypedContext {
    uint32_t* dcb;
    volatile uint32_t* fence;
    uint32_t fv;
    uint8_t* code; /* TYPED_CODE_SLOTS slots, never reused: every shader variant has its own */
    uint32_t slot;
    uint32_t hash;  /* the next shader's: step in bits 8.., number within the step below */
    uint32_t* tab;  /* TYPED_TAB_DW dwords per draw */
    uint32_t* out;  /* TYPED_OUT_DW dwords per draw */
    uint8_t* data;  /* source bytes */
    uint32_t* walk; /* dword k has bit k set */
    uint32_t* src;  /* store sources: 4 dwords per vertex, UINT at 0, FLOAT at 64 */
    uint8_t* image;
    void* ps;
    void* rt; /* 256 x 128 RGBA8, never drawn to */
    struct PM4Builder b;
    int draws;
};
static struct TypedContext g_typed;

static const uint8_t k_typed_data[] = {
    0x25, 0x4B, 0x63, 0x17, 0x39, 0x5E, 0x71, 0x2C, 0x53, 0x1D, 0x47, 0x36, 0x6A, 0x0E, 0x29, 0x5B,
    0x31, 0x67, 0x12, 0x4D, 0x74, 0x23, 0x58, 0x3F, 0x1A, 0x6D, 0x35, 0x62, 0x49, 0x2F, 0x7B, 0x14};

static void* typed_alloc(unsigned long size, unsigned long align) {
    return gpu_alloc_typed(size, align, MEM_TYPE_ONION);
}
static int typed_init(struct TypedContext* c) {
    my_memset(c, 0, sizeof(*c));
    c->dcb = (uint32_t*)typed_alloc(TYPED_DCB_DW * 4, 0x4000);
    c->fence = (volatile uint32_t*)typed_alloc(0x1000, 0x1000);
    c->code = (uint8_t*)typed_alloc(TYPED_CODE_SLOT * TYPED_CODE_SLOTS, 0x1000);
    c->tab = (uint32_t*)typed_alloc(TYPED_DRAWS * TYPED_TAB_DW * 4, 0x1000);
    c->out = (uint32_t*)typed_alloc(TYPED_DRAWS * TYPED_OUT_DW * 4, 0x10000);
    c->data = (uint8_t*)typed_alloc(0x4000, 0x1000);
    c->walk = (uint32_t*)typed_alloc(0x1000, 0x1000);
    c->src = (uint32_t*)typed_alloc(0x1000, 0x1000);
    c->image = (uint8_t*)typed_alloc(0x10000, 0x10000);
    c->ps = typed_alloc(sizeof(typed_ps_bin), 0x1000);
    c->rt = typed_alloc(256 * 128 * 4, 0x10000);
    if (!(c->dcb && c->fence && c->code && c->tab && c->out && c->data && c->walk && c->src &&
          c->image && c->ps && c->rt))
        return 0;
    for (int i = 0; i < 0x4000; i++)
        c->data[i] = (uint8_t)(k_typed_data[i & 31] + (i >> 5) * 3);
    for (int k = 0; k < 4; k++) {
        /* the 2-bit components of 10_10_10_2 and 2_10_10_10: 2, neither 0 nor 1 */
        c->data[k * 20] = (uint8_t)((c->data[k * 20] & ~3) | 2);
        c->data[k * 20 + 3] = (uint8_t)((c->data[k * 20 + 3] & 0x3F) | 0x80);
    }
    c->data[62] = 0x7C; /* no NaN in 10_11_11 FLOAT */
    for (int i = 0; i < 32; i++)
        c->walk[i] = 1u << i;
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 4; i++) {
            float f = 0.35f + 0.15f * (float)i + 0.01f * (float)k;
            c->src[k * 4 + i] = 0x11u * (uint32_t)(i + 1) + (uint32_t)k;
            my_memcpy(&c->src[64 + k * 4 + i], &f, 4);
        }
    my_memcpy(c->ps, typed_ps_bin, sizeof(typed_ps_bin));
    c->fence[0] = c->fence[1] = 0;
    return 1;
}

/* A copy of a template in its own slot, with its own hash; at / dw: the dword to replace. */
static uint32_t* typed_code(struct TypedContext* c, const uint32_t* bin, uint32_t size,
                            int hash_at) {
    uint32_t* p = (uint32_t*)(c->code + TYPED_CODE_SLOT * c->slot);
    my_memcpy(p, bin, size);
    if (hash_at >= 0)
        p[hash_at] = c->hash++;
    if (c->slot < TYPED_CODE_SLOTS - 1)
        c->slot++;
    return p;
}
/* tbuffer_load_format (store: op + 4) / buffer_load_format of n components, first dword. */
static uint32_t typed_mtbuf(uint32_t dfmt, uint32_t nfmt, uint32_t n, uint32_t store,
                            uint32_t ofs) {
    return 0xE8002000u | (nfmt << 23) | (dfmt << 19) | ((store * 4 + n - 1) << 16) | ofs;
}
static uint32_t typed_mubuf(uint32_t n, uint32_t store, uint32_t ofs) {
    return 0xE0002000u | ((store * 4 + n - 1) << 18) | ofs;
}
#define TYPED_V4_S8 0x80020400u   /* v4.., v0, s[8:11], 0 */
#define TYPED_V7_ONE 0x7E0E02F2u  /* v_mov_b32 v7, 1.0 */
#define TYPED_WAIT_VM 0xBF8C0F70u /* s_waitcnt vmcnt(0) */
enum { TYPED_FS_PLAIN, TYPED_FS_AFTER, TYPED_FS_AFTER_WAIT, TYPED_FS_BEFORE };
static uint32_t* typed_fetch_code(struct TypedContext* c, uint32_t load, int kind) {
    uint32_t f[16];
    int n = 0;
    f[n++] = 0xC0840300; /* s_load_dwordx4 s[8:11], s[2:3], 0 */
    f[n++] = 0xBF8C007F; /* s_waitcnt lgkmcnt(0) */
    if (kind == TYPED_FS_BEFORE)
        f[n++] = TYPED_V7_ONE;
    f[n++] = load;
    f[n++] = TYPED_V4_S8;
    if (kind == TYPED_FS_AFTER_WAIT)
        f[n++] = TYPED_WAIT_VM;
    if (kind == TYPED_FS_AFTER || kind == TYPED_FS_AFTER_WAIT)
        f[n++] = TYPED_V7_ONE;
    f[n++] = 0xBF8C0000; /* s_waitcnt 0 */
    f[n++] = 0xBE802000; /* s_setpc_b64 s[0:1] */
    return typed_code(c, f, (uint32_t)n * 4, -1);
}

/* ---- descriptors ---- */
#define TYPED_SEL(x, y, z, w) ((uint32_t)(x) | ((y) << 3) | ((z) << 6) | ((w) << 9))
#define TYPED_XYZW TYPED_SEL(4, 5, 6, 7)
static uint32_t typed_word3(uint32_t sel, uint32_t dfmt, uint32_t nfmt) {
    return sel | (nfmt << 12) | (dfmt << 15);
}
static void typed_vsharp(uint32_t* v, const void* base, uint32_t stride, uint32_t records,
                         uint32_t word3) {
    uint64_t a = (uint64_t)(uintptr_t)base;
    v[0] = (uint32_t)a;
    v[1] = ((uint32_t)(a >> 32) & 0xFFFFu) | (stride << 16);
    v[2] = records;
    v[3] = word3;
}
/* 2D, linear aligned. */
static void typed_tsharp(uint32_t* t, const void* base, uint32_t w, uint32_t h, uint32_t sel,
                         uint32_t dfmt, uint32_t nfmt) {
    uint64_t a = (uint64_t)(uintptr_t)base;
    my_memset(t, 0, 32);
    t[0] = (uint32_t)(a >> 8);
    t[1] = (uint32_t)(a >> 40) | (dfmt << 20) | (nfmt << 26);
    t[2] = (w - 1) | ((h - 1) << 14);
    t[3] = sel | (8u << 20) | (9u << 28);
    t[4] = (w - 1) << 13;
}

/* ---- draws ---- */
static void typed_eop(struct PM4Builder* b, volatile uint32_t* addr, uint32_t v) {
    uint64_t a = (uint64_t)(uintptr_t)addr;
    pm4_emit(b, pm4_type3(PM4_EVENT_WRITE_EOP, 5));
    pm4_emit(b, 0x14u | (5u << 8)); /* CACHE_FLUSH_AND_INV_TS, EVENT_INDEX 5 */
    pm4_emit(b, (uint32_t)(a & 0xFFFFFFFCu));
    pm4_emit(b, ((uint32_t)(a >> 32) & 0xFFFFu) | (1u << 29));
    pm4_emit(b, v);
    pm4_emit(b, 0);
}
static void typed_begin(struct TypedContext* c) {
    struct PM4Builder* b = &c->b;
    c->draws = 0;
    for (uint32_t i = 0; i < TYPED_DRAWS * TYPED_OUT_DW; i++)
        c->out[i] = TYPED_UNWRITTEN;
    pm4_init(b, c->dcb, TYPED_DCB_DW);
    int w = sceGnmDrawInitDefaultHardwareState350(b->buf + b->off, b->cap - b->off);
    if (w > 0)
        b->off += (uint32_t)w;
    pm4_acquire_mem(b, COHER_SH_ICACHE_ENA | COHER_SH_KCACHE_ENA | COHER_TCL1_ACTION_ENA |
                           COHER_TC_ACTION_ENA);
    pm4_context_control(b);
    pm4_set_context_reg(b, CTX_VGT_GS_ONCHIP_CNTL, VGT_GS_ONCHIP_CNTL_SAFE);
    {
        float vp[6] = {128.0f, 128.0f, -64.0f, 64.0f, 1.0f, 0.0f};
        uint32_t r[6], z[2] = {0x00000000u, 0x3F800000u}, sc[2] = {0, 256u | (128u << 16)};
        my_memcpy(r, vp, 24);
        pm4_set_context_regs(b, CTX_VIEWPORT0, r, 6);
        pm4_set_context_regs(b, CTX_VIEWPORT_ZMIN0, z, 2);
        pm4_set_context_regs(b, CTX_SCREEN_SCISSOR, sc, 2);
        pm4_set_context_regs(b, CTX_WINDOW_SCISSOR, sc, 2);
        pm4_set_context_regs(b, CTX_GENERIC_SCISSOR, sc, 2);
    }
    pm4_set_context_reg(b, CTX_WINDOW_OFFSET, 0);
    pm4_set_context_reg(b, CTX_SPI_BARYC_CNTL, 0);
    pm4_set_context_reg(b, CTX_INDEX_OFFSET, 0);
    pm4_set_context_reg(b, CTX_PS_INPUT_CNTL_0, 0);
    pm4_set_context_reg(b, CTX_VS_OUTPUT_CONFIG, 0);
    pm4_set_context_reg(b, CTX_PS_INPUT_ENA, 2);
    pm4_set_context_reg(b, CTX_PS_INPUT_ADDR, 2);
    pm4_set_context_reg(b, CTX_NUM_INTERP, 1);
    pm4_set_context_reg(b, CTX_SHADER_POS_FORMAT, 4);
    pm4_set_context_reg(b, CTX_COLOR_CONTROL, 0x00CC0010u);
    pm4_set_context_reg(b, CTX_CLIPPER_CONTROL, 1u << 19);
    pm4_set_context_reg(b, CTX_VIEWPORT_CONTROL, 0x43Fu);
    pm4_set_context_reg(b, CTX_VS_OUTPUT_CONTROL, 0);
    pm4_set_context_reg(b, CTX_POLYGON_CONTROL, 0);
    pm4_set_context_reg(b, CTX_DEPTH_CONTROL, 0);
    pm4_set_context_reg(b, CTX_DB_Z_INFO, 0);
    pm4_set_context_reg(b, CTX_Z_EXPORT_FORMAT, 0);
    pm4_set_context_reg(b, CTX_COLOR_EXPORT_FORMAT, 9);
    pm4_set_context_reg(b, CTX_COLOR_TARGET_MASK, 0xF);
    pm4_set_context_reg(b, CTX_COLOR_SHADER_MASK, 0xF);
    pm4_set_context_reg(b, CTX_BLEND_CONTROL0, 0);
    pm4_set_context_reg(b, CTX_DB_SHADER_CONTROL, 0);
    emit_msaa_state(b, 1);
    {
        /* linear 8_8_8_8 UNORM, pitch 256 */
        uint32_t cb[14] = {(uint32_t)((uint64_t)(uintptr_t)c->rt >> 8), 256 / 8 - 1,
                           256 * 128 / 64 - 1, 0, (0xAu << 2) | (1u << 7) | (1u << 15)};
        pm4_set_context_regs(b, CTX_CB_COLOR0_BASE, cb, 14);
        pm4_emit(b, 0xC0001000u);
        pm4_emit(b, 256u | (128u << 16));
    }
    pm4_set_uconfig_reg(b, UCFG_NUM_INSTANCES, 1);
    pm4_set_uconfig_reg(b, UCFG_PRIMITIVE_TYPE, 1); /* point list */
    {
        uint64_t a = (uint64_t)(uintptr_t)c->ps;
        uint32_t r[4] = {(uint32_t)(a >> 8), (uint32_t)(a >> 40), TYPED_PS_RSRC1, 0};
        pm4_set_sh_regs(b, SH_PS_PGM_LO, r, 4);
    }
}
static uint32_t* typed_tab(struct TypedContext* c, int d) {
    return c->tab + (uint32_t)d * TYPED_TAB_DW;
}
static uint32_t* typed_out(struct TypedContext* c, int d) {
    return c->out + (uint32_t)d * TYPED_OUT_DW;
}
static void typed_draw(struct TypedContext* c, const uint32_t* vs, uint32_t rsrc1, const void* ud0,
                       const void* ud1, uint32_t vertices) {
    uint64_t a = (uint64_t)(uintptr_t)vs, u0 = (uint64_t)(uintptr_t)ud0,
             u1 = (uint64_t)(uintptr_t)ud1;
    uint32_t r[4] = {(uint32_t)(a >> 8), (uint32_t)(a >> 40), rsrc1, (ud1 ? 4u : 2u) << 1};
    uint32_t ud[4] = {(uint32_t)u0, (uint32_t)(u0 >> 32), (uint32_t)u1, (uint32_t)(u1 >> 32)};
    pm4_set_sh_regs(&c->b, SH_VS_PGM_LO, r, 4);
    pm4_set_sh_regs(&c->b, SH_VS_USER_DATA_0, ud, ud1 ? 4 : 2);
    pm4_draw_index_auto(&c->b, vertices);
    c->draws++;
}
/* Submits and waits: 0 done, -1 fence timeout, -2 not submitted. */
static int typed_end(struct TypedContext* c) {
    struct PM4Builder* b = &c->b;
    pm4_emit(b, pm4_type3(0x46, 1));
    pm4_emit(b, 0x10u | (4u << 8)); /* PS_PARTIAL_FLUSH */
    pm4_emit(b, pm4_type3(0x46, 1));
    pm4_emit(b, 0xFu | (4u << 8)); /* VS_PARTIAL_FLUSH */
    pm4_acquire_mem(b, COHER_TC_ACTION_ENA | COHER_TCL1_ACTION_ENA | COHER_CB_ACTION_ENA |
                           COHER_DB_ACTION_ENA | COHER_CB_DEST_BASE_ENA | (1u << 14));
    c->fv++;
    /* GFX7 needs two EOPs for all engines to be idle. */
    typed_eop(b, c->fence + 1, c->fv);
    typed_eop(b, c->fence, c->fv);
    if (b->overflow || c->draws > (int)TYPED_DRAWS || c->slot >= TYPED_CODE_SLOTS - 1)
        return -2;
    uint32_t sz = b->off * 4;
    void* a[1] = {c->dcb};
    if (sceGnmSubmitCommandBuffers(1, a, &sz, 0, 0) != 0)
        return -2;
    sceGnmSubmitDone();
    uint64_t t0 = sceKernelGetProcessTime();
    while (*c->fence < c->fv) {
        if (sceKernelGetProcessTime() - t0 > TYPED_TIMEOUT_US)
            return -1;
        sceKernelUsleep(100);
    }
    return 0;
}

/* ---- formats ---- */
static const struct {
    uint8_t dfmt, comps, main, extra; /* number formats, one bit each */
    const char* name;
} k_typed_fmt[] = {
    {1, 1, 0x3F, 0x40, "8"},          {2, 1, 0xBF, 0x40, "16"},
    {3, 2, 0x3F, 0x40, "8_8"},        {4, 1, 0xB0, 0x4F, "32"},
    {5, 2, 0xBF, 0x40, "16_16"},      {6, 3, 0x80, 0x7F, "10_11_11"},
    {7, 3, 0x80, 0x7F, "11_11_10"},   {8, 4, 0x3F, 0x40, "10_10_10_2"},
    {9, 4, 0x3F, 0x40, "2_10_10_10"}, {10, 4, 0x3F, 0x40, "8_8_8_8"},
    {11, 2, 0xB0, 0x4F, "32_32"},     {12, 4, 0xBF, 0x40, "16_16_16_16"},
    {13, 3, 0xB0, 0x4F, "32_32_32"},  {14, 4, 0xB0, 0x4F, "32_32_32_32"},
};
#define TYPED_NFMT ((int)(sizeof(k_typed_fmt) / sizeof(k_typed_fmt[0])))
static const char* const k_typed_num[8] = {"UNORM", "SNORM", "USCALED",  "SSCALED",
                                           "UINT",  "SINT",  "SNORM_NZ", "FLOAT"};
static const char k_typed_xyzw[5] = "XYZW";

/* One letter for v; comp: the values of the format's own components. */
static char typed_letter(uint32_t v, const uint32_t* comp, int n) {
    if (v == TYPED_UNWRITTEN)
        return '.';
    for (int i = 0; i < n; i++)
        if (v == comp[i])
            return k_typed_xyzw[i];
    return v == 0 ? '0' : v == 0x3F800000u ? '1' : v == 1 ? 'i' : '?';
}
/* The letters of four components over nv vertices; v and comp step by the given dwords. */
static int typed_letters(char* t, const uint32_t* v, int step, const uint32_t* comp, int comp_step,
                         int n, int nv) {
    int odd = 0;
    for (int i = 0; i < 4; i++) {
        t[i] = typed_letter(v[i], comp, n);
        for (int k = 1; k < nv; k++)
            if (typed_letter(v[k * step + i], comp + k * comp_step, n) != t[i])
                t[i] = '!';
        odd |= t[i] == '?' || t[i] == '!';
    }
    t[4] = 0;
    return odd;
}
/* Counts a typed result with past-format components against the two models. */
static void typed_judge(const char* t, int comps) {
    int m = 1, r = 1;
    for (int i = 0; i < 4; i++) {
        m &= t[i] == (i < comps ? k_typed_xyzw[i] : '0');
        r &= t[i] == k_typed_xyzw[i % comps];
    }
    typed_s(m && r ? "=" : m ? "m" : r ? "r" : "*");
    if (comps == 4)
        return;
    g_typed_st.judged++;
    g_typed_st.manual += (uint32_t)m;
    g_typed_st.repeat += (uint32_t)r;
}

/* ---- L, LX, NZ ---- */
#define TYPED_STRIDE 20u
#define TYPED_NVS 9
#define TYPED_MTYPE4 0x20000000u /* V# MTYPE (word 3 bits 27..29) 4, as in 0x20000000 */
static const struct {
    const char* name;
    uint32_t sel;
    int kind; /* 0 the instruction's format, 1 word 3 0x20000000, 2 8_8_8_8 UNORM, 3 format 0 / 6,
                 4 format 0 / 0, 5 the instruction's format, MTYPE 4 */
} k_typed_vs[TYPED_NVS + 1] = {
    {"SAME   ", TYPED_XYZW, 0},
    {"S0000  ", TYPED_SEL(0, 0, 0, 0), 0},
    {"S1111  ", TYPED_SEL(1, 1, 1, 1), 0},
    {"SWZYX  ", TYPED_SEL(7, 6, 5, 4), 0},
    {"SX123  ", TYPED_SEL(4, 1, 2, 3), 0},
    {"INVALID", 0, 1},
    {"OTHER  ", TYPED_XYZW, 2},
    {"FMT0   ", TYPED_XYZW, 4},
    {"MTYPE4 ", TYPED_XYZW, 5},
    {"FMT0_N6", TYPED_XYZW, 3},
};
static uint32_t typed_vs_word3(int k, uint32_t dfmt, uint32_t nfmt) {
    switch (k_typed_vs[k].kind) {
    case 0:
        return typed_word3(k_typed_vs[k].sel, dfmt, nfmt);
    case 1:
        return 0x20000000u;
    case 2:
        return typed_word3(k_typed_vs[k].sel, 10, 0);
    case 4:
        return typed_word3(k_typed_vs[k].sel, 0, 0);
    case 5:
        return typed_word3(k_typed_vs[k].sel, dfmt, nfmt) | TYPED_MTYPE4;
    }
    return typed_word3(k_typed_vs[k].sel, 0, 6);
}
struct TypedVs {
    uint32_t *vs, *fetch;
};
static int g_typed_mubuf_fetch; /* the next typed_load_step fetches with buffer_load_format */
static struct TypedVs typed_load_code(struct TypedContext* c, uint32_t typed, uint32_t untyped,
                                      uint32_t fetch, int kind) {
    struct TypedVs r;
    r.vs = typed_code(c, typed_vs_load_bin, sizeof(typed_vs_load_bin), TYPED_VS_LOAD_AT_HASH);
    r.vs[TYPED_VS_LOAD_AT_TYPED] = typed;
    r.vs[TYPED_VS_LOAD_AT_UNTYPED] = untyped;
    r.fetch = typed_fetch_code(c, fetch, kind);
    return r;
}
static void typed_load_draw(struct TypedContext* c, struct TypedVs v, const void* base,
                            uint32_t stride, uint32_t records, uint32_t word3, uint32_t vertices) {
    uint32_t* t = typed_tab(c, c->draws);
    typed_vsharp(t, base, stride, records, word3);
    typed_vsharp(t + 4, typed_out(c, c->draws), 0, TYPED_OUT_DW * 4, typed_word3(TYPED_XYZW, 4, 4));
    typed_draw(c, v.vs, TYPED_VS_LOAD_RSRC1, v.fetch, t, vertices);
}
/* The three results of a draw: letters, the mark of the models when judged, raw values if odd. */
static void typed_load_report(const uint32_t* o, const uint32_t* base, int comps, int judge) {
    static const char* const path[3] = {"  fetch ", "  typed ", "  untyped "};
    int odd = 0;
    char t[5];
    for (int p = 0; p < 3; p++) {
        odd |= typed_letters(t, o + p * 4, 16, base, 16, comps, 4) << p;
        typed_s(path[p]);
        typed_s(t);
        if (judge && p < 2)
            typed_judge(t, comps);
    }
    for (int p = 0; p < 3; p++)
        if (odd >> p & 1) {
            typed_s("  raw");
            typed_s(path[p] + 1);
            typed_raw(o + p * 4, 4);
            typed_letters(t, o + p * 4, 16, base, 16, comps, 4);
            if (t[0] == '!' || t[1] == '!' || t[2] == '!' || t[3] == '!')
                for (int v = 1; v < 4; v++) {
                    typed_s(" /");
                    typed_raw(o + v * 16 + p * 4, 4);
                }
        }
    typed_s("\n");
}
/* The formats in fmts (bits of k_typed_fmt); extra: 0 their main number formats, 1 the extra ones,
   2 both. */
static int typed_load_step(struct TypedContext* c, uint32_t fmts, int extra, int first, int count,
                           int judge) {
    int r = 0, d = 0;
    const int mubuf = g_typed_mubuf_fetch;
    g_typed_mubuf_fetch = 0;
    for (int report = 0; report < 2; report++) {
        if (!report)
            typed_begin(c);
        else if ((r = typed_end(c)) < 0)
            return r;
        for (int f = 0; f < TYPED_NFMT; f++) {
            const uint32_t dfmt = k_typed_fmt[f].dfmt,
                           nfmts = (extra != 1 ? k_typed_fmt[f].main : 0) |
                                   (extra ? k_typed_fmt[f].extra : 0);
            for (uint32_t n = 0; n < 8; n++) {
                if (!(fmts >> f & 1) || !(nfmts >> n & 1))
                    continue;
                if (!report) {
                    const uint32_t load = typed_mtbuf(dfmt, n, 4, 0, 0);
                    struct TypedVs v =
                        typed_load_code(c, load, typed_mubuf(4, 0, 0),
                                        mubuf ? typed_mubuf(4, 0, 0) : load, TYPED_FS_PLAIN);
                    typed_load_draw(c, v, c->data, TYPED_STRIDE, 4, typed_vs_word3(0, dfmt, n), 4);
                    for (int k = first; k < first + count; k++)
                        typed_load_draw(c, v, c->data, TYPED_STRIDE, 4, typed_vs_word3(k, dfmt, n),
                                        4);
                    continue;
                }
                const int comps = k_typed_fmt[f].comps;
                const uint32_t* base = typed_out(c, d++) + 8;
                typed_s(k_typed_fmt[f].name);
                typed_s(" ");
                typed_s(k_typed_num[n]);
                typed_s("  components");
                typed_raw(base, comps);
                typed_s("\n");
                for (int k = first; k < first + count; k++) {
                    typed_s("  ");
                    typed_s(k_typed_vs[k].name);
                    typed_load_report(typed_out(c, d++), base, comps, judge);
                }
            }
        }
    }
    return 0;
}

/* ---- N, M, Z, O, I, A, H ---- */
static int typed_count_step(struct TypedContext* c) {
    static const uint8_t fmt[4] = {3, 10, 12, 9}, num[4] = {7, 7, 7, 0};
    typed_begin(c);
    for (int f = 0; f < 4; f++)
        for (uint32_t n = 1; n <= 4; n++) {
            const uint32_t dfmt = k_typed_fmt[fmt[f]].dfmt;
            const uint32_t load = typed_mtbuf(dfmt, num[f], n, 0, 0);
            typed_load_draw(c, typed_load_code(c, load, typed_mubuf(4, 0, 0), load, TYPED_FS_PLAIN),
                            c->data, TYPED_STRIDE, 4, typed_word3(TYPED_XYZW, dfmt, num[f]), 4);
        }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int d = 0; d < 16; d++) {
        const uint32_t* o = typed_out(c, d);
        typed_s("  ");
        typed_s(k_typed_fmt[fmt[d / 4]].name);
        typed_s(" count ");
        typed_u((unsigned)(d % 4 + 1));
        typed_load_report(o, o + 8, k_typed_fmt[fmt[d / 4]].comps, 0);
    }
    return 0;
}
static const struct {
    const char* name;
    uint8_t typed, count, kind;
} k_typed_mov[] = {
    {"tbuffer xyz, v_mov", 1, 3, TYPED_FS_AFTER},
    {"tbuffer xyzw, wait, v_mov", 1, 4, TYPED_FS_AFTER_WAIT},
    {"tbuffer xyzw, v_mov (no wait)", 1, 4, TYPED_FS_AFTER},
    {"v_mov, tbuffer xyzw", 1, 4, TYPED_FS_BEFORE},
    {"v_mov, tbuffer xyz", 1, 3, TYPED_FS_BEFORE},
    {"buffer xyz, v_mov", 0, 3, TYPED_FS_AFTER},
    {"v_mov, buffer xyzw", 0, 4, TYPED_FS_BEFORE},
};
#define TYPED_NMOV ((int)(sizeof(k_typed_mov) / sizeof(k_typed_mov[0])))
static int typed_mov_step(struct TypedContext* c) {
    static const uint32_t word3[2] = {TYPED_XYZW | (7u << 12) | (11u << 15), 0x20000000u};
    typed_begin(c);
    for (int m = 0; m < TYPED_NMOV; m++) {
        const uint32_t n = k_typed_mov[m].count;
        const uint32_t load =
            k_typed_mov[m].typed ? typed_mtbuf(11, 7, n, 0, 0) : typed_mubuf(n, 0, 0);
        struct TypedVs v = typed_load_code(c, typed_mtbuf(11, 7, 4, 0, 0), typed_mubuf(4, 0, 0),
                                           load, k_typed_mov[m].kind);
        for (int s = 0; s < 2; s++)
            typed_load_draw(c, v, c->data, TYPED_STRIDE, 4, word3[s], 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int d = 0; d < c->draws; d++) {
        typed_s("  ");
        typed_s(k_typed_mov[d / 2].name);
        typed_s(d & 1 ? ", V# INVALID" : ", V# 32_32 FLOAT XYZW");
        typed_load_report(typed_out(c, d), typed_out(c, 0) + 8, 2, 0);
    }
    return 0;
}
/* buffer_load_dword and buffer_store_dword, idxen, next to 32 UINT typed ones. */
static int typed_dword_step(struct TypedContext* c) {
    static const struct {
        const char* name;
        uint32_t word3;
    } v[4] = {{"32 UINT", TYPED_XYZW | (4u << 12) | (4u << 15)},
              {"INVALID", 0x20000000u},
              {"FMT0", TYPED_XYZW},
              {"MTYPE4", TYPED_XYZW | (4u << 12) | (4u << 15) | TYPED_MTYPE4}};
    const uint32_t load = typed_mtbuf(4, 4, 1, 0, 0);
    typed_begin(c);
    struct TypedVs l = typed_load_code(c, load, 0xE0302000u, load, TYPED_FS_PLAIN);
    uint32_t* st =
        typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
    st[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(4, 4, 1, 1, 0);
    st[TYPED_VS_STORE_AT_UNTYPED] = 0xE0702000u;
    for (int i = 0; i < 4; i++) {
        typed_load_draw(c, l, c->data, TYPED_STRIDE, 4, v[i].word3, 4);
        uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
        typed_vsharp(t, o, 16, 4, v[i].word3);
        typed_vsharp(t + 4, o + 64, 16, 4, v[i].word3);
        typed_vsharp(t + 8, c->src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, st, TYPED_VS_STORE_RSRC1, t, 0, 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("data");
    typed_raw((const uint32_t*)c->data, 1);
    typed_s(", store source");
    typed_raw(c->src, 1);
    typed_s("\n");
    for (int i = 0; i < 4; i++) {
        const uint32_t *l0 = typed_out(c, i * 2), *s0 = typed_out(c, i * 2 + 1);
        typed_s("  ");
        typed_s(v[i].name);
        typed_s("  fetch tbuffer");
        typed_raw(l0, 1);
        typed_s("  tbuffer");
        typed_raw(l0 + 4, 1);
        typed_s("  dword");
        typed_raw(l0 + 8, 1);
        typed_s("  stored by tbuffer");
        typed_raw(s0, 1);
        typed_s(", dword");
        typed_raw(s0 + 64, 1);
        typed_s("\n");
    }
    return 0;
}
static int typed_dfmt_step(struct TypedContext* c, uint32_t dfmt) {
    typed_begin(c);
    for (int i = 0; i < 4; i++) {
        const uint32_t load = typed_mtbuf(dfmt, i & 1 ? 7 : 0, 4, 0, 0);
        typed_load_draw(c, typed_load_code(c, load, typed_mubuf(4, 0, 0), load, TYPED_FS_PLAIN),
                        c->data, TYPED_STRIDE, 4,
                        typed_word3(i & 2 ? TYPED_SEL(1, 1, 1, 1) : TYPED_XYZW, 14, 7), 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int d = 0; d < 4; d++) {
        typed_s(d & 1 ? "  nfmt 7" : "  nfmt 0");
        typed_s(d & 2 ? ", V# 32_32_32_32 FLOAT 1111" : ", V# 32_32_32_32 FLOAT XYZW");
        typed_load_report(typed_out(c, d), typed_out(c, 0) + 8, 4, 0);
    }
    return 0;
}
static const struct {
    const char* name;
    uint32_t sel;
} k_typed_sel[] = {
    {"XYZW", TYPED_XYZW},
    {"XYZ1", TYPED_SEL(4, 5, 6, 1)},
    {"1111", TYPED_SEL(1, 1, 1, 1)},
    {"0000", TYPED_SEL(0, 0, 0, 0)},
    {"X123", TYPED_SEL(4, 1, 2, 3)},
};
static int typed_range_step(struct TypedContext* c) {
    static const uint8_t fmt[4] = {10, 9, 9, 9}, num[4] = {7, 0, 4, 6};
    typed_begin(c);
    for (int f = 0; f < 4; f++) {
        const uint32_t dfmt = k_typed_fmt[fmt[f]].dfmt, load = typed_mtbuf(dfmt, num[f], 4, 0, 0);
        struct TypedVs v = typed_load_code(c, load, typed_mubuf(4, 0, 0), load, TYPED_FS_PLAIN);
        for (int s = 0; s < 5; s++)
            for (uint32_t records = 0; records < 3; records += 2)
                typed_load_draw(c, v, c->data, TYPED_STRIDE, records,
                                typed_word3(k_typed_sel[s].sel, dfmt, num[f]), 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("the first vertex past NUM_RECORDS (vertex 0 of 0 records, vertex 2 of 2), raw\n");
    for (int d = 0; d < c->draws; d++) {
        const uint32_t* o = typed_out(c, d) + (d & 1 ? 32 : 0);
        typed_s("  ");
        typed_s(k_typed_fmt[fmt[d / 10]].name);
        typed_s(" ");
        typed_s(k_typed_num[num[d / 10]]);
        typed_s(" ");
        typed_s(k_typed_sel[d % 10 / 2].name);
        typed_s(d & 1 ? " records 2" : " records 0");
        typed_s("  fetch");
        typed_raw(o, 4);
        typed_s("  typed");
        typed_raw(o + 4, 4);
        typed_s("  untyped");
        typed_raw(o + 8, 4);
        typed_s("\n");
    }
    return 0;
}
static int typed_offset_step(struct TypedContext* c) {
    static const uint32_t ofs[4] = {0, 16, 256, 0xFF0};
    typed_begin(c);
    for (int i = 0; i < 8; i++) {
        const uint32_t load =
            i & 1 ? typed_mtbuf(4, 4, 1, 0, ofs[i / 2]) : typed_mubuf(1, 0, ofs[i / 2]);
        struct TypedVs v = typed_load_code(c, typed_mtbuf(4, 4, 1, 0, ofs[i / 2]),
                                           typed_mubuf(1, 0, ofs[i / 2]), load, TYPED_FS_PLAIN);
        typed_load_draw(c, v, c->data, 16, 1024, typed_word3(TYPED_XYZW, 4, 4), 4);
        typed_load_draw(c, v, c->data, 16, 2, typed_word3(TYPED_XYZW, 4, 4), 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("32 UINT, stride 16, 4 vertices: the byte offset each value came from\n");
    for (int d = 0; d < c->draws; d++) {
        static const char* const path[3] = {"  fetch", "  typed", "  untyped"};
        typed_s(d & 2 ? "  tbuffer fetch, offset " : "  buffer fetch, offset ");
        typed_u(ofs[d / 4]);
        typed_s(d & 1 ? ", records 2" : ", records 1024");
        for (int p = 0; p < 3; p++) {
            typed_s(path[p]);
            for (int k = 0; k < 4; k++) {
                const uint32_t v = typed_out(c, d)[k * 16 + p * 4];
                int at = -1;
                for (int a = 0; a < 0x1200 && at < 0; a += 4)
                    if (*(const uint32_t*)(c->data + a) == v)
                        at = a;
                typed_s(" ");
                if (at < 0)
                    typed_x(v);
                else
                    typed_u((unsigned)at);
            }
        }
        typed_s("\n");
    }
    return 0;
}
static int typed_align_step(struct TypedContext* c, int f) {
    const uint32_t dfmt = k_typed_fmt[f].dfmt, load = typed_mtbuf(dfmt, 4, 4, 0, 0);
    typed_begin(c);
    struct TypedVs v = typed_load_code(c, load, typed_mubuf(4, 0, 0), load, TYPED_FS_PLAIN);
    for (uint32_t i = 0; i < 4; i++)
        typed_load_draw(c, v, c->data + i, TYPED_STRIDE, 4, typed_word3(TYPED_XYZW, dfmt, 4), 4);
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("memory");
    for (int i = 0; i < 16; i++) {
        static const char h[] = "0123456789abcdef";
        typed_s(i & 3 ? "" : " ");
        typed_c(h[c->data[i] >> 4]);
        typed_c(h[c->data[i] & 15]);
    }
    typed_s(", vertex 0\n");
    for (int d = 0; d < 4; d++) {
        const uint32_t* o = typed_out(c, d);
        typed_s("  base + ");
        typed_u((unsigned)d);
        typed_s("  fetch");
        typed_raw(o, 4);
        typed_s("  typed");
        typed_raw(o + 4, 4);
        typed_s("  untyped");
        typed_raw(o + 8, 4);
        typed_s("\n");
    }
    return 0;
}
/* 0..31: the component each bit of the dword goes to and its place there. */
static int typed_walk_step(struct TypedContext* c, int f, const uint8_t* num, int count) {
    const uint32_t dfmt = k_typed_fmt[f].dfmt;
    typed_begin(c);
    for (int i = 0; i < count; i++) {
        const uint32_t load = typed_mtbuf(dfmt, num[i], 4, 0, 0);
        typed_load_draw(c, typed_load_code(c, load, typed_mubuf(4, 0, 0), load, TYPED_FS_PLAIN),
                        c->walk, 4, 32, typed_word3(TYPED_XYZW, dfmt, num[i]), 32);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < count; i++) {
        typed_s(k_typed_fmt[f].name);
        typed_s(" ");
        typed_s(k_typed_num[num[i]]);
        typed_s(": bit, fetch, typed, untyped\n");
        for (int k = 0; k < 32; k++) {
            const uint32_t* o = typed_out(c, i) + k * 16;
            typed_s("  ");
            typed_u((unsigned)k);
            typed_s(" ");
            typed_raw(o, 4);
            typed_s(" |");
            typed_raw(o + 4, 4);
            typed_s(" |");
            typed_raw(o + 8, 4);
            typed_s("\n");
        }
    }
    return 0;
}

/* ---- S: stores ---- */
static const struct {
    uint8_t dfmt, comps, size, wide, wide_dfmt; /* bytes per component; four of them; its format */
    uint8_t norm;                               /* second number format, next to UINT */
    const char* name;
} k_typed_store[] = {
    {1, 1, 1, 4, 10, 0, "8"},          {3, 2, 1, 4, 10, 0, "8_8"},
    {10, 4, 1, 4, 10, 0, "8_8_8_8"},   {2, 1, 2, 8, 12, 7, "16"},
    {5, 2, 2, 8, 12, 7, "16_16"},      {12, 4, 2, 8, 12, 7, "16_16_16_16"},
    {4, 1, 4, 16, 14, 7, "32"},        {11, 2, 4, 16, 14, 7, "32_32"},
    {13, 3, 4, 16, 14, 7, "32_32_32"}, {14, 4, 4, 16, 14, 7, "32_32_32_32"},
    {6, 3, 0, 4, 6, 7, "10_11_11"},    {7, 3, 0, 4, 7, 7, "11_11_10"},
    {8, 4, 0, 4, 8, 0, "10_10_10_2"},  {9, 4, 0, 4, 9, 0, "2_10_10_10"},
};
#define TYPED_NSTORE ((int)(sizeof(k_typed_store) / sizeof(k_typed_store[0])))
#define TYPED_NSEL_ST 8
static const struct {
    const char* name;
    uint32_t word; /* the DST_SEL; ~0: word 3 0x20000000; ~1: format 0, X Y Z W */
} k_typed_ssel[TYPED_NSEL_ST] = {
    {"XYZW   ", TYPED_XYZW},
    {"0000   ", TYPED_SEL(0, 0, 0, 0)},
    {"WZYX   ", TYPED_SEL(7, 6, 5, 4)},
    {"X111   ", TYPED_SEL(4, 1, 1, 1)},
    {"X000   ", TYPED_SEL(4, 0, 0, 0)},
    {"INVALID", ~0u},
    {"FMT0   ", ~1u},
    {"MTYPE4 ", TYPED_XYZW | TYPED_MTYPE4},
};
/* The letters of the elements (size bytes each) of the first 16 bytes at m; wide: the four source
   components as the four-component format stores them. */
static void typed_store_letters(const uint8_t* m, const uint8_t* wide, int size, int n) {
    for (int e = 0; e < n; e++) {
        char l = '?';
        int c = 1, z = 1;
        for (int b = 0; b < size; b++) {
            c &= m[e * size + b] == 0xCC;
            z &= m[e * size + b] == 0;
        }
        for (int s = 3; s >= 0; s--) {
            int same = 1;
            for (int b = 0; b < size; b++)
                same &= m[e * size + b] == wide[s * size + b];
            if (same)
                l = k_typed_xyzw[s];
        }
        typed_c(c ? 'c' : z ? '0' : l);
    }
}
/* passes: 1 UINT, 2 the second number format */
static int typed_store_step(struct TypedContext* c, int f, int passes) {
    const uint32_t dfmt = k_typed_store[f].dfmt;
    for (int pass = 0; pass < 2; pass++) {
        if (!(passes >> pass & 1))
            continue;
        const uint32_t num = pass ? k_typed_store[f].norm : 4u;
        const uint32_t* src = c->src + (pass ? 64 : 0);
        typed_begin(c);
        for (uint32_t i = 0; i < TYPED_DRAWS * TYPED_OUT_DW; i++)
            c->out[i] = TYPED_UNSTORED;
        for (int n = 0; n < 5; n++) {
            /* n 0: the four-component format of the same component size, the reference */
            const uint32_t df = n ? dfmt : k_typed_store[f].wide_dfmt;
            const uint32_t count = n ? (uint32_t)n : 4u;
            uint32_t* vs = typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin),
                                      TYPED_VS_STORE_AT_HASH);
            vs[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(df, num, count, 1, 0);
            vs[TYPED_VS_STORE_AT_UNTYPED] = typed_mubuf(count, 1, 0);
            for (int s = 0; s < (n ? TYPED_NSEL_ST : 1); s++) {
                uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
                const uint32_t sw = k_typed_ssel[s].word;
                const uint32_t w3 = sw == ~0u   ? 0x20000000u
                                    : sw == ~1u ? typed_word3(TYPED_XYZW, 0, 0)
                                                : typed_word3(sw, df, num);
                typed_vsharp(t, o, 16, 4, w3);
                typed_vsharp(t + 4, o + 64, 16, 4, w3);
                typed_vsharp(t + 8, src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
                typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, 4);
            }
        }
        int r = typed_end(c);
        if (r < 0)
            return r;
        const uint8_t* wide = (const uint8_t*)(typed_out(c, 0) + 64);
        const int size = k_typed_store[f].size;
        typed_s(k_typed_store[f].name);
        typed_s(" ");
        typed_s(k_typed_num[num]);
        typed_s("  source");
        typed_raw(src, 4);
        typed_s("  four components");
        typed_raw((const uint32_t*)wide, k_typed_store[f].wide / 4);
        typed_s("\n");
        for (int d = 1; d < c->draws; d++) {
            const uint32_t* o = typed_out(c, d);
            typed_s("  count ");
            typed_u((unsigned)((d - 1) / TYPED_NSEL_ST + 1));
            typed_s(" ");
            typed_s(k_typed_ssel[(d - 1) % TYPED_NSEL_ST].name);
            for (int p = 0; p < 2; p++) {
                typed_s(p ? "  untyped " : "  typed ");
                if (size)
                    typed_store_letters((const uint8_t*)(o + p * 64), wide, size, 4);
                typed_raw(o + p * 64, k_typed_store[f].wide / 4);
            }
            typed_s("\n");
        }
        typed_flush();
    }
    return 0;
}

/* ---- G, GH, T: images ---- */
static const struct {
    uint8_t dfmt, num, comps, bytes, bc;
    const char* name;
} k_typed_img[] = {
    {1, 0, 1, 1, 0, "8 UNORM"},          {3, 0, 2, 2, 0, "8_8 UNORM"},
    {10, 0, 4, 4, 0, "8_8_8_8 UNORM"},   {4, 7, 1, 4, 0, "32 FLOAT"},
    {4, 4, 1, 4, 0, "32 UINT"},          {4, 0, 1, 4, 0, "32 UNORM"},
    {5, 7, 2, 4, 0, "16_16 FLOAT"},      {11, 7, 2, 8, 0, "32_32 FLOAT"},
    {7, 7, 3, 4, 0, "11_11_10 FLOAT"},   {6, 7, 3, 4, 0, "10_11_11 FLOAT"},
    {34, 7, 3, 4, 0, "5_9_9_9 FLOAT"},   {10, 6, 4, 4, 0, "8_8_8_8 SNORM_NZ"},
    {10, 2, 4, 4, 0, "8_8_8_8 USCALED"}, {3, 4, 2, 2, 0, "8_8 UINT"},
    {38, 0, 1, 8, 1, "BC4 UNORM"},       {39, 0, 2, 16, 1, "BC5 UNORM"},
    {40, 0, 3, 16, 1, "BC6 UNORM"},      {40, 1, 3, 16, 1, "BC6 SNORM"},
};
#define TYPED_NIMG ((int)(sizeof(k_typed_img) / sizeof(k_typed_img[0])))
static void typed_ssharp(uint32_t* s) {
    my_memset(s, 0, 16); /* wrap, point */
    s[1] = 0xF00u << 12;
}
static void typed_image_draw(struct TypedContext* c, uint32_t* vs, uint32_t w, uint32_t h,
                             uint32_t sel, uint32_t dfmt, uint32_t num, uint32_t vertices) {
    uint32_t* t = typed_tab(c, c->draws);
    typed_tsharp(t, c->image, w, h, sel, dfmt, num);
    typed_ssharp(t + 8);
    typed_vsharp(t + 12, typed_out(c, c->draws), 0, TYPED_OUT_DW * 4 * 2,
                 typed_word3(TYPED_XYZW, 4, 4));
    typed_draw(c, vs, TYPED_VS_IMAGE_RSRC1, t, 0, vertices);
}
static int typed_image_step(struct TypedContext* c, int f) {
    /* Every texel is the same: the bytes of k_typed_data. BC4 / BC5: end points 0xB4 / 0x32, index
       0; BC6H: mode 11 (0x03), end points from the data. */
    static const uint8_t bc[3][16] = {
        {0xB4, 0x32, 0, 0, 0, 0, 0, 0, 0xB4, 0x32, 0, 0, 0, 0, 0, 0},
        {0xB4, 0x32, 0, 0, 0, 0, 0, 0, 0x5A, 0x32, 0, 0, 0, 0, 0, 0},
        {0x63, 0x2B, 0x4D, 0x31, 0x67, 0x12, 0x4D, 0x74, 0x01, 0, 0, 0, 0, 0, 0, 0}};
    const uint32_t bytes = k_typed_img[f].bytes, w = 256, h = k_typed_img[f].bc ? 32 : 8;
    const uint8_t* s = k_typed_img[f].bc ? bc[k_typed_img[f].dfmt - 38] : k_typed_data;
    for (uint32_t i = 0; i < 0x10000; i++)
        c->image[i] = s[i % bytes];
    typed_begin(c);
    uint32_t* vs =
        typed_code(c, typed_vs_image_bin, sizeof(typed_vs_image_bin), TYPED_VS_IMAGE_AT_HASH);
    for (int k = 0; k < 5; k++)
        typed_image_draw(c, vs, w, h, k_typed_sel[k].sel, k_typed_img[f].dfmt, k_typed_img[f].num,
                         4);
    int r = typed_end(c);
    if (r < 0)
        return r;
    const uint32_t* base = typed_out(c, 0);
    typed_s(k_typed_img[f].name);
    typed_s("  components");
    typed_raw(base, k_typed_img[f].comps);
    typed_s("\n");
    for (int k = 0; k < 5; k++) {
        const uint32_t* o = typed_out(c, k);
        const int n = k_typed_img[f].comps;
        char t[5];
        int odd = typed_letters(t, o, 24, base, 24, n, 4);
        typed_s("  ");
        typed_s(k_typed_sel[k].name);
        typed_s("  load ");
        typed_s(t);
        odd |= typed_letters(t, o + 4, 24, base, 24, n, 4) << 1;
        typed_s("  sample ");
        typed_s(t);
        typed_s("  gather ");
        for (int g = 0; g < 4; g++) {
            typed_letters(t, o + 8 + g * 4, 24, base, 24, n, 4);
            typed_c(t[0] == t[1] && t[1] == t[2] && t[2] == t[3] ? t[0] : '!');
            odd |= (t[0] == '?' || t[0] == '!' || t[0] != t[1]) << 2;
        }
        if (odd) {
            typed_s("  raw");
            typed_raw(o, 24);
        }
        typed_s("\n");
    }
    return 0;
}
static const struct {
    uint8_t dfmt, bits, num[2];
    const char* name;
} k_typed_iwalk[] = {
    {16, 16, {0, 0}, "5_6_5"},   {17, 16, {0, 0}, "1_5_5_5"},   {18, 16, {0, 0}, "5_5_5_1"},
    {19, 16, {0, 4}, "4_4_4_4"}, {8, 32, {4, 1}, "10_10_10_2"}, {9, 32, {4, 1}, "2_10_10_10"},
    {6, 32, {7, 7}, "10_11_11"}, {7, 32, {7, 7}, "11_11_10"},   {34, 32, {7, 7}, "5_9_9_9"},
};
#define TYPED_NIWALK ((int)(sizeof(k_typed_iwalk) / sizeof(k_typed_iwalk[0])))
static int typed_image_walk_step(struct TypedContext* c, int f) {
    const uint32_t bits = k_typed_iwalk[f].bits;
    my_memset(c->image, 0, 0x10000);
    for (uint32_t i = 0; i < bits; i++) {
        if (bits == 16)
            ((uint16_t*)c->image)[i] = (uint16_t)(1u << i);
        else
            ((uint32_t*)c->image)[i] = 1u << i;
    }
    typed_begin(c);
    uint32_t* vs =
        typed_code(c, typed_vs_image_bin, sizeof(typed_vs_image_bin), TYPED_VS_IMAGE_AT_HASH);
    for (int i = 0; i < 2; i++) {
        typed_image_draw(c, vs, 256, 8, TYPED_XYZW, k_typed_iwalk[f].dfmt, k_typed_iwalk[f].num[i],
                         bits);
        c->draws++; /* 32 texels take 3072 bytes, more than one draw's results */
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < 2; i++) {
        if (i && k_typed_iwalk[f].num[0] == k_typed_iwalk[f].num[1])
            break;
        typed_s(k_typed_iwalk[f].name);
        typed_s(" ");
        typed_s(k_typed_num[k_typed_iwalk[f].num[i]]);
        typed_s(": bit, image_load\n");
        for (uint32_t k = 0; k < bits; k++) {
            typed_s("  ");
            typed_u(k);
            typed_s(" ");
            typed_raw(typed_out(c, i * 2) + k * 24, 4);
            typed_s("\n");
        }
    }
    return 0;
}
static const struct {
    uint8_t dfmt, num, comps, size;
    const char* name;
} k_typed_ist[] = {
    {4, 4, 1, 4, "32 UINT"},       {11, 4, 2, 4, "32_32 UINT"}, {14, 4, 4, 4, "32_32_32_32 UINT"},
    {10, 4, 4, 1, "8_8_8_8 UINT"}, {3, 4, 2, 1, "8_8 UINT"},    {1, 4, 1, 1, "8 UINT"},
};
#define TYPED_NIST ((int)(sizeof(k_typed_ist) / sizeof(k_typed_ist[0])))
static int typed_image_store_step(struct TypedContext* c, int f) {
    static const uint32_t sel[11] = {TYPED_XYZW,
                                     TYPED_SEL(0, 5, 6, 7),
                                     TYPED_SEL(1, 5, 6, 7),
                                     TYPED_SEL(2, 5, 6, 7),
                                     TYPED_SEL(3, 5, 6, 7),
                                     TYPED_SEL(5, 5, 6, 7),
                                     TYPED_SEL(6, 5, 6, 7),
                                     TYPED_SEL(7, 5, 6, 7),
                                     TYPED_SEL(7, 6, 5, 4),
                                     TYPED_SEL(0, 0, 0, 0),
                                     TYPED_SEL(4, 0, 0, 1)};
    static const uint32_t dmask[3] = {1, 3, 15};
    const int size = k_typed_ist[f].size, bytes = size * k_typed_ist[f].comps;
    typed_begin(c);
    my_memset(c->image, 0xCC, 0x10000);
    for (int m = 0; m < 3; m++) {
        uint32_t* vs = typed_code(c, typed_vs_istore_bin, sizeof(typed_vs_istore_bin),
                                  TYPED_VS_ISTORE_AT_HASH);
        vs[TYPED_VS_ISTORE_AT_TYPED] =
            (vs[TYPED_VS_ISTORE_AT_TYPED] & ~(15u << 8)) | (dmask[m] << 8);
        for (int s = 0; s < 11; s++) {
            uint32_t* t = typed_tab(c, c->draws);
            typed_tsharp(t, c->image + c->draws * 0x400, 64, 1, sel[s], k_typed_ist[f].dfmt,
                         k_typed_ist[f].num);
            typed_vsharp(t + 8, c->src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, vs, TYPED_VS_ISTORE_RSRC1, t, 0, 4);
        }
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s(k_typed_ist[f].name);
    typed_s("  source");
    typed_raw(c->src, 4);
    typed_s("; the first texel and the dword after it\n");
    for (int d = 0; d < c->draws; d++) {
        const uint8_t* m = c->image + d * 0x400;
        uint8_t wide[16];
        for (int i = 0; i < 4; i++)
            my_memcpy(wide + i * size, &c->src[i], (unsigned)size);
        typed_s("  dmask ");
        typed_u(dmask[d / 11]);
        typed_s(" DST_SEL ");
        for (int i = 0; i < 4; i++)
            typed_c("0123XYZW"[(sel[d % 11] >> (3 * i)) & 7]);
        typed_s("  ");
        typed_store_letters(m, wide, size, k_typed_ist[f].comps);
        typed_raw((const uint32_t*)m, (bytes + 3) / 4 + 1);
        typed_s("\n");
    }
    return 0;
}

#include "typed_edge.h"
#include "typed_probe.h"

/* ---- run ---- */
/* The steps shadPS4 620a7e1 asserts in come last. */
static const uint8_t k_typed_align[6] = {0, 1, 2, 3, 4, 10}, k_typed_walk[4] = {5, 6, 7, 8};
enum {
    TYPED_L = 0,
    TYPED_N = TYPED_L + TYPED_NFMT,
    TYPED_M,
    TYPED_O,
    TYPED_I,
    TYPED_R,
    TYPED_A,
    TYPED_S = TYPED_A + 6,
    TYPED_G = TYPED_S + TYPED_NSTORE,
    TYPED_T = TYPED_G + TYPED_NIMG,
    TYPED_GH = TYPED_T + TYPED_NIST,
    TYPED_H = TYPED_GH + TYPED_NIWALK,
    TYPED_Z = TYPED_H + 4,
    TYPED_LX,
    TYPED_LX_PACKED,
    TYPED_LX_32,
    TYPED_Z15,
    TYPED_NZ,
    TYPED_SX,
    TYPED_HX,
    TYPED_EDGE,
    TYPED_PROBE = TYPED_EDGE + (int)(sizeof(k_edge_name) / sizeof(k_edge_name[0])),
    TYPED_STEPS = TYPED_PROBE + (int)(sizeof(k_probe_name) / sizeof(k_probe_name[0]))
};
static void typed_step_name(int k) {
    static const char* const last[] = {"Z_0",  "LX_8_16", "LX_packed", "LX_32",
                                       "Z_15", "NZ",      "SX",        "HX"};
    const char *a = "", *b = "";
    if (k >= TYPED_PROBE)
        a = k_probe_name[k - TYPED_PROBE];
    else if (k >= TYPED_EDGE)
        a = k_edge_name[k - TYPED_EDGE];
    else if (k >= TYPED_Z)
        a = last[k - TYPED_Z];
    else if (k >= TYPED_H)
        a = "H_", b = k_typed_fmt[k_typed_walk[k - TYPED_H]].name;
    else if (k >= TYPED_GH)
        a = "GH_", b = k_typed_iwalk[k - TYPED_GH].name;
    else if (k >= TYPED_T)
        a = "T_", b = k_typed_ist[k - TYPED_T].name;
    else if (k >= TYPED_G)
        a = "G_", b = k_typed_img[k - TYPED_G].name;
    else if (k >= TYPED_S)
        a = "S_", b = k_typed_store[k - TYPED_S].name;
    else if (k >= TYPED_A)
        a = "A_", b = k_typed_fmt[k_typed_align[k - TYPED_A]].name;
    else if (k >= TYPED_N)
        a = k == TYPED_N ? "N" : k == TYPED_M ? "M" : k == TYPED_O ? "O" : k == TYPED_I ? "I" : "R";
    else
        a = "L_", b = k_typed_fmt[k].name;
    typed_s(a);
    typed_s(b);
}
_Static_assert(TYPED_PROBE == 125, "TYPED_FIRST");
static int typed_step(struct TypedContext* c, int k) {
    static const uint8_t f32[1] = {7}, un[2] = {4, 1};
    int r;
    if (k >= TYPED_PROBE)
        return probe_step(c, k - TYPED_PROBE);
    if (k >= TYPED_EDGE)
        return edge_step(c, k - TYPED_EDGE);
    switch (k) {
    case TYPED_N:
        return typed_count_step(c);
    case TYPED_M:
        return typed_mov_step(c);
    case TYPED_O:
        return typed_range_step(c);
    case TYPED_I:
        return typed_offset_step(c);
    case TYPED_R:
        return typed_dword_step(c);
    case TYPED_Z:
        return typed_dfmt_step(c, 0);
    case TYPED_Z15:
        return typed_dfmt_step(c, 15);
    case TYPED_LX: /* 8, 16, 8_8, 16_16, 8_8_8_8, 16_16_16_16 */
        return typed_load_step(c, 0x0A17, 1, 0, TYPED_NVS, 0);
    case TYPED_LX_PACKED:
        return typed_load_step(c, 0x01E0, 1, 0, TYPED_NVS, 0);
    case TYPED_LX_32:
        return typed_load_step(c, 0x3408, 1, 0, TYPED_NVS, 0);
    case TYPED_NZ:
        return typed_load_step(c, 1u << 10, 0, TYPED_NVS, 1, 1);
    case TYPED_SX:
        r = typed_store_step(c, 10, 1);
        return r < 0 ? r : typed_store_step(c, 11, 1);
    case TYPED_HX:
        r = typed_walk_step(c, 5, un, 2);
        return r < 0 ? r : typed_walk_step(c, 6, un, 2);
    }
    if (k >= TYPED_H)
        return k < TYPED_H + 2 ? typed_walk_step(c, k_typed_walk[k - TYPED_H], f32, 1)
                               : typed_walk_step(c, k_typed_walk[k - TYPED_H], un, 2);
    if (k >= TYPED_GH)
        return typed_image_walk_step(c, k - TYPED_GH);
    if (k >= TYPED_T)
        return typed_image_store_step(c, k - TYPED_T);
    if (k >= TYPED_G)
        return typed_image_step(c, k - TYPED_G);
    if (k >= TYPED_S)
        return typed_store_step(
            c, k - TYPED_S,
            k_typed_store[k - TYPED_S].size || k_typed_store[k - TYPED_S].comps == 4 ? 3 : 2);
    if (k >= TYPED_A)
        return typed_align_step(c, k_typed_align[k - TYPED_A]);
    return typed_load_step(c, 1u << k, 0, 0, TYPED_NVS, 1);
}
/* Returns 0, or -1 when the GPU hung (the caller stops the app). */
static int typed_run(void) {
    struct TypedState* st = &g_typed_st;
    if (!typed_paths()) {
        trace_msg("typed: no folder takes a file (log / state)\n");
        return 0;
    }
    typed_state_load();
    if (st->next >= TYPED_STEPS && st->inflight < 0) {
        trace_msg("typed: all steps done earlier; delete typed.state to run them again\n");
        return 0;
    }
    if (!typed_init(&g_typed) || !edge_init(&g_typed) || !probe_init()) {
        trace_msg("typed: allocation failed\n");
        return 0;
    }
    const int fresh = st->next == TYPED_FIRST && st->inflight < 0;
    g_typed_fd = sceKernelOpen(g_typed_log_path, fresh ? 0x601 : 0x209, 0x1FF);
    if (g_typed_fd < 0) {
        trace_msg("typed: log open failed\n");
        return 0;
    }
    typed_s(fresh ? "# ShadCube4 TYPED_TEST, build " TYPED_BUILD
                    "\n# after a fetch / typed result: = both models, m MANUAL (missing components "
                    "0), r REPEAT, * neither\n"
                  : "\n## resumed\n");
    if (st->inflight >= 0) {
        typed_s("\n### ");
        typed_step_name(st->inflight);
        typed_s("\nCRASHED or HUNG, skipped\n");
        st->next = st->inflight + 1;
        st->inflight = -1;
        typed_state_save();
    }
    typed_flush();
    for (int k = st->next; k < TYPED_STEPS; k++) {
        st->inflight = k;
        st->next = k;
        typed_state_save();
        g_typed.hash = 0xA2A10000u + ((uint32_t)k << 8);
        typed_s("\n### ");
        typed_step_name(k);
        typed_s("\n");
        const int r = typed_step(&g_typed, k);
        if (r < 0)
            typed_s(r == -1 ? "HUNG: no fence after 2 s; close the app and launch it again\n"
                            : "NOT SUBMITTED\n");
        st->inflight = -1;
        st->next = k + 1;
        typed_state_save();
        typed_flush();
        if (r == -1)
            return -1;
    }
    typed_s("\n## all steps done\ntyped and fetched results with components past the format: ");
    typed_u(st->judged);
    typed_s(", MANUAL ");
    typed_u(st->manual);
    typed_s(", REPEAT ");
    typed_u(st->repeat);
    typed_s("\n");
    typed_flush();
    sceKernelClose(g_typed_fd);
    g_typed_fd = -1;
    return 0;
}
