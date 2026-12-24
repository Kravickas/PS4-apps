/* TYPED_TEST steps 85..: edge cases of formatted stores and loads, format 0 descriptors, record
 * offsets, memory types and render target formats. Included by typed_test.h, which has the log, the
 * draws and the letters. Except for V_*, these steps log no letters: every line has the inputs
 * (instruction, V# / T# words, source value) and the raw results. Memory a store did not reach
 * reads 5ec7a91b, a register a load did not reach a5a5a5a5; neither is a source value or the result
 * of one.
 *
 *   V_*      buffer_load_format through a fetch shader, letters as in L ("fetch" is the case here,
 *            "typed" and "untyped" the same V# from the shader's own instructions)
 *   F0       V# format 0 (and 15) with every DST_SEL selector, 0 records and 4 records
 *   OF       instruction offsets around the stride (0, 16, 20, swizzled), 8-byte elements
 *   LE_*     loads of the extreme bit patterns
 *   E_*      stores of k_edge_flt / k_edge_int in all four components: tbuffer_store_format,
 *            buffer_store_format, image_store
 *   SE       DST_SEL constants in buffer_store_format and image_store, per number format
 *   MT       V# memory types: stores read back by the CPU and by a later draw
 *   BC       BC4 / BC5 / BC6 in 1D tiling, sampled and gathered
 *   RT_*     a triangle that exports a constant colour (32_ABGR) to one linear target: its memory,
 *            and image_load of it with a T# of the same format
 *   EX_*     F0, E, V and RT with the formats and number formats the format tables
 *            leave out */

#define TYPED_UNREACHED 0x5EC7A91Bu
#define TYPED_RT_BYTES 0x8000u
#define TYPED_RTS 72u

static const uint32_t k_edge_flt[] = {
    /* zero, float denormals */
    0x00000000, 0x80000000, 0x00000001, 0x007FFFFF, 0x80000001,
    /* 2^-25, 2^-24, 1.5 * 2^-24; 2^-21, 2^-20, 1.5 * 2^-20; 2^-19; the largest below 2^-14, 2^-14
     */
    0x33000000, 0x33000001, 0x33800000, 0x33C00000, 0x35000000, 0x35800000, 0x35C00000, 0x36000000,
    0x387FFFFF, 0x38800000,
    /* 0.5 / 65535, / 1023, / 511, / 255 (and the value below), / 127, / 3; 1 / 3 */
    0x37000080, 0x3A002008, 0x3A802010, 0x3B008080, 0x3B008081, 0x3B810204, 0x3E2AAAAB, 0x3EAAAAAB,
    /* 0.35, 0.5, 0.8, the value below 1, 1, the value above, 1.5, 2.5, 3.5 */
    0x3EB33333, 0x3F000000, 0x3F4CCCCD, 0x3F7FFFFF, 0x3F800000, 0x3F800001, 0x3FC00000, 0x40200000,
    0x40600000,
    /* -0.35, -0.5, -1, -1.5, -2.5 */
    0xBEB33333, 0xBF000000, 0xBF800000, 0xBFC00000, 0xC0200000,
    /* 127, 127.5, 255, 255.5, 256, -128, -129 */
    0x42FE0000, 0x42FF0000, 0x437F0000, 0x437F8000, 0x43800000, 0xC3000000, 0xC3010000,
    /* 64512, 65024, 65504, 65519.99, 65520, 65535, 65536, -65536 */
    0x477C0000, 0x477E0000, 0x477FE000, 0x477FEFFF, 0x477FF000, 0x477FFF00, 0x47800000, 0xC7800000,
    /* 2^31, 2^32, 1e10, the largest and the smallest finite values */
    0x4F000000, 0x4F800000, 0x501502F9, 0x7F7FFFFF, 0xFF7FFFFF,
    /* infinities, quiet, negative and signalling NaN */
    0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000, 0x7F800001, 0xFFFFFFFF};
static const uint32_t k_edge_int[] = {
    0x00000000, 0x00000001, 0x00000002, 0x00000003, 0x00000004, 0x0000007F, 0x00000080, 0x000000FF,
    0x00000100, 0x000001FF, 0x00000200, 0x000003FF, 0x00000400, 0x000007FF, 0x00000800, 0x00007FFF,
    0x00008000, 0x0000FFFF, 0x00010000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFFE, 0xFFFFFFFD,
    0xFFFFFF80, 0xFFFFFF7F, 0xFFFFFE00, 0xFFFFFDFF, 0xFFFF8000, 0xFFFF7FFF};
#define EDGE_NFLT (sizeof(k_edge_flt) / sizeof(k_edge_flt[0]))
#define EDGE_NINT (sizeof(k_edge_int) / sizeof(k_edge_int[0]))
#define EDGE_VALUES 64u
_Static_assert(EDGE_NFLT <= EDGE_VALUES && EDGE_NINT <= EDGE_VALUES, "one draw's results");
#define EDGE_P2(x, y, z, w) ((uint32_t)(x) | ((y) << 10) | ((z) << 20) | ((uint32_t)(w) << 30))
#define EDGE_PX(x, y, z, w) ((uint32_t)(x) | ((y) << 2) | ((z) << 12) | ((uint32_t)(w) << 22))
#define EDGE_P11(x, y, z) ((uint32_t)(x) | ((y) << 11) | ((uint32_t)(z) << 22))
#define EDGE_P10(x, y, z) ((uint32_t)(x) | ((y) << 10) | ((uint32_t)(z) << 21))
static const uint32_t k_edge_bits[32] = {
    /* 8- and 16-bit components: the smallest, the next, the largest, -1 */
    0x80808080, 0x81818181, 0x7F7F7F7F, 0xFFFFFFFF, 0x80008000, 0x80018001, 0x7FFF7FFF, 0x00010001,
    /* half: denormal, the largest denormal, the smallest normal, the largest, infinities, NaNs */
    0x80010001, 0x03FF03FF, 0x04000400, 0x7BFF7BFF, 0xFC007C00, 0x7C017E00,
    /* 2_10_10_10: the smallest, the next, the largest; W 1, 2, 3 */
    EDGE_P2(0x200, 0x200, 0x200, 2), EDGE_P2(0x201, 0x201, 0x201, 1),
    EDGE_P2(0x1FF, 0x1FF, 0x1FF, 3),
    /* 10_10_10_2 */
    EDGE_PX(2, 0x200, 0x200, 0x200), EDGE_PX(1, 0x201, 0x201, 0x201),
    EDGE_PX(3, 0x1FF, 0x1FF, 0x1FF),
    /* 10_11_11: denormal, the largest denormal, the smallest normal, the largest, infinity, NaN */
    EDGE_P11(1, 1, 1), EDGE_P11(0x3F, 0x3F, 0x1F), EDGE_P11(0x40, 0x40, 0x20),
    EDGE_P11(0x7BF, 0x7BF, 0x3DF), EDGE_P11(0x7C0, 0x7C0, 0x3E0), EDGE_P11(0x7C1, 0x7C1, 0x3E1),
    /* 11_11_10 */
    EDGE_P10(1, 1, 1), EDGE_P10(0x1F, 0x3F, 0x3F), EDGE_P10(0x20, 0x40, 0x40),
    EDGE_P10(0x3DF, 0x7BF, 0x7BF), EDGE_P10(0x3E0, 0x7C0, 0x7C0), EDGE_P10(0x3E1, 0x7C1, 0x7C1)};

