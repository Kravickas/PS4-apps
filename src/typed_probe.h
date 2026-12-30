/* TYPED_TEST steps 125..: what the steps of typed_edge.h left open. Included by typed_test.h.
 * Every line has the inputs and the raw results; memory a store did not reach reads 5ec7a91b, a
 * register a load did not reach a5a5a5a5.
 *
 *   PB_S*      sweeps of 256 values through tbuffer_store_format_xyzw: every value once, in all
 *              four components, as source=result. buffer_store_format of the same V# has to
 *              agree, the values where it does not follow as "buffer"
 *   PB_LOAD, PB_STORE
 *              byte, short and dword loads and stores through V#s that a formatted access finds
 *              unusual: format 0 and 15, MTYPE 4..7, offsets past the stride, past the records
 *   PB_RT_*    colours close to 1 to 32-bit targets; scaled number types
 *   PB_GATHER  image_gather4_lz of the missing components
 *   PB_AGAIN   SNORM_NZ image stores twice to the same memory
 *   PB_ATOMIC* the same as PB_STORE for atomics, the likeliest to hang
 *   PB_ALIGN_* unaligned base, instruction offset and VGPR offset: the address bits that raw and
 *              formatted accesses drop
 *   PB_USHORT  the same for 16-bit loads, larger offsets and other V# formats */

#define PROBE_SETS 9u
#define PROBE_VALUES 256u

/* Source sets, four times the same dword per value. Floats: 0 signed steps over
   -1..1, 1 sixteen steps per octave from 2^-16 to 1, 2 the ties of x * 31744 at
   a multiple of 16 with their neighbours, then random signed values, 3 the last
   steps before 1, 8 small and near -1 negative values, single thresholds,
   values from 1 on and k_edge_flt. Integers: 4..7. */
static const uint32_t k_probe_single[8] = {0x3A000000, 0x3A002007, 0x3B800001, 0x3B808080,
                                           0x3B808081, 0x3B810203, 0x3F382000, 0x41F80000};
static uint32_t* g_probe_src;
static uint32_t probe_value(uint32_t set, uint32_t i) {
    uint32_t v;
    float f;
    switch (set) {
    case 0:
        f = (float)((int)i - 128) * 0.0078277886f;
        break;
    case 1:
        return 0x37800000u + i * 0x00080000u;
    case 2:
        if (i >= 129) {
            v = i * 2654435761u;
            return 0x3C000000u + ((v >> 6) % 0x03800000u) + (v & 0x80000000u);
        }
        f = ((float)(1 + i / 3 * 46) * 16.0f - 0.5f) / 31744.0f;
        my_memcpy(&v, &f, 4);
        return v + i % 3 - 1;
    case 3:
        return 0x3F7F0000u + i * 0x101u;
    case 8:
        return i < 128               ? 0xB7800000u + i * 0x00100000u
               : i < 184             ? 0xBF7FFFFFu - (i - 128) * 0x401u
               : i < 192             ? k_probe_single[i - 184]
               : i - 192 < EDGE_NFLT ? k_edge_flt[i - 192]
                                     : 0;
    case 4:
        return i - 128;
    case 5:
        return i + 128;
    case 6:
        return i - 384;
    default:
        return (i - 128) * 9;
    }
    my_memcpy(&v, &f, 4);
    return v;
}
static int probe_init(void) {
    g_probe_src = (uint32_t*)typed_alloc(PROBE_SETS * PROBE_VALUES * 16, 0x1000);
    if (!g_probe_src)
        return 0;
    for (uint32_t i = 0; i < PROBE_SETS * PROBE_VALUES * 4; i++)
        g_probe_src[i] = probe_value(i / (PROBE_VALUES * 4), i / 4 % PROBE_VALUES);
    return 1;
}

