#!/usr/bin/env python3
"""Generates shaders/vs_typed.s and shaders/vs_typed.h: the shader templates of TYPED_TEST
(src/typed_test.h). typed_test.h writes the tbuffer / buffer format instruction of a case and a
hash of its own into a copy of the template (offsets: the *_AT_* defines).

typed_vs_load   VS, user data s[0:1] fetch shader, s[2:3] table (dword 0 the V# of the case, dword 4
                the result V#). v[4:7], v[8:11] and v[12:15] start as 0xA5A5A5A5. Calls the fetch
                shader (v[4:7]), then loads the same V# with a tbuffer_load_format (AT_TYPED) into
                v[8:11] and with a buffer_load_format (AT_UNTYPED) into v[12:15]; stores the three at
                +0, +16, +32 of 64 bytes per vertex.
typed_vs_store  VS, user data s[0:1] table (dword 0 the V# of the typed store, dword 4 of the
                untyped store, dword 8 the source V#). Loads four source dwords at 16 * vertex index
                and stores them with a tbuffer_store_format (AT_TYPED) and a buffer_store_format
                (AT_UNTYPED), both with the vertex index.
typed_vs_image  VS, user data s[0:1] table (dword 0 the T#, dword 8 the S#, dword 12 the result V#).
                image_load at x = vertex index, y = 0; image_sample_lz and four image_gather4_lz (one
                DMASK bit each) at the centre. 96 bytes per vertex: load, sample, gather X, Y, Z, W.
typed_vs_istore VS, user data s[0:1] table (dword 0 the T#, dword 8 the source V#). Stores the four
                source dwords at 16 * vertex index with image_store (AT_TYPED) at x = vertex index,
                y = 0.
typed_ps        PS: exports 0 (never runs: every vertex is outside the clip volume).
typed_vs_cover  VS, no user data: one triangle over the whole viewport from the vertex index.
typed_ps_color  PS, user data s[0:3]: exported to MRT0 as four 32-bit values.
Fetch shaders are built by typed_test.h.

Needs llvm-mc-18 (-mcpu=bonaire). Run from the project root."""
import os, re, struct, subprocess, sys

PRE = ["v_mov_b32 v%d, 0xa5a5a5a5" % i for i in range(4, 16)]
CULL = [
    "v_mov_b32 v1, -2.0",
    "v_mov_b32 v2, 0",
    "v_mov_b32 v3, 1.0",
    "exp param0 v2, v2, v2, v2",
    "exp pos0 v1, v1, v2, v3 done",
]
SHADERS = [
    ("typed_vs_load", 0xA2A0E001, PRE + [
        "s_swappc_b64 s[0:1], s[0:1]",
        "s_load_dwordx4 s[8:11], s[2:3], 0x0",
        "s_load_dwordx4 s[12:15], s[2:3], 0x4",
        "s_waitcnt lgkmcnt(0)",
        "@TYPED tbuffer_load_format_xyzw v[8:11], v0, s[8:11], dfmt:11, nfmt:7, 0 idxen",
        "@UNTYPED buffer_load_format_xyzw v[12:15], v0, s[8:11], 0 idxen",
        "s_waitcnt vmcnt(0)",
        "v_lshlrev_b32 v16, 6, v0",
        "buffer_store_dwordx4 v[4:7], v16, s[12:15], 0 offen",
        "buffer_store_dwordx4 v[8:11], v16, s[12:15], 0 offen offset:16",
        "buffer_store_dwordx4 v[12:15], v16, s[12:15], 0 offen offset:32",
        "s_waitcnt vmcnt(0) expcnt(0)",
    ] + CULL),
    ("typed_vs_store", 0xA2A0E002, [
        "s_load_dwordx4 s[4:7], s[0:1], 0x0",
        "s_load_dwordx4 s[8:11], s[0:1], 0x4",
        "s_load_dwordx4 s[12:15], s[0:1], 0x8",
        "s_waitcnt lgkmcnt(0)",
        "v_lshlrev_b32 v8, 4, v0",
        "buffer_load_dwordx4 v[4:7], v8, s[12:15], 0 offen",
        "s_waitcnt vmcnt(0)",
        "@TYPED tbuffer_store_format_xyzw v[4:7], v0, s[4:7], dfmt:11, nfmt:7, 0 idxen",
        "@UNTYPED buffer_store_format_xyzw v[4:7], v0, s[8:11], 0 idxen",
        "s_waitcnt vmcnt(0) expcnt(0)",
    ] + CULL),
    ("typed_vs_image", 0xA2A0E004, [
        "s_load_dwordx8 s[8:15], s[0:1], 0x0",
        "s_load_dwordx4 s[4:7], s[0:1], 0x8",
        "s_load_dwordx4 s[16:19], s[0:1], 0xc",
        "v_mov_b32 v1, 0",
        "v_mov_b32 v2, 0.5",
        "v_mov_b32 v3, 0.5",
        "s_waitcnt lgkmcnt(0)",
        "image_load v[4:7], v[0:1], s[8:15] dmask:0xf unorm",
        "image_sample_lz v[8:11], v[2:3], s[8:15], s[4:7] dmask:0xf",
        "image_gather4_lz v[12:15], v[2:3], s[8:15], s[4:7] dmask:0x1",
        "image_gather4_lz v[16:19], v[2:3], s[8:15], s[4:7] dmask:0x2",
        "image_gather4_lz v[20:23], v[2:3], s[8:15], s[4:7] dmask:0x4",
        "image_gather4_lz v[24:27], v[2:3], s[8:15], s[4:7] dmask:0x8",
        "s_waitcnt vmcnt(0)",
        "v_mul_u32_u24 v28, 0x60, v0",
    ] + ["buffer_store_dwordx4 v[%d:%d], v28, s[16:19], 0 offen offset:%d" % (4 + 4 * i, 7 + 4 * i,
                                                                             16 * i)
         for i in range(6)] + [
        "s_waitcnt vmcnt(0) expcnt(0)",
    ] + CULL),
    ("typed_vs_istore", 0xA2A0E005, [
        "s_load_dwordx8 s[8:15], s[0:1], 0x0",
        "s_load_dwordx4 s[4:7], s[0:1], 0x8",
        "v_mov_b32 v1, 0",
        "v_lshlrev_b32 v8, 4, v0",
        "s_waitcnt lgkmcnt(0)",
        "buffer_load_dwordx4 v[4:7], v8, s[4:7], 0 offen",
        "s_waitcnt vmcnt(0)",
        "@TYPED image_store v[4:7], v[0:1], s[8:15] dmask:0xf unorm glc",
        "s_waitcnt vmcnt(0) expcnt(0)",
    ] + CULL),
    ("typed_vs_cover", 0xA2A0E006, [
        "v_and_b32 v1, 1, v0",
        "v_lshrrev_b32 v2, 1, v0",
        "v_cvt_f32_u32 v1, v1",
        "v_cvt_f32_u32 v2, v2",
        "v_mad_f32 v1, 4.0, v1, -1.0",
        "v_mad_f32 v2, 4.0, v2, -1.0",
        "v_mov_b32 v3, 0",
        "v_mov_b32 v4, 1.0",
        "exp param0 v3, v3, v3, v3",
        "exp pos0 v1, v2, v3, v4 done",
    ]),
    ("typed_ps_color", 0xA2A0E007, [
        "v_mov_b32 v0, s0",
        "v_mov_b32 v1, s1",
        "v_mov_b32 v2, s2",
        "v_mov_b32 v3, s3",
        "exp mrt0 v0, v1, v2, v3 done vm",
    ]),
    ("typed_ps", 0xA2A0E003, [
        "v_mov_b32 v0, 0",
        "exp mrt0 v0, v0, v0, v0 done vm",
    ]),
]