static uint32_t *g_edge_src, *g_edge_bits; /* 4 dwords per value: floats, then integers */
static uint8_t* g_edge_rt;
static void* g_edge_ps;
static int edge_init(struct TypedContext* c) {
    g_edge_src = (uint32_t*)typed_alloc(EDGE_VALUES * 2 * 16, 0x1000);
    g_edge_bits = (uint32_t*)typed_alloc(0x1000, 0x1000);
    g_edge_rt = (uint8_t*)typed_alloc(TYPED_RT_BYTES * TYPED_RTS, 0x10000);
    g_edge_ps = typed_alloc(sizeof(typed_ps_color_bin), 0x1000);
    if (!(g_edge_src && g_edge_bits && g_edge_rt && g_edge_ps))
        return 0;
    my_memset(g_edge_src, 0, EDGE_VALUES * 2 * 16);
    for (uint32_t i = 0; i < EDGE_VALUES * 4; i++) {
        if (i / 4 < EDGE_NFLT)
            g_edge_src[i] = k_edge_flt[i / 4];
        if (i / 4 < EDGE_NINT)
            g_edge_src[EDGE_VALUES * 4 + i] = k_edge_int[i / 4];
    }
    for (uint32_t i = 0; i < 16; i++) {
        /* edge_sel_src: SNORM, USCALED, SSCALED, SINT, SNORM_NZ */
        const uint32_t e = i & 3, v = i >> 2;
        const float n = 0.35f + 0.15f * (float)e + 0.01f * (float)v,
                    s = 17.0f * (float)(e + 1) + (float)v;
        const float w = e == 3 ? -1.0f : 1.0f, f[3] = {n * w, s, s * w};
        my_memcpy(c->src + 128 + 1 * 16 + i, f, 4);
        my_memcpy(c->src + 128 + 6 * 16 + i, f, 4);
        my_memcpy(c->src + 128 + 2 * 16 + i, f + 1, 4);
        my_memcpy(c->src + 128 + 3 * 16 + i, f + 2, 4);
        c->src[128 + 5 * 16 + i] = e == 3 ? 0u - (0x44u + v) : 0x11u * (e + 1) + v;
    }
    my_memcpy(g_edge_bits, k_edge_bits, sizeof(k_edge_bits));
    my_memcpy(g_edge_ps, typed_ps_color_bin, sizeof(typed_ps_color_bin));
    return 1;
}
static void edge_begin(struct TypedContext* c) {
    typed_begin(c);
    for (uint32_t i = 0; i < TYPED_DRAWS * TYPED_OUT_DW; i++)
        c->out[i] = TYPED_UNREACHED;
}
static void edge_format(uint32_t dfmt, uint32_t num) {
    static const char* const name[] = {
        "0",           "8",          "16",         "8_8",     "32",      "16_16",       "10_11_11",
        "11_11_10",    "10_10_10_2", "2_10_10_10", "8_8_8_8", "32_32",   "16_16_16_16", "32_32_32",
        "32_32_32_32", "15",         "5_6_5",      "1_5_5_5", "5_5_5_1", "4_4_4_4"};
    typed_s(name[dfmt]);
    typed_s(" ");
    typed_s(k_typed_num[num]);
}
static void edge_sel(uint32_t sel) {
    typed_s(" DST_SEL ");
    for (int i = 0; i < 4; i++)
        typed_c("0123XYZW"[(sel >> (3 * i)) & 7]);
}
static uint32_t edge_bytes(uint32_t dfmt) {
    static const uint8_t bytes[20] = {4, 1, 2, 2, 4, 4, 4, 4, 4, 4, 4, 8, 8, 12, 16, 4, 2, 2, 2, 2};
    return bytes[dfmt];
}
static void edge_words(const char* name, const uint32_t* v, int n) {
    typed_s("  ");
    typed_s(name);
    typed_raw(v, n);
}

/* ---- E: stores ---- */
struct EdgeCase {
    uint8_t dfmt, num;
};
/* Four components of the same value per vertex; typed at +0, untyped at +256 dwords, image_store in
   c->image, 0x400 bytes per case. */