/* The sets of a number format: four of integers, five of floats. */
static int probe_sets(uint32_t num) {
    return num == 4 || num == 5 ? 4 : 5;
}
static uint32_t probe_set(uint32_t num, int i) {
    return num == 4 || num == 5 ? (uint32_t)i + 4 : i == 4 ? 8 : (uint32_t)i;
}
static int probe_sweep_step(struct TypedContext* c, uint32_t dfmt, const uint8_t* nums, int nn) {
    edge_begin(c);
    for (int i = 0; i < nn * 5; i++) {
        const uint32_t num = nums[i / 5], w3 = typed_word3(TYPED_XYZW, dfmt, num);
        if (i % 5 >= probe_sets(num))
            continue;
        const uint32_t set = probe_set(num, i % 5);
        uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
        uint32_t* vs =
            typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
        vs[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(dfmt, num, 4, 1, 0);
        vs[TYPED_VS_STORE_AT_UNTYPED] = typed_mubuf(4, 1, 0);
        typed_vsharp(t, o, 4, PROBE_VALUES, w3);
        typed_vsharp(t + 4, o + PROBE_VALUES, 4, PROBE_VALUES, w3);
        typed_vsharp(t + 8, g_probe_src + set * PROBE_VALUES * 4, 0, PROBE_VALUES * 16,
                     typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, PROBE_VALUES);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0, d = 0; i < nn * 5; i++) {
        const uint32_t num = nums[i / 5];
        if (i % 5 >= probe_sets(num))
            continue;
        const uint32_t set = probe_set(num, i % 5);
        const uint32_t* o = typed_out(c, d++);
        edge_format(dfmt, num);
        typed_s(" set ");
        typed_u(set);
        typed_s("\n");
        for (uint32_t v = 0; v < PROBE_VALUES; v++) {
            typed_s(v % 8 ? " " : "  ");
            typed_x(g_probe_src[(set * PROBE_VALUES + v) * 4]);
            typed_s("=");
            typed_x(o[v]);
            if (o[PROBE_VALUES + v] != o[v]) {
                typed_s(" buffer ");
                typed_x(o[PROBE_VALUES + v]);
            }
            if (v % 8 == 7)
                typed_s("\n");
        }
        typed_flush();
    }
    return 0;
}

/* ---- raw access ---- */
static const struct {
    const char* name;
    uint8_t dfmt, num, mtype, stride, records, ofs;
} k_probe_vsharp[] = {{"32_32_32_32", 14, 4, 0, 16, 4, 0},
                      {"32_32_32_32, DST_SEL 0000", 14, 4, 0, 16, 4, 0},
                      {"format 0", 0, 0, 0, 16, 4, 0},
                      {"format 0, DST_SEL 0000, MTYPE 4", 0, 0, 4, 16, 4, 0},
                      {"format 15", 15, 0, 0, 16, 4, 0},
                      {"MTYPE 4", 14, 4, 4, 16, 4, 0},
                      {"MTYPE 5", 14, 4, 5, 16, 4, 0},
                      {"MTYPE 6", 14, 4, 6, 16, 4, 0},
                      {"MTYPE 7", 14, 4, 7, 16, 4, 0},
                      {"offset 12", 14, 4, 0, 16, 4, 12},
                      {"offset 16", 14, 4, 0, 16, 4, 16},
                      {"offset 20", 14, 4, 0, 16, 4, 20},
                      {"2 records", 14, 4, 0, 16, 2, 0},
                      {"stride 0, 40 bytes, offset 32", 14, 4, 0, 0, 40, 32},
                      {"stride 0, 40 bytes, offset 40", 14, 4, 0, 0, 40, 40}};
#define PROBE_VSHARPS ((int)(sizeof(k_probe_vsharp) / sizeof(k_probe_vsharp[0])))
struct ProbeOp {
    const char* name;
    uint8_t op; /* MUBUF opcode, 0: tbuffer, 32_32_32_32 UINT */
};
static uint32_t probe_mubuf(const struct ProbeOp* p, uint32_t store, uint32_t ofs) {
    return p->op ? 0xE0002000u | ((uint32_t)p->op << 18) | ofs : typed_mtbuf(14, 4, 4, store, ofs);
}
static uint32_t probe_word3(int k) {
    return typed_word3(k == 1 || k == 3 ? 0 : TYPED_XYZW, k_probe_vsharp[k].dfmt,
                       k_probe_vsharp[k].num) |
           ((uint32_t)k_probe_vsharp[k].mtype << 27);
}
static int probe_load_step(struct TypedContext* c) {
    static const struct ProbeOp op[8] = {{"ubyte", 8},    {"sbyte", 9},   {"ushort", 10},
                                         {"sshort", 11},  {"dword", 12},  {"dwordx2", 13},
                                         {"dwordx3", 15}, {"dwordx4", 14}};
    edge_begin(c);
    /* every byte and short negative */
    for (uint32_t i = 0; i < 0x1000; i++)
        c->image[i] = c->data[i] | 0x80;
    for (int k = 0; k < PROBE_VSHARPS; k++)
        for (int i = 0; i < 4; i++) {
            const uint32_t ofs = k_probe_vsharp[k].ofs;
            typed_load_draw(c,
                            typed_load_code(c, probe_mubuf(op + i * 2, 0, ofs),
                                            probe_mubuf(op + i * 2 + 1, 0, ofs),
                                            typed_mtbuf(14, 4, 4, 0, ofs), TYPED_FS_PLAIN),
                            c->image, k_probe_vsharp[k].stride, k_probe_vsharp[k].records,
                            probe_word3(k), 4);
        }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("memory");
    typed_raw((const uint32_t*)c->image, 24);
    typed_s("\n");
    for (int d = 0; d < c->draws; d++)
        for (int p = d % 4 ? 1 : 0; p < 3; p++) {
            typed_s("  ");
            typed_s(k_probe_vsharp[d / 4].name);
            typed_s(p ? ": buffer_load_" : ": tbuffer_load_format in the fetch shader");
            if (p)
                typed_s(op[d % 4 * 2 + p - 1].name);
            for (int v = 0; v < 4; v++) {
                typed_s(v ? " |" : "");
                typed_raw(typed_out(c, d) + v * 16 + p * 4, 4);
            }
            typed_s("\n");
        }
    return 0;
}
/* pairs of op from first on, V#s from k0 to k1 */
static int probe_store_step(struct TypedContext* c, int first, int pairs, int k0, int k1) {
    static const struct ProbeOp op[10] = {
        {"store_byte", 24},       {"store_short", 26},
        {"store_dword", 28},      {"store_dwordx2", 29},
        {"store_dwordx3", 31},    {"store_dwordx4", 30},
        {"store_format_xyzw", 7}, {"(tbuffer) store_format_xyzw", 0},
        {"atomic_swap", 48},      {"atomic_add", 50}};
    edge_begin(c);
    for (int k = k0; k < k1; k++)
        for (int i = first; i < first + pairs; i++) {
            const uint32_t ofs = k_probe_vsharp[k].ofs;
            uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
            uint32_t* vs = typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin),
                                      TYPED_VS_STORE_AT_HASH);
            vs[TYPED_VS_STORE_AT_TYPED] = probe_mubuf(op + i * 2, 1, ofs);
            vs[TYPED_VS_STORE_AT_UNTYPED] = probe_mubuf(op + i * 2 + 1, 1, ofs);
            typed_vsharp(t, o, k_probe_vsharp[k].stride, k_probe_vsharp[k].records, probe_word3(k));
            typed_vsharp(t + 4, o + 256, k_probe_vsharp[k].stride, k_probe_vsharp[k].records,
                         probe_word3(k));
            typed_vsharp(t + 8, c->src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
            /* stride 0: every vertex has the same address, so only one */
            typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, k_probe_vsharp[k].stride ? 4 : 1);
        }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("source");
    typed_raw(c->src, 16);
    typed_s("; memory after the store, 24 dwords\n");
    for (int d = 0; d < c->draws; d++)
        for (int p = 0; p < 2; p++) {
            typed_s("  ");
            typed_s(k_probe_vsharp[k0 + d / pairs].name);
            typed_s(": buffer_");
            typed_s(op[(first + d % pairs) * 2 + p].name);
            for (int v = 0; v < 6; v++) {
                typed_s(v ? " |" : "");
                typed_raw(typed_out(c, d) + p * 256 + v * 4, 4);
            }
            typed_s("\n");
        }
    return 0;
}