def assemble(text):
    p = subprocess.run(["llvm-mc-18", "-triple=amdgcn", "-mcpu=bonaire", "-filetype=obj", "-o",
                        "/tmp/vs_typed.o", "-"], input=text, capture_output=True, text=True)
    if p.returncode:
        sys.exit(p.stderr)
    subprocess.run(["llvm-objcopy-18", "-O", "binary", "--only-section=.text", "/tmp/vs_typed.o",
                    "/tmp/vs_typed.bin"], check=True)
    d = open("/tmp/vs_typed.bin", "rb").read()
    return list(struct.unpack("<%dI" % (len(d) // 4), d))


def regs_used(lines):
    r = {"v": 0, "s": 0}
    for ln in lines:
        for k, a, b in re.findall(r"\b([vs])\[(\d+):(\d+)\]", ln):
            r[k] = max(r[k], int(b))
        for k, a in re.findall(r"\b([vs])(\d+)\b", ln):
            r[k] = max(r[k], int(a))
    return r["v"], r["s"]


root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sh = os.path.join(root, "shaders")
src = ["; TYPED_TEST shader templates, generated by tools/gen_vs_typed.py"]
out = ["#pragma once", "#include <stdint.h>", "",
       "// TYPED_TEST shader templates: shaders/vs_typed.s, generated by tools/gen_vs_typed.py",
       "// (its docstring has the inputs and table layouts).", ""]
for name, h, body in SHADERS:
    # The header token as raw words: llvm-mc would encode a small literal as an inline constant.
    lines = [".long 0xbeeb03ff", ".long 0x7fff"]
    at = []
    for ln in body:
        if ln[0] == "@":
            tag, ln = ln[1:].split(" ", 1)
            at.append((tag, len(assemble("\n".join(lines) + "\n"))))
        lines.append(ln)
    lines.append("s_endpgm")
    words = assemble("\n".join(lines) + "\n")
    if len(words) % 2:
        lines.insert(len(lines) - 1, "s_nop 0")
        words = assemble("\n".join(lines) + "\n")
    lines[1] = ".long 0x%x" % (len(words) // 2 - 1)
    words = assemble("\n".join(lines) + "\n")
    src += ["; ---- %s ----" % name] + lines
    vmax, smax = regs_used(lines)
    # + 2: VCC (the header token writes vcc_hi)
    rsrc1 = (((smax + 3 + 7) // 8 - 1) << 6) | ((vmax + 1 + 3) // 4 - 1)
    out.append("#define %s_RSRC1 0x%08Xu /* v0-v%d, s0-s%d + VCC */" %
               (name.upper(), rsrc1, vmax, smax))
    for tag, o in at:
        out.append("#define %s_AT_%s %d" % (name.upper(), tag, o))
    out.append("#define %s_AT_HASH %d" % (name.upper(), len(words) + 5))
    words += [0x5362724F, 0x00726468, (len(words) * 4) << 8, 0, 0xDEADBEEF, h, 0]
    out.append("static const uint32_t %s_bin[] __attribute__((aligned(256))) = {" % name)
    for i in range(0, len(words), 8):
        out.append("    " + " ".join("0x%08X," % x for x in words[i:i + 8]))
    out += ["};", ""]
open(os.path.join(sh, "vs_typed.s"), "w").write("\n".join(src) + "\n")
open(os.path.join(sh, "vs_typed.h"), "w").write("\n".join(out))
print("shaders: " + ", ".join(n for n, _, _ in SHADERS))