static int edge_store_step(struct TypedContext* c, const struct EdgeCase* k, int count) {
    edge_begin(c);
    for (uint32_t i = 0; i < 0x10000 / 4; i++)
        ((uint32_t*)c->image)[i] = TYPED_UNREACHED;
    for (int i = 0; i < count; i++) {
        const int is_int = k[i].num == 4 || k[i].num == 5;
        const uint32_t n = is_int ? EDGE_NINT : EDGE_NFLT, dfmt = k[i].dfmt, num = k[i].num;
        const uint32_t* src = g_edge_src + (is_int ? EDGE_VALUES * 4 : 0);
        const uint32_t w3 = typed_word3(TYPED_XYZW, dfmt, num);
        uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
        uint32_t* vs =
            typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
        vs[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(dfmt, num, 4, 1, 0);
        vs[TYPED_VS_STORE_AT_UNTYPED] = typed_mubuf(4, 1, 0);
        typed_vsharp(t, o, 16, EDGE_VALUES, w3);
        typed_vsharp(t + 4, o + 256, 16, EDGE_VALUES, w3);
        typed_vsharp(t + 8, src, 0, EDGE_VALUES * 16, typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, n);
        t = typed_tab(c, c->draws);
        vs = typed_code(c, typed_vs_istore_bin, sizeof(typed_vs_istore_bin),
                        TYPED_VS_ISTORE_AT_HASH);
        typed_tsharp(t, c->image + (uint32_t)i * 0x400, 64, 1, TYPED_XYZW, dfmt, num);
        typed_vsharp(t + 8, src, 0, EDGE_VALUES * 16, typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, vs, TYPED_VS_ISTORE_RSRC1, t, 0, n);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < count; i++) {
        const int is_int = k[i].num == 4 || k[i].num == 5;
        const uint32_t n = is_int ? EDGE_NINT : EDGE_NFLT, bytes = edge_bytes(k[i].dfmt);
        const uint32_t* o = typed_out(c, i * 2);
        const uint32_t* m = (const uint32_t*)(c->image + (uint32_t)i * 0x400);
        const uint32_t ins[2] = {typed_mtbuf(k[i].dfmt, k[i].num, 4, 1, 0), typed_mubuf(4, 1, 0)};
        edge_format(k[i].dfmt, k[i].num);
        edge_words("tbuffer", ins, 1);
        edge_words("buffer", ins + 1, 1);
        edge_words("V#", typed_tab(c, i * 2), 4);
        edge_words("T#", typed_tab(c, i * 2 + 1), 5);
        typed_s("\n  source | tbuffer | buffer | image\n");
        for (uint32_t v = 0; v < n; v++) {
            typed_s(" ");
            typed_raw(is_int ? k_edge_int + v : k_edge_flt + v, 1);
            typed_s(" |");
            typed_raw(o + v * 4, (int)(bytes + 3) / 4);
            typed_s(" |");
            typed_raw(o + 256 + v * 4, (int)(bytes + 3) / 4);
            typed_s(" |");
            typed_raw(m + v * bytes / 4, (int)(bytes + 3) / 4);
            typed_s("\n");
        }
        typed_flush();
    }
    return 0;
}

/* ---- SE: DST_SEL constants in stores ---- */
/* Sources no DST_SEL constant and no other component stores the same bits as; W is negative for the
   signed number formats. */
static const uint32_t* edge_sel_src(struct TypedContext* c, uint32_t num) {
    return num == 4 ? c->src : num == 0 || num == 7 ? c->src + 64 : c->src + 128 + num * 16;
}
static int edge_store_sel_step(struct TypedContext* c, const uint8_t* dfmts, int nd,
                               const uint8_t* nums, int nn) {
    static const uint32_t sel[8] = {TYPED_XYZW,
                                    TYPED_SEL(1, 1, 1, 1),
                                    TYPED_SEL(4, 1, 1, 1),
                                    TYPED_SEL(1, 5, 6, 7),
                                    TYPED_SEL(4, 1, 6, 7),
                                    TYPED_SEL(4, 5, 6, 1),
                                    TYPED_SEL(4, 2, 3, 0),
                                    TYPED_SEL(5, 6, 7, 4)};
    edge_begin(c);
    for (uint32_t i = 0; i < 0x10000 / 4; i++)
        ((uint32_t*)c->image)[i] = TYPED_UNREACHED;
    for (int i = 0; i < nd * nn; i++) {
        const uint32_t dfmt = dfmts[i / nn], num = nums[i % nn];
        const uint32_t* src = edge_sel_src(c, num);
        uint32_t* vs =
            typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
        uint32_t* is = typed_code(c, typed_vs_istore_bin, sizeof(typed_vs_istore_bin),
                                  TYPED_VS_ISTORE_AT_HASH);
        vs[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(dfmt, num, 4, 1, 0);
        vs[TYPED_VS_STORE_AT_UNTYPED] = typed_mubuf(4, 1, 0);
        for (int s = 0; s < 8; s++) {
            const uint32_t w3 = typed_word3(sel[s], dfmt, num);
            uint32_t *t = typed_tab(c, c->draws), *o = typed_out(c, c->draws);
            typed_vsharp(t, o, 16, 4, w3);
            typed_vsharp(t + 4, o + 64, 16, 4, w3);
            typed_vsharp(t + 8, src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, 4);
            t = typed_tab(c, c->draws);
            typed_tsharp(t, c->image + (uint32_t)(i * 8 + s) * 0x400, 64, 1, sel[s], dfmt, num);
            typed_vsharp(t + 8, src, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, is, TYPED_VS_ISTORE_RSRC1, t, 0, 1);
        }
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < nd * nn; i++) {
        const uint32_t dfmt = dfmts[i / nn], num = nums[i % nn];
        const int dw = (int)(edge_bytes(dfmt) + 3) / 4;
        edge_format(dfmt, num);
        edge_words("source", edge_sel_src(c, num), 4);
        typed_s("\n");
        for (int s = 0; s < 8; s++) {
            const int d = (i * 8 + s) * 2;
            typed_s(" ");
            edge_sel(sel[s]);
            edge_words("tbuffer", typed_out(c, d), dw);
            edge_words("buffer", typed_out(c, d) + 64, dw);
            edge_words("image", (const uint32_t*)(c->image + (uint32_t)(i * 8 + s) * 0x400), dw);
            typed_s("\n");
        }
    }
    typed_flush();
    return 0;
}

/* ---- F0: format 0 ---- */
/* first / count: rows of k */
static int edge_format0_step(struct TypedContext* c, int first, int count) {
    static const uint32_t sel[7] = {TYPED_XYZW,
                                    TYPED_SEL(1, 1, 1, 1),
                                    TYPED_SEL(2, 2, 2, 2),
                                    TYPED_SEL(3, 3, 3, 3),
                                    TYPED_SEL(0, 0, 0, 0),
                                    TYPED_SEL(4, 5, 6, 1),
                                    TYPED_SEL(4, 1, 2, 3)};
    static const struct {
        uint32_t dfmt, num, mtype, records;
    } k[11] = {{0, 0, 0, 4}, {0, 4, 0, 4}, {0, 7, 0, 4}, {0, 0, 4, 4}, {0, 0, 0, 0}, {14, 7, 0, 4},
               {5, 6, 0, 0}, {2, 6, 0, 0}, {0, 6, 0, 4}, {8, 6, 0, 0}, {15, 0, 0, 4}};
    const uint32_t load = typed_mubuf(4, 0, 0);
    edge_begin(c);
    struct TypedVs v = typed_load_code(c, typed_mtbuf(14, 7, 4, 0, 0), load, load, TYPED_FS_PLAIN);
    for (int i = first; i < first + count; i++)
        for (int s = 0; s < 7; s++)
            typed_load_draw(c, v, c->data, TYPED_STRIDE, k[i].records,
                            typed_word3(sel[s], k[i].dfmt, k[i].num) | (k[i].mtype << 27), 4);
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("buffer_load_format_xyzw in the fetch shader and in the shader; tbuffer: control, "
            "32_32_32_32 FLOAT from the instruction; vertex 0 and 3\n");
    for (int d = 0; d < c->draws; d++) {
        const uint32_t* o = typed_out(c, d);
        typed_s("  format ");
        edge_format(k[first + d / 7].dfmt, k[first + d / 7].num);
        typed_s(" MTYPE ");
        typed_u(k[first + d / 7].mtype);
        typed_s(" records ");
        typed_u(k[first + d / 7].records);
        edge_sel(sel[d % 7]);
        for (int n = 0; n < 2; n++) {
            edge_words(n ? "| fetch" : "fetch", o + n * 48, 4);
            edge_words("buffer", o + n * 48 + 8, 4);
            edge_words("tbuffer", o + n * 48 + 4, 4);
        }
        typed_s("\n");
    }
    return 0;
}

/* ---- OF: offsets around the stride ---- */
static int edge_offset_step(struct TypedContext* c) {
    static const uint32_t ofs[9] = {0, 4, 8, 12, 15, 16, 17, 20, 32};
    static const struct {
        uint32_t stride, records, swizzle;
    } k[8] = {{16, 64, 0}, {20, 64, 0},  {4, 64, 0}, {16, 2, 0},
              {4, 2, 0},   {0, 1024, 0}, {0, 20, 0}, {16, 64, 1}};
    edge_begin(c);
    for (int f = 0; f < 9; f++) {
        const uint32_t load = typed_mubuf(4, 0, ofs[f]);
        struct TypedVs v =
            typed_load_code(c, typed_mtbuf(11, 7, 4, 0, ofs[f]), load, load, TYPED_FS_PLAIN);
        /* the raw loads: buffer_load_dwordx2 */
        struct TypedVs w = typed_load_code(c, typed_mtbuf(11, 7, 4, 0, ofs[f]),
                                           0xE0342000u | ofs[f], load, TYPED_FS_PLAIN);
        for (int i = 0; i < 16; i++) {
            /* swizzled: element size 4, 16 records interleaved, 1 in the unused component */
            const uint32_t sw = k[i % 8].swizzle;
            typed_load_draw(c, i < 8 ? v : w, c->data, k[i % 8].stride, k[i % 8].records,
                            typed_word3(TYPED_SEL(4, 5, 0, 1), 11, 7) | (sw << 19) | (sw << 21), 3);
            if (sw)
                typed_tab(c, c->draws - 1)[1] |= 1u << 31;
        }
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    typed_s("32_32 FLOAT, DST_SEL XY01, vertices 0..2: value @ the byte offsets of X, Y in the "
            "buffer\n");
    for (int d = 0; d < c->draws; d++) {
        static const char* const path[3] = {"  fetch", "  tbuffer", "  buffer"};
        if (d % 16 >= 8)
            continue;
        typed_s("  offset ");
        typed_u(ofs[d / 16]);
        edge_words("V#", typed_tab(c, d), 4);
        typed_s("\n");
        for (int p = 0; p < 4; p++) {
            const uint32_t* o = p < 3 ? typed_out(c, d) + p * 4 : typed_out(c, d + 8) + 8;
            typed_s(p < 3 ? path[p] : "  dwordx2");
            for (int n = 0; n < 3; n++) {
                const uint32_t* e = o + n * 16;
                typed_s(n ? " |" : "");
                typed_raw(e, p < 3 ? 4 : 2);
                for (int q = 0; q < 2; q++) {
                    int at = -1;
                    for (int a = 0; a < 0x400 && at < 0; a++) {
                        int same = 1;
                        for (int b = 0; b < 4; b++)
                            same &= c->data[a + b] == ((const uint8_t*)(e + q))[b];
                        if (same)
                            at = a;
                    }
                    typed_s(q ? "," : " @");
                    if (at >= 0)
                        typed_u((unsigned)at);
                    else
                        typed_s("-");
                }
            }
            typed_s("\n");
        }
    }
    return 0;
}

/* ---- LE: loads of extreme patterns ---- */
static int edge_load_step(struct TypedContext* c, const struct EdgeCase* k, int count) {
    edge_begin(c);
    for (int i = 0; i < count; i++) {
        const uint32_t load = typed_mubuf(4, 0, 0);
        typed_load_draw(c,
                        typed_load_code(c, typed_mtbuf(k[i].dfmt, k[i].num, 4, 0, 0), load, load,
                                        TYPED_FS_PLAIN),
                        g_edge_bits, 4, 32, typed_word3(TYPED_XYZW, k[i].dfmt, k[i].num), 32);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < count; i++) {
        edge_format(k[i].dfmt, k[i].num);
        typed_s("\n  memory | fetch (buffer) | tbuffer | buffer\n");
        for (int v = 0; v < 32; v++) {
            const uint32_t* o = typed_out(c, i) + v * 16;
            typed_s(" ");
            typed_raw(k_edge_bits + v, 1);
            for (int p = 0; p < 3; p++) {
                typed_s(" |");
                typed_raw(o + p * 4, 4);
            }
            typed_s("\n");
        }
        typed_flush();
    }
    return 0;
}

/* ---- MT: memory types ---- */
/* Pass 0 stores and reads the memory back in a later draw of the same submit; pass 1 the same with
   TC_WB_ACTION_ENA in the ACQUIRE_MEM between them and before the fences. */
static int edge_mtype_step(struct TypedContext* c) {
    for (int pass = 0; pass < 2; pass++) {
        const uint32_t wb = pass ? 1u << 18 : 0;
        uint32_t* mem = (uint32_t*)c->image;
        edge_begin(c);
        for (uint32_t i = 0; i < 0x4000 / 4; i++)
            mem[i] = TYPED_UNREACHED;
        uint32_t* vs =
            typed_code(c, typed_vs_store_bin, sizeof(typed_vs_store_bin), TYPED_VS_STORE_AT_HASH);
        vs[TYPED_VS_STORE_AT_TYPED] = typed_mtbuf(4, 4, 1, 1, 0);
        vs[TYPED_VS_STORE_AT_UNTYPED] = 0xE0702000u; /* buffer_store_dword */
        for (uint32_t m = 0; m < 8; m++) {
            uint32_t* t = typed_tab(c, c->draws);
            const uint32_t w3 = typed_word3(TYPED_XYZW, 4, 4) | (m << 27);
            typed_vsharp(t, mem + m * 0x100, 16, 4, w3);
            typed_vsharp(t + 4, mem + m * 0x100 + 0x80, 16, 4, w3);
            typed_vsharp(t + 8, c->src + pass, 0, 64, typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, vs, TYPED_VS_STORE_RSRC1, t, 0, 4);
        }
        pm4_emit(&c->b, pm4_type3(0x46, 1));
        pm4_emit(&c->b, 0xFu | (4u << 8)); /* VS_PARTIAL_FLUSH */
        pm4_acquire_mem(&c->b, COHER_TC_ACTION_ENA | COHER_TCL1_ACTION_ENA | wb);
        const uint32_t load = typed_mtbuf(4, 4, 1, 0, 0);
        struct TypedVs v = typed_load_code(c, load, 0xE0302000u, load, TYPED_FS_PLAIN);
        for (uint32_t i = 0; i < 32; i++)
            typed_load_draw(c, v, mem + (i / 4) * 0x100 + (i & 1) * 0x80, 16, 4,
                            typed_word3(TYPED_XYZW, 4, 4) | ((i & 2 ? i / 4 : 0) << 27), 4);
        if (wb)
            pm4_acquire_mem(&c->b, COHER_TC_ACTION_ENA | COHER_TCL1_ACTION_ENA | wb);
        int r = typed_end(c);
        if (r < 0)
            return r;
        typed_s(pass ? "with TC_WB_ACTION_ENA" : "without TC_WB_ACTION_ENA");
        edge_words("source", c->src + pass, 1);
        typed_s("; GPU: fetch tbuffer, tbuffer, dword\n");
        for (uint32_t m = 0; m < 8; m++)
            for (int p = 0; p < 2; p++) {
                typed_s("  MTYPE ");
                typed_u(m);
                typed_s(p ? " buffer_store_dword" : " tbuffer_store     ");
                edge_words("CPU", mem + m * 0x100 + (uint32_t)p * 0x80, 1);
                for (int q = 0; q < 2; q++) {
                    const uint32_t* o = typed_out(c, 8 + (int)m * 4 + q * 2 + p);
                    edge_words(q ? "GPU, the same MTYPE" : "GPU, MTYPE 0", o, 1);
                    typed_raw(o + 4, 1);
                    typed_raw(o + 8, 1);
                }
                typed_s("\n");
            }
        typed_flush();
    }
    return 0;
}

/* ---- BC in 1D tiling ---- */
static int edge_bc_step(struct TypedContext* c) {
    static const struct {
        uint8_t dfmt, num, bytes, block[16];
    } k[5] = {
        {38, 0, 8, {0xB4, 0x32, 0, 0, 0, 0, 0, 0}},
        {38, 1, 8, {0x5A, 0xD2, 0, 0, 0, 0, 0, 0}},
        {39, 0, 16, {0xB4, 0x32, 0, 0, 0, 0, 0, 0, 0x5A, 0x32, 0, 0, 0, 0, 0, 0}},
        {39, 1, 16, {0x5A, 0xD2, 0, 0, 0, 0, 0, 0, 0xB4, 0x32, 0, 0, 0, 0, 0, 0}},
        {40, 0, 16, {0x63, 0x2B, 0x4D, 0x31, 0x67, 0x12, 0x4D, 0x74, 0x01, 0, 0, 0, 0, 0, 0, 0}}};
    edge_begin(c);
    uint32_t* vs =
        typed_code(c, typed_vs_image_bin, sizeof(typed_vs_image_bin), TYPED_VS_IMAGE_AT_HASH);
    for (uint32_t i = 0; i < 5; i++) {
        /* 64 x 64 texels, every block the same: the place of a block does not matter */
        uint8_t* m = c->image + i * 0x2000;
        for (uint32_t b = 0; b < 0x2000; b++)
            m[b] = k[i].block[b % k[i].bytes];
        for (int s = 0; s < 5; s++) {
            uint32_t* t = typed_tab(c, c->draws);
            typed_tsharp(t, m, 64, 64, k_typed_sel[s].sel, k[i].dfmt, k[i].num);
            t[3] = (t[3] & ~(31u << 20)) | (13u << 20); /* Thin1dThin */
            typed_ssharp(t + 8);
            typed_vsharp(t + 12, typed_out(c, c->draws), 0, TYPED_OUT_DW * 4,
                         typed_word3(TYPED_XYZW, 4, 4));
            typed_draw(c, vs, TYPED_VS_IMAGE_RSRC1, t, 0, 1);
        }
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int d = 0; d < c->draws; d++) {
        static const char* const name[6] = {"load",     "sample",   "gather X",
                                            "gather Y", "gather Z", "gather W"};
        typed_s(k[d / 5].dfmt == 38 ? "  BC4 " : k[d / 5].dfmt == 39 ? "  BC5 " : "  BC6 ");
        typed_s(k_typed_num[k[d / 5].num]);
        edge_sel(k_typed_sel[d % 5].sel);
        for (int p = 0; p < 6; p++)
            edge_words(name[p], typed_out(c, d) + p * 4, 4);
        typed_s("\n");
    }
    return 0;
}

/* ---- RT: render targets ---- */
struct EdgeTarget {
    uint8_t dfmt, num, swaps; /* COMP_SWAP values, one bit each */
    uint8_t colors;           /* k_edge_color rows, one bit each */
    uint8_t masks;            /* 0: CB_TARGET_MASK 15; 1: colour 0 with each of its bits */
};
static const uint32_t k_edge_color[8][4] = {
    {0x3EB33333, 0x3F000000, 0x3F266666, 0x3F800000}, /* 0.35 0.5 0.65 1 */
    {0x3F800000, 0x00000000, 0x00000000, 0x00000000}, /* one component each */
    {0x00000000, 0x3F800000, 0x00000000, 0x00000000},
    {0x00000000, 0x00000000, 0x3F800000, 0x00000000},
    {0x00000000, 0x00000000, 0x00000000, 0x3F800000},
    {0xBF800000, 0x40200000, 0x3E2AAAAB, 0xBEB33333}, /* -1 2.5 1/6 -0.35 */
    {0x7F800000, 0x7FC00000, 0xFF800000, 0x501502F9}, /* inf NaN -inf 1e10 */
    {0x00000007, 0x00000102, 0x80000000, 0x00010003}, /* integers */
};
static const uint32_t (*g_edge_color)[4] = k_edge_color;
static int edge_target_step(struct TypedContext* c, const struct EdgeTarget* k, int count) {
    static const uint32_t w = 256, h = 8;
    static uint8_t of[TYPED_RTS][4];
    int n = 0;
    for (int i = 0; i < count; i++)
        for (uint32_t s = 0; s < 4; s++)
            for (uint32_t e = 0; e < 8; e++)
                if ((k[i].swaps >> s & 1) && (k[i].colors >> e & 1) && n < (int)TYPED_RTS) {
                    of[n][0] = (uint8_t)i;
                    of[n][1] = (uint8_t)s;
                    of[n][2] = k[i].masks ? 0 : (uint8_t)e;
                    of[n++][3] = k[i].masks ? (uint8_t)(1u << e) : 15;
                }
    edge_begin(c);
    for (int i = 0; i < n; i++)
        for (uint32_t j = 0; j < TYPED_RT_BYTES / 4; j++)
            /* 16-bit texels: a91b and its inverse, so a bit that is not written differs between two
               neighbours */
            ((uint32_t*)(g_edge_rt + TYPED_RT_BYTES * (uint32_t)i))[j] =
                edge_bytes(k[of[i][0]].dfmt) == 2 ? 0x56E4A91Bu : TYPED_UNREACHED;
    struct PM4Builder* b = &c->b;
    {
        const uint64_t a = (uint64_t)(uintptr_t)g_edge_ps;
        const uint32_t r[4] = {(uint32_t)(a >> 8), (uint32_t)(a >> 40), TYPED_PS_COLOR_RSRC1,
                               4u << 1};
        const uint32_t sc[2] = {0, w | (h << 16)};
        pm4_set_sh_regs(b, SH_PS_PGM_LO, r, 4);
        pm4_set_context_regs(b, CTX_SCREEN_SCISSOR, sc, 2);
        pm4_set_context_regs(b, CTX_GENERIC_SCISSOR, sc, 2);
    }
    uint32_t* cover =
        typed_code(c, typed_vs_cover_bin, sizeof(typed_vs_cover_bin), TYPED_VS_COVER_AT_HASH);
    pm4_set_uconfig_reg(b, UCFG_PRIMITIVE_TYPE, 4); /* triangle list */
    for (int i = 0; i < n; i++) {
        const struct EdgeTarget* e = k + of[i][0];
        const uint64_t a = (uint64_t)(uintptr_t)(g_edge_rt + TYPED_RT_BYTES * (uint32_t)i);
        const uint64_t p = (uint64_t)(uintptr_t)cover;
        const int norm = e->num <= 1 || e->num == 6, integer = e->num == 4 || e->num == 5;
        const uint32_t info = ((uint32_t)e->dfmt << 2) | ((uint32_t)e->num << 8) |
                              ((uint32_t)of[i][1] << 11) | (norm ? 1u << 15 : 1u << 18) |
                              (integer ? 1u << 16 : 0);
        const uint32_t cb[14] = {(uint32_t)(a >> 8),
                                 w / 8 - 1,
                                 w * h / 64 - 1,
                                 0,
                                 info,
                                 8u}; /* tile index 8: linear aligned */
        const uint32_t vs[4] = {(uint32_t)(p >> 8), (uint32_t)(p >> 40), TYPED_VS_COVER_RSRC1, 0};
        pm4_set_context_regs(b, CTX_CB_COLOR0_BASE, cb, 14);
        pm4_emit(b, 0xC0001000u);
        pm4_emit(b, w | (h << 16));
        pm4_set_sh_regs(b, SH_VS_PGM_LO, vs, 4);
        pm4_set_context_reg(b, CTX_COLOR_TARGET_MASK, of[i][3]);
        pm4_set_sh_regs(b, SH_PS_USER_DATA_0, g_edge_color[of[i][2]], 4);
        pm4_draw_index_auto(b, 3);
        my_memcpy(typed_tab(c, i) + 20, &info, 4);
    }
    pm4_emit(b, pm4_type3(0x46, 1));
    pm4_emit(b, 0x10u | (4u << 8)); /* PS_PARTIAL_FLUSH */
    pm4_acquire_mem(b, COHER_RT_TO_TEXTURE);
    pm4_set_uconfig_reg(b, UCFG_PRIMITIVE_TYPE, 1);
    pm4_set_context_reg(b, CTX_COLOR_TARGET_MASK, 0);
    uint32_t* vs =
        typed_code(c, typed_vs_image_bin, sizeof(typed_vs_image_bin), TYPED_VS_IMAGE_AT_HASH);
    for (int i = 0; i < n; i++) {
        uint32_t* t = typed_tab(c, i);
        const struct EdgeTarget* e = k + of[i][0];
        typed_tsharp(t, g_edge_rt + TYPED_RT_BYTES * (uint32_t)i, w, h, TYPED_XYZW, e->dfmt,
                     e->num == 6 ? 9u : e->num); /* SRGB: CB number type 6, T# number format 9 */
        typed_ssharp(t + 8);
        typed_vsharp(t + 12, typed_out(c, i), 0, TYPED_OUT_DW * 4, typed_word3(TYPED_XYZW, 4, 4));
        typed_draw(c, vs, TYPED_VS_IMAGE_RSRC1, t, 0, 1);
    }
    int r = typed_end(c);
    if (r < 0)
        return r;
    for (int i = 0; i < n; i++) {
        const struct EdgeTarget* e = k + of[i][0];
        const uint8_t* m = g_edge_rt + TYPED_RT_BYTES * (uint32_t)i;
        const uint32_t bytes = edge_bytes(e->dfmt);
        const uint32_t step = bytes == 2 ? 4 : bytes, end = bytes * w * h;
        uint32_t odd = step;
        while (odd < end && m[odd] == m[odd - step])
            odd++;
        typed_s("  ");
        if (e->num == 6)
            typed_s("8_8_8_8 SRGB");
        else
            edge_format(e->dfmt, e->num);
        typed_s(" COMP_SWAP ");
        typed_u(of[i][1]);
        typed_s(" mask ");
        typed_u(of[i][3]);
        edge_words("CB_INFO", typed_tab(c, i) + 20, 1);
        edge_words("export", g_edge_color[of[i][2]], 4);
        edge_words("memory", (const uint32_t*)m, (int)(bytes + 3) / 4);
        if (odd == end)
            typed_s(" (all pixels)");
        else {
            typed_s(" (PIXELS DIFFER: x ");
            typed_u(odd / bytes % w);
            typed_s(" y ");
            typed_u(odd / bytes / w);
            typed_raw((const uint32_t*)(m + odd / step * step), (int)(step + 3) / 4);
            typed_s(", last");
            typed_raw((const uint32_t*)(m + end - step), (int)(step + 3) / 4);
            typed_s(")");
        }
        edge_words("image_load", typed_out(c, i), 4);
        typed_s("\n");
    }
    return 0;
}

/* ---- the steps ---- */
static const struct EdgeCase k_edge_e11[] = {{6, 7}, {7, 7}},
                             k_edge_e16[] = {{12, 7}, {12, 0}, {12, 1}, {12, 2}, {12, 3}, {12, 6}},
                             k_edge_e16i[] = {{12, 4}, {12, 5}},
                             k_edge_e8[] = {{10, 0}, {10, 1}, {10, 2}, {10, 3},
                                            {10, 6}, {10, 4}, {10, 5}},
                             k_edge_e2[] = {{9, 0}, {9, 1}, {9, 2}, {9, 3}, {9, 4}, {9, 5}},
                             k_edge_ex[] = {{8, 0}, {8, 1}, {8, 2}, {8, 3}, {8, 4}, {8, 5}},
                             k_edge_e32[] = {{4, 7}, {4, 4}, {4, 5}, {4, 0}, {4, 2}},
                             k_edge_x32[] = {{4, 1}, {4, 3}, {4, 6}, {14, 0}, {14, 1}},
                             k_edge_xnz[] = {{9, 6}, {8, 6}},
                             k_edge_x11[] = {{6, 0}, {6, 1}, {6, 4}, {6, 5}, {7, 0}, {7, 4}},
                             k_edge_l8[] = {{10, 0}, {10, 1}, {10, 2}, {10, 3},
                                            {10, 4}, {10, 5}, {10, 6}},
                             k_edge_l16[] = {{5, 0}, {5, 1}, {5, 2}, {5, 3},
                                             {5, 4}, {5, 5}, {5, 6}, {5, 7}},
                             k_edge_l2[] = {{9, 0}, {9, 1}, {9, 2}, {9, 3}, {9, 4}, {9, 5},
                                            {8, 0}, {8, 1}, {8, 2}, {8, 3}, {8, 4}, {8, 5}},
                             k_edge_l11[] = {{6, 7}, {7, 7}};
static const struct EdgeTarget
    k_edge_rt16[] = {{16, 0, 3, 0x7F}, {17, 0, 15, 0x3F}},
    k_edge_rt5551[] = {{18, 0, 15, 0x7F}, {19, 0, 15, 0x1F}},
    k_edge_rtmask[] = {{18, 0, 15, 0x0F, 1}, {17, 0, 15, 0x0F, 1}, {10, 0, 15, 0x0F, 1}},
    k_edge_rt10[] = {{8, 0, 15, 0x3F}, {9, 0, 15, 0x3F}},
    k_edge_rt10s[] = {{9, 1, 3, 0x7F}, {9, 4, 3, 0x80}, {9, 5, 3, 0x80},
                      {8, 1, 1, 0x7F}, {8, 4, 3, 0x80}, {8, 5, 1, 0x80}},
    k_edge_rt11[] = {{6, 7, 3, 0x7F}, {7, 7, 3, 0x7F}},
    k_edge_rt8[] = {{10, 0, 15, 0x7F}, {10, 1, 1, 0x7F}, {10, 4, 1, 0x80}, {10, 6, 1, 0x7F}},
    k_edge_rt32[] = {{4, 7, 1, 0x7F}, {4, 4, 1, 0x80}, {4, 5, 1, 0x80}, {14, 7, 1, 0x61}},
    k_edge_rt32u[] = {{4, 0, 1, 0xFF}}, k_edge_rt32n[] = {{4, 1, 1, 0xFF}},
    k_edge_rt32x[] = {{11, 0, 1, 0x61}, {14, 0, 1, 0x61}},
    k_edge_rt32s[] = {{4, 2, 1, 0xE1}, {4, 3, 1, 0xE1}};
#define EDGE_N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* The steps shadPS4 dc908648 asserts in come last, then the targets no format table lists. */
static const char* const k_edge_name[] = {"V_8_16",
                                          "V_32",
                                          "V_packed",
                                          "F0",
                                          "OF",
                                          "LE_8",
                                          "LE_16",
                                          "LE_10",
                                          "LE_11",
                                          "E_11",
                                          "E_16",
                                          "E_16_int",
                                          "E_8",
                                          "E_2_10",
                                          "E_10_2",
                                          "E_32",
                                          "SE_8_16",
                                          "SE_10",
                                          "SE_11",
                                          "SE_32",
                                          "MT",
                                          "BC",
                                          "RT_8",
                                          "RT_16",
                                          "RT_5551_4444",
                                          "RT_10",
                                          "RT_10_other",
                                          "RT_11",
                                          "RT_32",

                                          "RT_mask",
                                          "EX_F0_N6",
                                          "EX_F0_15",
                                          "EX_V_packed",
                                          "EX_V_32",
                                          "EX_E_NZ",
                                          "EX_E_11",
                                          "EX_E_32",
                                          "RT_32_UNORM",
                                          "EX_RT_32_SNORM",
                                          "EX_RT_32_wide",
                                          "EX_RT_32_scaled"};
static int edge_step(struct TypedContext* c, int k) {
    static const uint8_t d8[2] = {10, 12}, d10[2] = {9, 8}, d11[2] = {6, 7}, d32[1] = {14},
                         all[7] = {0, 1, 2, 3, 4, 5, 6}, six[6] = {0, 1, 2, 3, 4, 5}, f[1] = {7},
                         three[3] = {4, 5, 7};
    int r;
    switch (k) {
    case 0:
        g_typed_mubuf_fetch = 1;
        return typed_load_step(c, 0x0A17, 2, 0, 5, 0);
    case 1:
        g_typed_mubuf_fetch = 1;
        return typed_load_step(c, 0x3408, 0, 0, 5, 0);
    case 2:
        g_typed_mubuf_fetch = 1;
        return typed_load_step(c, 0x01E0, 0, 0, 5, 0);
    case 3:
        return edge_format0_step(c, 0, 8);
    case 4:
        return edge_offset_step(c);
    case 5:
        return edge_load_step(c, k_edge_l8, EDGE_N(k_edge_l8));
    case 6:
        return edge_load_step(c, k_edge_l16, EDGE_N(k_edge_l16));
    case 7:
        return edge_load_step(c, k_edge_l2, EDGE_N(k_edge_l2));
    case 8:
        return edge_load_step(c, k_edge_l11, EDGE_N(k_edge_l11));
    case 9:
        return edge_store_step(c, k_edge_e11, EDGE_N(k_edge_e11));
    case 10:
        return edge_store_step(c, k_edge_e16, EDGE_N(k_edge_e16));
    case 11:
        return edge_store_step(c, k_edge_e16i, EDGE_N(k_edge_e16i));
    case 12:
        return edge_store_step(c, k_edge_e8, EDGE_N(k_edge_e8));
    case 13:
        return edge_store_step(c, k_edge_e2, EDGE_N(k_edge_e2));
    case 14:
        return edge_store_step(c, k_edge_ex, EDGE_N(k_edge_ex));
    case 15:
        return edge_store_step(c, k_edge_e32, EDGE_N(k_edge_e32));
    case 16:
        r = edge_store_sel_step(c, d8, 1, all, 7);
        return r < 0 ? r : edge_store_sel_step(c, d8 + 1, 1, all, 7);
    case 17:
        r = edge_store_sel_step(c, d10, 1, six, 6);
        return r < 0 ? r : edge_store_sel_step(c, d10 + 1, 1, six, 6);
    case 18:
        return edge_store_sel_step(c, d11, 2, f, 1);
    case 19:
        return edge_store_sel_step(c, d32, 1, three, 3);
    case 20:
        return edge_mtype_step(c);
    case 21:
        return edge_bc_step(c);
    case 22:
        return edge_target_step(c, k_edge_rt8, EDGE_N(k_edge_rt8));
    case 23:
        return edge_target_step(c, k_edge_rt16, EDGE_N(k_edge_rt16));
    case 24:
        return edge_target_step(c, k_edge_rt5551, EDGE_N(k_edge_rt5551));
    case 25:
        return edge_target_step(c, k_edge_rt10, EDGE_N(k_edge_rt10));
    case 26:
        return edge_target_step(c, k_edge_rt10s, EDGE_N(k_edge_rt10s));
    case 27:
        return edge_target_step(c, k_edge_rt11, EDGE_N(k_edge_rt11));
    case 28:
        return edge_target_step(c, k_edge_rt32, EDGE_N(k_edge_rt32));
    case 29:
        return edge_target_step(c, k_edge_rtmask, EDGE_N(k_edge_rtmask));
    case 30:
        return edge_format0_step(c, 8, 2);
    case 31:
        return edge_format0_step(c, 10, 1);
    case 32:
        g_typed_mubuf_fetch = 1;
        return typed_load_step(c, 0x01E0, 1, 0, 5, 0);
    case 33:
        g_typed_mubuf_fetch = 1;
        return typed_load_step(c, 0x3408, 1, 0, 5, 0);
    case 34:
        return edge_store_step(c, k_edge_xnz, EDGE_N(k_edge_xnz));
    case 35:
        return edge_store_step(c, k_edge_x11, EDGE_N(k_edge_x11));
    case 36:
        return edge_store_step(c, k_edge_x32, EDGE_N(k_edge_x32));
    case 37:
        return edge_target_step(c, k_edge_rt32u, EDGE_N(k_edge_rt32u));
    case 38:
        return edge_target_step(c, k_edge_rt32n, EDGE_N(k_edge_rt32n));
    case 39:
        return edge_target_step(c, k_edge_rt32x, EDGE_N(k_edge_rt32x));
    default:
        return edge_target_step(c, k_edge_rt32s, EDGE_N(k_edge_rt32s));
    }
}