/* ---- alignment ---- */
/* offen instead of idxen, so the VGPR is a byte offset. Together with a base and an instruction
   offset that aren't dword aligned the results tell which address bits are dropped, and whether
   before or after the sum. */
#define PROBE_OFFEN(w) ((w) ^ 0x3000u)

/* What is added to the base and the VGPR offset. With a stride the VGPR is an index instead. */
static const struct ProbeAdd {
    uint8_t inst, soffset, stride;
} k_probe_add[] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 3, 0},
                   {3, 0, 0}, {0, 3, 0}, {1, 0, 5}, {0, 1, 5}};
#define PROBE_ADDS 8
#define PROBE_STORE_ADDS 4                     /* the first ones */
#define PROBE_SOFFSET(n) ((uint32_t)(n) << 24) /* on top of the inline constant 0 */
static void probe_add_label(uint32_t base, const struct ProbeAdd* a) {
    typed_s("  base + ");
    typed_u(base);
    typed_s(", offset ");
    typed_u(a->inst);
    typed_s(", soffset ");
    typed_u(a->soffset);
    typed_s(", stride ");
    typed_u(a->stride);
}

/* v0, the vertex index, is the VGPR offset. Byte a of the memory is 0x80 + a. */
static int probe_align_load_step(struct TypedContext* c) {
    static const struct ProbeOp op[8] = {{"ubyte", 8},       {"ushort", 10},    {"dword", 12},
                                         {"dwordx2", 13},    {"dwordx3", 15},   {"dwordx4", 14},
                                         {"format_xyzw", 0}, {"format_xyzw", 3}};
    edge_begin(c);
    for (uint32_t i = 0; i < 128; i++)
        c->image[i] = (uint8_t)(0x80 + i);
    for (uint32_t d = 0; d < 4 * PROBE_ADDS * 4; d++) {
        const struct ProbeAdd* a = k_probe_add + d / 4 % PROBE_ADDS;
        const struct ProbeOp* p = op + d % 4 * 2;
        uint32_t typed = probe_mubuf(p, 0, a->inst), untyped = probe_mubuf(p + 1, 0, a->inst);
        if (!a->stride) {
            typed = PROBE_OFFEN(typed);
            untyped = PROBE_OFFEN(untyped);
        }
        struct TypedVs v =
            typed_load_code(c, typed, untyped, typed_mtbuf(14, 4, 4, 0, 0), TYPED_FS_PLAIN);
        v.vs[TYPED_VS_LOAD_AT_TYPED + 1] += PROBE_SOFFSET(a->soffset);
        v.vs[TYPED_VS_LOAD_AT_UNTYPED + 1] += PROBE_SOFFSET(a->soffset);
        typed_load_draw(c, v, c->image + d / (4 * PROBE_ADDS), a->stride, 100,
                        typed_word3(TYPED_XYZW, 12, 4), 4);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("byte a of the memory is 80 + a; VGPR offset (stride 0) or index 0 | 1 | 2 | 3\n");
    for (int d = 0; d < c->draws; d++)
        for (int p = 0; p < 2; p++) {
            probe_add_label((uint32_t)d / (4 * PROBE_ADDS), k_probe_add + d / 4 % PROBE_ADDS);
            typed_s(d % 4 < 3 ? ": buffer_load_"
                    : p       ? ": 16_16_16_16 UINT buffer_load_"
                              : ": 32_32_32_32 UINT tbuffer_load_");
            typed_s(op[d % 4 * 2 + p].name);
            for (int v = 0; v < 4; v++) {
                typed_s(v ? " |" : "");
                typed_raw(typed_out(c, d) + v * 16 + 4 + p * 4, 4);
            }
            typed_s("\n");
        }
    return 0;
}

/* One vertex per draw, the VGPR offset is a constant in v8. */
static int probe_align_store_step(struct TypedContext* c) {
    static const struct ProbeOp op[8] = {{"byte", 24},       {"short", 26},     {"dword", 28},
                                         {"dwordx2", 29},    {"dwordx3", 31},   {"dwordx4", 30},
                                         {"format_xyzw", 0}, {"format_xyzw", 7}};
    edge_begin(c);
    for (uint32_t d = 0; d < 4 * PROBE_STORE_ADDS * 16; d++) {
        const struct ProbeAdd* a = k_probe_add + d / 16 % PROBE_STORE_ADDS;
        const struct ProbeOp* p = op + d % 4 * 2;
        const uint32_t w3 = typed_word3(TYPED_XYZW, 12, 4);
        uint32_t *t = typed_tab(c, (int)d), *o = typed_out(c, (int)d);
        uint32_t* vs =
            typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
        vs[6] = 0x7E100280u + d / 4 % 4; /* v_mov_b32 v8, 0..3 */
        vs[8] &= ~0xFFu;                 /* the source is read at v0 = 0 */
        vs[TYPED_VS_STORE_AT_TYPED] = PROBE_OFFEN(probe_mubuf(p, 1, a->inst));
        vs[TYPED_VS_STORE_AT_TYPED + 1] += 8 + PROBE_SOFFSET(a->soffset); /* vaddr v8 */
        vs[TYPED_VS_STORE_AT_UNTYPED] = PROBE_OFFEN(probe_mubuf(p + 1, 1, a->inst));
        vs[TYPED_VS_STORE_AT_UNTYPED + 1] += 8 + PROBE_SOFFSET(a->soffset);
        typed_vsharp(t, (uint8_t*)o + d / (16 * PROBE_STORE_ADDS), 0, 100, w3);
        typed_vsharp(t + 4, (uint8_t*)(o + 256) + d / (16 * PROBE_STORE_ADDS), 0, 100, w3);
        typed_vsharp(t + 8, c->src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, 1);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("source");
    typed_raw(c->src, 4);
    typed_s("; the first 6 dwords of the memory after the store\n");
    for (int d = 0; d < c->draws; d++)
        for (int p = 0; p < 2; p++) {
            probe_add_label((uint32_t)d / (16 * PROBE_STORE_ADDS),
                            k_probe_add + d / 16 % PROBE_STORE_ADDS);
            typed_s(", VGPR offset ");
            typed_u((unsigned)d / 4 % 4);
            typed_s(d % 4 < 3 ? ": buffer_store_"
                    : p       ? ": 16_16_16_16 UINT buffer_store_"
                              : ": 32_32_32_32 UINT tbuffer_store_");
            typed_s(op[d % 4 * 2 + p].name);
            typed_raw(typed_out(c, d) + p * 256, 6);
            typed_s("\n");
        }
    return 0;
}

/* 16-bit loads at every offset 0..15 (the vertex index) of a base 0..3 bytes past a dword, through
   V#s with a dword, a word and an 8-byte format, next to a second 16-bit or a dword load. Byte a of
   the memory is 0x80 + a, so the low byte of a result is the address it was read from. */
static int probe_ushort_step(struct TypedContext* c) {
    static const struct ProbeOp op[4] = {
        {"ushort", 10}, {"sshort", 11}, {"dword", 12}, {"ushort", 10}};
    static const uint8_t fmt[3][2] = {{4, 4}, {2, 4}, {12, 4}};
    edge_begin(c);
    for (uint32_t i = 0; i < 128; i++)
        c->image[i] = (uint8_t)(0x80 + i);
    for (uint32_t d = 0; d < 24; d++) {
        const struct ProbeOp* p = op + d % 2 * 2;
        typed_load_draw(c,
                        typed_load_code(c, PROBE_OFFEN(probe_mubuf(p, 0, 0)),
                                        PROBE_OFFEN(probe_mubuf(p + 1, 0, 0)),
                                        typed_mtbuf(14, 4, 4, 0, 0), TYPED_FS_PLAIN),
                        c->image + d / 2 % 4, 0, 100,
                        typed_word3(TYPED_XYZW, fmt[d / 8][0], fmt[d / 8][1]), 16);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("byte a of the memory is 80 + a; results for VGPR offset 0..15\n");
    for (int d = 0; d < c->draws; d++)
        for (int p = 0; p < 2; p++) {
            typed_s("  V# ");
            edge_format(fmt[d / 8][0], fmt[d / 8][1]);
            typed_s(", base + ");
            typed_u((unsigned)d / 2 % 4);
            typed_s(", pair ");
            typed_u((unsigned)d % 2);
            typed_s(": buffer_load_");
            typed_s(op[d % 2 * 2 + p].name);
            for (int v = 0; v < 16; v++)
                typed_raw(typed_out(c, d) + v * 16 + 4 + p * 4, 1);
            typed_s("\n");
        }
    return 0;
}

/* ---- targets ---- */
static const uint32_t k_probe_color[8][4] = {
    {0x3F28F5C3, 0x3F400000, 0x3F666666, 0x3F7851EC}, /* 0.66 0.75 0.9 0.97 */
    {0x3F7D70A4, 0x3F7FBE77, 0x3F7FF972, 0x3F7FFFFF}, /* 0.99 0.999 0.9999, the last below 1 */
    {0xBF28F5C3, 0xBF400000, 0xBF666666, 0xBF7851EC}, /* the same, negative */
    {0xBF7D70A4, 0xBF7FBE77, 0xBF7FF972, 0xBF7FFFFF},
    {0x3F7FFF00, 0x3F7FFF80, 0x3F7FFFF0, 0x3F7FFFFE},
    {0x3A83126F, 0x3C23D70A, 0x3DCCCCCD, 0x3E99999A}, /* 0.001 0.01 0.1 0.3 */
    {0x40000000, 0xC0000000, 0x3F800000, 0xBF800000}, /* 2 -2 1 -1 */
    {0x41200000, 0xC1200000, 0x43000000, 0x3F000000}, /* 10 -10 128 0.5 */
};
static const struct EdgeTarget k_probe_rt32[] = {{14, 0, 1, 0xFF}, {14, 1, 1, 0xFF}},
                               k_probe_rts[] = {{9, 2, 1, 0xE3},  {9, 3, 1, 0xE3},
                                                {8, 2, 1, 0xE3},  {8, 3, 1, 0xE3},
                                                {10, 2, 1, 0xE3}, {10, 3, 1, 0xE3},
                                                {12, 2, 1, 0xE3}, {12, 3, 1, 0xE3}};
static int probe_target_step(struct TypedContext* c, const struct EdgeTarget* k, int count) {
    g_edge_color = k_probe_color;
    int r = edge_target_step(c, k, count);
    g_edge_color = k_edge_color;
    return r;
}

/* ---- gather ---- */
static int probe_gather_step(struct TypedContext* c) {
    static const uint8_t fmt[][2] = {{1, 4}, {2, 0},  {2, 7},  {2, 4},  {3, 1},  {5, 0},
                                     {5, 4}, {11, 4}, {12, 7}, {14, 7}, {16, 0}, {9, 0},
                                     {9, 4}, {6, 7},  {1, 0},  {4, 7}};
    static const uint32_t sel[2] = {TYPED_XYZW, TYPED_SEL(7, 6, 5, 4)}, w = 256, h = 2;
    static const char* const name[6] = {"load",     "sample",   "gather X",
                                        "gather Y", "gather Z", "gather W"};
    for (int i = 0; i < (int)(sizeof(fmt) / sizeof(fmt[0])); i++) {
        const uint32_t bytes = edge_bytes(fmt[i][0]);
        for (uint32_t b = 0; b < bytes * w * h; b++)
            c->image[b] = k_typed_data[b % bytes] | (bytes == 4 && b % 4 == 3 ? 0x80 : 0);
        edge_begin(c);
        uint32_t* vs =
            typed_code(c, typed_vs_image_bin, sizeof(typed_vs_image_bin), TYPED_VS_IMAGE_AT_HASH);
        for (int s = 0; s < 2; s++) {
            uint32_t* t = typed_tab(c, c->draws);
            typed_tsharp(t, c->image, w, h, sel[s], fmt[i][0], fmt[i][1]);
            typed_ssharp(t + 8);
            typed_vsharp(t + 12, typed_out(c, c->draws), 0, TYPED_OUT_DW * 4,
                         typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, vs, TYPED_VS_IMAGE_RSRC1, t, 0, 1);
        }
        int r = typed_end(c);
        if (r < 0)
            return r;
        for (int s = 0; s < 2; s++) {
            typed_s("  ");
            edge_format(fmt[i][0], fmt[i][1]);
            edge_sel(sel[s]);
            for (int p = 0; p < 6; p++)
                edge_words(name[p], typed_out(c, s) + p * 4, 4);
            typed_s("\n");
        }
        typed_flush();
    }
    return 0;
}

/* ---- the steps ---- */
static const char* const k_probe_name[] = {"PB_S_10_11_11",   "PB_S_10_11_11_scaled",
                                           "PB_S_11_11_10",   "PB_S_11_11_10_scaled",
                                           "PB_S_32",         "PB_LOAD",
                                           "PB_STORE",        "PB_RT_32",
                                           "PB_RT_scaled",    "PB_GATHER",
                                           "PB_AGAIN",        "PB_ATOMIC",
                                           "PB_ATOMIC_MTYPE", "PB_ALIGN_LOAD",
                                           "PB_ALIGN_STORE",  "PB_USHORT"};
static int probe_step(struct TypedContext* c, int k) {
    static const uint8_t plain[4] = {0, 1, 4, 5}, scaled[3] = {2, 3, 6}, all[5] = {0, 1, 2, 3, 6};
    int r;
    switch (k) {
    case 0:
        return probe_sweep_step(c, 6, plain, 4);
    case 1:
        return probe_sweep_step(c, 6, scaled, 3);
    case 2:
        return probe_sweep_step(c, 7, plain, 4);
    case 3:
        return probe_sweep_step(c, 7, scaled, 3);
    case 4:
        return probe_sweep_step(c, 4, all, 5);
    case 5:
        return probe_load_step(c);
    case 6:
        return probe_store_step(c, 0, 4, 0, PROBE_VSHARPS);
    case 7:
        return probe_target_step(c, k_probe_rt32, EDGE_N(k_probe_rt32));
    case 8:
        return probe_target_step(c, k_probe_rts, EDGE_N(k_probe_rts));
    case 9:
        return probe_gather_step(c);
    case 11: /* all but MTYPE 4..7 */
        r = probe_store_step(c, 4, 1, 0, 5);
        return r < 0 ? r : probe_store_step(c, 4, 1, 9, PROBE_VSHARPS);
    case 12:
        return probe_store_step(c, 4, 1, 5, 9);
    case 13:
        return probe_align_load_step(c);
    case 14:
        return probe_align_store_step(c);
    case 15:
        return probe_ushort_step(c);
    default:
        r = edge_store_step(c, k_edge_xnz, EDGE_N(k_edge_xnz));
        return r < 0 ? r : edge_store_step(c, k_edge_xnz, EDGE_N(k_edge_xnz));
    }
}
