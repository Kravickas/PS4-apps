// Direct memory release test: kernel return codes and the virtual mappings left behind.
// Results go to the screen and /data/dmem_results.txt (fallback /temp0/). Addresses are printed
// relative to each test's own block, so a PS4 log and a shadPS4 log diff line for line.
//   phys:  A allocated  F free
//   va:    M mapped, data intact   m mapped, data changed   n mapped, no CPU read
//          r mapped, backing released (not read)   . unmapped

#include <stddef.h>
#include <stdint.h>

#ifdef DMEM_SDK10
// a package for one SDK version from 10.00 (make SDK10=1 SDK=0x...): that version only, no chain
static const uint32_t g_chain_sdks[] = {DMEM_SDK10};
static const int g_chain_n = 1;
#define DMEM_CHAIN_STATE "dmem_chain10.state"
#else
#include "sdk_chain.h"
#define DMEM_CHAIN_STATE "dmem_chain.state"
#endif

extern "C" {
// the process SDK version (from the executable's process parameter): the kernel picks some
// behaviour by it, so every run names it
int32_t sceKernelGetCompiledSdkVersion(uint32_t* version);
// replaces this process with another executable of the package (the next SDK version)
int32_t sceSystemServiceLoadExec(const char* path, const char* args[]);
[[nodiscard]] int32_t sceKernelAllocateDirectMemory(long search_start, long search_end, size_t len,
                                      size_t alignment, int memory_type, long* phys_out);
[[nodiscard]] int32_t sceKernelMapDirectMemory(void** addr, size_t len, int prot, int flags, long phys,
                                 size_t alignment);
[[nodiscard]] int32_t sceKernelMunmap(void* addr, size_t len);
[[nodiscard]] int32_t sceKernelReleaseDirectMemory(long start, size_t len);
// OpenOrbis declares this void; libkernel returns the ioctl result (0x17904: mov eax, ebx).
[[nodiscard]] int32_t sceKernelCheckedReleaseDirectMemory(long start, size_t len);
[[nodiscard]] int32_t sceKernelDirectMemoryQuery(long offset, int32_t flags, void* info, size_t info_size);
[[nodiscard]] int32_t sceKernelQueryMemoryProtection(void* addr, void** start, void** end, int32_t* prot);
[[nodiscard]] int32_t sceKernelEnableDmemAliasing(void);
[[nodiscard]] int32_t sceKernelMtypeprotect(const void* addr, size_t len, int32_t mtype, int32_t prot);
[[nodiscard]] int32_t sceKernelMprotect(const void* addr, size_t len, int32_t prot);
// OpenOrbis declares the last two by value; libkernel stores through them (0x19019, 0x19027).
[[nodiscard]] int32_t sceKernelAvailableDirectMemorySize(long search_start, long search_end, size_t alignment,
                                           long* phys_out, size_t* size_out);
// Not in the OpenOrbis headers; argument registers from libkernel 0x19d80 / 0x19f30.
[[nodiscard]] int32_t sceKernelMemoryPoolExpand(uint64_t search_start, uint64_t search_end, uint64_t len,
                                  uint64_t alignment, uint64_t* phys_out);
[[nodiscard]] int32_t sceKernelMemoryPoolReserve(void* addr_in, uint64_t len, uint64_t alignment, int32_t flags,
                                   void** addr_out);
[[nodiscard]] int32_t sceKernelMemoryPoolCommit(void* addr, uint64_t len, int32_t type, int32_t prot,
                                  int32_t flags);
[[nodiscard]] int32_t sceKernelMemoryPoolDecommit(void* addr, uint64_t len, int32_t flags);
// libkernel 0x19e80: ioctl 0x4010a802 into 16 bytes, copies min(size, 0x10); no null check.
[[nodiscard]] int32_t sceKernelMemoryPoolGetBlockStats(void* stats, size_t size);
[[nodiscard]] int32_t sceKernelGetDirectMemoryType(long start, int32_t* type, long* region_start,
                                     long* region_end);
[[nodiscard]] int32_t sceKernelVirtualQuery(const void* addr, int32_t flags, void* info, size_t info_size);
[[nodiscard]] int32_t sceKernelMapFlexibleMemory(void** addr, size_t len, int32_t prot, int32_t flags);
[[nodiscard]] int32_t sceKernelMmap(void* addr, size_t len, int32_t prot, int32_t flags, int32_t fd, long offset,
                      void** res);
int32_t sceKernelUnlink(const char* path);
long sceKernelLseek(int32_t fd, long offset, int whence);
long sceKernelGetDirectMemorySize(void);
int sceKernelUsleep(unsigned int usec);
int sceKernelOpen(const char* path, int flags, unsigned short mode);
long sceKernelWrite(int fd, const void* buf, unsigned long nbytes);
int sceKernelClose(int fd);
int sceKernelFsync(int fd);
int32_t sceVideoOutOpen(int32_t user_id, int32_t bus_type, int32_t index, const void* param);
void sceVideoOutSetBufferAttribute(void* attr, uint32_t format, uint32_t tmode, uint32_t aspect,
                                   uint32_t w, uint32_t h, uint32_t pitch);
int32_t sceVideoOutRegisterBuffers(int32_t handle, int32_t start, void* const* addrs, int32_t num,
                                   const void* attr);
int32_t sceVideoOutSubmitFlip(int32_t handle, int32_t buf, uint32_t mode, int64_t arg);
int32_t sceVideoOutSetFlipRate(int32_t handle, int32_t rate);
int32_t sceVideoOutGetFlipStatus(int32_t handle, void* status);
[[nodiscard]] int32_t sceKernelReserveVirtualRange(void** addr, size_t len, int32_t flags, size_t alignment);
[[nodiscard]] int32_t sceKernelMapNamedDirectMemory(void** addr, size_t len, int32_t prot, int32_t flags, long phys,
                                      size_t alignment, const char* name);
[[nodiscard]] int32_t sceKernelMapNamedFlexibleMemory(void** addr, size_t len, int32_t prot, int32_t flags,
                                        const char* name);
[[nodiscard]] int32_t sceKernelSetVirtualRangeName(const void* addr, size_t len, const char* name);
// orbis/libkernel.h declares it without parameters; the signature as libkernel exports it
[[nodiscard]] int32_t sceKernelMapNamedSystemFlexibleMemory(void** addr, size_t len, int32_t prot, int32_t flags,
                                              const char* name);
[[nodiscard]] int32_t sceKernelReleaseFlexibleMemory(void* addr, size_t len);
[[nodiscard]] int32_t sceKernelAvailableFlexibleMemorySize(size_t* size);
[[nodiscard]] int32_t sceKernelBatchMap(void* entries, int32_t count, int32_t* processed);
[[nodiscard]] int32_t sceKernelBatchMap2(void* entries, int32_t count, int32_t* processed, int32_t flags);
[[nodiscard]] int32_t sceKernelMemoryPoolBatch(const void* entries, int32_t count, int32_t* processed,
                                 int32_t flags);
[[nodiscard]] int32_t sceKernelMapDirectMemory2(void** addr, size_t len, int32_t type, int32_t prot, int32_t flags,
                                  long phys, size_t alignment);
[[nodiscard]] int32_t sceKernelAllocateMainDirectMemory(size_t len, size_t alignment, int32_t type, long* phys);
const char* sceKernelGetFsSandboxRandomWord(void);
long sceKernelRead(int fd, void* buf, unsigned long nbytes);
// module list (OpenOrbis orbis/libkernel.h; same layout as shadPS4's core/module.h)
struct DtModuleSegment {
    void* address;
    uint32_t size;
    int32_t prot;
};
struct DtModuleInfo {
    size_t size;
    char name[256];
    DtModuleSegment segment[4];
    uint32_t segment_count;
    uint8_t fingerprint[20];
};
int32_t sceKernelGetModuleList(int32_t* handles, size_t count, size_t* available);
int32_t sceKernelGetModuleInfo(int32_t handle, DtModuleInfo* info);
int32_t sceKernelDlsym(int32_t handle, const char* symbol, void** addr);
int32_t sceKernelSetPrtAperture(int32_t id, void* addr, size_t size);
int32_t sceKernelGetPrtAperture(int32_t id, void** addr, size_t* size);
int getpagesize(void);
int32_t sceKernelIsStack(void* addr, void** start, void** end);
int32_t sceKernelMlock(void* addr, size_t len);
int32_t sceKernelMunlock(void* addr, size_t len);
int32_t sceKernelGetPrtAperture(int32_t id, void** addr, size_t* size);
void* mmap(void* addr, size_t len, int prot, int flags, int fd, long offset);
int munmap(void* addr, size_t len);
int mprotect(const void* addr, size_t len, int prot);
int msync(void* addr, size_t len, int flags);
int mlock(const void* addr, size_t len);
int munlock(const void* addr, size_t len);
int* __error(void);
}

// ---- SB: silent-behaviour checker. Every successful call below reads back what it set (protection,
//      memory type, name) and prints an SB line when that differs from what was asked for. The bodies
//      are defined after head(); these names route every call in the file through them. ---------------
[[nodiscard]] static int32_t sb_mprotect(const void* addr, size_t len, int32_t prot);
[[nodiscard]] static int32_t sb_map_direct(void** addr, size_t len, int32_t prot, int32_t flags, long phys,
                             size_t alignment);
[[nodiscard]] static int32_t sb_map_direct2(void** addr, size_t len, int32_t type, int32_t prot, int32_t flags,
                              long phys, size_t alignment);
[[nodiscard]] static int32_t sb_map_flex(void** addr, size_t len, int32_t prot, int32_t flags);
[[nodiscard]] static int32_t sb_map_named_direct(void** addr, size_t len, int32_t prot, int32_t flags, long phys,
                                   size_t alignment, const char* name);
[[nodiscard]] static int32_t sb_map_named_flex(void** addr, size_t len, int32_t prot, int32_t flags,
                                 const char* name);
[[nodiscard]] static int32_t sb_mmap(void* addr, size_t len, int32_t prot, int32_t flags, int32_t fd, long offset,
                       void** res);
[[nodiscard]] static int32_t sb_set_name(const void* addr, size_t len, const char* name);
#define sceKernelMprotect sb_mprotect
#define sceKernelMapDirectMemory sb_map_direct
#define sceKernelMapDirectMemory2 sb_map_direct2
#define sceKernelMapFlexibleMemory sb_map_flex
#define sceKernelMapNamedDirectMemory sb_map_named_direct
#define sceKernelMapNamedFlexibleMemory sb_map_named_flex
#define sceKernelMmap sb_mmap
#define sceKernelSetVirtualRangeName sb_set_name
static const char* g_section = "start";

static void* my_memset(void* d, int v, unsigned long n) {
    unsigned char* p = (unsigned char*)d;
    while (n--)
        *p++ = (unsigned char)v;
    return d;
}

// Every buffer a query writes its result to is filled with this before the call (round 128): the
// first 0x48 bytes (the size of the largest result) with 0xEE, the rest with zero. A field the call
// does not write then reads as EE, the same on every run, not as whatever the stack held (round
// 127, SY1: flags 31 on shadPS4, which sets five bits of that byte and leaves the other three).
static void out_prefill(void* b, unsigned long n) {
    my_memset(b, 0, n);
    my_memset(b, 0xEE, n < 0x48 ? n : 0x48);
}

// ---- screen ----------------------------------------------------------------------------------

struct VideoBufAttr { // OrbisVideoOutBufferAttribute
    int32_t format, tmode, aspect;
    uint32_t width, height, pitch;
    uint64_t reserved[2];
};
struct VideoFlipStatus { // OrbisVideoOutFlipStatus
    uint64_t num, ptime, stime;
    int64_t flip_arg;
    uint64_t reserved[2];
    int32_t gpu_pending, pending, current_buffer;
    uint32_t r1;
};

static const unsigned char FONT[95][8] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // 0x20  
    {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00},  // 0x21 !
    {0x36, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // 0x22 "
    {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00},  // 0x23 #
    {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00},  // 0x24 $
    {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00},  // 0x25 %
    {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00},  // 0x26 &
    {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00},  // 0x27 '
    {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00},  // 0x28 (
    {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00},  // 0x29 )
    {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00},  // 0x2A *
    {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00},  // 0x2B +
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x06},  // 0x2C ,
    {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00},  // 0x2D -
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00},  // 0x2E .
    {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00},  // 0x2F /
    {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00},  // 0x30 0
    {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00},  // 0x31 1
    {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00},  // 0x32 2
    {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00},  // 0x33 3
    {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00},  // 0x34 4
    {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00},  // 0x35 5
    {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00},  // 0x36 6
    {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00},  // 0x37 7
    {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00},  // 0x38 8
    {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00},  // 0x39 9
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x00},  // 0x3A :
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x06},  // 0x3B ;
    {0x18, 0x0C, 0x06, 0x03, 0x06, 0x0C, 0x18, 0x00},  // 0x3C <
    {0x00, 0x00, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00},  // 0x3D =
    {0x06, 0x0C, 0x18, 0x30, 0x18, 0x0C, 0x06, 0x00},  // 0x3E >
    {0x1E, 0x33, 0x30, 0x18, 0x0C, 0x00, 0x0C, 0x00},  // 0x3F ?
    {0x3E, 0x63, 0x7B, 0x7B, 0x7B, 0x03, 0x1E, 0x00},  // 0x40 @
    {0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00},  // 0x41 A
    {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00},  // 0x42 B
    {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00},  // 0x43 C
    {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00},  // 0x44 D
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00},  // 0x45 E
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00},  // 0x46 F
    {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00},  // 0x47 G
    {0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00},  // 0x48 H
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},  // 0x49 I
    {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00},  // 0x4A J
    {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00},  // 0x4B K
    {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00},  // 0x4C L
    {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00},  // 0x4D M
    {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00},  // 0x4E N
    {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00},  // 0x4F O
    {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00},  // 0x50 P
    {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00},  // 0x51 Q
    {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00},  // 0x52 R
    {0x1E, 0x33, 0x07, 0x0E, 0x38, 0x33, 0x1E, 0x00},  // 0x53 S
    {0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},  // 0x54 T
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00},  // 0x55 U
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00},  // 0x56 V
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00},  // 0x57 W
    {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00},  // 0x58 X
    {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00},  // 0x59 Y
    {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00},  // 0x5A Z
    {0x1E, 0x06, 0x06, 0x06, 0x06, 0x06, 0x1E, 0x00},  // 0x5B [
    {0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00},  // 0x5C (backslash)
    {0x1E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x1E, 0x00},  // 0x5D ]
    {0x08, 0x1C, 0x36, 0x63, 0x00, 0x00, 0x00, 0x00},  // 0x5E ^
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF},  // 0x5F _
    {0x0C, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00},  // 0x60 `
    {0x00, 0x00, 0x1E, 0x30, 0x3E, 0x33, 0x6E, 0x00},  // 0x61 a
    {0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3B, 0x00},  // 0x62 b
    {0x00, 0x00, 0x1E, 0x33, 0x03, 0x33, 0x1E, 0x00},  // 0x63 c
    {0x38, 0x30, 0x30, 0x3e, 0x33, 0x33, 0x6E, 0x00},  // 0x64 d
    {0x00, 0x00, 0x1E, 0x33, 0x3f, 0x03, 0x1E, 0x00},  // 0x65 e
    {0x1C, 0x36, 0x06, 0x0f, 0x06, 0x06, 0x0F, 0x00},  // 0x66 f
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x1F},  // 0x67 g
    {0x07, 0x06, 0x36, 0x6E, 0x66, 0x66, 0x67, 0x00},  // 0x68 h
    {0x0C, 0x00, 0x0E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},  // 0x69 i
    {0x30, 0x00, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E},  // 0x6A j
    {0x07, 0x06, 0x66, 0x36, 0x1E, 0x36, 0x67, 0x00},  // 0x6B k
    {0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00},  // 0x6C l
    {0x00, 0x00, 0x33, 0x7F, 0x7F, 0x6B, 0x63, 0x00},  // 0x6D m
    {0x00, 0x00, 0x1F, 0x33, 0x33, 0x33, 0x33, 0x00},  // 0x6E n
    {0x00, 0x00, 0x1E, 0x33, 0x33, 0x33, 0x1E, 0x00},  // 0x6F o
    {0x00, 0x00, 0x3B, 0x66, 0x66, 0x3E, 0x06, 0x0F},  // 0x70 p
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x78},  // 0x71 q
    {0x00, 0x00, 0x3B, 0x6E, 0x66, 0x06, 0x0F, 0x00},  // 0x72 r
    {0x00, 0x00, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x00},  // 0x73 s
    {0x08, 0x0C, 0x3E, 0x0C, 0x0C, 0x2C, 0x18, 0x00},  // 0x74 t
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x6E, 0x00},  // 0x75 u
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00},  // 0x76 v
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x7F, 0x36, 0x00},  // 0x77 w
    {0x00, 0x00, 0x63, 0x36, 0x1C, 0x36, 0x63, 0x00},  // 0x78 x
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x3E, 0x30, 0x1F},  // 0x79 y
    {0x00, 0x00, 0x3F, 0x19, 0x0C, 0x26, 0x3F, 0x00},  // 0x7A z
    {0x38, 0x0C, 0x0C, 0x07, 0x0C, 0x0C, 0x38, 0x00},  // 0x7B {
    {0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00},  // 0x7C |
    {0x07, 0x0C, 0x0C, 0x38, 0x0C, 0x0C, 0x07, 0x00},  // 0x7D }
    {0x6E, 0x3B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // 0x7E ~
};


#define SCR_MAXLINES 160
#define SCR_COLS 120

struct Screen {
    int handle, w, h, cur;
    bool ok;
    long fb_phys;
    unsigned long fb_len;
    long long flipid;
    uint32_t* fb[2];
    char lines[SCR_MAXLINES][SCR_COLS];
    int nlines;

    bool init() {
        ok = false;
        fb_phys = -1;
        fb_len = 0;
        cur = 0;
        flipid = 0;
        nlines = 0;
        handle = sceVideoOutOpen(0xFF, 0, 0, 0);
        if (handle < 0)
            return false;
        w = 1920;
        h = 1080;
        const unsigned long fbsz = (unsigned long)w * h * 4ul;
        const unsigned long align = 0x200000ul;
        const unsigned long total = (fbsz * 2ul + align - 1) / align * align;
        long off = 0;
        if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), total, align, 3,
                                          &off) < 0)
            return false;
        fb_phys = off;
        fb_len = total;
        void* base = 0;
        if (sceKernelMapDirectMemory(&base, total, 0x33, 0, off, align) < 0)
            return false;
        fb[0] = (uint32_t*)base;
        fb[1] = (uint32_t*)((char*)base + fbsz);
        VideoBufAttr attr;
        my_memset(&attr, 0, sizeof(attr));
        sceVideoOutSetBufferAttribute(&attr, 0x80000000u, 1u, 0u, (uint32_t)w, (uint32_t)h,
                                      (uint32_t)w);
        void* bufs[2] = {fb[0], fb[1]};
        if (sceVideoOutRegisterBuffers(handle, 0, bufs, 2, &attr) != 0)
            return false;
        sceVideoOutSetFlipRate(handle, 0);
        ok = true;
        return true;
    }

    void push(const char* s, int n) {
        int i = 0;
        while (i < n) {
            int j = i, t = 0;
            char tmp[SCR_COLS];
            while (j < n && s[j] != '\n') {
                if (t < SCR_COLS - 1)
                    tmp[t++] = s[j];
                j++;
            }
            tmp[t] = 0;
            if (t > 0) {
                if (nlines >= SCR_MAXLINES) {
                    for (int k = 1; k < SCR_MAXLINES; k++)
                        for (int c = 0; c < SCR_COLS; c++)
                            lines[k - 1][c] = lines[k][c];
                    nlines = SCR_MAXLINES - 1;
                }
                for (int c = 0; c <= t; c++)
                    lines[nlines][c] = tmp[c];
                nlines++;
            }
            i = (j < n) ? j + 1 : j;
        }
    }

    void glyph(uint32_t* dst, int px, int py, char ch, uint32_t col, int scale) {
        if (ch < 0x20 || ch > 0x7e)
            ch = '?';
        const unsigned char* g = FONT[ch - 0x20];
        for (int ry = 0; ry < 8; ry++) {
            const unsigned char row = g[ry];
            for (int rx = 0; rx < 8; rx++) {
                if (!(row & (1 << rx)))
                    continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++) {
                        const int x = px + rx * scale + sx, y = py + ry * scale + sy;
                        if (x >= 0 && x < w && y >= 0 && y < h)
                            dst[(long)y * w + x] = col;
                    }
            }
        }
    }

    void present() {
        flipid++;
        sceVideoOutSubmitFlip(handle, cur, 1, flipid);
        VideoFlipStatus st;
        for (int t = 0; t < 300; t++) {
            my_memset(&st, 0, sizeof(st));
            sceVideoOutGetFlipStatus(handle, &st);
            if (st.flip_arg == flipid)
                break;
            sceKernelUsleep(100);
        }
        cur = 1 - cur;
    }

    static bool has(const char* s, const char* k) {
        for (; *s; s++) {
            int i = 0;
            while (k[i] && s[i] == k[i])
                i++;
            if (!k[i])
                return true;
        }
        return false;
    }

    void render() {
        if (!ok)
            return;
        uint32_t* dst = fb[cur];
        for (long i = 0, n = (long)w * h; i < n; i++)
            dst[i] = 0x80101018u;
        const int scale = nlines * 20 > h - 8 ? 1 : 2;
        const int gw = 8 * scale, rowh = 10 * scale;
        const int maxrows = (h - 8) / rowh;
        const int first = nlines > maxrows ? nlines - maxrows : 0;
        int y = 4;
        for (int li = first; li < nlines; li++) {
            const char* s = lines[li];
            uint32_t col = 0x80E0E0E0u;
            if (s[0] == '=')
                col = 0x8060C0F0u;
            else if (has(s, "WARN") || has(s, "SKIP"))
                col = 0x80F0C040u;
            int x = 6;
            for (const char* q = s; *q; q++) {
                glyph(dst, x, y, *q, col, scale);
                x += gw;
                if (x > w - gw)
                    break;
            }
            y += rowh;
        }
        present();
    }
};
static Screen g_screen;

// ---- log ------------------------------------------------------------------------------------
// Each line is opened, written, fsynced and closed, so it survives the process dying mid-test.

// dmem_results_<SDK version>.txt in /data (or /temp0): one file per SDK version of the chain.
// Empty until log_init: nothing is written to a file before then.
static char g_log_buf[64] = "";
static const char* g_log_path = g_log_buf;

static int put_str(char* out, int n, const char* s) {
    while (*s)
        out[n++] = *s++;
    out[n] = 0;
    return n;
}
static int put_hex8(char* out, int n, uint32_t v) {
    n = put_str(out, n, "0x");
    for (int sh = 28; sh >= 0; sh -= 4)
        out[n++] = "0123456789ABCDEF"[(v >> sh) & 0xF];
    out[n] = 0;
    return n;
}

static void log_init() {
    uint32_t sdk = 0;
    sceKernelGetCompiledSdkVersion(&sdk);
    static const char* const dirs[] = {"/data/", "/temp0/"};
    for (const char* dir : dirs) {
        int n = put_str(g_log_buf, 0, dir);
        n = put_str(g_log_buf, n, "dmem_results_");
        n = put_hex8(g_log_buf, n, sdk);
        put_str(g_log_buf, n, ".txt");
        const int fd = sceKernelOpen(g_log_path, 0x0601, 0777);
        if (fd >= 0) {
            sceKernelClose(fd);
            return;
        }
    }
}

// Set while a resumed run goes again through what the run before it already wrote (see
// section_begin).
static bool g_mute = false;

static void emit(const char* s, int n) {
    if (g_mute)
        return;
    sceKernelWrite(1, s, (unsigned long)n);
    const int fd = g_log_path[0] ? sceKernelOpen(g_log_path, 0x0209, 0777) : -1;
    if (fd >= 0) {
        sceKernelWrite(fd, s, (unsigned long)n);
        sceKernelFsync(fd);
        sceKernelClose(fd);
    }
    if (g_screen.ok) {
        g_screen.push(s, n);
        g_screen.render();
    }
}

// Result codes printed as '?' (not one of the letters), with their values: every line that printed
// one ends in " ?=<value>,..." (round 128: for every line; until round 127 only where the probe
// asked for it, so a '?' elsewhere did not say which code it was).
static uint32_t g_unk[16];
static int g_nunk = 0;
// Every memory call whose result a probe does not print goes through HF() (round 128): when such a
// call fails, a line "HF <code> <the call as written>" is written at once, before the probe's
// result line. Until round 127 a set-up or clean-up step that failed left no trace, and the result
// line read as a measurement of the intended case. The comparison treats HF lines like SB lines:
// both runs must have the same ones.
static int32_t hf_check(const char* text, int32_t r);
#define HF(call) hf_check(#call, (call))

// How many result lines and layout (LY) lines were written; printed as the COUNT line before DONE,
// so that a results file with lines missing, or two runs that did not run the same probes, show.
static int g_n_result = 0, g_n_layout = 0;

// One result line. A line that does not fit ends in "[TRUNCATED]" rather than losing its tail silently.
struct Line {
    static constexpr int kCap = 4000;
    char b[kCap + 32];
    int p = 0;
    bool cut = false;
    // Layout notes (round 128). A result line holds behaviour only: what must be the same on the
    // PS4 and on an emulator that follows its rules. What depends on where things happen to be
    // (absolute addresses, sizes of what is free, module lists) is written between lay() and beh()
    // and comes out as a separate line "LY <id> ..." after the result line; a comparison of two
    // runs leaves the LY lines out.
    static constexpr int kLay = 900;
    char ly[kLay + 8];
    int lp = 0;
    bool in_lay = false;
    Line& lay() {
        in_lay = true;
        return *this;
    }
    Line& beh() {
        in_lay = false;
        return *this;
    }
    Line& s(const char* t) {
        while (*t)
            c(*t++);
        return *this;
    }
    Line& c(char ch) {
        if (in_lay) {
            if (lp < kLay)
                ly[lp++] = ch;
            return *this;
        }
        if (p < kCap)
            b[p++] = ch;
        else
            cut = true;
        return *this;
    }
    Line& to(int col) {
        while (p < col && p < kCap)
            b[p++] = ' ';
        return *this;
    }
    Line& hex(uint64_t v) {
        char t[16];
        int n = 0;
        do {
            const int d = (int)(v & 0xF);
            t[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
            v >>= 4;
        } while (v);
        while (n)
            c(t[--n]);
        return *this;
    }
    Line& dec(long long v) {
        if (v < 0) {
            c('-');
            v = -v;
        }
        char t[20];
        int n = 0;
        do {
            t[n++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        while (n)
            c(t[--n]);
        return *this;
    }
    Line& shex(long long v) {
        if (v < 0) {
            c('-');
            return hex((uint64_t)-v);
        }
        return hex((uint64_t)v);
    }
    Line& ret(const char* tag, int32_t r) {
        s(tag).c('=');
        const int start = p;
        hex((uint32_t)r);
        return to(start + 9);
    }
    void end() {
        in_lay = false;
        if (g_nunk) {
            s(" ?=");
            for (int k = 0; k < g_nunk; k++)
                hex(g_unk[k]).c(k + 1 < g_nunk ? ',' : ' ');
            g_nunk = 0;
        }
        while (p > 0 && b[p - 1] == ' ')
            p--;
        if (cut) {
            for (const char* t = " [TRUNCATED]"; *t; t++)
                b[p++] = *t;
        }
        b[p++] = '\n';
        // a result line starts with a probe ID: an upper-case letter, and not one of the prefixes
        // of the other kinds of line (SB, TR, PS, LY and a blank after it)
        const bool other = p > 3 && b[2] == ' ' &&
                           ((b[0] == 'S' && b[1] == 'B') || (b[0] == 'T' && b[1] == 'R') ||
                            (b[0] == 'H' && b[1] == 'F') ||
                            (b[0] == 'P' && b[1] == 'S') || (b[0] == 'L' && b[1] == 'Y'));
        if (b[0] == 'L' && b[1] == 'Y' && b[2] == ' ')
            g_n_layout++;
        else if (!other && b[0] >= 'A' && b[0] <= 'Z')
            g_n_result++;
        emit(b, p);
        if (lp > 0) {
            g_n_layout++;
            // "LY <id>" and the notes
            char o[kLay + 48];
            int n = 0;
            o[n++] = 'L';
            o[n++] = 'Y';
            o[n++] = ' ';
            for (int i = 0; i < p && i < 12 && b[i] != ' ' && b[i] != '\n'; i++)
                o[n++] = b[i];
            if (ly[0] != ' ')
                o[n++] = ' ';
            for (int i = 0; i < lp; i++)
                o[n++] = ly[i];
            while (n > 0 && o[n - 1] == ' ')
                n--;
            o[n++] = '\n';
            emit(o, n);
        }
    }
};

// 1 when r is success. For calls a probe only counts: a failure's code goes to the line's ?= list.
static int okc(int32_t r) {
    if (r != 0 && g_nunk < 16)
        g_unk[g_nunk++] = (uint32_t)r;
    return r == 0;
}

static int32_t hf_check(const char* text, int32_t r) {
    if (r != 0) {
        // the '?' codes waiting for the probe's own line stay with that line
        const int waiting = g_nunk;
        g_nunk = 0;
        Line l;
        l.s("HF ").hex((uint32_t)r).c(' ');
        for (int k = 0; k < 90 && text[k]; k++)
            l.c(text[k]);
        l.end();
        g_nunk = waiting;
    }
    return r;
}

// From SDK 2.50, a fixed direct mapping over pool memory (T19: a reservation holding a committed
// block) did not return on the PS4 (FW 12.02): the console soft-locked (SDK chain, run 0x02508001;
// at 2.00 the same call is ENOMEM). Every probe that maps direct memory over pool memory is skipped
// from SDK 2.50 on.
static uint32_t g_own_sdk = 0;
static bool skip_dmem_over_pool(Line& l) {
    if (g_own_sdk < 0x02500000)
        return false;
    l.s("SKIP from SDK 2.50: fixed direct map over pool memory hung the PS4 (T19) ");
    return true;
}

static void say(const char* t) {
    Line l;
    l.s(t).end();
}

// ---- dmem helpers ---------------------------------------------------------------------------

static const uint64_t PG = 0x4000; // direct memory granularity
static const uint64_t BIG = 0xFFFFFFFFFFFFC000ull;
static uint64_t g_dmem = 0;

struct DmemInfo { // OrbisQueryInfo
    uint64_t start, end;
    int32_t mtype, pad;
};

static long alloc_in(uint64_t lo, uint64_t hi, int pages, int type, int32_t* ret) {
    long pa = -1;
    const int32_t r =
        sceKernelAllocateDirectMemory((long)lo, (long)hi, pages * PG, PG, type, &pa);
    if (ret)
        *ret = r;
    return r == 0 ? pa : -1;
}

static long alloc(int pages, int type, int32_t* ret) {
    return alloc_in(0, g_dmem, pages, type, ret);
}

// pages of the given type with a free page on both sides, so a query of the region reports these
// pages alone (no neighbouring allocation of the same type joins it)
static long alloc_guarded(int pages, int type, int32_t* r) {
    long g = -1;
    *r = sceKernelAllocateDirectMemory(0, (long)g_dmem, (uint64_t)(pages + 2) * PG, PG, type, &g);
    if (*r != 0)
        return -1;
    HF(sceKernelReleaseDirectMemory(g, PG));
    HF(sceKernelReleaseDirectMemory(g + (long)(pages + 1) * (long)PG, PG));
    return g + (long)PG;
}
static long alloc_al(uint64_t lo, uint64_t hi, int pages, uint64_t align, int type,
                     int32_t* ret) {
    long pa = -1;
    const int32_t r =
        sceKernelAllocateDirectMemory((long)lo, (long)hi, pages * PG, align, type, &pa);
    if (ret)
        *ret = r;
    return r == 0 ? pa : -1;
}

static bool allocated(uint64_t pa) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    // Free memory is EACCES on the PS4 (Q2); any other failure is not "free": its code is
    // put on the line as ?=<code> (round 128)
    const int32_t r = sceKernelDirectMemoryQuery((long)pa, 0, &q, sizeof(q));
    if (r != 0) {
        if ((uint32_t)r != 0x8002000D && g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return false;
    }
    return q.start <= pa && pa < q.end;
}

static bool mapped(void* va, int32_t* prot) {
    void* s = 0;
    void* e = 0;
    int32_t p = 0;
    // Unmapped memory is EACCES on the PS4 (QP1); any other failure is not "unmapped": its code
    // is put on the line as ?=<code> (round 128)
    const int32_t r = sceKernelQueryMemoryProtection(va, &s, &e, &p);
    if (r != 0) {
        if ((uint32_t)r != 0x8002000D && g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return false;
    }
    if (prot)
        *prot = p;
    return true;
}

static uint8_t* map(uint64_t pa, int pages, int32_t* ret) {
    void* va = 0;
    const int32_t r = sceKernelMapDirectMemory(&va, pages * PG, 0x3, 0, (long)pa, PG);
    if (ret)
        *ret = r;
    return r == 0 ? (uint8_t*)va : nullptr;
}

static void stamp(uint8_t* va, int pages, uint32_t tag) {
    for (int i = 0; i < pages; i++)
        *(volatile uint32_t*)(va + i * PG) = tag + i;
}

// One char per page. A page is read only if its backing is still allocated and CPU-readable.
static char va_state(uint8_t* va, uint64_t pa, uint32_t expect) {
    int32_t prot = 0;
    if (!mapped(va, &prot))
        return '.';
    if (!allocated(pa))
        return 'r';
    if (!(prot & 1))
        return 'n';
    return *(volatile uint32_t*)va == expect ? 'M' : 'm';
}

static Line& phys_str(Line& l, uint64_t pa, int pages) {
    l.s("phys=[");
    for (int i = 0; i < pages; i++)
        l.c(allocated(pa + i * PG) ? 'A' : 'F');
    return l.s("]");
}

// va pages map phys pages starting at pa_first.
static Line& va_str(Line& l, const char* tag, uint8_t* va, uint64_t pa_first, int pages,
                    uint32_t stamp_tag) {
    l.s(tag).s("=[");
    for (int i = 0; i < pages; i++)
        l.c(va ? va_state(va + i * PG, pa_first + i * PG, stamp_tag + i) : '-');
    return l.s("]");
}

static void unmap_all(uint8_t* va, int pages) {
    if (!va)
        return;
    for (int i = 0; i < pages; i++)
        if (mapped(va + i * PG, nullptr))
            HF(sceKernelMunmap(va + i * PG, PG));
}

static void release_all(long pa, int pages) {
    if (pa < 0)
        return;
    for (int i = 0; i < pages; i++)
        if (allocated(pa + i * PG))
            HF(sceKernelReleaseDirectMemory(pa + (long)(i * PG), PG));
}

static Line head(const char* id, const char* name) {
    Line l;
    l.s(id).to(5).s(name).c(' ').to(36);
    return l;
}

// ---- behaviour and layout (round 128) ----------------------------------------------------------
// Which part of the address space an address is in: L below 200000000, D from there to the system
// library area (where the default search places mappings), S the system library area
// 7F0000000-FF0000000, H above it.
static char region(uint64_t a) {
    return a < 0x200000000ull ? 'L' : a < 0x7F0000000ull ? 'D' : a < 0xFF0000000ull ? 'S' : 'H';
}

// Where a mapping went, as behaviour: "=" at the address asked for, "F" exactly at FF0000000 (the
// first address above the system library area), otherwise the region letter. The address itself
// goes to the layout notes as tag=address.
static void where(Line& l, const char* tag, uint64_t got, uint64_t asked) {
    if (asked != 0 && got == asked)
        l.c('=');
    else if (got == 0xFF0000000ull)
        l.c('F');
    else
        l.c(region(got));
    l.lay().c(' ').s(tag).c('=').hex(got).beh();
}

// What the application can see in [at, at+len) before a probe uses it: 'f' nothing mapped, 'u' a
// mapping, 's' the range touches the system library area, whose mappings VirtualQuery does not
// report to the application. A probe at a chosen address prints this, so that a result caused by
// what already was at that address reads differently from one caused by a rule. It is always
// printed as '@' and the letter (@f, @u, @s): the comparison script takes two lines whose @ letters
// differ as two different cases, not as two behaviours.
static char occ(uint64_t at, uint64_t len) {
    if (at < 0xFF0000000ull && at + len > 0x7F0000000ull)
        return 's';
    struct {
        uint64_t start, end;
        unsigned char rest[0x50];
    } qi;
    out_prefill(&qi, sizeof(qi));
    if (sceKernelVirtualQuery((void*)at, 1, &qi, 0x48) != 0)
        return 'f';
    return qi.start < at + len ? 'u' : 'f';
}

// ---- SB bodies: they call the real functions, then read back -----------------------------------
#pragma push_macro("sceKernelMprotect")
#pragma push_macro("sceKernelMapDirectMemory")
#pragma push_macro("sceKernelMapDirectMemory2")
#pragma push_macro("sceKernelMapFlexibleMemory")
#pragma push_macro("sceKernelMapNamedDirectMemory")
#pragma push_macro("sceKernelMapNamedFlexibleMemory")
#pragma push_macro("sceKernelMmap")
#pragma push_macro("sceKernelSetVirtualRangeName")
#undef sceKernelMprotect
#undef sceKernelMapDirectMemory
#undef sceKernelMapDirectMemory2
#undef sceKernelMapFlexibleMemory
#undef sceKernelMapNamedDirectMemory
#undef sceKernelMapNamedFlexibleMemory
#undef sceKernelMmap
#undef sceKernelSetVirtualRangeName

[[nodiscard]] static int32_t sb_read_prot(const void* at) {
    void* s = 0;
    void* e = 0;
    int32_t p = 0;
    return sceKernelQueryMemoryProtection((void*)at, &s, &e, &p) == 0 ? p : -1;
}

[[nodiscard]] static int32_t sb_read_type(const void* at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0)
        return -1;
    return (int32_t)((uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8) | ((uint32_t)vi[0x1E] << 16) |
                     ((uint32_t)vi[0x1F] << 24));
}

[[nodiscard]] static int32_t sb_read_vprot(const void* at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0)
        return -1;
    return (int32_t)((uint32_t)vi[0x18] | ((uint32_t)vi[0x19] << 8) | ((uint32_t)vi[0x1A] << 16) |
                     ((uint32_t)vi[0x1B] << 24));
}

static bool sb_read_name(const void* at, char* out) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0)
        return false;
    for (int k = 0; k < 32; k++)
        out[k] = (char)vi[0x21 + k];
    out[32] = 0;
    return true;
}

static void sb_report(const char* op, uint64_t len, const char* what, int64_t req, int64_t got) {
    Line l;
    l.s("SB   ").s(g_section).c(' ').s(op).s(" len=").hex(len).c(' ').s(what);
    l.s(" req=").hex((uint64_t)req).s(" got=");
    if (got < 0)
        l.s("unreadable");
    else
        l.hex((uint64_t)got);
    l.end();
}

// protection of the first and the last page of [at, at+len)
// ---- cross-checks: real access through the kernel (a copy that fails with EFAULT instead of faulting),
//      no side effects of a failed call, memory type from two sources --------------------------------
static int g_xc_fd = -1; // a one-byte scratch file
// file and device mappings: the writable check never writes into them
static uint64_t g_xc_file_lo[256], g_xc_file_hi[256];
static int g_xc_file_n = 0;

static void xc_note_file_map(const void* at, uint64_t len) {
    const int i = g_xc_file_n++ & 255;
    g_xc_file_lo[i] = (uint64_t)at & ~(uint64_t)0x3FFF;
    g_xc_file_hi[i] = (uint64_t)at + len;
}

static bool xc_in_file_map(const void* at) {
    const uint64_t a = (uint64_t)at;
    const int n = g_xc_file_n < 256 ? g_xc_file_n : 256;
    for (int i = 0; i < n; i++)
        if (a >= g_xc_file_lo[i] && a < g_xc_file_hi[i])
            return true;
    return false;
}

// 1 if the kernel can read a byte at a, 0 if not, -1 if not checked
static int xc_can_read(const void* a) {
    if (g_xc_fd < 0)
        return -1;
    sceKernelLseek(g_xc_fd, 0, 0);
    return sceKernelWrite(g_xc_fd, a, 1) == 1 ? 1 : 0;
}

// 1 if the kernel can write the byte at a (it writes back the byte it just read, so the contents stay
// the same), 0 if not, -1 if not checked
static int xc_can_write(void* a) {
    if (g_xc_fd < 0 || xc_in_file_map(a) || xc_can_read(a) != 1)
        return -1;
    sceKernelLseek(g_xc_fd, 0, 0);
    return sceKernelRead(g_xc_fd, a, 1) == 1 ? 1 : 0;
}

// what VirtualQuery says the CPU may do must also be what the kernel can actually do
static void xc_check_access(const char* op, uint64_t len, const void* page, int32_t vprot) {
    if (vprot < 0)
        return;
    if (vprot & 0x1) {
        const int r = xc_can_read(page);
        if (r == 0)
            sb_report(op, len, "access(read)", vprot, 0);
    }
    if (vprot & 0x2) {
        const int w = xc_can_write((void*)page);
        if (w == 0)
            sb_report(op, len, "access(write)", vprot, 0);
    }
}

struct XcSnap {
    int32_t prot, vprot;
    char name[33];
};

static XcSnap xc_snap(const void* at) {
    XcSnap s;
    const void* a = (const void*)((uint64_t)at & ~(uint64_t)0x3FFF);
    s.prot = sb_read_prot(a);
    s.vprot = sb_read_vprot(a);
    if (!sb_read_name(a, s.name))
        s.name[0] = 0;
    return s;
}

// a failed call must leave protection, real protection and name as they were
static void xc_check_unchanged(const char* op, uint64_t len, const void* at, const XcSnap& before) {
    const XcSnap after = xc_snap(at);
    if (after.prot != before.prot)
        sb_report(op, len, "failed but prot changed", before.prot, after.prot);
    if (after.vprot != before.vprot)
        sb_report(op, len, "failed but vprot changed", before.vprot, after.vprot);
    int k = 0;
    while (k < 32 && before.name[k] == after.name[k] && before.name[k])
        k++;
    if (before.name[k] != after.name[k]) {
        Line l;
        l.s("SB   ").s(g_section).c(' ').s(op).s(" len=").hex(len).s(" failed but name changed \"");
        l.s(before.name).s("\" -> \"").s(after.name).c('"').end();
    }
}

// direct memory: VirtualQuery's type must match GetDirectMemoryType for the same physical address
static void xc_check_type_sources(const char* op, uint64_t len, const void* at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0 || (vi[0x20] & 0x2) == 0)
        return;
    uint64_t st = 0, off = 0;
    for (int k = 7; k >= 0; k--) {
        st = (st << 8) | vi[k];
        off = (off << 8) | vi[0x10 + k];
    }
    const int32_t vt = (int32_t)((uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8));
    int32_t t = -1;
    long s0 = 0, e0 = 0;
    const long phys = (long)(off + ((uint64_t)at - st));
    if (sceKernelGetDirectMemoryType(phys, &t, &s0, &e0) == 0 && t != vt)
        sb_report(op, len, "type: vq vs dmem", vt, t);
}

static void sb_check_prot(const char* op, const void* at, uint64_t len, int32_t req) {
    const uint8_t* a = (const uint8_t*)((uint64_t)at & ~(uint64_t)0x3FFF);
    const int32_t first = sb_read_prot(a);
    if (first != req)
        sb_report(op, len, "prot", req, first);
    // VirtualQuery's protection field, which can differ from QueryMemoryProtection's
    const int32_t vfirst = sb_read_vprot(a);
    if (vfirst != req)
        sb_report(op, len, "vprot", req, vfirst);
    xc_check_access(op, len, a, vfirst);
    if (len > 0x4000) {
        const uint8_t* last = (const uint8_t*)(((uint64_t)at + len - 1) & ~(uint64_t)0x3FFF);
        const int32_t lp = sb_read_prot(last);
        if (lp != req)
            sb_report(op, len, "prot(last)", req, lp);
    }
}

static void sb_check_name(const char* op, const void* at, uint64_t len, const char* req) {
    if (!req || !req[0])
        return;
    char got[33];
    if (!sb_read_name(at, got)) {
        sb_report(op, len, "name", 0, -1);
        return;
    }
    int k = 0;
    while (k < 32 && req[k] && req[k] == got[k])
        k++;
    if (!(k < 32 && req[k] == 0 && got[k] == 0)) {
        Line l;
        l.s("SB   ").s(g_section).c(' ').s(op).s(" len=").hex(len).s(" name req=\"").s(req);
        l.s("\" got=\"").s(got).c('"').end();
    }
}

[[nodiscard]] static int32_t sb_mprotect(const void* addr, size_t len, int32_t prot) {
    const XcSnap before = xc_snap(addr);
    const int32_t r = sceKernelMprotect(addr, len, prot);
    if (r == 0 && len)
        sb_check_prot("mprotect", addr, len, prot);
    else if (r != 0)
        xc_check_unchanged("mprotect", len, addr, before);
    return r;
}
[[nodiscard]] static int32_t sb_map_direct(void** addr, size_t len, int32_t prot, int32_t flags, long phys,
                             size_t alignment) {
    const int32_t r = sceKernelMapDirectMemory(addr, len, prot, flags, phys, alignment);
    if (r == 0)
        sb_check_prot("map_direct", *addr, len, prot);
    return r;
}
[[nodiscard]] static int32_t sb_map_direct2(void** addr, size_t len, int32_t type, int32_t prot, int32_t flags,
                              long phys, size_t alignment) {
    const int32_t r = sceKernelMapDirectMemory2(addr, len, type, prot, flags, phys, alignment);
    if (r == 0) {
        xc_check_type_sources("map_direct2", len, *addr);
        sb_check_prot("map_direct2", *addr, len, prot);
        const int32_t t = sb_read_type(*addr);
        if (t != type)
            sb_report("map_direct2", len, "type", type, t);
    }
    return r;
}
[[nodiscard]] static int32_t sb_map_flex(void** addr, size_t len, int32_t prot, int32_t flags) {
    const int32_t r = sceKernelMapFlexibleMemory(addr, len, prot, flags);
    if (r == 0)
        sb_check_prot("map_flex", *addr, len, prot);
    return r;
}
[[nodiscard]] static int32_t sb_map_named_direct(void** addr, size_t len, int32_t prot, int32_t flags, long phys,
                                   size_t alignment, const char* name) {
    const int32_t r =
        sceKernelMapNamedDirectMemory(addr, len, prot, flags, phys, alignment, name);
    if (r == 0) {
        sb_check_prot("map_named_direct", *addr, len, prot);
        sb_check_name("map_named_direct", *addr, len, name);
    }
    return r;
}
[[nodiscard]] static int32_t sb_map_named_flex(void** addr, size_t len, int32_t prot, int32_t flags,
                                 const char* name) {
    const int32_t r = sceKernelMapNamedFlexibleMemory(addr, len, prot, flags, name);
    if (r == 0) {
        sb_check_prot("map_named_flex", *addr, len, prot);
        sb_check_name("map_named_flex", *addr, len, name);
    }
    return r;
}
[[nodiscard]] static int32_t sb_mmap(void* addr, size_t len, int32_t prot, int32_t flags, int32_t fd, long offset,
                       void** res) {
    const bool fixed = (flags & 0x10) != 0 && addr;
    const XcSnap before = fixed ? xc_snap(addr) : XcSnap{};
    const int32_t r = sceKernelMmap(addr, len, prot, flags, fd, offset, res);
    if (r == 0 && fd >= 0)
        xc_note_file_map(*res, len);
    if (r == 0)
        sb_check_prot("mmap", *res, len, prot);
    else if (fixed)
        xc_check_unchanged("mmap fixed", len, addr, before);
    return r;
}
[[nodiscard]] static int32_t sb_set_name(const void* addr, size_t len, const char* name) {
    const XcSnap before = xc_snap(addr);
    const int32_t r = sceKernelSetVirtualRangeName(addr, len, name);
    if (r == 0 && len)
        sb_check_name("set_name", addr, len, name);
    else if (r != 0)
        xc_check_unchanged("set_name", len, addr, before);
    return r;
}

#pragma pop_macro("sceKernelMprotect")
#pragma pop_macro("sceKernelMapDirectMemory")
#pragma pop_macro("sceKernelMapDirectMemory2")
#pragma pop_macro("sceKernelMapFlexibleMemory")
#pragma pop_macro("sceKernelMapNamedDirectMemory")
#pragma pop_macro("sceKernelMapNamedFlexibleMemory")
#pragma pop_macro("sceKernelMmap")
#pragma pop_macro("sceKernelSetVirtualRangeName")


static void setup_failed(const char* id, const char* name, const char* what, int32_t r) {
    Line l = head(id, name);
    l.s("SKIP ").s(what).c(' ').ret("ret", r).end();
}

// ---- S: the probes themselves ---------------------------------------------------------------

static void q_line(const char* id, const char* name, long at, long ref) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    const int32_t r = sceKernelDirectMemoryQuery(at, 0, &q, sizeof(q));
    Line l = head(id, name);
    l.ret("ret", r);
    if (r == 0)
        l.s("start=").shex((long long)(q.start - (uint64_t)ref)).s(" end=");
    if (r == 0)
        l.shex((long long)(q.end - (uint64_t)ref)).s(" mtype=").dec(q.mtype);
    l.end();
}

// [E0 type0][A type3][B type3][D type3][E1 type0], 4 pages each; offsets relative to B.
static void neighbours() {
    say("== S3-S7 query extent, neighbours A|B|D type 3 between type-0 walls, rel to B (0..10000)");
    int32_t r = 0;
    const long c = alloc(20, 3, &r);
    if (c < 0)
        return setup_failed("S3", "neighbour layout", "alloc scratch", r);
    HF(sceKernelReleaseDirectMemory(c, 20 * PG));
    const int types[5] = {0, 3, 3, 3, 0};
    long blk[5];
    bool ok = true;
    for (int i = 0; i < 5; i++) {
        blk[i] = alloc_in(c + i * 4 * PG, c + (i + 1) * 4 * PG, 4, types[i], &r);
        ok = ok && blk[i] == (long)(c + i * 4 * PG);
    }
    if (ok) {
        const long b = blk[2];
        q_line("S3", "query B, all unmapped", b, b);
        uint8_t* va_a = map(blk[1], 4, &r);
        q_line("S4", "query B, A mapped", b, b);
        uint8_t* va_d = map(blk[3], 4, &r);
        q_line("S5", "query B, A and D mapped", b, b);
        q_line("S6", "query A (mapped)", blk[1], b);
        q_line("S7", "query D (mapped)", blk[3], b);
        unmap_all(va_a, 4);
        unmap_all(va_d, 4);
    } else {
        setup_failed("S3", "neighbour layout", "adjacent alloc", r);
    }
    for (int i = 0; i < 5; i++)
        release_all(blk[i], 4);
}

static bool sanity() {
    int32_t r = 0;
    const long pa = alloc_guarded(2, 3, &r);
    if (pa < 0) {
        setup_failed("S1", "alloc 2pg", "alloc", r);
        return false;
    }
    DmemInfo q0, q1;
    my_memset(&q0, 0, sizeof(q0));
    my_memset(&q1, 0, sizeof(q1));
    const int32_t r0 = sceKernelDirectMemoryQuery(pa, 0, &q0, sizeof(q0));
    const int32_t r1 = sceKernelDirectMemoryQuery(pa + (long)PG, 0, &q1, sizeof(q1));
    {
        Line l = head("S1", "query start / mid of alloc");
        l.ret("q0", r0).ret("q1", r1).s("start=").shex((long long)(q0.start - (uint64_t)pa));
        l.s(" end=").shex((long long)(q0.end - (uint64_t)pa)).s(" (block is 0..8000)");
        l.s(" mtype=").dec(q0.mtype).end();
    }
    const bool phys_ok = r0 == 0 && r1 == 0 && allocated(pa) && allocated(pa + PG);
    uint8_t* va = map(pa, 2, &r);
    if (!va) {
        setup_failed("S2", "map 2pg", "map", r);
        release_all(pa, 2);
        return false;
    }
    stamp(va, 2, 0x5A000000);
    int32_t prot = 0;
    const bool m = mapped(va, &prot);
    {
        Line l = head("S2", "map 2pg, query prot");
        l.ret("ret", r).s("prot=").hex((uint32_t)prot).c(' ');
        va_str(l, "va", va, pa, 2, 0x5A000000).end();
    }
    unmap_all(va, 2);
    release_all(pa, 2);
    if (!phys_ok || !m) {
        say("S    WARN probes unreliable: query of an allocated/mapped page failed");
        return false;
    }
    return true;
}

// ---- A: release return codes, unmapped memory -----------------------------------------------

enum Op { REL, CHK };

static int32_t release(Op op, long start, uint64_t len) {
    return op == REL ? sceKernelReleaseDirectMemory(start, len)
                     : sceKernelCheckedReleaseDirectMemory(start, len);
}

// 4-page block; optionally pre-free some pages; one release; report ret and the block.
static void a_case(const char* id, const char* name, Op op, uint64_t off, uint64_t len,
                   uint32_t prefree_mask = 0, bool twice = false) {
    int32_t r = 0;
    const long pa = alloc(4, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    for (int i = 0; i < 4; i++)
        if (prefree_mask & (1u << i))
            HF(sceKernelReleaseDirectMemory(pa + (long)(i * PG), PG));
    const int32_t r1 = release(op, pa + (long)off, len);
    Line l = head(id, name);
    l.ret("ret", r1);
    if (twice)
        l.ret("ret2", release(op, pa + (long)off, len));
    phys_str(l, pa, 4).end();
    release_all(pa, 4);
}

// A page known to be free: allocate it, then release it.
static void a_free(const char* id, const char* name, Op op) {
    int32_t r = 0;
    const long pa = alloc(1, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    HF(sceKernelReleaseDirectMemory(pa, PG));
    Line l = head(id, name);
    l.ret("ret", release(op, pa, PG));
    phys_str(l, pa, 1).end();
    release_all(pa, 1);
}

static void a_raw(const char* id, const char* name, Op op, uint64_t start, uint64_t len) {
    Line l = head(id, name);
    l.ret("ret", release(op, (long)start, len)).end();
}

static void run_a() {
    say("== A  release return codes (4-page block, unmapped)");
    a_case("A1", "rel  whole block", REL, 0, 4 * PG);
    a_case("A2", "rel  len 0", REL, 0, 0);
    a_case("A3", "rel  start +1000", REL, 0x1000, PG);
    a_case("A4", "rel  len +1000", REL, 0, PG + 0x1000);
    a_case("A5", "rel  start +1000, len 0", REL, 0x1000, 0);
    a_case("A6", "rel  page 1 only", REL, PG, PG);
    a_case("A7", "rel  whole block twice", REL, 0, 4 * PG, 0, true);
    a_case("A8", "rel  pages 2-3 already free", REL, 0, 4 * PG, 0xC);
    a_free("A9", "rel  free page", REL);
    a_raw("A10", "rel  start = dmem size", REL, g_dmem, PG);
    a_case("A11", "chk  whole block", CHK, 0, 4 * PG);
    a_case("A12", "chk  len 0", CHK, 0, 0);
    a_case("A13", "chk  start +1000", CHK, 0x1000, PG);
    a_case("A14", "chk  len +1000", CHK, 0, PG + 0x1000);
    a_case("A15", "chk  whole block twice", CHK, 0, 4 * PG, 0, true);
    a_case("A16", "chk  pages 2-3 already free", CHK, 0, 4 * PG, 0xC);
    a_free("A17", "chk  free page", CHK);
    a_raw("A18", "chk  start = dmem size", CHK, g_dmem, PG);
}

// ---- B: what release does to mappings of the released memory --------------------------------

// Allocate `pages`, map [map_first, map_first + map_pages), stamp, release, report.
static void b_case(const char* id, const char* name, Op op, int pages, int map_first,
                   int map_pages, uint64_t rel_off, uint64_t rel_len, uint32_t tag) {
    int32_t r = 0;
    const long pa = alloc(pages, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    const uint64_t map_pa = pa + map_first * PG;
    uint8_t* va = map(map_pa, map_pages, &r);
    if (!va) {
        setup_failed(id, name, "map", r);
        return release_all(pa, pages);
    }
    stamp(va, map_pages, tag);
    Line l = head(id, name);
    l.ret("ret", release(op, pa + (long)rel_off, rel_len));
    va_str(l, "va", va, map_pa, map_pages, tag).c(' ');
    phys_str(l, pa, pages).end();
    unmap_all(va, map_pages);
    release_all(pa, pages);
}

// One mapping over two adjacent allocations, released across their boundary.
static void b_split(const char* id, const char* name, int type_a, int type_b, uint32_t tag) {
    int32_t r = 0;
    const long scratch = alloc(8, 3, &r);
    if (scratch < 0)
        return setup_failed(id, name, "alloc scratch", r);
    HF(sceKernelReleaseDirectMemory(scratch, 8 * PG));
    const uint64_t c = (uint64_t)scratch;
    int32_t ra = 0, rb = 0;
    const long a = alloc_in(c, c + 4 * PG, 4, type_a, &ra);
    const long b = alloc_in(c + 4 * PG, c + 8 * PG, 4, type_b, &rb);
    if (a != (long)c || b != (long)(c + 4 * PG)) {
        Line l = head(id, name);
        l.s("SKIP adjacent alloc ").ret("a", ra).ret("b", rb).end();
        release_all(a, 4);
        release_all(b, 4);
        return;
    }
    uint8_t* va = map(c, 8, &r);
    if (!va) {
        Line l = head(id, name);
        l.ret("map", r).s("one mapping over both refused").end();
        release_all(a, 4);
        release_all(b, 4);
        return;
    }
    stamp(va, 8, tag);
    Line l = head(id, name);
    l.ret("ret", sceKernelReleaseDirectMemory((long)(c + 2 * PG), 4 * PG));
    va_str(l, "va", va, c, 8, tag).c(' ');
    phys_str(l, c, 8).end();
    unmap_all(va, 8);
    release_all(a, 4);
    release_all(b, 4);
}

// The same memory mapped twice, then released.
static void b_alias(const char* id, const char* name, uint32_t tag) {
    int32_t r = 0;
    const long pa = alloc(2, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    uint8_t* v1 = map(pa, 2, &r);
    if (!v1) {
        setup_failed(id, name, "map 1", r);
        return release_all(pa, 2);
    }
    stamp(v1, 2, tag);
    int32_t r2 = 0;
    uint8_t* v2 = map(pa, 2, &r2);
    Line l = head(id, name);
    l.ret("map2", r2);
    if (v2) {
        l.ret("ret", sceKernelReleaseDirectMemory(pa, 2 * PG));
        va_str(l, "va1", v1, pa, 2, tag).c(' ');
        va_str(l, "va2", v2, pa, 2, tag).c(' ');
    }
    phys_str(l, pa, 2).end();
    unmap_all(v1, 2);
    unmap_all(v2, 2);
    release_all(pa, 2);
}

// ---- TW: a second mapping of direct memory that is mapped (round 129) -----------------------------
// (TW1-TW6 were AL1-AL6 in round 129: those IDs were already taken by the allocation probes of the
// firmware test list, so each of AL1-AL3 was the ID of two different lines.)
// For shadPS4 PR 5736 ("Preserve DMEM mapping state while aliases remain"): the emulator refuses a
// second mapping with EBUSY when aliasing is not enabled, from what it records as "mapped". B10 has
// one case of it (plain MapDirectMemory twice: allowed up to SDK 2.00, EBUSY from 2.50). Not
// measured until now: which mapping functions make the check, whether memory still counts as
// mapped after one of two mappings is removed, and what else ends "mapped".
// TW1-TW5 run between B10 and B11, with aliasing never enabled in this process; TW6 after B11.

static char code(int32_t r); // the code letter (defined with the H probes)

// One mapping attempt of `pages` pages at pa by one function; unmapped again when it succeeds.
//   p MapDirectMemory   n MapNamedDirectMemory   2 MapDirectMemory2 (type 3)
//   s MapDirectMemory with MAP_STACK (0x400)   b BatchMap   B BatchMap2 with flags 0x10
// (the two batch calls map at a reservation made for the attempt)
static int32_t al_try(char kind, long pa, int pages) {
    struct {
        void* start;
        uint64_t offset;
        uint64_t length;
        char protection;
        char type;
        int16_t reserved;
        int32_t operation;
    } e = {nullptr, (uint64_t)pa, (uint64_t)pages * PG, 0x3, 0, 0, 0};
    const size_t len = (size_t)pages * PG;
    void* m = 0;
    int32_t r = -1;
    if (kind == 'b' || kind == 'B') {
        void* rv = 0;
        const int32_t rs = sceKernelReserveVirtualRange(&rv, len, 0, 0);
        if (rs != 0)
            return HF(rs);
        e.start = rv;
        int32_t n = -1;
        r = kind == 'b' ? sceKernelBatchMap(&e, 1, &n) : sceKernelBatchMap2(&e, 1, &n, 0x10);
        HF(sceKernelMunmap(rv, len));
        return r;
    }
    if (kind == 'p')
        r = sceKernelMapDirectMemory(&m, len, 0x3, 0, pa, PG);
    else if (kind == 'n')
        r = sceKernelMapNamedDirectMemory(&m, len, 0x3, 0, pa, PG, "al");
    else if (kind == '2')
        r = sceKernelMapDirectMemory2(&m, len, 3, 0x3, 0, pa, PG);
    else
        r = sceKernelMapDirectMemory(&m, len, 0x3, 0x400, pa, PG);
    if (r == 0)
        HF(sceKernelMunmap(m, len));
    return r;
}

// " <label>=" and the code of each kind in `kinds`
static void al_row(Line& l, const char* label, const char* kinds, long pa, int pages) {
    l.c(' ').s(label).c('=');
    for (const char* k = kinds; *k; k++)
        l.c(code(al_try(*k, pa, pages)));
}

// The functions an alias can be made with here, tried in this order: plain MapDirectMemory (works
// below SDK 2.50, B10), then MAP_STACK. Returns the mapping and which one made it ('-' none).
static uint8_t* al_alias(long pa, int pages, char* how, int32_t* codes) {
    void* m = 0;
    codes[0] = sceKernelMapDirectMemory(&m, (size_t)pages * PG, 0x3, 0, pa, PG);
    codes[1] = 1; // MAP_STACK not tried
    *how = 'p';
    if (codes[0] != 0) {
        m = 0;
        codes[1] = sceKernelMapDirectMemory(&m, (size_t)pages * PG, 0x3, 0x400, pa, PG);
        *how = codes[1] == 0 ? 's' : '-';
    }
    return *how == '-' ? nullptr : (uint8_t*)m;
}

static void run_al_off() {
    say("== TW second mapping of mapped direct memory, aliasing not enabled (shadPS4 PR 5736)");
    static const char* const kinds = "pn2sbB";
    int32_t rr = 0;
    {
        // TW1: which function refuses. A maps pages 0-3 of a 6-page allocation; every function
        // maps 0-3 again ("same"), before that the same attempts with nothing mapped ("free":
        // every one must work, or its code under "same" says nothing about aliasing).
        // Then plain MapDirectMemory of pages 1-2 (inside A), 3-4 (one page of A, one not),
        // 4-5 (none of A).
        Line l = head("TW1", "p n 2 s b B: nothing mapped | pages 0-3 mapped | plain 1-2, 3-4, 4-5");
        const long pa = alloc(6, 3, &rr);
        if (pa < 0) {
            l.s("SKIP").ret("alloc", rr).end();
        } else {
            al_row(l, "free", kinds, pa, 4);
            int32_t ra = 0;
            uint8_t* a = map((uint64_t)pa, 4, &ra);
            if (!a) {
                l.ret(" mapA", ra);
            } else {
                al_row(l, "| same", kinds, pa, 4);
                l.s(" | ").c(code(al_try('p', pa + (long)PG, 2)));
                l.c(code(al_try('p', pa + 3 * (long)PG, 2)));
                l.c(code(al_try('p', pa + 4 * (long)PG, 2)));
            }
            unmap_all(a, 4);
            release_all(pa, 6);
            l.end();
        }
    }
    for (int t = 0; t < 2; t++) {
        // TW2, TW3: is memory still "mapped" after one of two mappings is removed. A maps 4 pages;
        // an alias S of the same pages is made with the first function that allows one (alias=p
        // plain, s MAP_STACK, - none: then the rest cannot be measured this way; "by" has the two
        // codes). The checks at each step are a plain MapDirectMemory and a MapDirectMemory2 of the
        // same pages (p2), each unmapped again when it works.
        //   both: A and S mapped
        //   TW2: S unmapped ("A left"), then A unmapped ("none")
        //   TW3: A unmapped ("S left"), then S unmapped ("none")
        // PR 5736 is the middle step of TW2: before it shadPS4 took the memory as not mapped once
        // S was gone.
        Line l = head(t == 0 ? "TW2" : "TW3",
                      t == 0 ? "A + alias S, p 2: both | S unmapped | A unmapped too"
                             : "A + alias S, p 2: both | A unmapped | S unmapped too");
        const long pa = alloc(4, 3, &rr);
        int32_t ra = 0;
        uint8_t* a = pa >= 0 ? map((uint64_t)pa, 4, &ra) : nullptr;
        if (!a) {
            l.s("SKIP").ret("alloc", rr).ret("mapA", ra).end();
            release_all(pa, 4);
            continue;
        }
        char how = '-';
        int32_t by[2] = {0, 0};
        uint8_t* s = al_alias(pa, 4, &how, by);
        // by: the code of the plain attempt, then of the MAP_STACK attempt ('-' not tried)
        l.s("alias=").c(how).s(" by=").c(code(by[0])).c(by[1] == 1 ? '-' : code(by[1]));
        if (s) {
            al_row(l, "| both", "p2", pa, 4);
            uint8_t* first = t == 0 ? s : a;
            uint8_t* second = t == 0 ? a : s;
            l.s(" | unmap=").c(code(sceKernelMunmap(first, 4 * PG)));
            al_row(l, t == 0 ? "A left" : "S left", "p2", pa, 4);
            l.s(" | unmap=").c(code(sceKernelMunmap(second, 4 * PG)));
            al_row(l, "none", "p2", pa, 4);
        } else {
            HF(sceKernelMunmap(a, 4 * PG));
        }
        release_all(pa, 4);
        l.end();
    }
    {
        // TW4: what ends "mapped", with one mapping A of 4 pages and plain MapDirectMemory as the
        // check. Each case on its own allocation; first the check with A untouched ("ctl").
        //   part:   pages 1-2 of A unmapped: check pages 1-2 | check pages 0-3
        //   over:   a flexible mapping put over all of A (fixed): check 0-3
        //   prot:   A made no-access: check 0-3
        //   rel:    the allocation released (which unmaps A) and allocated again at the same
        //           place: check 0-3 ("moved" when the allocation did not come back there)
        Line l = head("TW4", "what ends mapped: ctl | part 1-2, 0-3 | flex over | no access | "
                             "released + allocated");
        for (int c = 0; c < 5; c++) {
            static const char* const tag[5] = {"ctl=", " | part=", " | over=", " | prot=", " | rel="};
            l.s(tag[c]);
            long pa = alloc(4, 3, &rr);
            int32_t ra = 0;
            uint8_t* a = pa >= 0 ? map((uint64_t)pa, 4, &ra) : nullptr;
            if (!a) {
                l.s("SKIP");
                release_all(pa, 4);
                continue;
            }
            if (c == 0) {
                l.c(code(al_try('p', pa, 4)));
            } else if (c == 1) {
                l.c(code(sceKernelMunmap(a + PG, 2 * PG))).c(':');
                l.c(code(al_try('p', pa + (long)PG, 2))).c(code(al_try('p', pa, 4)));
            } else if (c == 2) {
                void* f = a;
                l.c(code(sceKernelMapFlexibleMemory(&f, 4 * PG, 0x3, 0x10))).c(':');
                l.c(code(al_try('p', pa, 4)));
            } else if (c == 3) {
                l.c(code(sceKernelMprotect(a, 4 * PG, 0x0))).c(':');
                l.c(code(al_try('p', pa, 4)));
            } else {
                l.c(code(sceKernelReleaseDirectMemory(pa, 4 * PG))).c(':');
                const long again = alloc_in((uint64_t)pa, (uint64_t)pa + 4 * PG, 4, 3, &rr);
                if (again != pa) {
                    l.s("moved");
                    release_all(again, 4);
                    pa = -1;
                } else {
                    l.c(code(al_try('p', pa, 4)));
                }
            }
            // whatever is mapped at A's address now (A, its rest, or the flexible mapping) goes
            unmap_all(a, 4);
            release_all(pa, 4);
        }
        l.end();
    }
    {
        // TW5: the same memory mapped twice by one call each way round is B10; here two mappings
        // that share no page but lie in one allocation, then a third over both: A pages 0-1, B
        // pages 2-3 (must work: nothing shared), then plain and Map2 of pages 0-3.
        Line l = head("TW5", "A 0-1, B 2-3 (no page shared): map B | p 2 of 0-3");
        const long pa = alloc(4, 3, &rr);
        int32_t ra = 0, rb = 0;
        uint8_t* a = pa >= 0 ? map((uint64_t)pa, 2, &ra) : nullptr;
        uint8_t* b = a ? map((uint64_t)pa + 2 * PG, 2, &rb) : nullptr;
        if (!a) {
            l.s("SKIP").ret("alloc", rr).ret("mapA", ra);
        } else {
            l.c(code(rb));
            al_row(l, "|", "p2", pa, 4);
        }
        unmap_all(a, 2);
        unmap_all(b, 2);
        release_all(pa, 4);
        l.end();
    }
}

// TW6, after B11: the row of TW1 with aliasing enabled
static void run_al_on() {
    int32_t rr = 0;
    Line l = head("TW6", "aliasing enabled, p n 2 s b B: pages 0-3 mapped");
    const long pa = alloc(4, 3, &rr);
    int32_t ra = 0;
    uint8_t* a = pa >= 0 ? map((uint64_t)pa, 4, &ra) : nullptr;
    if (!a)
        l.s("SKIP").ret("alloc", rr).ret("mapA", ra);
    else
        al_row(l, "same", "pn2sbB", pa, 4);
    unmap_all(a, 4);
    release_all(pa, 4);
    l.end();
}

static void run_b() {
    say("== B  release of mapped memory (va: one char per mapped page)");
    b_case("B1", "rel  all 4, mapped all 4", REL, 4, 0, 4, 0, 4 * PG, 0x5A010000);
    b_case("B2", "rel  pages 1-2, mapped all 4", REL, 4, 0, 4, PG, 2 * PG, 0x5A020000);
    b_case("B3", "rel  page 0, mapped all 4", REL, 4, 0, 4, 0, PG, 0x5A030000);
    b_case("B4", "rel  2-5, mapped 4-7", REL, 8, 4, 4, 2 * PG, 4 * PG, 0x5A040000);
    b_case("B5", "rel  2-5, mapped 0-3", REL, 8, 0, 4, 2 * PG, 4 * PG, 0x5A050000);
    b_case("B6", "rel  1-6, mapped 2-5", REL, 8, 2, 4, PG, 6 * PG, 0x5A060000);
    b_case("B7", "chk  all 4, mapped all 4", CHK, 4, 0, 4, 0, 4 * PG, 0x5A070000);
    b_split("B8", "rel  2-5, 1 map, types 0+3", 0, 3, 0x5A080000);
    b_split("B9", "rel  2-5, 1 map, types 3+3", 3, 3, 0x5A090000);
    b_alias("B10", "map twice, rel", 0x5A0A0000);
    run_al_off();
    say("== B  (continued)");
    {
        Line l = head("B11", "enable dmem aliasing");
        l.ret("ret", sceKernelEnableDmemAliasing()).end();
    }
    b_alias("B12", "map twice after enable, rel", 0x5A0C0000);
    run_al_on();
}

// ---- D: release edges -----------------------------------------------------------------------

// Block of `pages`; pre-free pages in `prefree`; one release; report the whole block.
static void d_block(const char* id, const char* name, Op op, int pages, uint32_t prefree,
                    uint64_t off, uint64_t len) {
    int32_t r = 0;
    const long pa = alloc(pages, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    for (int i = 0; i < pages; i++)
        if (prefree & (1u << i))
            HF(sceKernelReleaseDirectMemory(pa + (long)(i * PG), PG));
    Line l = head(id, name);
    l.ret("ret", release(op, pa + (long)off, len));
    phys_str(l, pa, pages).end();
    release_all(pa, pages);
}

// Pages 4-5 mapped and outside the released range; a hole at 2-3 inside it.
static void d_outside_mapped(const char* id, const char* name) {
    int32_t r = 0;
    const long pa = alloc(6, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    uint8_t* va = map(pa + 4 * PG, 2, &r);
    if (!va) {
        setup_failed(id, name, "map", r);
        return release_all(pa, 6);
    }
    stamp(va, 2, 0x5A0D0000);
    HF(sceKernelReleaseDirectMemory(pa + (long)(2 * PG), 2 * PG));
    Line l = head(id, name);
    l.ret("ret", sceKernelReleaseDirectMemory(pa, 4 * PG));
    va_str(l, "va45", va, pa + 4 * PG, 2, 0x5A0D0000).c(' ');
    phys_str(l, pa, 6).end();
    unmap_all(va, 2);
    release_all(pa, 6);
}

static void d_own_page(const char* id, const char* name, Op op, uint64_t len) {
    int32_t r = 0;
    const long pa = alloc(1, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    Line l = head(id, name);
    l.ret("ret", release(op, pa, len));
    phys_str(l, pa, 1).end();
    release_all(pa, 1);
}

static void run_d() {
    say("== D  release edges (block pages outside the released range must stay A)");
    const uint64_t last = g_dmem - PG;
    a_raw("D1", "chk  last page, len 1<<63", CHK, last, 0x8000000000000000ull);
    a_raw("D2", "chk  last page, len 7FFF..C000", CHK, last, 0x7FFFFFFFFFFFC000ull);
    a_raw("D3", "rel  start 1<<63, len 4000", REL, 0x8000000000000000ull, PG);
    a_raw("D4", "chk  start 1<<63, len 4000", CHK, 0x8000000000000000ull, PG);
    a_raw("D5", "rel  start FFFF..C000, len 4000", REL, 0xFFFFFFFFFFFFC000ull, PG);
    a_raw("D6", "chk  start FFFF..C000, len 4000", CHK, 0xFFFFFFFFFFFFC000ull, PG);
    d_block("D7", "rel  0-3 of 6, hole at 2-3", REL, 6, 0xC, 0, 4 * PG);
    d_block("D8", "chk  0-3 of 6, hole at 2-3", CHK, 6, 0xC, 0, 4 * PG);
    d_block("D9", "rel  0-3 of 6, hole at 0-1", REL, 6, 0x3, 0, 4 * PG);
    d_block("D10", "rel  0-3 of 8, holes at 1,3", REL, 8, 0xA, 0, 4 * PG);
    d_block("D11", "rel  1-4 of 6, hole at 2", REL, 6, 0x4, PG, 4 * PG);
    d_outside_mapped("D12", "rel  0-3, hole 2-3, 4-5 mapped");
    d_own_page("D13", "chk  own page, len 1<<62", CHK, 1ull << 62);
    d_own_page("D14", "rel  own page, len 0", REL, 0);
}

// ---- Q: query edges --------------------------------------------------------------------------

static void q_raw(const char* id, const char* name, long at, int32_t flags, size_t size,
                  long ref) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    const int32_t r = sceKernelDirectMemoryQuery(at, flags, &q, size);
    Line l = head(id, name);
    l.ret("ret", r);
    if (r == 0) {
        l.s("start=").shex((long long)(q.start - (uint64_t)ref)).s(" end=");
        if (q.end == 0)
            l.s("unset");
        else
            l.shex((long long)(q.end - (uint64_t)ref));
        l.s(" mtype=").dec(q.mtype);
    }
    l.end();
}

// Contiguous 4-page blocks of the given types; returns the base or -1. Unused slots: type -1.
// The layout gets one alignment unit of free space on both sides, so nothing else borders it: a
// region or find-next result can only come from the layout itself (phase 3 of COVERAGE.md; before
// round 112 the neighbours were whatever happened to be there, which Q1 and Q6 depended on).
static long build(int n, const int* types, long* blk, uint64_t align) {
    int32_t r = 0;
    const uint64_t guard = align < PG ? PG : align;
    const long g = alloc_al(0, g_dmem, n * 4 + (int)(2 * guard / PG), align, 3, &r);
    if (g < 0)
        return -1;
    HF(sceKernelReleaseDirectMemory(g, n * 4 * PG + 2 * guard));
    const long c = g + (long)guard;
    bool ok = true;
    for (int i = 0; i < n; i++) {
        blk[i] = -1;
        if (types[i] < 0)
            continue;
        blk[i] = alloc_in(c + i * 4 * PG, c + (i + 1) * 4 * PG, 4, types[i], &r);
        ok = ok && blk[i] == (long)(c + i * 4 * PG);
    }
    if (!ok) {
        for (int i = 0; i < n; i++)
            release_all(blk[i], 4);
        return -1;
    }
    return c;
}

static void run_q() {
    say("== Q  query edges");
    {
        // [free guard][hole][A t3][B t3][wall t0]; offsets relative to A. Q1: the hole is preceded by
        // free memory (Q19: by a type 0 allocation, Q20: by a pool block)
        const int t[4] = {-1, 3, 3, 0};
        long blk[4];
        const long c = build(4, t, blk, PG);
        if (c < 0) {
            say("Q1   SKIP layout");
        } else {
            q_raw("Q1", "find-next from hole before A|B", c, 1, sizeof(DmemInfo), blk[1]);
            q_raw("Q2", "exact query of the hole", c, 0, sizeof(DmemInfo), blk[1]);
            q_raw("Q3", "find-next from inside B", blk[2], 1, sizeof(DmemInfo), blk[1]);
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
    }
    {
        // [wall t3][X t0][Y t0][wall t3]; offsets relative to X
        const int t[4] = {3, 0, 0, 3};
        long blk[4];
        const long c = build(4, t, blk, PG);
        if (c < 0) {
            say("Q4   SKIP layout");
        } else {
            q_raw("Q4", "type 0 run: query Y", blk[2], 0, sizeof(DmemInfo), blk[1]);
            int32_t r = 0;
            uint8_t* vx = map(blk[1], 4, &r);
            q_raw("Q5", "type 0 run: query Y, X mapped", blk[2], 0, sizeof(DmemInfo), blk[1]);
            unmap_all(vx, 4);
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
    }
    {
        // [A t3][8-page hole][B t3]; offsets relative to A
        const int t[4] = {3, -1, -1, 3};
        long blk[4];
        const long c = build(4, t, blk, PG);
        if (c < 0) {
            say("Q12  SKIP layout");
        } else {
            const long hole = c + (long)(4 * PG);
            q_raw("Q12", "find-next at hole start (A end)", hole, 1, sizeof(DmemInfo), c);
            q_raw("Q13", "find-next at hole +4000", hole + (long)PG, 1, sizeof(DmemInfo), c);
            q_raw("Q14", "find-next at hole +10000", hole + (long)(4 * PG), 1, sizeof(DmemInfo), c);
            q_raw("Q15", "find-next at last hole page", hole + (long)(7 * PG), 1,
                  sizeof(DmemInfo), c);
            q_raw("Q16", "find-next at A end - 4000", hole - (long)PG, 1, sizeof(DmemInfo), c);
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
    }
    {
        // Q19: [guard][X t0][hole][A t3][wall t0]: find-next at the hole start (X end) and inside it
        const int t[4] = {0, -1, 3, 0};
        long blk[4];
        const long c = build(4, t, blk, PG);
        if (c < 0) {
            say("Q19  SKIP layout");
        } else {
            q_raw("Q19", "find-next at hole start after a type 0 alloc", c + (long)(4 * PG), 1,
                  sizeof(DmemInfo), c);
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
    }
    {
        // Q20: [guard][pool block 64K][hole 64K][A t3][wall t0], 64K units: find-next at the hole
        // start (pool block end) and from the pool block's last page
        const int t[4] = {-1, -1, 3, 0};
        long blk[4];
        const long c = build(4, t, blk, 0x10000);
        uint64_t px = 0;
        if (c < 0 || sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + 0x10000, 0x10000, 0x10000,
                                               &px) != 0 ||
            px != (uint64_t)c) {
            say("Q20  SKIP layout");
        } else {
            q_raw("Q20", "find-next at hole start after a pool block", c + 0x10000, 1,
                  sizeof(DmemInfo), c);
            q_raw("Q21", "find-next from the pool block's last page", c + 0x10000 - (long)PG, 1,
                  sizeof(DmemInfo), c);
        }
        if (c >= 0)
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
    }
    // Q22-Q25: P22 and Q20 have the same layout after the pool block, but P22 gives EACCES at the
    // hole start and Q20 the next allocation (round 118-120, every SDK). They differ in what lies
    // before the pool block: [guard][X][pool][hole][A t3][wall t0] in 64K units, X = free (Q22, as
    // Q20) | type 3 allocation (Q23) | type 0 allocation (Q24) | another pool block (Q25)
    for (int v = 0; v < 4; v++) {
        static const char* const ids[4] = {"Q22", "Q23", "Q24", "Q25"};
        static const char* const names[4] = {"hole start after pool, before it: free",
                                             "hole start after pool, before it: t3 alloc",
                                             "hole start after pool, before it: t0 alloc",
                                             "hole start after pool, before it: pool"};
        const int t[5] = {v == 1 ? 3 : (v == 2 ? 0 : -1), -1, -1, 3, 0};
        long blk[5];
        const long c = build(5, t, blk, 0x10000);
        bool ok = c >= 0;
        uint64_t px = 0;
        if (ok && v == 3)
            ok = sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + 0x10000, 0x10000, 0x10000,
                                           &px) == 0 &&
                 px == (uint64_t)c;
        if (ok)
            ok = sceKernelMemoryPoolExpand((uint64_t)c + 0x10000, (uint64_t)c + 0x20000, 0x10000,
                                           0x10000, &px) == 0 &&
                 px == (uint64_t)c + 0x10000;
        if (!ok) {
            Line l = head(ids[v], names[v]);
            l.s("SKIP layout").end();
        } else {
            q_raw(ids[v], names[v], c + 0x20000, 1, sizeof(DmemInfo), c);
        }
        if (c >= 0)
            for (int k = 0; k < 5; k++)
                release_all(blk[k], 4);
    }
    {
        // Q26: Q22-Q25 all give the next allocation (round 121, every SDK), P22 still EACCES. Left as
        // the difference: P22 expands the pool block first and allocates after it; build() allocates
        // first. [guard][free][pool][hole][A t3][wall t0], 64K units, in P22's order: pool block
        // first, then A and the wall
        const int t[5] = {-1, -1, -1, -1, -1};
        long blk[5];
        const long c = build(5, t, blk, 0x10000);
        uint64_t px = 0;
        int32_t r = 0;
        long a = -1, w = -1;
        bool ok = c >= 0 &&
                  sceKernelMemoryPoolExpand((uint64_t)c + 0x10000, (uint64_t)c + 0x20000, 0x10000,
                                            0x10000, &px) == 0 &&
                  px == (uint64_t)c + 0x10000;
        if (ok) {
            a = alloc_in(c + 0x30000, c + 0x40000, 4, 3, &r);
            w = alloc_in(c + 0x40000, c + 0x50000, 4, 0, &r);
            ok = a == c + 0x30000 && w == c + 0x40000;
        }
        if (!ok) {
            Line l = head("Q26", "hole start after pool, pool expanded before A was allocated");
            l.s("SKIP layout").end();
        } else {
            q_raw("Q26", "hole start after pool, pool expanded before A was allocated", c + 0x20000,
                  1, sizeof(DmemInfo), c);
        }
        if (a >= 0)
            release_all(a, 4);
        if (w >= 0)
            release_all(w, 4);
    }
    // Q27-Q32: Q26 (pool block first, then A) is EACCES like P22, Q22 (A first) the next allocation
    // (round 122, every SDK). How far that reaches in the 64K hole: start | +4000 | last page, in
    // P22's order (Q27-Q29) and in build()'s (Q30-Q32)
    for (int order = 0; order < 2; order++) {
        static const char* const ids[2][3] = {{"Q27", "Q28", "Q29"}, {"Q30", "Q31", "Q32"}};
        static const char* const names[2][3] = {
            {"pool first: hole start", "pool first: hole +4000", "pool first: hole last page"},
            {"alloc first: hole start", "alloc first: hole +4000", "alloc first: hole last page"}};
        const int t[5] = {-1, -1, -1, order == 0 ? -1 : 3, order == 0 ? -1 : 0};
        long blk[5];
        const long c = build(5, t, blk, 0x10000);
        uint64_t px = 0;
        int32_t r = 0;
        long a = -1, w = -1;
        bool ok = c >= 0 &&
                  sceKernelMemoryPoolExpand((uint64_t)c + 0x10000, (uint64_t)c + 0x20000, 0x10000,
                                            0x10000, &px) == 0 &&
                  px == (uint64_t)c + 0x10000;
        if (ok && order == 0) {
            a = alloc_in(c + 0x30000, c + 0x40000, 4, 3, &r);
            w = alloc_in(c + 0x40000, c + 0x50000, 4, 0, &r);
            ok = a == c + 0x30000 && w == c + 0x40000;
        }
        static const long at[3] = {0x20000, 0x24000, 0x2C000};
        for (int k = 0; k < 3; k++) {
            if (!ok) {
                Line l = head(ids[order][k], names[order][k]);
                l.s("SKIP layout").end();
            } else {
                q_raw(ids[order][k], names[order][k], c + at[k], 1, sizeof(DmemInfo), c);
            }
        }
        if (a >= 0)
            release_all(a, 4);
        if (w >= 0)
            release_all(w, 4);
        if (c >= 0 && order == 1)
            for (int k = 0; k < 5; k++)
                release_all(blk[k], 4);
    }
    // Q33, Q34 (round 124): Q27-Q32 show EACCES only at the pool block's end address, and only when
    // the pool block was expanded before the allocation after it. Q33: pool block, nothing after it
    // in the layout. Q34: A allocated first, then the pool block, then A released and allocated
    // again (now made after the pool block)
    for (int v = 0; v < 2; v++) {
        const char* id = v == 0 ? "Q33" : "Q34";
        const char* name = v == 0 ? "hole start after pool, nothing allocated after it"
                                   : "hole start after pool, A released and allocated again after";
        const int t[5] = {-1, -1, -1, v == 0 ? -1 : 3, v == 0 ? -1 : 0};
        long blk[5];
        const long c = build(5, t, blk, 0x10000);
        uint64_t px = 0;
        int32_t r = 0;
        bool ok = c >= 0 &&
                  sceKernelMemoryPoolExpand((uint64_t)c + 0x10000, (uint64_t)c + 0x20000, 0x10000,
                                            0x10000, &px) == 0 &&
                  px == (uint64_t)c + 0x10000;
        if (ok && v == 1) {
            release_all(blk[3], 4);
            blk[3] = alloc_in(c + 0x30000, c + 0x40000, 4, 3, &r);
            ok = blk[3] == c + 0x30000;
        }
        if (!ok) {
            Line l = head(id, name);
            l.s("SKIP layout").end();
        } else {
            q_raw(id, name, c + 0x20000, 1, sizeof(DmemInfo), c);
        }
        if (c >= 0)
            for (int k = 0; k < 5; k++)
                release_all(blk[k], 4);
    }
    // two pages with a free page on both sides, so the region reported is the allocation alone
    int32_t r = 0;
    const long pa = alloc_guarded(2, 3, &r);
    if (pa < 0) {
        setup_failed("Q6", "query edges", "alloc", r);
        return;
    }
    q_raw("Q6", "offset +1000 inside alloc", pa + 0x1000, 0, sizeof(DmemInfo), pa);
    q_raw("Q7", "info size 10", pa, 0, 0x10, pa);
    q_raw("Q8", "info size 0", pa, 0, 0, pa);
    q_raw("Q9", "offset = dmem size", (long)g_dmem, 0, sizeof(DmemInfo), pa);
    q_raw("Q10", "find-next from last page", (long)(g_dmem - PG), 1, sizeof(DmemInfo), pa);
    q_raw("Q11", "flags 2", pa, 2, sizeof(DmemInfo), pa);
    q_raw("Q17", "flags 3", pa, 3, sizeof(DmemInfo), pa);
    q_raw("Q18", "flags -1", pa, -1, sizeof(DmemInfo), pa);
    {
        // Bytes written into a 0xCC-filled buffer for each info size.
        static const uint32_t sizes[] = {0, 1, 4, 7, 8, 9, 0xF, 0x10, 0x11, 0x14, 0x18, 0x20, 0x40};
        Line l = head("QS", "info size: bytes written");
        for (uint32_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
            unsigned char buf[0x48];
            out_prefill(buf, sizeof(buf));
            my_memset(buf, 0xCC, sizeof(buf));
            const int32_t rq = sceKernelDirectMemoryQuery(pa, 0, buf, sizes[i]);
            int last = 0;
            for (int k = 0; k < 0x48; k++)
                if (buf[k] != 0xCC)
                    last = k + 1;
            l.hex(sizes[i]).c(':');
            if (rq != 0)
                l.s("e");
            else
                l.hex((uint64_t)last);
            l.c(' ');
        }
        l.end();
    }
    release_all(pa, 2);
}

// ---- V: available direct memory --------------------------------------------------------------

static void v_line(const char* id, const char* name, long lo, long hi, size_t align, long ref) {
    long phys = -1;
    size_t size = 0;
    const int32_t r = sceKernelAvailableDirectMemorySize(lo, hi, align, &phys, &size);
    Line l = head(id, name);
    l.ret("ret", r).s("phys=").shex((long long)(phys - ref)).s(" size=").hex(size).end();
}

static void run_v() {
    say("== V  available size; layout A(0-3) hole(4-7) B(8-11) free(12-19), rel to base");
    const int t[5] = {3, -1, 3, -1, -1};
    long blk[5];
    const long c = build(5, t, blk, 0x40000);
    if (c < 0)
        return say("V1   SKIP layout");
    v_line("V1", "whole layout, align 4000", c, c + (long)(20 * PG), PG, c);
    v_line("V2", "whole layout, align 20000", c, c + (long)(20 * PG), 0x20000, c);
    v_line("V3", "only the hole 4-7", c + (long)(4 * PG), c + (long)(8 * PG), PG, c);
    v_line("V4", "only allocated A", c, c + (long)(4 * PG), PG, c);
    v_line("V5", "end before start", c + (long)(8 * PG), c, PG, c);
    v_line("V6", "align 3000", c, c + (long)(20 * PG), 0x3000, c);
    for (int i = 0; i < 5; i++)
        release_all(blk[i], 4);
}

// ---- E: allocate / map validation ------------------------------------------------------------

static void e_alloc(const char* id, const char* name, long lo, long hi, size_t len, size_t align,
                    int type) {
    long pa = -1;
    const int32_t r = sceKernelAllocateDirectMemory(lo, hi, len, align, type, &pa);
    Line l = head(id, name);
    l.ret("ret", r);
    if (r == 0) {
        l.s("phys%4000=").hex((uint64_t)pa % PG);
        HF(sceKernelReleaseDirectMemory(pa - (pa % (long)PG), len ? (len + PG - 1) / PG * PG : PG));
    }
    l.end();
}

static void e_map(const char* id, const char* name, long phys, size_t len, int prot) {
    void* va = 0;
    const int32_t r = sceKernelMapDirectMemory(&va, len, prot, 0, phys, PG);
    Line l = head(id, name);
    l.ret("ret", r);
    if (r == 0) {
        int32_t pr = -1;
        l.s("prot=").c(mapped(va, &pr) ? (char)('0' + (pr & 7)) : '.');
        if (len)
            HF(sceKernelMunmap(va, len));
    }
    l.end();
}

static void run_e() {
    say("== E  allocate / map validation");
    e_alloc("E1", "alloc len 0", 0, (long)g_dmem, 0, PG, 3);
    e_alloc("E2", "alloc len 1000", 0, (long)g_dmem, 0x1000, PG, 3);
    e_alloc("E3", "alloc align 3000", 0, (long)g_dmem, PG, 0x3000, 3);
    e_alloc("E4", "alloc align 1000", 0, (long)g_dmem, PG, 0x1000, 3);
    e_alloc("E5", "alloc align 0", 0, (long)g_dmem, PG, 0, 3);
    e_alloc("E6", "alloc type 11", 0, (long)g_dmem, PG, PG, 11);
    e_alloc("E7", "alloc type -1", 0, (long)g_dmem, PG, PG, -1);
    e_alloc("E8", "alloc range smaller than len", (long)(g_dmem - PG), (long)g_dmem, 2 * PG, PG,
            3);
    e_alloc("E9", "alloc search start +1000", 0x1000, (long)g_dmem, PG, PG, 3);
    e_alloc("E10", "alloc end before start", (long)g_dmem, 0, PG, PG, 3);
    {
        // E19: a valid range with nothing free in it: the range of a page already allocated
        long x = -1;
        Line l = head("E19", "alloc in the range of an allocated page");
        if (sceKernelAllocateDirectMemory(0, (long)g_dmem, PG, PG, 3, &x) != 0) {
            l.s("SKIP alloc").end();
        } else {
            long y = -1;
            const int32_t r = sceKernelAllocateDirectMemory(x, x + (long)PG, PG, PG, 3, &y);
            l.ret("ret", r);
            if (r == 0)
                HF(sceKernelReleaseDirectMemory(y, PG));
            l.end();
            HF(sceKernelReleaseDirectMemory(x, PG));
        }
    }
    int32_t r = 0;
    const long pa = alloc(4, 3, &r);
    if (pa < 0)
        return setup_failed("E11", "map validation", "alloc", r);
    HF(sceKernelReleaseDirectMemory(pa + (long)(2 * PG), 2 * PG));
    e_map("E11", "map free page", pa + (long)(2 * PG), PG, 0x3);
    e_map("E12", "map phys +1000", pa + 0x1000, PG, 0x3);
    e_map("E13", "map len 5000", pa, PG + 0x1000, 0x3);
    e_map("E14", "map half free (2 alloc + 2 free)", pa, 4 * PG, 0x3);
    e_map("E15", "map len 0", pa, 0, 0x3);
    e_map("E16", "map prot 0", pa, PG, 0);
    e_map("E17", "map prot 1 (read only)", pa, PG, 0x1);
    release_all(pa, 4);
}

// ---- F: mapping variants -------------------------------------------------------------------

static Line& prot_str(Line& l, uint8_t* va, int pages) {
    l.s("prot=[");
    for (int i = 0; i < pages; i++) {
        int32_t pr = 0;
        l.c(mapped(va + i * PG, &pr) ? (char)('0' + (pr & 7)) : '.');
    }
    return l.s("]");
}

static uint8_t* f_setup(const char* id, const char* name, long* pa, int pages, uint32_t tag) {
    int32_t r = 0;
    *pa = alloc(pages, 3, &r);
    if (*pa < 0) {
        setup_failed(id, name, "alloc", r);
        return nullptr;
    }
    uint8_t* va = map(*pa, pages, &r);
    if (!va) {
        setup_failed(id, name, "map", r);
        release_all(*pa, pages);
        return nullptr;
    }
    stamp(va, pages, tag);
    return va;
}

static void run_f() {
    say("== F  mapping variants, 4 pages unless noted");
    long pa = -1;
    if (uint8_t* va = f_setup("F1", "mtype 2-3 -> 0, rel 1-2", &pa, 4, 0x5A0F1000)) {
        const int32_t rm = sceKernelMtypeprotect(va + 2 * PG, 2 * PG, 0, 0x3);
        DmemInfo q;
        my_memset(&q, 0, sizeof(q));
        HF(sceKernelDirectMemoryQuery(pa + (long)(2 * PG), 0, &q, sizeof(q)));
        Line l = head("F1", "mtype 2-3 -> 0, rel 1-2");
        l.ret("mt", rm).s("q2mtype=").dec(q.mtype).c(' ');
        l.ret("ret", sceKernelReleaseDirectMemory(pa + (long)PG, 2 * PG));
        va_str(l, "va", va, pa, 4, 0x5A0F1000).c(' ');
        phys_str(l, pa, 4).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F2", "mprotect 1-2 ro, rel all", &pa, 4, 0x5A0F2000)) {
        const int32_t rp = sceKernelMprotect(va + PG, 2 * PG, 0x1);
        Line l = head("F2", "mprotect 1-2 ro, rel all");
        l.ret("mp", rp);
        prot_str(l, va, 4).c(' ');
        l.ret("ret", sceKernelReleaseDirectMemory(pa, 4 * PG));
        va_str(l, "va", va, pa, 4, 0x5A0F2000).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F3", "munmap page 1, rel all", &pa, 4, 0x5A0F3000)) {
        const int32_t ru = sceKernelMunmap(va + PG, PG);
        Line l = head("F3", "munmap page 1, rel all");
        l.ret("unmap", ru).ret("ret", sceKernelReleaseDirectMemory(pa, 4 * PG));
        va_str(l, "va", va, pa, 4, 0x5A0F3000).c(' ');
        phys_str(l, pa, 4).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    {
        int32_t r = 0;
        pa = alloc(4, 3, &r);
        uint8_t* v1 = pa >= 0 ? map(pa, 2, &r) : nullptr;
        uint8_t* v2 = pa >= 0 ? map(pa + 2 * PG, 2, &r) : nullptr;
        if (!v1 || !v2) {
            setup_failed("F4", "two maps 0-1 / 2-3, rel 1-2", "alloc/map", r);
        } else {
            stamp(v1, 2, 0x5A0F4000);
            stamp(v2, 2, 0x5A0F4002);
            Line l = head("F4", "two maps 0-1 / 2-3, rel 1-2");
            l.ret("ret", sceKernelReleaseDirectMemory(pa + (long)PG, 2 * PG));
            va_str(l, "va1", v1, pa, 2, 0x5A0F4000).c(' ');
            va_str(l, "va2", v2, pa + 2 * PG, 2, 0x5A0F4002).c(' ');
            phys_str(l, pa, 4).end();
        }
        unmap_all(v1, 2);
        unmap_all(v2, 2);
        release_all(pa, 4);
    }
    {
        int32_t r = 0;
        pa = alloc(4, 3, &r);
        uint8_t* v1 = pa >= 0 ? map(pa, 4, &r) : nullptr;
        uint8_t* v2 = pa >= 0 ? map(pa, 4, &r) : nullptr;
        if (!v1 || !v2) {
            setup_failed("F5", "aliased twice, rel 1-2", "alloc/map", r);
        } else {
            stamp(v1, 4, 0x5A0F5000);
            Line l = head("F5", "aliased twice, rel 1-2");
            l.ret("ret", sceKernelReleaseDirectMemory(pa + (long)PG, 2 * PG));
            va_str(l, "va1", v1, pa, 4, 0x5A0F5000).c(' ');
            va_str(l, "va2", v2, pa, 4, 0x5A0F5000).c(' ');
            phys_str(l, pa, 4).end();
        }
        unmap_all(v1, 4);
        unmap_all(v2, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F6", "rel all, re-alloc same phys", &pa, 4, 0x5A0F6000)) {
        HF(sceKernelReleaseDirectMemory(pa, 4 * PG));
        int32_t r = 0;
        const long again = alloc_in(pa, pa + 4 * PG, 4, 3, &r);
        Line l = head("F6", "rel all, re-alloc same phys");
        l.ret("realloc", r).s("same=").c(again == pa ? '1' : '0').c(' ');
        va_str(l, "oldva", va, pa, 4, 0x5A0F6000).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F7", "rel 1-2, munmap whole range", &pa, 4, 0x5A0F7000)) {
        HF(sceKernelReleaseDirectMemory(pa + (long)PG, 2 * PG));
        Line l = head("F7", "rel 1-2, munmap whole range");
        l.ret("unmap", sceKernelMunmap(va, 4 * PG));
        va_str(l, "va", va, pa, 4, 0x5A0F7000).c(' ');
        phys_str(l, pa, 4).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F8", "rel 1-2, mprotect released 1", &pa, 4, 0x5A0F8000)) {
        HF(sceKernelReleaseDirectMemory(pa + (long)PG, 2 * PG));
        Line l = head("F8", "rel 1-2, mprotect released 1");
        l.ret("mp", sceKernelMprotect(va + PG, PG, 0x1));
        prot_str(l, va, 4).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
    if (uint8_t* va = f_setup("F9", "mtype released page 1", &pa, 4, 0x5A0F9000)) {
        HF(sceKernelReleaseDirectMemory(pa + (long)PG, PG));
        Line l = head("F9", "mtype released page 1");
        l.ret("mt", sceKernelMtypeprotect(va + PG, PG, 0, 0x3));
        va_str(l, "va", va, pa, 4, 0x5A0F9000).end();
        unmap_all(va, 4);
        release_all(pa, 4);
    }
}

// ---- P: memory pool --------------------------------------------------------------------------

static void run_p() {
    say("== P  memory pool, 64 KiB blocks");
    const uint64_t blk = 0x10000;
    uint64_t pp = 0;
    const int32_t re = sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &pp);
    {
        Line l = head("P1", "pool expand 64K");
        l.ret("ret", re).end();
    }
    if (re == 0) {
        q_raw("P2", "query pooled block", (long)pp, 0, sizeof(DmemInfo), (long)pp);
        q_raw("P3", "find-next from pooled block", (long)pp, 1, sizeof(DmemInfo), (long)pp);
    }
    void* va = 0;
    const int32_t rr = sceKernelMemoryPoolReserve(0, blk, blk, 0, &va);
    const int32_t rc = rr == 0 ? sceKernelMemoryPoolCommit(va, blk, 3, 0x3, 0) : -1;
    {
        Line l = head("P4", "reserve + commit 64K");
        l.ret("res", rr).ret("commit", rc);
        if (rc == 0) {
            int32_t pr = 0;
            l.s("prot=").c(mapped(va, &pr) ? (char)('0' + (pr & 7)) : '.');
            if (mapped(va, &pr) && (pr & 1)) {
                *(volatile uint32_t*)va = 0x5A0B0001;
                l.s(" rw=").c(*(volatile uint32_t*)va == 0x5A0B0001 ? '1' : '0');
            }
        }
        l.end();
    }
    if (rc == 0) {
        const int32_t rd = sceKernelMemoryPoolDecommit(va, blk, 0);
        int32_t pr = 0;
        Line l = head("P5", "decommit 64K");
        l.ret("ret", rd).s("va=").c(mapped(va, &pr) ? (char)('0' + (pr & 7)) : '.').end();
    }
    if (re == 0) {
        Line l = head("P6", "rel  pooled block");
        l.ret("ret", sceKernelReleaseDirectMemory((long)pp, blk));
        l.end();
        q_raw("P7", "query pooled block after rel", (long)pp, 0, sizeof(DmemInfo), (long)pp);
    }
    uint64_t pp2 = 0;
    const int32_t re2 = sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &pp2);
    if (re2 == 0) {
        Line l = head("P8", "chk  pooled block");
        l.ret("ret", sceKernelCheckedReleaseDirectMemory((long)pp2, blk));
        l.end();
        q_raw("P9", "query after chk", (long)pp2, 0, sizeof(DmemInfo), (long)pp2);
    } else {
        Line l = head("P96", "pool expand again");
        l.ret("ret", re2).end();
    }
}

// ---- G: release under a large mapping ----------------------------------------------------------

static void g_case(const char* id, const char* name, int prot) {
    const int pages = 0x400;   // 16 MiB, like the framebuffer
    int32_t r = 0;
    const long pa = alloc_al(0, g_dmem, pages, 0x200000, 3, &r);
    if (pa < 0)
        return setup_failed(id, name, "alloc", r);
    void* v = 0;
    r = sceKernelMapDirectMemory(&v, pages * PG, prot, 0, pa, 0x200000);
    uint8_t* va = r == 0 ? (uint8_t*)v : nullptr;
    if (!va) {
        setup_failed(id, name, "map", r);
        return release_all(pa, pages);
    }
    stamp(va, pages, 0x5A060000);
    {
        Line l;
        l.s(id).s("   starting").end();
    }
    const int32_t rr = sceKernelReleaseDirectMemory(pa, pages * PG);
    int maps = 0, allocs = 0;
    for (int i = 0; i < pages; i++) {
        maps += mapped(va + i * PG, nullptr) ? 1 : 0;
        allocs += allocated(pa + i * PG) ? 1 : 0;
    }
    Line l = head(id, name);
    l.ret("ret", rr).s("mapped=").hex((uint64_t)maps).s(" allocated=").hex((uint64_t)allocs).end();
    unmap_all(va, pages);
    release_all(pa, pages);
}

static void run_g() {
    say("== G  release all of a 16 MiB 2 MiB-aligned mapped block (pages 400)");
    g_case("G1", "rel  16M, prot 3", 0x3);
    g_case("G2", "rel  16M, prot 33 (GPU)", 0x33);
}

// ---- H: ladders over values that were tested at one point only -------------------------------

static char code(int32_t r) {
    switch ((uint32_t)r) {
    case 0:
        return 'o';
    case 0x80020016:
        return 'I';
    case 0x8002000C:
        return 'M';
    case 0x8002000D:
        return 'A';
    case 0x80020002:
        return 'N';
    case 0x8002000E:
        return 'F';
    default:
        if (g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return '?';
    }
}

static void run_h() {
    say("== H  ladders; codes: o ok, I EINVAL, M ENOMEM, A EACCES, N ENOENT, F EFAULT, ? other");
    static const uint64_t starts[] = {1ull << 33, 1ull << 40, 1ull << 62, 0x7FFFFFFFFFFFC000ull,
                                      0x8000000000000000ull};
    {
        Line l = head("H1", "start: rel/chk (1<<33,40,62,7F..,63)");
        for (uint64_t st : starts) {
            l.c(code(sceKernelReleaseDirectMemory((long)st, PG)));
            l.c(code(sceKernelCheckedReleaseDirectMemory((long)st, PG))).c(' ');
        }
        l.end();
    }
    int32_t r = 0;
    const long pa = alloc(2, 3, &r);
    if (pa < 0)
        return setup_failed("H2", "ladders", "alloc", r);
    {
        Line l = head("H2", "query flags 1<<31 .. 1<<0");
        for (int b = 31; b >= 0; b--) {
            DmemInfo q;
            l.c(code(sceKernelDirectMemoryQuery(pa, (int32_t)(1u << b), &q, sizeof(q))));
        }
        l.end();
    }
    {
        Line l = head("H3", "alloc memory type -2 .. 12");
        for (int t = -2; t <= 12; t++) {
            long ph = -1;
            const int32_t ra = sceKernelAllocateDirectMemory(0, (long)g_dmem, PG, PG, t, &ph);
            l.c(code(ra));
            if (ra == 0)
                HF(sceKernelReleaseDirectMemory(ph, PG));
        }
        l.end();
    }
    {
        static const uint64_t al[] = {0,      0x1000,   0x2000,     0x3000,     0x4000,   0x6000,
                                      0x8000, 0x10000,  0x200000,   1ull << 31, 1ull << 32,
                                      1ull << 40};
        Line l = head("H4", "available align 0,1000..1<<40");
        for (uint64_t a1 : al) {
            long ph = -1;
            size_t sz = 0;
            l.c(code(sceKernelAvailableDirectMemorySize(0, (long)g_dmem, a1, &ph, &sz)));
        }
        l.end();
    }
    {
        Line l = head("H5", "available, null outputs");
        l.ret("ret", sceKernelAvailableDirectMemorySize(0, (long)g_dmem, PG, nullptr, nullptr));
        l.end();
    }
    {
        // bytes written by a failing query, and by find-next past the end
        unsigned char buf[0x48];
        out_prefill(buf, sizeof(buf));
        Line l = head("H6", "bytes written by failing query");
        for (int pass = 0; pass < 2; pass++) {
            my_memset(buf, 0xCC, sizeof(buf));
            const long at = pass == 0 ? pa + (long)(2 * PG) : (long)(g_dmem - PG);
            const int32_t rq = sceKernelDirectMemoryQuery(at, pass, buf, 0x18);
            int last = 0;
            for (int k = 0; k < 0x48; k++)
                if (buf[k] != 0xCC)
                    last = k + 1;
            l.c(code(rq)).c(':').hex((uint64_t)last).c(' ');
        }
        l.end();
    }
    release_all(pa, 2);
}

// ---- H7: checked release beyond dmem, boundary found on the console ----------------------------

static int32_t chk(uint64_t start, uint64_t len) {
    return sceKernelCheckedReleaseDirectMemory((long)start, len);
}

// ---- coverage batch 2 (analysis/COVERAGE.md): reservation, named direct mapping, MapDirectMemory2 -
static void cov_unmap(int32_t r, void* m, size_t len) {
    if (r == 0 && m != nullptr)
        HF(sceKernelMunmap(m, len));
}
static void run_cov2() {
    say("== coverage batch 2: ReserveVirtualRange, MapNamedDirectMemory, MapDirectMemory2");
    {
        // RV7: a fixed reservation over a direct mapping, 10 and 90 (the null output: RV8, after DONE)
        Line l = head("RV7", "fixed rsv over a direct map: 10 | 90");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        static const int32_t fl[] = {0x10, 0x90};
        for (int32_t f : fl) {
            void* base = 0;
            if (pa < 0 || sceKernelReserveVirtualRange(&base, 0x200000, 0, 0x200000) != 0) {
                l.s("SKIP ");
                continue;
            }
            void* d = base;
            const int32_t rm = sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG);
            void* v = base;
            const int32_t r = rm == 0 ? sceKernelReserveVirtualRange(&v, PG, f, 0) : -1;
            l.c(code(rm)).c(code(r)).c(r == 0 ? (v == base ? '=' : '!') : ' ');
            HF(sceKernelMunmap(base, 0x200000));
        }
        release_all(pa, 1);
        l.end();
    }
    {
        // NM5: MapNamedDirectMemory with the edge arguments the unnamed function was probed with
        // (E12, E13, E15, BT5-BT7, EX2, FW1, LA1)
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        Line l = head("NM5", "named: len0 5000 | phys+1000 | al 6000 1000 1<<31 | prot 4 7 100 | "
                             "fl 1 2000 | fixed 0 | fixed 7F0000000");
        if (pa < 0) {
            l.s("SKIP alloc").end();
        } else {
            auto nm = [&](void* at, size_t len, int32_t prot, int32_t flags, long phys, size_t al) {
                void* m = at;
                const int32_t r =
                    sceKernelMapNamedDirectMemory(&m, len, prot, flags, phys, al, "nm5");
                l.c(code(r));
                cov_unmap(r, m, len ? len : PG);
            };
            nm(0, 0, 0x3, 0, pa, PG);
            nm(0, 0x5000, 0x3, 0, pa, PG);
            l.c(' ');
            nm(0, PG, 0x3, 0, pa + 0x1000, PG);
            l.c(' ');
            nm(0, PG, 0x3, 0, pa, 0x6000);
            nm(0, PG, 0x3, 0, pa, 0x1000);
            nm(0, PG, 0x3, 0, pa, 1ull << 31);
            l.c(' ');
            nm(0, PG, 0x4, 0, pa, PG);
            nm(0, PG, 0x7, 0, pa, PG);
            nm(0, PG, 0x100, 0, pa, PG);
            l.c(' ');
            nm(0, PG, 0x3, 0x1, pa, PG);
            nm(0, PG, 0x3, 0x2000, pa, PG);
            l.c(' ');
            nm(0, PG, 0x3, 0x10, pa, PG);
            nm((void*)0x7F0000000ull, PG, 0x3, 0x10, pa, PG);
            l.end();
            release_all(pa, 1);
        }
    }
    {
        // MS6: MapDirectMemory2 with execute: prot 4 | 5 | 7
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        Line l = head("MS6", "MapDirectMemory2 prot 4 | 5 | 7");
        if (pa < 0) {
            l.s("SKIP alloc").end();
        } else {
            static const int32_t pr[] = {0x4, 0x5, 0x7};
            for (int32_t p : pr) {
                void* m = 0;
                const int32_t r = sceKernelMapDirectMemory2(&m, PG, -1, p, 0, pa, PG);
                l.c(code(r));
                cov_unmap(r, m, PG);
            }
            l.end();
            release_all(pa, 1);
        }
    }
}

// ---- coverage batch 3 (analysis/COVERAGE.md): flexible mapping, POSIX mprotect, naming -------------
static void run_cov3() {
    say("== coverage batch 3: MapNamedFlexibleMemory, MapNamedSystemFlexibleMemory, mprotect, names");
    {
        // NM6: MapFlexibleMemory len 0 | 1000, then MapNamedFlexibleMemory with the arguments the
        // unnamed function was probed with (BT3, BT4, FW1): len 0 | 1000 | prot 8 100 | fl 1 2000 |
        // fixed 0
        Line l = head("NM6", "flex len0 1000 | named: len0 1000 | prot 8 100 | fl 1 2000 | fixed 0");
        auto un = [&](size_t len) {
            void* m = 0;
            const int32_t r = sceKernelMapFlexibleMemory(&m, len, 0x3, 0);
            l.c(code(r));
            cov_unmap(r, m, len ? len : PG);
        };
        auto nm = [&](size_t len, int32_t prot, int32_t flags) {
            void* m = 0;
            const int32_t r = sceKernelMapNamedFlexibleMemory(&m, len, prot, flags, "nm6");
            l.c(code(r));
            cov_unmap(r, m, len ? len : PG);
        };
        un(0);
        un(0x1000);
        l.s(" | ");
        nm(0, 0x3, 0);
        nm(0x1000, 0x3, 0);
        l.c(' ');
        nm(PG, 0x8, 0);
        nm(PG, 0x100, 0);
        l.c(' ');
        nm(PG, 0x3, 0x1);
        nm(PG, 0x3, 0x2000);
        l.c(' ');
        nm(PG, 0x3, 0x10);
        l.end();
    }
    {
        // SY1: MapNamedSystemFlexibleMemory, never probed before: null name | 32 characters | len 0 |
        // len 1000 | fixed 0 | a valid mapping (code, VirtualQuery prot, flags, name)
        // valid: code, where it went (region; the address is in the notes), protection, flags and
        // name from VirtualQuery (the buffer is filled with EE before, round 128), and the change
        // of the available flexible size by the mapping, written to, and by its release
        Line l = head("SY1", "system flex: null | 32 | len0 | 1000 | fixed 0 | valid: code where prot "
                             "flags name avail");
        char n32[33];
        for (int i = 0; i < 32; i++)
            n32[i] = 'a';
        n32[32] = 0;
        auto sy = [&](size_t len, int32_t flags, const char* name) {
            void* m = 0;
            const int32_t r = sceKernelMapNamedSystemFlexibleMemory(&m, len, 0x3, flags, name);
            l.c(code(r));
            cov_unmap(r, m, len ? len : PG);
        };
        sy(PG, 0, nullptr);
        sy(PG, 0, n32);
        sy(0, 0, "sy1");
        sy(0x1000, 0, "sy1");
        sy(PG, 0x10, "sy1");
        void* m = 0;
        size_t av0 = 0, av1 = 0, av2 = 0;
        HF(sceKernelAvailableFlexibleMemorySize(&av0));
        const int32_t r = sceKernelMapNamedSystemFlexibleMemory(&m, PG, 0x3, 0, "sy1");
        l.s(" | ").c(code(r));
        if (r == 0) {
            l.c(' ');
            where(l, "at", (uint64_t)m, 0);
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            if (sceKernelVirtualQuery(m, 0, vi, 0x48) == 0)
                l.s(" prot=").hex((uint32_t)vi[0x18]).s(" flags=").hex((uint32_t)vi[0x20])
                    .s(" name=").s((const char*)vi + 0x21);
            else
                l.s(" vq fails");
            *(volatile uint32_t*)m = 1;
            HF(sceKernelAvailableFlexibleMemorySize(&av1));
            HF(sceKernelMunmap(m, PG));
            HF(sceKernelAvailableFlexibleMemorySize(&av2));
            l.s(" avail ").shex((long long)av1 - (long long)av0).c(' ');
            l.shex((long long)av2 - (long long)av1);
        }
        l.end();
    }
    {
        // PX5: POSIX mprotect that fails: read/write on direct memory of type 10 (TP1 shows
        // sceKernelMprotect refuses it with EACCES)
        int32_t rr = 0;
        const long pa = alloc(1, 10, &rr);
        Line l = head("PX5", "POSIX mprotect rw on type 10");
        void* m = 0;
        if (pa < 0 || sceKernelMapDirectMemory(&m, PG, 0x1, 0, pa, PG) != 0) {
            l.s("SKIP").end();
        } else {
            const int r = mprotect(m, PG, 0x3);
            if (r == -1)
                l.s("-1/").hex((uint32_t)*__error());
            else
                l.hex((uint64_t)r);
            l.end();
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
    }
    {
        // NM7: SetVirtualRangeName with no name
        void* f = 0;
        Line l = head("NM7", "set name: null");
        if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) != 0) {
            l.s("SKIP").end();
        } else {
            l.c(code(sceKernelSetVirtualRangeName(f, PG, nullptr))).end();
            HF(sceKernelMunmap(f, PG));
        }
    }
}

// ---- coverage batch 5 (analysis/COVERAGE.md): configured flexible size, mlock, munlock, flexible
//      release, PRT apertures ---------------------------------------------------------------------
static void cov_posix(Line& l, int r) {
    if (r == -1)
        l.s("-1/").hex((uint32_t)*__error());
    else
        l.hex((uint64_t)r);
    l.c(' ');
}
static void co_scan(Line& l, uint64_t base, uint64_t size);
// A libkernel function OpenOrbis' stub does not have, looked up by name (null if not found). With a
// line, every step is written to it: the module list code, each module whose name has "kernel" in
// it (name, handle) and the sceKernelDlsym code for it. Round 118: found at SDK 1.00-3.50, not from
// 5.00; sceKernelClearVirtualRangeName never (its NID is the hash of this name, as shadPS4's).
static void* cov_libkernel_sym(const char* name, Line* diag = nullptr) {
    static int32_t handles[64];
    size_t n = 0;
    const int32_t rl = sceKernelGetModuleList(handles, 64, &n);
    if (diag) {
        diag->s("list=").c(code(rl)).c(' ');
        diag->lay().s("modules=").dec((int)n).c(' ').beh();
    }
    if (rl != 0)
        n = 0;
    void* found = nullptr;
    bool kernel_listed = false;
    for (size_t i = 0; i < n && i < 64; i++) {
        static DtModuleInfo info;
        my_memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelGetModuleInfo(handles[i], &info) != 0)
            continue;
        bool kernel = false;
        for (int k = 0; info.name[k] && info.name[k + 5]; k++)
            kernel = kernel || (info.name[k] == 'k' && info.name[k + 1] == 'e' &&
                                info.name[k + 2] == 'r' && info.name[k + 3] == 'n' &&
                                info.name[k + 4] == 'e' && info.name[k + 5] == 'l');
        if (!kernel)
            continue;
        kernel_listed = true;
        void* fn = nullptr;
        const int32_t rd = sceKernelDlsym(handles[i], name, &fn);
        // which modules have "kernel" in the name is the module list (layout): in the notes
        if (diag) {
            diag->lay().s(info.name).c('#').hex((uint32_t)handles[i]).c(':').hex((uint32_t)rd);
            diag->c(' ').beh();
        }
        if (rd == 0 && fn && !found)
            found = fn;
    }
    // From SDK 5.00 the list holds only the application's module (round 120: list=1); below 5.00
    // libkernel.sprx is handle 0x2001. Whether sceKernelDlsym takes that handle anyway:
    if (diag)
        diag->s("kernel in list=").c(kernel_listed ? '1' : '0').c(' ');
    if (!found) {
        void* fn = nullptr;
        const int32_t rd = sceKernelDlsym(0x2001, name, &fn);
        if (diag)
            diag->s("h2001:").hex((uint32_t)rd).c(' ');
        if (rd == 0 && fn)
            found = fn;
    }
    return found;
}
static void run_cov5() {
    say("== coverage batch 5: ConfiguredFlexibleMemorySize, mlock, munlock, ReleaseFlexible, PRT");
    {
        // CF1: sceKernelConfiguredFlexibleMemorySize (not in OpenOrbis' libkernel stub: looked up in
        // libkernel by name): null out | the size
        Line l = head("CF1", "ConfiguredFlexibleMemorySize: dlsym | size");
        void* fn = cov_libkernel_sym("sceKernelConfiguredFlexibleMemorySize", &l);
        const int32_t rd = fn ? 0 : -1;
        l.c(code(rd)).s(" | ");
        if (rd == 0 && fn) {
            auto cfg = (int32_t(*)(uint64_t*))fn;
            uint64_t sz = 0;
            l.c(code(cfg(&sz))).c(' ').hex(sz);
        }
        l.end();
    }
    {
        // ML3: mlock null | len 0 | wrap | unmapped | no access; munlock null | len 0 | wrap |
        // unmapped (PX2 has both on mapped memory: mlock 0, munlock -1/EINVAL)
        Line l = head("ML3", "mlock: null len0 wrap unmapped noaccess | munlock: null len0 wrap unmapped");
        void* f = 0;
        void* na = 0;
        void* hole = 0;
        HF(sceKernelMapFlexibleMemory(&f, PG, 0x3, 0));
        HF(sceKernelMapFlexibleMemory(&na, PG, 0x0, 0));
        if (sceKernelReserveVirtualRange(&hole, PG, 0, 0) == 0)
            HF(sceKernelMunmap(hole, PG));
        if (!f || !na || !hole) {
            l.s("SKIP setup");
        } else {
            const size_t wrap = (size_t)0 - (size_t)PG;
            cov_posix(l, mlock(nullptr, PG));
            cov_posix(l, mlock(f, 0));
            cov_posix(l, mlock(f, wrap));
            cov_posix(l, mlock(hole, PG));
            cov_posix(l, mlock(na, PG));
            l.s("| ");
            cov_posix(l, munlock(nullptr, PG));
            cov_posix(l, munlock(f, 0));
            cov_posix(l, munlock(f, wrap));
            cov_posix(l, munlock(hole, PG));
        }
        l.end();
        if (f)
            HF(sceKernelMunmap(f, PG));
        if (na)
            HF(sceKernelMunmap(na, PG));
    }
    {
        // CL1: sceKernelClearVirtualRangeName (not in OpenOrbis' stub): on a mapping named "cl1":
        // code, VirtualQuery name after | free memory | len 0 | address +1000
        // CL2: two adjacent no-access pages named "x" and "y", both cleared: areas
        Line l = head("CL1", "clear name: lookup | named map (code, name) | free | len0 | +1000");
        auto clr = (int32_t(*)(const void*, size_t))cov_libkernel_sym("sceKernelClearVirtualRangeName",
                                                                       &l);
        l.s("| ");
        void* f = 0;
        void* hole = 0;
        if (sceKernelReserveVirtualRange(&hole, PG, 0, 0) == 0)
            HF(sceKernelMunmap(hole, PG));
        if (!clr || sceKernelMapNamedFlexibleMemory(&f, 2 * PG, 0x3, 0, "cl1") != 0) {
            l.s(clr ? "SKIP map" : "SKIP dlsym").end();
        } else {
            l.c(code(clr(f, PG)));
            unsigned char vi[0x48];
            out_prefill(vi, sizeof(vi));
            if (sceKernelVirtualQuery(f, 0, vi, 0x48) == 0)
                l.c(' ').s("\"").s((const char*)vi + 0x21).c('"');
            l.s(" | ").c(hole ? code(clr(hole, PG)) : '-');
            l.s(" | ").c(code(clr((uint8_t*)f + PG, 0)));
            l.s(" | ").c(code(clr((uint8_t*)f + 0x1000, PG)));
            l.end();
            HF(sceKernelMunmap(f, 2 * PG));
        }
        Line l2 = head("CL2", "two no-access pages named x, y: areas | both cleared: areas");
        void* a = 0;
        if (!clr || sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) != 0) {
            l2.s("SKIP").end();
        } else {
            uint8_t* b = (uint8_t*)a;
            void* o = 0;
            HF(sceKernelMmap(b, PG, 0x0, 0x1012, -1, 0, &o));
            HF(sceKernelMmap(b + PG, PG, 0x0, 0x1012, -1, 0, &o));
            HF(sceKernelSetVirtualRangeName(b, PG, "x"));
            HF(sceKernelSetVirtualRangeName(b + PG, PG, "y"));
            co_scan(l2, (uint64_t)b, 2 * PG);
            l2.s(" | ").c(code(clr(b, 2 * PG))).c(' ');
            co_scan(l2, (uint64_t)b, 2 * PG);
            l2.end();
            HF(sceKernelMunmap(b, 2 * PG));
        }
    }
    {
        // RF1: ReleaseFlexibleMemory null address | len 1000 (FL2 has address +1000)
        Line l = head("RF1", "ReleaseFlexibleMemory: null | len 1000");
        void* f = 0;
        l.c(code(sceKernelReleaseFlexibleMemory(nullptr, PG))).s(" | ");
        if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) == 0) {
            l.c(code(sceKernelReleaseFlexibleMemory(f, 0x1000)));
            HF(sceKernelMunmap(f, PG));
        } else {
            l.c('-');
        }
        l.end();
    }
    {
        // PRT1: SetPrtAperture id -1 | id 3 | below the area | past its end | address +800 | valid
        // (id 0, area start, 64K); GetPrtAperture id 0 (address, size) | id -1 | id 3
        Line l = head("PRT1", "set: id-1 id3 below past +800 valid | get: id0 addr size | id-1 id3");
        const uint64_t A = 0x1000000000ull, E = A + 0xEC00000000ull;
        l.c(code(sceKernelSetPrtAperture(-1, (void*)A, 0x10000)));
        l.c(code(sceKernelSetPrtAperture(3, (void*)A, 0x10000)));
        l.c(code(sceKernelSetPrtAperture(0, (void*)(A - 0x10000), 0x10000)));
        l.c(code(sceKernelSetPrtAperture(0, (void*)(E - 0x10000), 0x20000)));
        l.c(code(sceKernelSetPrtAperture(0, (void*)(A + 0x800), 0x10000)));
        l.c(code(sceKernelSetPrtAperture(0, (void*)A, 0x10000))).s(" | ");
        void* ga = 0;
        size_t gs = 0;
        const int32_t rg = sceKernelGetPrtAperture(0, &ga, &gs);
        l.c(code(rg));
        if (rg == 0)
            l.c(' ').hex((uint64_t)ga).c(' ').hex((uint64_t)gs);
        l.s(" | ").c(code(sceKernelGetPrtAperture(-1, &ga, &gs)));
        l.c(code(sceKernelGetPrtAperture(3, &ga, &gs)));
        l.end();
    }
}

static void run_h7() {
    say("== H7 checked release past dmem end: ENOENT below X, OK from X; start in [1<<33, 1<<40]");
    const uint64_t lo0 = 1ull << 33, hi0 = 1ull << 40;
    {
        Line l = head("H7", "16 samples 1<<33..1<<40 chk/rel");
        for (int i = 0; i < 16; i++)
            l.c(code(chk((lo0 + (hi0 - lo0) / 15 * i) & ~(PG - 1), PG)));
        l.c(' ');
        for (int i = 0; i < 16; i++)
            l.c(code(sceKernelReleaseDirectMemory(
                (long)((lo0 + (hi0 - lo0) / 15 * i) & ~(PG - 1)), PG)));
        l.end();
    }
    if (chk(lo0, PG) == 0 || chk(hi0, PG) != 0)
        return say("H8   SKIP not bracketed");
    uint64_t lo = lo0, hi = hi0;
    while (hi - lo > PG) {
        uint64_t mid = (lo + (hi - lo) / 2) & ~(PG - 1);
        if (mid <= lo)
            mid = lo + PG;
        if (chk(mid, PG) == 0)
            hi = mid;
        else
            lo = mid;
    }
    {
        Line l = head("H8", "boundary X");
        l.s("X=").hex(hi).s(" X-4000:").c(code(chk(hi - PG, PG))).s(" X:").c(code(chk(hi, PG)));
        l.s(" X+4000:").c(code(chk(hi + PG, PG))).s(" X-4000,len8000:");
        l.c(code(chk(hi - PG, 2 * PG))).s(" 1<<33,len to X+4000:");
        l.c(code(chk(lo0, hi + PG - lo0))).end();
    }
}

// ---- P2: memory pool with a 2 MiB reservation ---------------------------------------------------

struct PoolStats {
    int32_t avail_flushed, avail_cached, alloc_flushed, alloc_cached;
};

static Line& stats(Line& l) {
    PoolStats st;
    my_memset(&st, 0, sizeof(st));
    const int32_t r = sceKernelMemoryPoolGetBlockStats(&st, sizeof(st));
    l.s("stats=");
    if (r != 0)
        return l.s("err");
    return l.hex((uint32_t)st.avail_flushed).c('/').hex((uint32_t)st.avail_cached).c('/')
        .hex((uint32_t)st.alloc_flushed).c('/').hex((uint32_t)st.alloc_cached);
}

// ---- TR: while g_trace names a section, every pool-related call that changes the block counters
//      prints the call, its length (and type), the result and the change of each counter. ---------

static const char* g_trace = nullptr;

static PoolStats tr_read() {
    PoolStats st;
    my_memset(&st, 0, sizeof(st));
    HF(sceKernelMemoryPoolGetBlockStats(&st, sizeof(st)));
    return st;
}

static int32_t tr_done(const char* op, uint64_t len, int32_t type, int32_t r, const PoolStats& b) {
    if (!g_trace)
        return r;
    const PoolStats a = tr_read();
    if (a.avail_flushed == b.avail_flushed && a.avail_cached == b.avail_cached &&
        a.alloc_flushed == b.alloc_flushed && a.alloc_cached == b.alloc_cached)
        return r;
    Line l;
    l.s("TR   ").s(g_trace).c(' ').s(op).s(" len=").hex(len);
    if (type >= 0)
        l.s(" t=").dec(type);
    l.s(" -> ").c(code(r)).s(" d=").shex((long long)a.avail_flushed - b.avail_flushed).c('/');
    l.shex((long long)a.avail_cached - b.avail_cached).c('/');
    l.shex((long long)a.alloc_flushed - b.alloc_flushed).c('/');
    l.shex((long long)a.alloc_cached - b.alloc_cached).end();
    return r;
}

[[nodiscard]] static int32_t tr_commit(void* a, uint64_t len, int32_t type, int32_t prot, int32_t flags) {
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    const int32_t r =
        tr_done("commit", len, type, sceKernelMemoryPoolCommit(a, len, type, prot, flags), b);
    if (r == 0 && len) {
        sb_check_prot("pool_commit", a, len, prot);
        const int32_t t = sb_read_type(a);
        if (t != type)
            sb_report("pool_commit", len, "type", type, t);
    }
    return r;
}
[[nodiscard]] static int32_t tr_decommit(void* a, uint64_t len, int32_t flags) {
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    return tr_done("decommit", len, -1, sceKernelMemoryPoolDecommit(a, len, flags), b);
}
[[nodiscard]] static int32_t tr_reserve(void* in, uint64_t len, uint64_t align, int32_t flags, void** out) {
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    return tr_done("reserve", len, -1, sceKernelMemoryPoolReserve(in, len, align, flags, out), b);
}
[[nodiscard]] static int32_t tr_expand(uint64_t lo, uint64_t hi, uint64_t len, uint64_t align, uint64_t* out) {
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    return tr_done("expand", len, -1, sceKernelMemoryPoolExpand(lo, hi, len, align, out), b);
}
[[nodiscard]] static int32_t tr_munmap(void* a, size_t len) {
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    return tr_done("munmap", len, -1, sceKernelMunmap(a, len), b);
}
[[nodiscard]] static int32_t tr_mtypeprotect(const void* a, size_t len, int32_t type, int32_t prot) {
    const XcSnap before = xc_snap(a);
    const PoolStats b = g_trace ? tr_read() : PoolStats{};
    const int32_t r =
        tr_done("mtypeprotect", len, type, sceKernelMtypeprotect(a, len, type, prot), b);
    if (r != 0)
        xc_check_unchanged("mtypeprotect", len, a, before);
    if (r == 0 && len) {
        xc_check_type_sources("mtypeprotect", len, a);
        sb_check_prot("mtypeprotect", a, len, prot);
        const int32_t t = sb_read_type(a);
        if (t != type)
            sb_report("mtypeprotect", len, "type", type, t);
    }
    return r;
}
#define sceKernelMemoryPoolCommit tr_commit
#define sceKernelMemoryPoolDecommit tr_decommit
#define sceKernelMemoryPoolReserve tr_reserve
#define sceKernelMemoryPoolExpand tr_expand
#define sceKernelMunmap tr_munmap
#define sceKernelMtypeprotect tr_mtypeprotect

// PS: the four pool counters before a section, then again after one idle second
static void pool_checkpoint(const char* section) {
    char name[40] = "before ";
    int n = 7;
    for (const char* c = section; *c && n < 39; c++)
        name[n++] = *c;
    name[n] = 0;
    // trace the sections where the PS4's counters take a different path
    static const char* traced[] = {"u", "w", "z", "j", "l"};
    g_trace = nullptr;
    for (const char* t : traced)
        if (section[0] == t[0] && section[1] == 0)
            g_trace = t;
    g_section = section;
    Line l = head("PS", name);
    stats(l);
    // the same counters after one idle second, to see whether they change on their own
    sceKernelUsleep(1000000);
    l.s(" +1s ");
    stats(l).end();
}

static void run_p2() {
    say("== P2 pool with 2 MiB reserve; stats = avail flushed/cached, alloc flushed/cached");
    const uint64_t blk = 0x10000;
    {
        Line l = head("P20", "stats before");
        stats(l).end();
    }
    // [pool block 0-3][hole 4-7][B 8-11], 64 KiB aligned
    int32_t r = 0;
    const long c = alloc_al(0, g_dmem, 12, blk, 3, &r);
    if (c < 0)
        return setup_failed("P21", "pool layout", "alloc", r);
    HF(sceKernelReleaseDirectMemory(c, 12 * PG));
    uint64_t pp = 0;
    const int32_t re = sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + blk, blk, blk, &pp);
    const long b = alloc_in(c + 8 * PG, c + 12 * PG, 4, 3, &r);
    {
        Line l = head("P21", "expand at base, B at +20000");
        l.ret("ret", re).s("at_base=").c(re == 0 && pp == (uint64_t)c ? '1' : '0');
        l.s(" B=").c(b == (long)(c + 8 * PG) ? '1' : '0').c(' ');
        stats(l).end();
    }
    if (re == 0 && pp == (uint64_t)c && b == (long)(c + 8 * PG)) {
        q_raw("P22", "find-next at pool end (hole start)", c + (long)(4 * PG), 1,
              sizeof(DmemInfo), c);
        q_raw("P23", "find-next inside hole", c + (long)(5 * PG), 1, sizeof(DmemInfo), c);
        e_map("P24", "map pooled block", c, blk, 0x3);
    }
    {
        // search window smaller than the length
        uint64_t px = 0;
        const uint64_t w = (uint64_t)c + 0x40000;
        const int32_t rx = sceKernelMemoryPoolExpand(w, w + 0x4000, blk, blk, &px);
        Line l = head("P25", "expand, window 4000 < len 10000");
        l.ret("ret", rx);
        if (rx == 0)
            l.s("inside=").c(px >= w && px + blk <= w + 0x4000 ? '1' : '0');
        l.end();
    }
    void* va = 0;
    const int32_t rr = sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &va);
    int32_t rc3 = -1, rc0 = -1;
    if (rr == 0) {
        rc3 = sceKernelMemoryPoolCommit(va, blk, 3, 0x3, 0);
        if (rc3 != 0)
            rc0 = sceKernelMemoryPoolCommit(va, blk, 0, 0x3, 0);
    }
    const bool committed = rc3 == 0 || rc0 == 0;
    {
        Line l = head("P26", "reserve 2M, commit 64K");
        l.ret("res", rr).ret("c3", rc3).ret("c0", rc0);
        if (committed) {
            *(volatile uint32_t*)va = 0x5A0C0001;
            l.s("rw=").c(*(volatile uint32_t*)va == 0x5A0C0001 ? '1' : '0').c(' ');
        }
        stats(l).end();
    }
    if (committed && re == 0 && pp == (uint64_t)c) {
        q_raw("P27", "exact query of pool block", c, 0, sizeof(DmemInfo), c);
        {
            Line l = head("P28", "chk  pool block, committed");
            l.ret("ret", sceKernelCheckedReleaseDirectMemory(c, blk));
            int32_t pr = 0;
            l.s("va=").c(mapped(va, &pr) ? 'M' : '.').c(' ');
            stats(l).end();
        }
        {
            Line l = head("P29", "rel  pool block, committed");
            l.ret("ret", sceKernelReleaseDirectMemory(c, blk));
            int32_t pr = 0;
            l.s("va=").c(mapped(va, &pr) ? 'M' : '.').c(' ');
            stats(l).end();
        }
    }
    if (committed) {
        Line l = head("P30", "decommit 64K");
        l.ret("ret", sceKernelMemoryPoolDecommit(va, blk, 0));
        int32_t pr = 0;
        l.s("va=").c(mapped(va, &pr) ? 'M' : '.').c(' ');
        stats(l).end();
    }
    if (re == 0) {
        Line l = head("P31", "rel  pool block, decommitted");
        l.ret("ret", sceKernelReleaseDirectMemory((long)pp, blk)).c(' ');
        stats(l).end();
    }
    release_all(b, 4);
}

// ---- P4: pool block counters through commit, decommit and unmap ---------------------------------

static void p_line(const char* id, const char* name, const char* tag, int32_t r) {
    Line l = head(id, name);
    l.ret(tag, r);
    stats(l).end();
}

static void run_p4() {
    say("== P4 pool counters; stats = avail flushed/cached, alloc flushed/cached");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    {
        Line l = head("P40", "stats before");
        stats(l).end();
    }
    uint64_t px = 0;
    p_line("P41", "expand 4 blocks", "ret", sceKernelMemoryPoolExpand(0, g_dmem, 4 * blk, blk, &px));
    void* r1 = 0;
    void* r2 = 0;
    const int32_t a1 = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r1);
    const int32_t a2 = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r2);
    {
        Line l = head("P42", "reserve R1, R2 (2M each)");
        l.ret("r1", a1).ret("r2", a2);
        stats(l).end();
    }
    if (a1 != 0 || a2 != 0)
        return say("P43  SKIP reserve");
    uint8_t* b1 = (uint8_t*)r1;
    uint8_t* b2 = (uint8_t*)r2;
    p_line("P43", "commit R1+0 64K t3", "ret", sceKernelMemoryPoolCommit(b1, blk, 3, 0x3, 0));
    p_line("P44", "commit R1+10000 64K t3", "ret",
           sceKernelMemoryPoolCommit(b1 + blk, blk, 3, 0x3, 0));
    p_line("P45", "commit R2+0 64K t0", "ret", sceKernelMemoryPoolCommit(b2, blk, 0, 0x3, 0));
    p_line("P46", "commit R1+20000 128K t3", "ret",
           sceKernelMemoryPoolCommit(b1 + 2 * blk, 2 * blk, 3, 0x3, 0));
    p_line("P47", "decommit R1+10000 64K", "ret", sceKernelMemoryPoolDecommit(b1 + blk, blk, 0));
    p_line("P48", "decommit R1+0 64K", "ret", sceKernelMemoryPoolDecommit(b1, blk, 0));
    p_line("P49", "decommit R1+20000 128K", "ret",
           sceKernelMemoryPoolDecommit(b1 + 2 * blk, 2 * blk, 0));
    p_line("P50", "munmap R1 (all decommitted)", "ret", sceKernelMunmap(b1, rsv));
    void* r3 = 0;
    const int32_t a3 = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r3);
    const int32_t c3 = a3 == 0 ? sceKernelMemoryPoolCommit(r3, blk, 3, 0x3, 0) : -1;
    {
        Line l = head("P51", "reserve R3, commit 64K t3");
        l.ret("res", a3).ret("commit", c3);
        stats(l).end();
    }
    {
        const int32_t ru = sceKernelMunmap(b2, rsv);
        int32_t pr = 0;
        Line l = head("P52", "munmap R2, 64K still committed");
        l.ret("ret", ru).s("va=").c(mapped(b2, &pr) ? 'M' : '.').c(' ');
        stats(l).end();
    }
    if (a3 == 0) {
        const int32_t ru = sceKernelMunmap(r3, rsv);
        int32_t pr = 0;
        Line l = head("P53", "munmap R3, 64K still committed");
        l.ret("ret", ru).s("va=").c(mapped(r3, &pr) ? 'M' : '.').c(' ');
        stats(l).end();
    }
}

// ---- P7: pool model; every line prints counter deltas ------------------------------------------

struct PS {
    int32_t af, ac, lf, lc;
};

static PS ps() {
    PS st;
    my_memset(&st, 0, sizeof(st));
    HF(sceKernelMemoryPoolGetBlockStats(&st, sizeof(st)));
    return st;
}

// Which counter moved: one char for (af, ac, lf, lc) going down (-) / up (+) / not at all.
static char moved(const PS& a, const PS& b) {
    const int d[4] = {b.af - a.af, b.ac - a.ac, b.lf - a.lf, b.lc - a.lc};
    // encode the pair "from where -> to where" as a single letter for one-block moves
    if (d[0] == -1 && d[2] == 1 && !d[1] && !d[3]) return 'F';  // avail flushed -> alloc flushed
    if (d[0] == -1 && d[3] == 1 && !d[1] && !d[2]) return 'f';  // avail flushed -> alloc cached
    if (d[1] == -1 && d[3] == 1 && !d[0] && !d[2]) return 'C';  // avail cached  -> alloc cached
    if (d[1] == -1 && d[2] == 1 && !d[0] && !d[3]) return 'c';  // avail cached  -> alloc flushed
    if (d[2] == -1 && d[0] == 1 && !d[1] && !d[3]) return 'R';  // alloc flushed -> avail flushed
    if (d[2] == -1 && d[1] == 1 && !d[0] && !d[3]) return 'r';  // alloc flushed -> avail cached
    if (d[3] == -1 && d[1] == 1 && !d[0] && !d[2]) return 'K';  // alloc cached  -> avail cached
    if (d[3] == -1 && d[0] == 1 && !d[1] && !d[2]) return 'k';  // alloc cached  -> avail flushed
    if (!d[0] && !d[1] && !d[2] && !d[3]) return '=';
    return '*';
}

static Line& delta(Line& l, const PS& a, const PS& b) {
    const int d[4] = {b.af - a.af, b.ac - a.ac, b.lf - a.lf, b.lc - a.lc};
    l.s("d=");
    for (int i = 0; i < 4; i++) {
        if (i)
            l.c('/');
        l.dec(d[i]);
    }
    return l;
}

static void run_p7() {
    say("== P7 pool model. moves: F af>lf  f af>lc  C ac>lc  c ac>lf  R lf>af  r lf>ac  K lc>ac  "
        "k lc>af  = none  * other");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    uint64_t px = 0;
    {
        const PS a = ps();
        const int32_t r = sceKernelMemoryPoolExpand(0, g_dmem, 16 * blk, blk, &px);
        Line l = head("P70", "expand 16 blocks");
        l.ret("ret", r);
        delta(l, a, ps()).end();
    }
    void* rv = 0;
    PS a = ps();
    const int32_t rr = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rv);
    {
        Line l = head("P70b", "reserve 2M");
        l.ret("ret", rr).s("move=").c(moved(a, ps())).end();
    }
    if (rr != 0)
        return;
    uint8_t* base = (uint8_t*)rv;
    int32_t cr[11];
    {
        Line l = head("P71", "commit 64K type 0..10: move");
        for (int t = 0; t <= 10; t++) {
            a = ps();
            cr[t] = sceKernelMemoryPoolCommit(base + t * blk, blk, t, 0x3, 0);
            l.c(cr[t] == 0 ? moved(a, ps()) : code(cr[t]));
        }
        l.end();
    }
    {
        Line l = head("P72", "decommit each: move");
        for (int t = 0; t <= 10; t++) {
            if (cr[t] != 0) {
                l.c('-');
                continue;
            }
            a = ps();
            const int32_t rd = sceKernelMemoryPoolDecommit(base + t * blk, blk, 0);
            l.c(rd == 0 ? moved(a, ps()) : code(rd));
        }
        l.end();
    }
    HF(sceKernelMunmap(rv, rsv));
    {
        Line l = head("P73", "reserve 2,4,6,8M / munmap: delta");
        for (int m = 1; m <= 4; m++) {
            void* v = 0;
            a = ps();
            const int32_t r = sceKernelMemoryPoolReserve(0, m * rsv, 0, 0, &v);
            l.c(code(r)).c(':');
            delta(l, a, ps());
            if (r == 0) {
                a = ps();
                HF(sceKernelMunmap(v, m * rsv));
                l.c('|');
                delta(l, a, ps());
            }
            l.c(' ');
        }
        l.end();
    }
    {
        // both available pools non-empty: from which does each kind draw?
        const PS st = ps();
        Line l = head("P74", "draw order (needs af>0 and ac>0)");
        l.s("af=").dec(st.af).s(" ac=").dec(st.ac).c(' ');
        if (st.af > 0 && st.ac > 0) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
                uint8_t* b = (uint8_t*)v;
                a = ps();
                const int32_t c3 = sceKernelMemoryPoolCommit(b, blk, 3, 0x3, 0);
                l.s("t3:").c(c3 == 0 ? moved(a, ps()) : code(c3));
                if (c3 == 0)
                    HF(sceKernelMemoryPoolDecommit(b, blk, 0));
                a = ps();
                const int32_t c0 = sceKernelMemoryPoolCommit(b, blk, 0, 0x3, 0);
                l.s(" t0:").c(c0 == 0 ? moved(a, ps()) : code(c0));
                if (c0 == 0)
                    HF(sceKernelMemoryPoolDecommit(b, blk, 0));
                HF(sceKernelMunmap(v, rsv));
            }
            void* w = 0;
            a = ps();
            const int32_t r2 = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &w);
            l.s(" reserve:").c(r2 == 0 ? moved(a, ps()) : code(r2));
            if (r2 == 0)
                HF(sceKernelMunmap(w, rsv));
        }
        l.end();
    }
    {
        // drain every available block into 64K commits, then try a reserve and a commit
        void* rs[16];
        int nr = 0, used = 32, commits = 0;
        int32_t last = 0;
        for (int it = 0; it < 512; it++) {
            const PS st = ps();
            if (st.af + st.ac == 0)
                break;
            if (used == 32) {
                if (nr == 16 || sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rs[nr]) != 0)
                    break;
                nr++;
                used = 0;
                continue;
            }
            last = sceKernelMemoryPoolCommit((uint8_t*)rs[nr - 1] + used * blk, blk, 3, 0x3, 0);
            if (last != 0)
                break;
            used++;
            commits++;
        }
        const PS st = ps();
        void* v = 0;
        const int32_t r_res = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v);
        if (r_res == 0)
            HF(sceKernelMunmap(v, rsv));
        int32_t r_com = -1;
        if (nr > 0 && used < 32)
            r_com = sceKernelMemoryPoolCommit((uint8_t*)rs[nr - 1] + used * blk, blk, 3, 0x3, 0);
        Line l = head("P75", "drained pool: reserve / commit");
        l.s("commits=").dec(commits).s(" reserves=").dec(nr).s(" left=").dec(st.af + st.ac);
        l.s(" last=").c(code(last)).s(" reserve=").c(code(r_res));
        l.s(" commit=").c(r_com == -1 ? '-' : code(r_com));
        if (r_com == 0)
            used++;
        for (int i = 0; i < nr; i++)
            HF(sceKernelMunmap(rs[i], rsv));
        l.c(' ');
        stats(l).end();
    }
}

// ---- P8: reservation sizes, partial unmap, split draws, timing of returned blocks ---------------

static Line& d4(Line& l, const PS& a, const PS& b) {
    l.dec(b.af - a.af).c('/').dec(b.ac - a.ac).c('/').dec(b.lf - a.lf).c('/').dec(b.lc - a.lc);
    return l;
}

static Line& s4(Line& l, const PS& a) {
    l.dec(a.af).c('/').dec(a.ac).c('/').dec(a.lf).c('/').dec(a.lc);
    return l;
}

static void reserve_sizes(const char* id, const char* name, const int* mb, int n) {
    Line l = head(id, name);
    for (int i = 0; i < n; i++) {
        void* v = 0;
        const PS a = ps();
        const int32_t r = sceKernelMemoryPoolReserve(0, (uint64_t)mb[i] << 20, 0, 0, &v);
        l.c(code(r)).c(':');
        d4(l, a, ps());
        if (r == 0) {
            const PS b = ps();
            HF(sceKernelMunmap(v, (uint64_t)mb[i] << 20));
            l.c('|');
            d4(l, b, ps());
        }
        l.c(' ');
    }
    l.end();
}

static void series(Line& l) {
    static const unsigned us[] = {0, 1000, 9000, 90000, 900000};
    const char* tag[] = {"0:", " 1ms:", " 10ms:", " 100ms:", " 1s:"};
    for (int i = 0; i < 5; i++) {
        if (us[i])
            sceKernelUsleep(us[i]);
        l.s(tag[i]);
        s4(l, ps());
    }
}

static void run_p8() {
    say("== P8 pool: stats are af/ac/lf/lc, deltas the same order");
    const uint64_t blk = 0x10000, mb = 0x100000;
    {
        Line l = head("P80", "stats now / after 1s");
        s4(l, ps());
        sceKernelUsleep(1000000);
        l.s(" -> ");
        s4(l, ps()).end();
    }
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 48 * blk, blk, &px));
    static const int big1[] = {16, 32, 64};
    static const int big2[] = {128, 256, 512};
    reserve_sizes("P81", "reserve 16,32,64M | munmap", big1, 3);
    reserve_sizes("P82", "reserve 128,256,512M | munmap", big2, 3);
    {
        void* v = 0;
        PS a = ps();
        const int32_t r = sceKernelMemoryPoolReserve(0, 4 * mb, 0, 0, &v);
        Line l = head("P83", "4M: reserve | unmap 1st 2M | 2nd");
        l.c(code(r)).c(':');
        d4(l, a, ps());
        if (r == 0) {
            a = ps();
            l.s(" |").c(code(sceKernelMunmap(v, 2 * mb))).c(':');
            d4(l, a, ps());
            a = ps();
            l.s(" |").c(code(sceKernelMunmap((uint8_t*)v + 2 * mb, 2 * mb))).c(':');
            d4(l, a, ps());
        }
        l.end();
    }
    {
        // avail flushed down to exactly 1 with avail cached >= 1, then one 128K type-3 commit
        void* v = 0;
        Line l = head("P84", "128K t3 with af=1, ac>=1");
        if (sceKernelMemoryPoolReserve(0, 8 * mb, 0, 0, &v) != 0) {
            l.s("SKIP reserve").end();
        } else {
            uint8_t* b = (uint8_t*)v;
            int used = 0;
            if (ps().ac == 0) {
                HF(sceKernelMemoryPoolCommit(b, blk, 0, 0x3, 0));
                HF(sceKernelMemoryPoolDecommit(b, blk, 0));
            }
            while (ps().af > 1 && used < 120 &&
                   sceKernelMemoryPoolCommit(b + used * blk, blk, 3, 0x3, 0) == 0)
                used++;
            const PS a = ps();
            l.s("before=");
            s4(l, a);
            if (a.af == 1 && a.ac >= 1) {
                const int32_t r = sceKernelMemoryPoolCommit(b + used * blk, 2 * blk, 3, 0x3, 0);
                l.s(" ret=").c(code(r)).s(" d=");
                d4(l, a, ps());
            } else {
                l.s(" SKIP state");
            }
            HF(sceKernelMunmap(v, 8 * mb));
            sceKernelUsleep(1000000);
            l.end();
        }
    }
    {
        void* v = 0;
        Line l = head("P85", "16x64K t3, munmap: series");
        if (sceKernelMemoryPoolReserve(0, 2 * mb, 0, 0, &v) == 0) {
            int n = 0;
            for (int i = 0; i < 16; i++)
                n += okc(sceKernelMemoryPoolCommit((uint8_t*)v + i * blk, blk, 3, 0x3, 0));
            l.s("n=").dec(n).s(" before=");
            s4(l, ps()).c(' ');
            HF(sceKernelMunmap(v, 2 * mb));
            series(l);
        } else {
            l.s("SKIP reserve");
        }
        l.end();
    }
    {
        void* v = 0;
        Line l = head("P86", "1M t3 commit, decommit: series");
        if (sceKernelMemoryPoolReserve(0, 2 * mb, 0, 0, &v) == 0) {
            const int32_t r = sceKernelMemoryPoolCommit(v, mb, 3, 0x3, 0);
            l.s("c=").c(code(r)).s(" before=");
            s4(l, ps()).c(' ');
            if (r == 0)
                l.s("dc=").c(code(sceKernelMemoryPoolDecommit(v, mb, 0))).c(' ');
            series(l);
            HF(sceKernelMunmap(v, 2 * mb));
        } else {
            l.s("SKIP reserve");
        }
        l.end();
    }
}

// ---- P9: memory type changed between commit and decommit; GetDirectMemoryType --------------

static void p9_case(const char* id, const char* name, int commit_type, int new_type) {
    const uint64_t blk = 0x10000;
    void* v = 0;
    Line l = head(id, name);
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &v) != 0)
        return l.s("SKIP reserve").end();
    PS a = ps();
    const int32_t rc = sceKernelMemoryPoolCommit(v, blk, commit_type, 0x3, 0);
    l.s("commit=").c(code(rc)).c(':');
    d4(l, a, ps());
    if (rc == 0) {
        a = ps();
        l.s(" mtype=").c(code(sceKernelMtypeprotect(v, blk, new_type, 0x3))).c(':');
        d4(l, a, ps());
        a = ps();
        l.s(" decommit=").c(code(sceKernelMemoryPoolDecommit(v, blk, 0))).c(':');
        d4(l, a, ps());
    }
    HF(sceKernelMunmap(v, 0x200000));
    l.end();
}

static void gdt_line(const char* id, const char* name, long at, long ref) {
    int32_t type = -1;
    long st = -1, en = -1;
    const int32_t r = sceKernelGetDirectMemoryType(at, &type, &st, &en);
    Line l = head(id, name);
    l.ret("ret", r);
    if (r == 0)
        l.s("type=").dec(type).s(" start=").shex(st - ref).s(" end=").shex(en - ref);
    l.end();
}

static void run_p9() {
    say("== P9 mtypeprotect between commit and decommit (deltas af/ac/lf/lc); GetDirectMemoryType");
    p9_case("P90", "commit t3, mtype->0, decommit", 3, 0);
    p9_case("P91", "commit t0, mtype->3, decommit", 0, 3);
    uint64_t pp = 0;
    if (sceKernelMemoryPoolExpand(0, g_dmem, 0x10000, 0x10000, &pp) == 0)
        gdt_line("P92", "type of an uncommitted pool block", (long)pp, (long)pp);
    int32_t r = 0;
    const long pa = alloc(2, 3, &r);
    if (pa >= 0) {
        gdt_line("P93", "type of a plain allocation", pa, pa);
        gdt_line("P94", "type of a free page", pa + (long)(2 * PG), pa);
        release_all(pa, 2);
    }
}

// ---- T: every path the shadPS4 changes touch that the sections above do not isolate ----------

static int32_t pdelta_run(Line& l, const char* tag, int32_t r, const PS& a) {
    l.s(tag).c(code(r)).c(':');
    d4(l, a, ps());
    return r;
}

static void run_t() {
    say("== T  touched paths: committed pool block, mixed ranges, nulls, fixed maps, partial ops");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    // T1-T7: the committed block itself, located through VirtualQuery
    {
        uint64_t x = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &x));
        void* r = 0;
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r) != 0 ||
            sceKernelMemoryPoolCommit(r, blk, 3, 0x3, 0) != 0) {
            say("T1   SKIP reserve/commit");
        } else {
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            const int32_t rq = sceKernelVirtualQuery(r, 0, vi, 0x48);
            uint64_t off = 0;
            for (int k = 7; k >= 0; k--)
                off = (off << 8) | vi[0x10 + k];
            const bool committed = (vi[0x20] >> 4) & 1, pooled = (vi[0x20] >> 3) & 1;
            const bool located = rq == 0 && committed && off != 0 && off % blk == 0;
            {
                Line l = head("T1", "VirtualQuery of committed VA");
                l.ret("ret", rq).s("pooled=").c(pooled ? '1' : '0').s(" committed=");
                l.c(committed ? '1' : '0').s(" located=").c(located ? '1' : '0').end();
            }
            if (located) {
                const long pa = (long)off;
                q_raw("T2", "exact query of committed block", pa, 0, sizeof(DmemInfo), pa);
                q_raw("T3", "find-next from committed block", pa, 1, sizeof(DmemInfo), pa);
                gdt_line("T4", "type of committed block", pa, pa);
                e_map("T5", "map committed block", pa, blk, 0x3);
                {
                    PS a = ps();
                    Line l = head("T6", "chk / rel committed block");
                    pdelta_run(l, "chk=", sceKernelCheckedReleaseDirectMemory(pa, blk), a);
                    a = ps();
                    pdelta_run(l, " rel=", sceKernelReleaseDirectMemory(pa, blk), a);
                    int32_t pr = 0;
                    l.s(" va=").c(mapped(r, &pr) ? 'M' : '.').end();
                }
            }
            HF(sceKernelMunmap(r, rsv));
        }
    }
    // T8: one release over [allocated A 4 pages][pool block]
    {
        int32_t rr = 0;
        const long c = alloc_al(0, g_dmem, 8, blk, 3, &rr);
        Line l = head("T8", "[A 4pg][pool blk]: chk / rel all");
        if (c < 0) {
            l.s("SKIP alloc").end();
        } else {
            HF(sceKernelReleaseDirectMemory(c, 8 * PG));
            const long a4 = alloc_in(c, c + (long)blk, 4, 3, &rr);
            uint64_t pp = 0;
            const int32_t re =
                sceKernelMemoryPoolExpand((uint64_t)c + blk, (uint64_t)c + 2 * blk, blk, blk, &pp);
            if (a4 != c || re != 0 || pp != (uint64_t)c + blk) {
                l.s("SKIP layout").end();
                release_all(a4, 4);
            } else {
                PS a = ps();
                pdelta_run(l, "chk=", sceKernelCheckedReleaseDirectMemory(c, 2 * blk), a);
                phys_str(l.c(' '), c, 4);
                a = ps();
                pdelta_run(l, " rel=", sceKernelReleaseDirectMemory(c, 2 * blk), a);
                phys_str(l.c(' '), c, 4).end();
                release_all(c, 4);
            }
        }
    }
    // T9: query next to a pool block, [pool blk][A t3][B t3]
    {
        int32_t rr = 0;
        const long c = alloc_al(0, g_dmem, 12, blk, 3, &rr);
        if (c < 0) {
            say("T9   SKIP alloc");
        } else {
            HF(sceKernelReleaseDirectMemory(c, 12 * PG));
            uint64_t pp = 0;
            const int32_t re =
                sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + blk, blk, blk, &pp);
            const long a = alloc_in(c + (long)blk, c + 2 * (long)blk, 4, 3, &rr);
            const long b = alloc_in(c + 2 * (long)blk, c + 3 * (long)blk, 4, 3, &rr);
            if (re != 0 || pp != (uint64_t)c || a != c + (long)blk || b != c + 2 * (long)blk) {
                say("T9   SKIP layout");
            } else {
                q_raw("T9", "[pool][A][B]: query B, rel to B", b, 0, sizeof(DmemInfo), b);
                q_raw("T10", "[pool][A][B]: find-next at pool", c, 1, sizeof(DmemInfo), b);
            }
            release_all(a, 4);
            release_all(b, 4);
        }
    }
    // T11: type of mapped memory
    {
        int32_t rr = 0;
        const long pa = alloc(2, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
        if (va)
            gdt_line("T11", "type of mapped memory", pa, pa);
        unmap_all(va, 2);
        release_all(pa, 2);
    }
    // T12: available size with one output null; T13: query with a null info pointer
    {
        long ph = -1;
        size_t sz = 0;
        Line l = head("T12", "available: null phys / null size");
        l.ret("np", sceKernelAvailableDirectMemorySize(0, (long)g_dmem, PG, nullptr, &sz));
        l.s("size!=0:").c(sz ? '1' : '0').c(' ');
        l.ret("ns", sceKernelAvailableDirectMemorySize(0, (long)g_dmem, PG, &ph, nullptr));
        l.s("phys set:").c(ph != -1 ? '1' : '0').end();
    }
    {
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        if (pa >= 0) {
            Line l = head("T13", "query, null info: size 0 / 18");
            l.ret("s0", sceKernelDirectMemoryQuery(pa, 0, nullptr, 0));
            l.ret("s18", sceKernelDirectMemoryQuery(pa, 0, nullptr, 0x18)).end();
            release_all(pa, 1);
        }
    }
    // T14: reserve that cannot be placed (1 TiB): counters must not move
    {
        void* v = 0;
        const PS a = ps();
        Line l = head("T14", "reserve 1T");
        const int32_t r = pdelta_run(l, "", sceKernelMemoryPoolReserve(0, 1ull << 40, 0, 0, &v), a);
        if (r == 0) {
            const PS b = ps();
            pdelta_run(l, " munmap=", sceKernelMunmap(v, 1ull << 40), b);
        }
        l.end();
    }
    // T15: munmap of only the committed 64K inside a reservation
    {
        void* v = 0;
        Line l = head("T15", "munmap committed 64K of a reserve");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0 &&
            sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) == 0) {
            const PS a = ps();
            pdelta_run(l, "", sceKernelMunmap(v, blk), a);
            int32_t pr = 0;
            l.s(" va=").c(mapped(v, &pr) ? 'M' : '.');
            const PS b = ps();
            pdelta_run(l, " whole=", sceKernelMunmap(v, rsv), b);
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    // T16: decommit half of a 128K commit, then the rest
    {
        void* v = 0;
        Line l = head("T16", "128K t3: decommit 1st 64K / 2nd");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0 &&
            sceKernelMemoryPoolCommit(v, 2 * blk, 3, 0x3, 0) == 0) {
            PS a = ps();
            pdelta_run(l, "", sceKernelMemoryPoolDecommit(v, blk, 0), a);
            a = ps();
            pdelta_run(l, " ", sceKernelMemoryPoolDecommit((uint8_t*)v + blk, blk, 0), a);
            HF(sceKernelMunmap(v, rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    // T17: mtypeprotect of committed pool memory to types other than 0 and 3
    {
        static const int types[] = {1, 2, 10};
        Line l = head("T17", "t3 commit, mtype->1,2,10: mt|dc");
        for (int t : types) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0)
                break;
            if (sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) == 0) {
                PS a = ps();
                l.dec(t).c(':');
                pdelta_run(l, "", sceKernelMtypeprotect(v, blk, t, 0x3), a);
                a = ps();
                pdelta_run(l, "|", sceKernelMemoryPoolDecommit(v, blk, 0), a);
                l.c(' ');
            }
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    // T18: munmap covering two reservations at once
    {
        void* r1 = 0;
        void* r2 = 0;
        Line l = head("T18", "munmap over two reservations");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r1) == 0 &&
            sceKernelMemoryPoolReserve((uint8_t*)r1 + rsv, rsv, 0, 0, &r2) == 0) {
            if (r2 == (uint8_t*)r1 + rsv) {
                const PS a = ps();
                pdelta_run(l, "", sceKernelMunmap(r1, 2 * rsv), a);
            } else {
                l.s("SKIP not adjacent");
                HF(sceKernelMunmap(r1, rsv));
                HF(sceKernelMunmap(r2, rsv));
            }
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    // T19: fixed direct mapping over a reservation that holds a committed block
    {
        void* v = 0;
        int32_t rr = 0;
        const long pa = alloc(4, 3, &rr);
        Line l = head("T19", "MAP_FIXED dmem over reserve | munmap");
        if (!skip_dmem_over_pool(l) && pa >= 0 && sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0 &&
            sceKernelMemoryPoolCommit(v, blk, 0, 0x3, 0) == 0) {
            PS a = ps();
            void* at = v;
            pdelta_run(l, "", sceKernelMapDirectMemory(&at, blk, 0x3, 0x10, pa, PG), a);
            l.s(" same=").c(at == v ? '1' : '0');
            a = ps();
            pdelta_run(l, " munmap=", sceKernelMunmap(v, rsv), a);
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 4);
    }
    // T20: block stats with sizes other than 16
    {
        static const uint32_t sizes[] = {0, 4, 8, 12, 16, 32};
        Line l = head("T20", "block stats: bytes written per size");
        for (uint32_t sz : sizes) {
            unsigned char buf[0x30];
            out_prefill(buf, sizeof(buf));
            my_memset(buf, 0xCC, sizeof(buf));
            const int32_t r = sceKernelMemoryPoolGetBlockStats(buf, sz);
            int last = 0;
            for (int k = 0; k < 0x30; k++)
                if (buf[k] != 0xCC)
                    last = k + 1;
            l.hex(sz).c(':').c(code(r)).hex((uint64_t)last).c(' ');
        }
        l.end();
    }
}

// ---- U: committed block isolated by draining, mtype ladders, reserve limit, fixed maps --------

static void run_u() {
    say("== U  committed pool block, mtypeprotect ladders, reserve size limit, MAP_FIXED variants");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    // U1-U6: drain the pool, expand one known block, commit it, probe it
    {
        void* rx = 0;
        void* rs[16];
        int nr = 0, used = 32;
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rx) != 0) {
            say("U1   SKIP reserve");
        } else {
            for (int it = 0; it < 1024; it++) {
                const PS st = ps();
                if (st.af + st.ac == 0)
                    break;
                if (used == 32) {
                    if (st.af + st.ac < 2 || nr == 16 ||
                        sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rs[nr]) != 0)
                        break;
                    nr++;
                    used = 0;
                    continue;
                }
                if (sceKernelMemoryPoolCommit((uint8_t*)rs[nr - 1] + used * blk, blk, 3, 0x3, 0) !=
                    0)
                    break;
                used++;
            }
            const PS drained = ps();
            uint64_t x = 0;
            const int32_t re = sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &x);
            const int32_t rc = re == 0 ? sceKernelMemoryPoolCommit(rx, blk, 3, 0x3, 0) : -1;
            const bool ok = drained.af + drained.ac == 0 && re == 0 && rc == 0;
            {
                Line l = head("U1", "drain, expand X, commit X");
                l.s("left=").dec(drained.af + drained.ac).ret(" expand", re).ret("commit", rc);
                l.s("isolated=").c(ok ? '1' : '0').end();
            }
            if (ok) {
                const long pa = (long)x;
                q_raw("U2", "exact query of committed X", pa, 0, sizeof(DmemInfo), pa);
                q_raw("U3", "find-next from committed X", pa, 1, sizeof(DmemInfo), pa);
                gdt_line("U4", "type of committed X", pa, pa);
                e_map("U5", "map committed X", pa, blk, 0x3);
                PS a = ps();
                Line l = head("U6", "chk / rel committed X");
                pdelta_run(l, "chk=", sceKernelCheckedReleaseDirectMemory(pa, blk), a);
                a = ps();
                pdelta_run(l, " rel=", sceKernelReleaseDirectMemory(pa, blk), a);
                int32_t pr = 0;
                l.s(" va=").c(mapped(rx, &pr) ? 'M' : '.');
                if (mapped(rx, &pr) && (pr & 1)) {
                    *(volatile uint32_t*)rx = 0x5A0E0001;
                    l.s(" rw=").c(*(volatile uint32_t*)rx == 0x5A0E0001 ? '1' : '0');
                }
                l.end();
            }
            HF(sceKernelMunmap(rx, rsv));
            for (int i = 0; i < nr; i++)
                HF(sceKernelMunmap(rs[i], rsv));
        }
    }
    // U7: null info on a failing lookup
    {
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        if (pa >= 0) {
            HF(sceKernelReleaseDirectMemory(pa, PG));
            Line l = head("U7", "null info, free page: size 18 / 0");
            l.ret("s18", sceKernelDirectMemoryQuery(pa, 0, nullptr, 0x18));
            l.ret("s0", sceKernelDirectMemoryQuery(pa, 0, nullptr, 0)).end();
        }
    }
    // U8: mtypeprotect of committed pool memory, types -1..12
    {
        Line l = head("U8", "pool t3 commit, mtype -1..12: move");
        for (int t = -1; t <= 12; t++) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0) {
                l.c('R');
                continue;
            }
            if (sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) == 0) {
                const PS a = ps();
                const int32_t r = sceKernelMtypeprotect(v, blk, t, 0x3);
                l.c(r == 0 ? moved(a, ps()) : code(r));
                HF(sceKernelMemoryPoolDecommit(v, blk, 0));
            } else {
                l.c('C');
            }
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    // U9: mtypeprotect of direct memory, types -1..12, then the type a query reports
    {
        Line l = head("U9", "dmem mtype -1..12: ret/query type");
        for (int t = -1; t <= 12; t++) {
            int32_t rr = 0;
            const long pa = alloc(1, 3, &rr);
            uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
            if (!va) {
                l.s("? ");
                release_all(pa, 1);
                continue;
            }
            const int32_t r = sceKernelMtypeprotect(va, PG, t, 0x3);
            DmemInfo q;
            my_memset(&q, 0, sizeof(q));
            HF(sceKernelDirectMemoryQuery(pa, 0, &q, sizeof(q)));
            l.c(code(r)).dec(q.mtype).c(' ');
            unmap_all(va, 1);
            release_all(pa, 1);
        }
        l.end();
    }
    // U10: largest pool reservation, 2 MiB granularity, between 2 MiB and 1 TiB
    {
        auto try_reserve = [&](uint64_t size) {
            void* v = 0;
            const int32_t r = sceKernelMemoryPoolReserve(0, size, 0, 0, &v);
            if (r == 0)
                HF(sceKernelMunmap(v, size));
            return r;
        };
        uint64_t lo = rsv, hi = 1ull << 40;
        Line l = head("U10", "largest pool reserve (2M steps): one step more");
        if (try_reserve(lo) != 0) {
            l.s("SKIP 2M fails");
        } else if (try_reserve(hi) == 0) {
            l.s("1T fits");
        } else {
            while (hi - lo > rsv) {
                const uint64_t mid = (lo + (hi - lo) / 2) & ~(rsv - 1);
                if (try_reserve(mid) == 0)
                    lo = mid;
                else
                    hi = mid;
            }
            l.s("next fails=").c(code(try_reserve(lo + rsv)));
            l.lay().s("max=").hex(lo).beh();
        }
        l.end();
    }
    // U11: MAP_FIXED direct map over an empty pool reservation, over a direct map, over free VA
    {
        int32_t rr = 0;
        const long pa = alloc(2, 3, &rr);
        Line l = head("U11", "MAP_FIXED over: empty rsv/dmem/free");
        if (pa < 0) {
            l.s("SKIP").end();
        } else {
            void* v = 0;
            if (!skip_dmem_over_pool(l) && sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
                PS a = ps();
                void* at = v;
                pdelta_run(l, "rsv=", sceKernelMapDirectMemory(&at, PG, 0x3, 0x10, pa, PG), a);
                HF(sceKernelMunmap(v, rsv));
            }
            uint8_t* d = map(pa, 1, &rr);
            if (d) {
                *(volatile uint32_t*)d = 0x5A0F0001;
                void* at = d;
                const int32_t r = sceKernelMapDirectMemory(&at, PG, 0x3, 0x10, pa + (long)PG, PG);
                l.s(" dmem=").c(code(r)).s(" same=").c(at == d ? '1' : '0');
                unmap_all(d, 1);
            }
            uint8_t* f = map(pa, 1, &rr);
            if (f) {
                unmap_all(f, 1);
                void* at = f;
                const int32_t r = sceKernelMapDirectMemory(&at, PG, 0x3, 0x10, pa, PG);
                l.s(" free=").c(code(r)).s(" same=").c(at == f ? '1' : '0');
                if (r == 0)
                    unmap_all((uint8_t*)at, 1);
            }
            l.end();
            release_all(pa, 2);
        }
    }
}

// ---- W: deltas for mtype 4-9, reserve limit, read-only info, fixed maps, rejected-mtype order --

static void run_w() {
    say("== W  pool mtype 4..9 deltas, reserve limit, read-only info, fixed maps, rejected mtype");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    {
        Line l = head("W1", "pool t3 commit, mtype 4..9: delta");
        for (int t = 4; t <= 9; t++) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0)
                break;
            if (sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) == 0) {
                PS a = ps();
                l.dec(t).c(':');
                pdelta_run(l, "", sceKernelMtypeprotect(v, blk, t, 0x3), a);
                a = ps();
                pdelta_run(l, "|", sceKernelMemoryPoolDecommit(v, blk, 0), a);
                l.c(' ');
            }
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    {
        void* v1 = 0;
        void* v2 = 0;
        Line l = head("W2", "two reserves of 3FFE00000 at once");
        const int32_t r1 = sceKernelMemoryPoolReserve(0, 0x3FFE00000ull, 0, 0, &v1);
        const int32_t r2 = sceKernelMemoryPoolReserve(0, 0x3FFE00000ull, 0, 0, &v2);
        l.s("1st=").c(code(r1)).s(" 2nd=").c(code(r2));
        void* v3 = 0;
        const int32_t r3 = sceKernelMemoryPoolReserve(0, 0x400000000ull, 0, 0, &v3);
        l.s(" 16G=").c(code(r3)).end();
        if (r1 == 0)
            HF(sceKernelMunmap(v1, 0x3FFE00000ull));
        if (r2 == 0)
            HF(sceKernelMunmap(v2, 0x3FFE00000ull));
        if (r3 == 0)
            HF(sceKernelMunmap(v3, 0x400000000ull));
    }
    {
        int32_t rr = 0;
        const long pa = alloc(2, 3, &rr);
        void* ro = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&ro, PG, 0x1, 0, pa + (long)PG, PG) == 0) {
            const uint32_t before = *(volatile uint32_t*)ro;
            Line l = head("W3", "query info = read-only page");
            l.ret("ret", sceKernelDirectMemoryQuery(pa, 0, ro, 0x18));
            l.s("written=").c(*(volatile uint32_t*)ro != before ? '1' : '0').end();
            HF(sceKernelMunmap(ro, PG));
        } else {
            say("W3   SKIP");
        }
        release_all(pa, 2);
    }
    {
        int32_t rr = 0;
        const long pa = alloc(128, 3, &rr);
        Line l = head("W4", "fixed dmem: whole rsv / rsv tail");
        void* v = 0;
        if (!skip_dmem_over_pool(l) && pa >= 0 && sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
            PS a = ps();
            void* at = v;
            pdelta_run(l, "whole=", sceKernelMapDirectMemory(&at, rsv, 0x3, 0x10, pa, PG), a);
            a = ps();
            at = (uint8_t*)v + rsv - PG;
            pdelta_run(l, " tail=", sceKernelMapDirectMemory(&at, PG, 0x3, 0x10, pa, PG), a);
            HF(sceKernelMunmap(v, rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 128);
    }
    {
        Line l = head("W5", "fixed flexible over rsv / free VA");
        void* v = 0;
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
            const PS a = ps();
            void* at = v;
            pdelta_run(l, "rsv=", sceKernelMapFlexibleMemory(&at, PG, 0x3, 0x10), a);
            HF(sceKernelMunmap(v, rsv));
            void* f = v;
            const int32_t r = sceKernelMapFlexibleMemory(&f, PG, 0x3, 0x10);
            l.s(" free=").c(code(r)).s(" same=").c(f == v ? '1' : '0');
            if (r == 0)
                HF(sceKernelMunmap(f, PG));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    {
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
        if (va) {
            Line l = head("W6", "mtype 11 prot 1 / 10 prot 1: prot");
            int32_t pr = 0;
            l.c(code(sceKernelMtypeprotect(va, PG, 11, 0x1))).c(':');
            l.c(mapped(va, &pr) ? (char)('0' + (pr & 7)) : '.').c(' ');
            l.c(code(sceKernelMtypeprotect(va, PG, 10, 0x1))).c(':');
            l.c(mapped(va, &pr) ? (char)('0' + (pr & 7)) : '.');
            DmemInfo q;
            my_memset(&q, 0, sizeof(q));
            HF(sceKernelDirectMemoryQuery(pa, 0, &q, sizeof(q)));
            l.s(" mtype=").dec(q.mtype).end();
            unmap_all(va, 1);
        }
        release_all(pa, 1);
    }
}

// ---- X: type 10 by protection, fixed maps over parts of reservations ---------------------------

static void fixed_over(const char* id, const char* name, uint64_t at_off, uint64_t len,
                       bool commit) {
    const uint64_t blk = 0x10000, rsv = 0x200000;
    int32_t rr = 0;
    const int pages = (int)((at_off + len + PG - 1) / PG) + 4;
    const long pa = alloc(pages, 3, &rr);
    void* v = 0;
    Line l = head(id, name);
    if (skip_dmem_over_pool(l) || pa < 0 || sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0) {
        l.s("SKIP").end();
        release_all(pa, pages);
        return;
    }
    if (commit && sceKernelMemoryPoolCommit(v, blk, 0, 0x3, 0) != 0)
        l.s("commit failed ");
    PS a = ps();
    void* at = (uint8_t*)v + at_off;
    const int32_t r = sceKernelMapDirectMemory(&at, len, 0x3, 0x10, pa, PG);
    pdelta_run(l, "", r, a);
    if (r == 0) {
        l.s(" same=").c(at == (uint8_t*)v + at_off ? '1' : '0');
        HF(sceKernelMunmap(at, len));
    }
    a = ps();
    pdelta_run(l, " munmap rsv=", sceKernelMunmap(v, rsv), a);
    l.end();
    release_all(pa, pages);
}

static void run_x() {
    say("== X  type 10 by protection; fixed maps over parts of a reservation");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    {
        static const int prots[] = {0, 1, 2, 3, 0x10, 0x20, 0x30, 0x11, 0x22, 0x33};
        Line l = head("X1", "dmem mtype 10, prot 0,1,2,3,10..33");
        for (int pr : prots) {
            int32_t rr = 0;
            const long pa = alloc(1, 3, &rr);
            uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
            if (!va) {
                l.s("? ");
                release_all(pa, 1);
                continue;
            }
            const int32_t r = sceKernelMtypeprotect(va, PG, 10, pr);
            DmemInfo q;
            my_memset(&q, 0, sizeof(q));
            HF(sceKernelDirectMemoryQuery(pa, 0, &q, sizeof(q)));
            l.c(code(r)).dec(q.mtype).c(' ');
            unmap_all(va, 1);
            release_all(pa, 1);
        }
        l.end();
    }
    {
        Line l = head("X2", "pool commit t10, prot 0,1,2,3: move");
        for (int pr = 0; pr <= 3; pr++) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0)
                break;
            const PS a = ps();
            const int32_t r = sceKernelMemoryPoolCommit(v, blk, 10, pr, 0);
            l.c(r == 0 ? moved(a, ps()) : code(r));
            if (r == 0)
                HF(sceKernelMemoryPoolDecommit(v, blk, 0));
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    {
        void* v = 0;
        Line l = head("X3", "pool t3 commit, mtype->10 prot 1");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0 &&
            sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) == 0) {
            PS a = ps();
            pdelta_run(l, "mt=", sceKernelMtypeprotect(v, blk, 10, 0x1), a);
            a = ps();
            pdelta_run(l, " dc=", sceKernelMemoryPoolDecommit(v, blk, 0), a);
        } else {
            l.s("SKIP");
        }
        if (v)
            HF(sceKernelMunmap(v, rsv));
        l.end();
    }
    fixed_over("X4", "fixed over rsv tail (last page)", rsv - PG, PG, false);
    fixed_over("X5", "fixed over rsv middle", 0x100000, PG, false);
    fixed_over("X6", "fixed whole rsv holding a commit", 0, rsv, true);
    fixed_over("X7", "fixed rsv + 2M past it", 0, 2 * rsv, false);
}

// ---- Y: pool reservation address range and total, type 10 commit details -----------------------

static uint64_t max_reserve(uint64_t hi) {
    const uint64_t rsv = 0x200000;
    auto ok = [](uint64_t size) {
        void* v = 0;
        const int32_t r = sceKernelMemoryPoolReserve(0, size, 0, 0, &v);
        if (r == 0)
            HF(sceKernelMunmap(v, size));
        return r == 0;
    };
    if (!ok(rsv))
        return 0;
    uint64_t lo = rsv;
    if (ok(hi))
        return hi;
    while (hi - lo > rsv) {
        const uint64_t mid = (lo + (hi - lo) / 2) & ~(rsv - 1);
        if (ok(mid))
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}

static void run_y() {
    say("== Y  pool reservation addresses and total size; type 10 commit by GPU prot and draw");
    const uint64_t blk = 0x10000, rsv = 0x200000, top = 1ull << 40;
    {
        void* r = 0;
        void* f = 0;
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        uint8_t* d = pa >= 0 ? map(pa, 1, &rr) : nullptr;
        const int32_t a = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r);
        const int32_t b = sceKernelMapFlexibleMemory(&f, PG, 0x3, 0);
        // region of each (the addresses are layout), the reservation 2 MiB aligned (=), and whether
        // the flexible page follows the direct page directly (flex-dmem)
        Line l = head("Y1", "pool rsv / dmem map / flex: region, rsv aligned, flex-dmem");
        l.s("rsv=").c(a == 0 ? region((uint64_t)r) : '-');
        l.c(a == 0 && (uint64_t)r % rsv == 0 ? '=' : '!');
        l.s(" dmem=").c(d ? region((uint64_t)d) : '-');
        l.s(" flex=").c(b == 0 ? region((uint64_t)f) : '-');
        if (d && b == 0)
            l.s(" flex-dmem=").shex((long long)((uint64_t)f - (uint64_t)d));
        l.lay().s("rsv=").hex(a == 0 ? (uint64_t)r : 0).s(" dmem=").hex((uint64_t)d);
        l.s(" flex=").hex(b == 0 ? (uint64_t)f : 0).beh();
        l.end();
        if (a == 0)
            HF(sceKernelMunmap(r, rsv));
        if (b == 0)
            HF(sceKernelMunmap(f, PG));
        unmap_all(d, 1);
        release_all(pa, 1);
    }
    {
        // m1 the largest reservation; m2 the largest while m1 is held; m3 the largest while an
        // 8 GiB one is held. The sizes and addresses are layout; behaviour is m2, m1-m3 (8 GiB
        // when the 8 GiB reservation is taken out of the same space) and both at one address (=).
        Line l = head("Y2", "max rsv: m2 holding it | m1-m3 holding 8G | same address");
        const uint64_t m1 = max_reserve(top);
        l.lay().s("m1=").hex(m1).beh();
        void* h = 0;
        if (m1 && sceKernelMemoryPoolReserve(0, m1, 0, 0, &h) == 0) {
            l.s("m2=").hex(max_reserve(top));
            l.lay().s(" at=").hex((uint64_t)h).beh();
            HF(sceKernelMunmap(h, m1));
        } else {
            l.s("SKIP m1");
        }
        void* e = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000000ull, 0, 0, &e) == 0) {
            const uint64_t m3 = max_reserve(top);
            l.s(" | m1-m3=").shex((long long)(m1 - m3)).s(" | ").c(e == h ? '=' : '!');
            l.lay().s(" m3=").hex(m3).s(" at8G=").hex((uint64_t)e).beh();
            HF(sceKernelMunmap(e, 0x200000000ull));
        } else {
            l.s(" | 8G fails");
        }
        l.end();
    }
    {
        static const int prots[] = {0x10, 0x11, 0x20, 0x21, 0x30};
        Line l = head("Y3", "pool commit t10, prot 10,11,20,21,30");
        for (int pr : prots) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0)
                break;
            const int32_t r = sceKernelMemoryPoolCommit(v, blk, 10, pr, 0);
            l.c(code(r));
            if (r == 0)
                HF(sceKernelMemoryPoolDecommit(v, blk, 0));
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    {
        // avail cached > 0 when the type 10 commit is made
        void* v = 0;
        Line l = head("Y4", "t10 prot 1 commit with ac>0: move");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
            uint8_t* b = (uint8_t*)v;
            HF(sceKernelMemoryPoolCommit(b, blk, 0, 0x3, 0));
            HF(sceKernelMemoryPoolDecommit(b, blk, 0));
            const PS a = ps();
            l.s("ac=").dec(a.ac).s(" af=").dec(a.af).c(' ');
            if (a.ac > 0 && a.af > 0) {
                const int32_t r = sceKernelMemoryPoolCommit(b + blk, blk, 10, 0x1, 0);
                l.s("move=").c(r == 0 ? moved(a, ps()) : code(r));
                if (r == 0)
                    HF(sceKernelMemoryPoolDecommit(b + blk, blk, 0));
            } else {
                l.s("SKIP state");
            }
            HF(sceKernelMunmap(v, rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
}

// ---- Z: type 10 commit when no flushed block is available -------------------------------------

static void run_z() {
    const uint64_t blk = 0x10000, rsv = 0x200000;
    void* rx = 0;
    void* rs[16];
    int nr = 0, used = 32;
    Line l = head("Z1", "t10 commit with af=0, ac>0: move");
    if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rx) != 0) {
        l.s("SKIP reserve").end();
        return;
    }
    uint8_t* x = (uint8_t*)rx;
    // a cached block: commit type 0 then decommit it
    if (ps().ac == 0) {
        HF(sceKernelMemoryPoolCommit(x, blk, 0, 0x3, 0));
        HF(sceKernelMemoryPoolDecommit(x, blk, 0));
    }
    // type 3 commits draw flushed blocks first: use them up
    for (int it = 0; it < 1024 && ps().af > 0; it++) {
        if (used == 32) {
            if (nr == 16 || sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rs[nr]) != 0)
                break;
            nr++;
            used = 0;
            continue;
        }
        if (sceKernelMemoryPoolCommit((uint8_t*)rs[nr - 1] + used * blk, blk, 3, 0x3, 0) != 0)
            break;
        used++;
    }
    const PS a = ps();
    l.s("af=").dec(a.af).s(" ac=").dec(a.ac).c(' ');
    if (a.af == 0 && a.ac > 0) {
        const int32_t r = sceKernelMemoryPoolCommit(x + blk, blk, 10, 0x1, 0);
        l.s("move=").c(r == 0 ? moved(a, ps()) : code(r));
    } else {
        l.s("SKIP state");
    }
    l.end();
    HF(sceKernelMunmap(rx, rsv));
    for (int i = 0; i < nr; i++)
        HF(sceKernelMunmap(rs[i], rsv));
}

// ---- J: paths in the shadPS4 changes that no other line exercises ----------------------------

static void run_j() {
    say("== J  remaining code paths: reserved info, straddling info, commit types, size-0 mtype, "
        "fixed+no-overwrite, reserve rollback");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    int32_t rr = 0;
    {
        void* v = 0;
        const long pa = alloc(1, 3, &rr);
        Line l = head("J1", "query info inside a pool reservation");
        if (pa >= 0 && sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
            l.ret("ret", sceKernelDirectMemoryQuery(pa, 0, v, 0x18));
            HF(sceKernelMunmap(v, rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 1);
    }
    {
        // two pages mapped, second unmapped; info starts 8 bytes before the end of the first
        const long pa = alloc(3, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa + (long)PG, 2, &rr) : nullptr;
        Line l = head("J2", "info straddles writable->unmapped");
        if (va) {
            HF(sceKernelMunmap(va + PG, PG));
            unsigned char* tail = va + PG - 8;
            my_memset(tail, 0xCC, 8);
            const int32_t r = sceKernelDirectMemoryQuery(pa, 0, tail, 0x18);
            int written = 0;
            for (int k = 0; k < 8; k++)
                written += tail[k] != 0xCC;
            l.ret("ret", r).s("bytes changed in first page=").dec(written);
            HF(sceKernelMunmap(va, PG));
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 3);
    }
    {
        static const int types[] = {-1, 11, 12};
        Line l = head("J3", "pool commit type -1, 11, 12");
        for (int t : types) {
            void* v = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) != 0)
                break;
            const int32_t r = sceKernelMemoryPoolCommit(v, blk, t, 0x3, 0);
            l.c(code(r));
            if (r == 0)
                HF(sceKernelMemoryPoolDecommit(v, blk, 0));
            HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    {
        const long pa = alloc(1, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
        Line l = head("J4", "mtype size 0: type 11 / type 10 p3");
        if (va) {
            l.c(code(sceKernelMtypeprotect(va, 0, 11, 0x3))).c(' ');
            l.c(code(sceKernelMtypeprotect(va, 0, 10, 0x3)));
            unmap_all(va, 1);
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 1);
    }
    {
        const long pa = alloc(128, 3, &rr);
        Line l = head("J5", "fixed+no-overwrite: rsv start / whole");
        void* v = 0;
        if (!skip_dmem_over_pool(l) && pa >= 0 && sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) == 0) {
            PS a = ps();
            void* at = v;
            pdelta_run(l, "start=", sceKernelMapDirectMemory(&at, PG, 0x3, 0x90, pa, PG), a);
            a = ps();
            at = v;
            const int32_t r = sceKernelMapDirectMemory(&at, rsv, 0x3, 0x90, pa, PG);
            pdelta_run(l, " whole=", r, a);
            a = ps();
            pdelta_run(l, " munmap=", sceKernelMunmap(v, rsv), a);
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 128);
    }
    {
        // hold the largest reservation, then ask for more than is left: the block must come back
        Line l = head("J6", "reserve that does not fit: delta");
        const uint64_t m1 = max_reserve(1ull << 40);
        void* h = 0;
        if (m1 && sceKernelMemoryPoolReserve(0, m1, 0, 0, &h) == 0) {
            const uint64_t left = max_reserve(1ull << 40);
            const uint64_t ask = (left + 2 * rsv) < 0x400000000ull ? left + 2 * rsv : 0;
            l.lay().s("left=").hex(left).beh();
            if (ask) {
                void* v = 0;
                const PS a = ps();
                const int32_t r = sceKernelMemoryPoolReserve(0, ask, 0, 0, &v);
                pdelta_run(l, "ask left+4M=", r, a);
                if (r == 0)
                    HF(sceKernelMunmap(v, ask));
            } else {
                l.s("SKIP left too large");
            }
            HF(sceKernelMunmap(h, m1));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
}

// ---- M: reserve flags/alignment/MAP_FIXED, direct-map alignment, type 10 fallback deltas ------

static void run_m() {
    say("== M  reserve flags, alignment and MAP_FIXED; direct map alignment; t10 fallback deltas");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    int32_t rr = 0;
    {
        // M1: type 10 commit with no flushed block free
        void* rx = 0;
        void* rs[16];
        int nr = 0, used = 32;
        Line l = head("M1", "t10 commit with af=0, ac>0: delta");
        if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rx) == 0) {
            uint8_t* x = (uint8_t*)rx;
            if (ps().ac == 0) {
                HF(sceKernelMemoryPoolCommit(x, blk, 0, 0x3, 0));
                HF(sceKernelMemoryPoolDecommit(x, blk, 0));
            }
            for (int it = 0; it < 1024 && ps().af > 0; it++) {
                if (used == 32) {
                    if (nr == 16 || sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rs[nr]) != 0)
                        break;
                    nr++;
                    used = 0;
                    continue;
                }
                if (sceKernelMemoryPoolCommit((uint8_t*)rs[nr - 1] + used * blk, blk, 3, 0x3, 0) !=
                    0)
                    break;
                used++;
            }
            const PS a = ps();
            l.s("af=").dec(a.af).s(" ac=").dec(a.ac).c(' ');
            if (a.af == 0 && a.ac > 0)
                pdelta_run(l, "d=", sceKernelMemoryPoolCommit(x + blk, blk, 10, 0x1, 0), a);
            else
                l.s("SKIP state");
            HF(sceKernelMunmap(rx, rsv));
            for (int i = 0; i < nr; i++)
                HF(sceKernelMunmap(rs[i], rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    {
        static const int32_t flags[] = {0x1, 0x2, 0x4, 0x8, 0x20, 0x40, 0x100, 0x1000, 0x80, 0x10};
        Line l = head("M2", "reserve flags 1,2,4,8,20,40,100,1000,80,10");
        for (int32_t f : flags) {
            void* v = 0;
            const int32_t r = sceKernelMemoryPoolReserve(0, rsv, 0, f, &v);
            l.c(code(r));
            if (r == 0)
                HF(sceKernelMunmap(v, rsv));
        }
        l.end();
    }
    {
        static const uint64_t al[] = {0x4000, 0x10000, 0x100000, 0x200000, 0x300000, 0x80000000ull,
                                      0x100000000ull};
        Line l = head("M3", "reserve align 4000,10000,1M,2M,3M,2G,4G");
        for (uint64_t a : al) {
            void* v = 0;
            const int32_t r = sceKernelMemoryPoolReserve(0, rsv, a, 0, &v);
            l.c(code(r));
            if (r == 0) {
                l.c((uint64_t)v % a == 0 ? '=' : '!');
                HF(sceKernelMunmap(v, rsv));
            }
            l.c(' ');
        }
        l.end();
    }
    {
        // M4: reserve with MAP_FIXED over free VA, part of a reservation, a whole reservation, a
        // direct mapping; each plain (10) and with no-overwrite (90)
        Line l = head("M4", "fixed rsv 10|90: free/part/whole/dmem at an unaligned address");
        static const int32_t fixed_flags[] = {0x10, 0x90};
        for (int32_t f : fixed_flags) {
            l.hex((uint64_t)f).c(':');
            void* base = 0;
            if (sceKernelMemoryPoolReserve(0, 2 * rsv, 0, 0, &base) != 0) {
                l.s("SKIP ");
                continue;
            }
            HF(sceKernelMunmap(base, 2 * rsv));
            PS a = ps();
            void* v = base;
            int32_t r = sceKernelMemoryPoolReserve(base, rsv, 0, f, &v);
            pdelta_run(l, "free=", r, a);
            l.c(r == 0 && v == base ? '=' : '.');
            if (r == 0) {
                a = ps();
                void* w = (uint8_t*)base + rsv - PG;
                const int32_t r2 = sceKernelMemoryPoolReserve(w, rsv, 0, f, &w);
                pdelta_run(l, " part=", r2, a);
                if (r2 == 0)
                    HF(sceKernelMunmap(w, rsv));
                a = ps();
                void* x = base;
                const int32_t r3 = sceKernelMemoryPoolReserve(base, rsv, 0, f, &x);
                pdelta_run(l, " whole=", r3, a);
                HF(sceKernelMunmap(base, rsv));
            }
            // dmem: a direct mapping at an address that is not 2 MiB aligned, chosen by the test
            // (round 128; until round 127 it was left to the search: unaligned on the PS4, aligned
            // on shadPS4, so the two ran different cases). One page into a 2 MiB aligned reserved
            // range, then the fixed pool reservation at that page. '!' not aligned, as intended.
            // M5 is the aligned case.
            const long pa = alloc(1, 3, &rr);
            void* b2 = 0;
            if (pa >= 0 && sceKernelReserveVirtualRange(&b2, 2 * rsv, 0, rsv) == 0) {
                void* d = (uint8_t*)b2 + PG;
                const int32_t rm = sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG);
                a = ps();
                void* y = d;
                const int32_t r4 = sceKernelMemoryPoolReserve(d, rsv, 0, f, &y);
                l.s(" map=").c(code(rm));
                pdelta_run(l, " dmem=", r4, a);
                l.c((uint64_t)d % rsv == 0 ? '=' : '!');
                HF(sceKernelMunmap(b2, 2 * rsv));
            } else {
                l.s(" dmem=SKIP");
            }
            release_all(pa, 1);
            l.c(' ');
        }
        l.end();
    }
    {
        // M5: M4's direct case at a 2 MiB aligned address. M4's direct mapping lands where the search
        // puts it, on the PS4 not 2 MiB aligned, so the fixed reservation there was EINVAL for its
        // address alone (as M4's "part" is): here a direct mapping at the start of a 2 MiB aligned
        // reserved range, then a fixed pool reservation over it. map code and '=' (2 MiB aligned).
        Line l = head("M5", "fixed rsv 10|90 over a direct map at a 2M aligned address");
        static const int32_t fixed_flags[] = {0x10, 0x90};
        for (int32_t f : fixed_flags) {
            l.hex((uint64_t)f).c(':');
            void* base = 0;
            int32_t rr5 = 0;
            const long pa = alloc(1, 3, &rr5);
            if (pa < 0 || sceKernelReserveVirtualRange(&base, rsv, 0, rsv) != 0) {
                release_all(pa, 1);
                l.s("SKIP ");
                continue;
            }
            void* d = base;
            const int32_t rm = sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG);
            l.c(code(rm)).c((uint64_t)base % rsv == 0 ? '=' : '!');
            PS a = ps();
            void* y = base;
            const int32_t r = sceKernelMemoryPoolReserve(base, rsv, 0, f, &y);
            pdelta_run(l, " rsv=", r, a);
            HF(sceKernelMunmap(base, rsv));
            release_all(pa, 1);
            l.c(' ');
        }
        l.end();
    }
    {
        static const uint64_t al[] = {0x80000000ull, 0x100000000ull, 0x300000};
        const long pa = alloc(1, 3, &rr);
        Line l = head("M6", "dmem map align 2G, 4G, 3M");
        for (uint64_t a : al) {
            void* d = 0;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, a) : -1;
            l.c(code(r));
            if (r == 0) {
                l.c((uint64_t)d % a == 0 ? '=' : '!');
                HF(sceKernelMunmap(d, PG));
            }
            l.c(' ');
        }
        l.end();
        release_all(pa, 1);
    }
}

// ---- N: alignment ladders, fixed reservations at aligned targets ------------------------------

static void run_n() {
    say("== N  alignment ladders (reserve, direct map); fixed reservations at 2 MiB aligned targets");
    const uint64_t rsv = 0x200000;
    int32_t rr = 0;
    {
        Line l = head("N1", "reserve align 2M,4M,..,2G");
        for (int b = 21; b <= 31; b++) {
            void* v = 0;
            const int32_t r = sceKernelMemoryPoolReserve(0, rsv, 1ull << b, 0, &v);
            l.c(code(r));
            if (r == 0) {
                l.c((uint64_t)v % (1ull << b) == 0 ? '=' : '!');
                HF(sceKernelMunmap(v, rsv));
            }
        }
        l.end();
    }
    {
        static const int bits[] = {12, 14, 15, 16, 20, 21, 24, 28, 30};
        const long pa = alloc(1, 3, &rr);
        Line l = head("N2", "dmem align 4K,16K,32K,64K,1M,2M,16M,256M,1G");
        for (int b : bits) {
            void* d = 0;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, 1ull << b) : -1;
            l.c(code(r));
            if (r == 0) {
                l.c((uint64_t)d % (1ull << b) == 0 ? '=' : '!');
                HF(sceKernelMunmap(d, PG));
            }
        }
        l.end();
        release_all(pa, 1);
    }
    {
        static const uint64_t lows[] = {0x200000ull, 0x40000000ull};
        // per address: what is visible there before (occ), code, = at the address
        Line l = head("N3", "fixed rsv at 200000, 40000000: occ code");
        for (uint64_t at : lows) {
            void* v = (void*)at;
            l.c('@').c(occ(at, rsv));
            const int32_t r = sceKernelMemoryPoolReserve((void*)at, rsv, 0, 0x90, &v);
            l.c(code(r));
            if (r == 0) {
                l.c(v == (void*)at ? '=' : '!');
                HF(sceKernelMunmap(v, rsv));
            }
            l.c(' ');
        }
        l.end();
    }
    {
        // N6: the lowest address that can be mapped. N3's 2 MiB pool reservation at 200000 maps on
        // the PS4 (fpPS4 and shadPS4 start the user space at 400000); a fixed 16 KiB reservation at
        // each address below 400000, then at 400000. '=' when it lands at the address.
        static const uint64_t lows[] = {0x4000ull,   0x10000ull,  0x100000ull,
                                        0x1FC000ull, 0x200000ull, 0x3FC000ull, 0x400000ull};
        Line l = head("N6", "fixed 16K rsv at 4000 10000 100000 1FC000 200000 3FC000 400000: "
                            "occ code");
        for (uint64_t at : lows) {
            void* v = (void*)at;
            l.c('@').c(occ(at, PG));
            const int32_t r = sceKernelReserveVirtualRange(&v, PG, 0x90, 0);
            l.c(code(r));
            if (r == 0) {
                l.c(v == (void*)at ? '=' : '!');
                HF(sceKernelMunmap(v, PG));
            }
            l.c(' ');
        }
        l.end();
    }
    {
        // a 4 MiB reservation, then a fixed 4 MiB reservation starting 2 MiB into it
        Line l = head("N4", "fixed rsv over 2nd half of a 4M rsv");
        void* base = 0;
        if (sceKernelMemoryPoolReserve(0, 4 * rsv, 0, 0, &base) == 0) {
            HF(sceKernelMunmap(base, 4 * rsv));
            void* r1 = base;
            if (sceKernelMemoryPoolReserve(base, 2 * rsv, 0, 0x10, &r1) == 0) {
                static const int32_t ff[] = {0x10, 0x90};
                for (int32_t f : ff) {
                    PS a = ps();
                    void* w = (uint8_t*)base + rsv;
                    const int32_t r = sceKernelMemoryPoolReserve(w, 2 * rsv, 0, f, &w);
                    l.hex((uint64_t)f).c(':');
                    pdelta_run(l, "", r, a);
                    l.c(' ');
                    if (r == 0)
                        HF(sceKernelMunmap(w, 2 * rsv));
                }
                HF(sceKernelMunmap(base, 2 * rsv));
            } else {
                l.s("SKIP fixed");
            }
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    {
        // a 2 MiB aligned direct mapping, then a fixed reservation over it
        const long pa = alloc(128, 3, &rr);
        Line l = head("N5", "fixed rsv over a 2M dmem map 10|90");
        void* d = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&d, rsv, 0x3, 0, pa, rsv) == 0) {
            static const int32_t ff[] = {0x90, 0x10};
            for (int32_t f : ff) {
                PS a = ps();
                void* w = d;
                const int32_t r = sceKernelMemoryPoolReserve(d, rsv, 0, f, &w);
                l.hex((uint64_t)f).c(':');
                pdelta_run(l, "", r, a);
                l.c(' ');
                if (r == 0) {
                    HF(sceKernelMunmap(w, rsv));
                    d = 0;
                    break;
                }
            }
            if (d)
                HF(sceKernelMunmap(d, rsv));
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 128);
    }
}

// ---- L: the occupied band above the stacks, and where the default search ends -----------------

// The code of a 16 KiB fixed, no-overwrite direct mapping at `at` (unmapped again when it fits).
// Round 128: LA1 and LA2 print the code; until round 127 they printed o or x, and x did not say
// whether the address was refused (EINVAL) or taken (ENOMEM).
static int32_t fixed_code(long pa, uint64_t at) {
    void* d = (void*)at;
    const int32_t r = sceKernelMapDirectMemory(&d, PG, 0x3, 0x90, pa, PG);
    if (r == 0)
        HF(sceKernelMunmap(d, PG));
    return r;
}
static bool fixed_probe(long pa, uint64_t at) {
    return fixed_code(pa, at) == 0;
}

static void run_l() {
    say("== LA occupied band above the stacks (fixed no-overwrite probes) and default search end");
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    if (pa < 0)
        return say("LA1  SKIP alloc");
    {
        static const uint64_t at[] = {0x7EEC00000ull, 0x7EF000000ull, 0x7F0000000ull,
                                      0x7F8000000ull, 0x7FC000000ull, 0x7FFFF8000ull,
                                      0x7FFFFC000ull, 0x800000000ull, 0x880000000ull,
                                      0xFC0000000ull, 0xFC4000000ull, 0x1000000000ull};
        Line l = head("LA1", "free at 7EEC0,7EF0,7F00,7F80,7FC0,..,10000");
        for (uint64_t a : at)
            l.c(code(fixed_code(pa, a)));
        l.end();
    }
    {
        // lowest occupied address above the stacks, and the first free one after the band
        auto edge = [&](uint64_t lo, uint64_t hi, bool lo_free) {
            // invariant: fixed_probe(lo) == lo_free, fixed_probe(hi) == !lo_free
            while (hi - lo > PG) {
                const uint64_t mid = (lo + (hi - lo) / 2) & ~(PG - 1);
                if (fixed_probe(pa, mid) == lo_free)
                    lo = mid;
                else
                    hi = mid;
            }
            return hi;
        };
        Line l = head("LA2", "band edges (16K)");
        const int32_t c1 = fixed_code(pa, 0x7EF000000ull), c2 = fixed_code(pa, 0x7F0000000ull);
        const int32_t c3 = fixed_code(pa, 0x800000000ull);
        const bool f1 = c1 == 0, f2 = c2 == 0, f3 = c3 == 0;
        // the codes at 7EF000000, 7F0000000, 800000000, then the edges
        l.c(code(c1)).c(code(c2)).c(code(c3)).c(' ');
        if (f1 && !f2)
            l.s("first occupied=").hex(edge(0x7EF000000ull, 0x7F0000000ull, true));
        else
            l.s("lower edge not bracketed ").c(f1 ? 'o' : 'x').c(f2 ? 'o' : 'x');
        if (!f2 && f3)
            l.s(" first free after=").hex(edge(0x7F0000000ull, 0x800000000ull, false));
        else
            l.s(" upper edge not bracketed ").c(f2 ? 'o' : 'x').c(f3 ? 'o' : 'x');
        l.end();
    }
    {
        // fill all 2 MiB gaps, then the small holes, until the default search leaves the area
        void* held[16];
        uint64_t held_size[16];
        int nh = 0;
        for (; nh < 16; nh++) {
            const uint64_t m = max_reserve(1ull << 40);
            if (!m || sceKernelMemoryPoolReserve(0, m, 0, 0, &held[nh]) != 0)
                break;
            held_size[nh] = m;
            if ((uint64_t)held[nh] >= 0x7FFFFC000ull) {
                nh++;
                break;
            }
        }
        static void* small[2048];
        int ns = 0;
        int32_t last = 0;
        uint64_t outside = 0;
        for (; ns < 2048; ns++) {
            void* d = 0;
            last = sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, PG);
            if (last != 0)
                break;
            small[ns] = d;
            if ((uint64_t)d >= 0x7EF000000ull) {
                outside = (uint64_t)d;
                ns++;
                break;
            }
        }
        Line l = head("LA3", "default search after filling");
        // how many reservations and small mappings it took is layout; behaviour is the code of the
        // mapping that no longer fits and whether one was placed at or above 7EF000000
        l.s("last=").c(code(last)).s(" above 7EF000000=").c(outside ? '1' : '0');
        l.lay().s("rsv=").dec(nh);
        if (nh)
            l.s(" last rsv at=").hex((uint64_t)held[nh - 1]);
        l.s(" small maps=").dec(ns);
        if (outside)
            l.s(" first above at=").hex(outside);
        l.beh();
        l.end();
        for (int i = 0; i < ns; i++)
            HF(sceKernelMunmap(small[i], PG));
        for (int i = 0; i < nh; i++)
            HF(sceKernelMunmap(held[i], held_size[i]));
    }
    release_all(pa, 1);
}

// ---- HB: a non-fixed mapping whose address hint is occupied or runs past the search end ------

// own: the hint range is one this test made itself (the distance from the hint is behaviour).
// Otherwise the hint is a fixed address, and what is there depends on the layout: the line shows
// what is visible in the hint range before (occ) and whether the mapping is at the hint (=) or
// not (!); the address and the distance are in the notes.
static void hint_line(const char* id, const char* name, void* hint, uint64_t len, bool own) {
    const char pre = occ((uint64_t)hint, len);
    void* v = hint;
    const int32_t r = sceKernelMemoryPoolReserve(hint, len, 0, 0, &v);
    Line l = head(id, name);
    l.c('@').c(pre).c(' ').c(code(r));
    if (r == 0) {
        const long long rel = (long long)((uint64_t)v - (uint64_t)hint);
        if (own)
            l.s(" rel hint=").shex(rel);
        else
            l.c(rel == 0 ? '=' : '!').lay().s("rel hint=").shex(rel).beh();
        l.lay().s(" at=").hex((uint64_t)v).beh();
        HF(sceKernelMunmap(v, len));
    }
    l.end();
}

static void run_hb() {
    say("== HB non-fixed reservations with an occupied hint or a hint near the search end");
    const uint64_t rsv = 0x200000;
    void* held = 0;
    if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &held) == 0) {
        hint_line("HB1", "hint = an existing reservation", held, rsv, true);
        HF(sceKernelMunmap(held, rsv));
    } else {
        say("HB1  SKIP");
    }
    hint_line("HB2", "hint 7EEA00000, 4M (crosses 7EEC00000)", (void*)0x7EEA00000ull, 2 * rsv,
              false);
    hint_line("HB3", "hint 800000000 (system region)", (void*)0x800000000ull, rsv, false);
    hint_line("HB4", "hint 7EEC00000 exactly, 2M", (void*)0x7EEC00000ull, rsv, false);
    {
        // HB5: what VirtualQuery (next area) reports from 7EEA00000 and from 800000000: are the
        // ranges HB2-HB4 skipped mapped (layout) or empty (a rule)? first 4 areas from each
        // (layout: the areas are in the notes; the line has how many were found)
        Line l = head("HB5", "areas from 7EEA00000 | from 800000000: count (up to 4)");
        static const uint64_t from[] = {0x7EEA00000ull, 0x800000000ull};
        for (int k = 0; k < 2; k++) {
            uint64_t a = from[k];
            for (int j = 0; j < 4; j++) {
                // OrbisVirtualQueryInfo: start at 0, end at 8 (prot 0x18, flags 0x20, name 0x21)
                struct {
                    uint64_t start, end;
                    unsigned char rest[0x38];
                } qi;
                out_prefill(&qi, sizeof(qi));
                if (sceKernelVirtualQuery((void*)a, 1, &qi, 0x48) != 0)
                    break;
                l.lay().hex(qi.start >> 12).c('-').hex(qi.end >> 12).c(' ').beh();
                if (qi.end <= a)
                    break;
                a = qi.end;
            }
            if (k == 0)
                l.lay().s("| ").beh();
        }
        l.s("see LY").end();
    }
}

// ---- XC / MF: independent cross-checks of rules that rested on one probe; file mappings ---------

// Takes every space the default search would use: largest reservations first, then 16 KiB aliases
// of one physical page until the search fails or lands at or above `stop`.
struct DefaultFill {
    void* held[16];
    uint64_t held_size[16];
    int nh = 0;
    void* small[2048];
    int ns = 0;
    int32_t last = 0;
    uint64_t escaped = 0;
};

static void fill_default(DefaultFill& f, long pa, uint64_t stop) {
    for (; f.nh < 16; f.nh++) {
        const uint64_t m = max_reserve(1ull << 40);
        if (!m || sceKernelMemoryPoolReserve(0, m, 0, 0, &f.held[f.nh]) != 0)
            break;
        f.held_size[f.nh] = m;
        if ((uint64_t)f.held[f.nh] >= stop) {
            f.nh++;
            break;
        }
    }
    for (; f.ns < 2048; f.ns++) {
        void* d = 0;
        f.last = sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, PG);
        if (f.last != 0)
            break;
        f.small[f.ns] = d;
        if ((uint64_t)d >= stop) {
            f.escaped = (uint64_t)d;
            f.ns++;
            break;
        }
    }
}

static void unfill_default(DefaultFill& f) {
    for (int i = 0; i < f.ns; i++)
        HF(sceKernelMunmap(f.small[i], PG));
    for (int i = 0; i < f.nh; i++)
        HF(sceKernelMunmap(f.held[i], f.held_size[i]));
}

static int mf_open() {
    // a 64 KiB file next to the results file
    char path[64];
    const char* dir = g_log_path[1] == 'd' ? "/data/" : "/temp0/";
    int n = 0;
    for (const char* c = dir; *c; c++)
        path[n++] = *c;
    for (const char* c = "dmem_mf.bin"; *c; c++)
        path[n++] = *c;
    path[n] = 0;
    const int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd < 0)
        return fd;
    static unsigned char zero[0x4000];
    for (int i = 0; i < 4; i++)
        sceKernelWrite(fd, zero, sizeof(zero));
    return fd;
}

static void mf_line(const char* id, const char* name, int fd, void* hint) {
    void* v = 0;
    const int32_t r = sceKernelMmap(hint, 0x10000, 0x1, 0x1, fd, 0, &v);
    Line l = head(id, name);
    l.c(code(r));
    if (r == 0) {
        // the region; with a hint the distance from it (MF3's hint is a reservation made by the
        // test, MF4's a fixed address: free on the PS4 and shadPS4, round 127)
        l.c(' ');
        where(l, "at", (uint64_t)v, (uint64_t)hint);
        if (hint)
            l.s(" rel hint=").shex((long long)((uint64_t)v - (uint64_t)hint));
        HF(sceKernelMunmap(v, 0x10000));
    }
    l.end();
}

static void run_xc() {
    say("== XC cross-checks: expand window, fixed reserve alignment, checked release past X, "
        "partial copy, default search end for flexible and pool");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    int32_t rr = 0;
    {
        // XC1: expand windows over a known layout, 64 KiB aligned base c:
        // [page at c][free ...]
        const long c = alloc_al(0, g_dmem, 16, blk, 3, &rr);
        Line l = head("XC1", "expand win: fit@c, fit@end, 1 page short");
        if (c < 0) {
            l.s("SKIP").end();
        } else {
            HF(sceKernelReleaseDirectMemory(c, 16 * PG));
            uint64_t px = 0;
            // fits exactly at the start of the window
            int32_t r = sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + blk, blk, blk, &px);
            l.c(code(r)).c(r == 0 && px == (uint64_t)c ? '=' : '.').c(' ');
            // c is now pooled: the next aligned fit is c+10000, window ends exactly there + blk
            r = sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + 2 * blk, blk, blk, &px);
            l.c(code(r)).c(r == 0 && px == (uint64_t)c + blk ? '=' : '.').c(' ');
            // fit needs c+20000..c+30000, window stops one page short of it
            r = sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + 3 * blk - PG, blk, blk, &px);
            l.c(code(r));
            l.end();
        }
    }
    {
        // XC2: fixed reservations inside a free, 2 MiB aligned 4 MiB range
        Line l = head("XC2", "fixed rsv at +4000, +100000, +200000");
        void* base = 0;
        if (sceKernelMemoryPoolReserve(0, 2 * rsv, 0, 0, &base) == 0) {
            HF(sceKernelMunmap(base, 2 * rsv));
            static const uint64_t offs[] = {0x4000, 0x100000, 0x200000};
            for (uint64_t o : offs) {
                void* at = (uint8_t*)base + o;
                void* v = at;
                const int32_t r = sceKernelMemoryPoolReserve(at, rsv, 0, 0x90, &v);
                l.c(code(r));
                if (r == 0) {
                    l.c(v == at ? '=' : '!');
                    HF(sceKernelMunmap(v, rsv));
                }
                l.c(' ');
            }
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    {
        // XC3: checked and unchecked release past 0x5000000000 with other lengths and starts
        static const uint64_t st[] = {0x5000000000ull, 0x5000000000ull, 0x5000004000ull,
                                      0x6000000000ull, 0x4FFFFFC000ull};
        static const uint64_t ln[] = {1ull << 20, 1ull << 35, PG, 1ull << 30, 1ull << 20};
        Line l = head("XC3", "chk/rel: X+1M, X+32G, X+4000, 6000.., X-4000+1M");
        for (int i = 0; i < 5; i++) {
            l.c(code(sceKernelCheckedReleaseDirectMemory((long)st[i], ln[i])));
            l.c(code(sceKernelReleaseDirectMemory((long)st[i], ln[i]))).c(' ');
        }
        l.end();
    }
    {
        // XC4: info straddling writable -> read-only, and a 4-byte straddle into unmapped
        const long pa = alloc(3, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
        Line l = head("XC4", "straddle into RO (8) / unmapped (4)");
        if (va) {
            HF(sceKernelMprotect(va + PG, PG, 0x1));
            unsigned char* t = va + PG - 8;
            my_memset(t, 0xCC, 8);
            int32_t r = sceKernelDirectMemoryQuery(pa, 0, t, 0x18);
            int w = 0;
            for (int k = 0; k < 8; k++)
                w += t[k] != 0xCC;
            l.s("ro: ").c(code(r)).c(':').dec(w).c(' ');
            HF(sceKernelMunmap(va + PG, PG));
            t = va + PG - 4;
            my_memset(t, 0xCC, 4);
            r = sceKernelDirectMemoryQuery(pa, 0, t, 0x18);
            w = 0;
            for (int k = 0; k < 4; k++)
                w += t[k] != 0xCC;
            l.s("unmapped: ").c(code(r)).c(':').dec(w);
            HF(sceKernelMunmap(va, PG));
        } else {
            l.s("SKIP");
        }
        l.end();
        release_all(pa, 3);
    }
    {
        // XC5 / MF2: with the default search space full, flexible, pool and file mappings
        const long pa = alloc(1, 3, &rr);
        DefaultFill f;
        if (pa >= 0)
            fill_default(f, pa, 0x7EEC00000ull);
        void* fx = 0;
        const int32_t rf = sceKernelMapFlexibleMemory(&fx, PG, 0x3, 0);
        void* rv = 0;
        const int32_t rp = sceKernelMemoryPoolReserve(0, rsv, 0, 0, &rv);
        Line l = head("XC5", "default space full: flex / pool rsv");
        l.lay().s("filled small=").dec(f.ns).beh();
        l.s("escaped=").c(f.escaped ? '1' : '0');
        l.s(" flex=").c(code(rf));
        if (rf == 0) {
            where(l, "flex", (uint64_t)fx, 0);
            HF(sceKernelMunmap(fx, PG));
        }
        l.s(" rsv=").c(code(rp));
        if (rp == 0) {
            where(l, "rsv", (uint64_t)rv, 0);
            HF(sceKernelMunmap(rv, rsv));
        }
        l.end();
        const int fd = mf_open();
        if (fd >= 0) {
            mf_line("MF2", "file mmap, default space full", fd, 0);
            sceKernelClose(fd);
        } else {
            say("MF2  SKIP open");
        }
        unfill_default(f);
        release_all(pa, 1);
    }
    {
        const int fd = mf_open();
        if (fd < 0) {
            Line l = head("MF1", "file mmap, no hint");
            l.s("SKIP open ").hex((uint64_t)(uint32_t)fd).end();
        } else {
            mf_line("MF1", "file mmap, no hint", fd, 0);
            void* held = 0;
            if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &held) == 0) {
                mf_line("MF3", "file mmap, hint = a reservation", fd, held);
                HF(sceKernelMunmap(held, rsv));
            }
            mf_line("MF4", "file mmap, hint 900000000", fd, (void*)0x900000000ull);
            sceKernelClose(fd);
        }
    }
}

// ---- CG: how many bytes a query writes before faulting, by size and writable bytes -----------

static void cg_case(const char* id, const char* name, uint64_t writable, uint64_t size, bool ro) {
    int32_t rr = 0;
    const long pa = alloc(3, 3, &rr);
    uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
    Line l = head(id, name);
    if (!va) {
        l.s("SKIP").end();
        release_all(pa, 3);
        return;
    }
    if (ro)
        HF(sceKernelMprotect(va + PG, PG, 0x1));
    else
        HF(sceKernelMunmap(va + PG, PG));
    unsigned char* t = va + PG - writable;
    my_memset(t, 0xCC, writable);
    const int32_t r = sceKernelDirectMemoryQuery(pa, 0, t, size);
    int w = 0;
    for (uint64_t k = 0; k < writable; k++)
        w += t[k] != 0xCC;
    l.c(code(r)).s(" written=").hex((uint64_t)w).end();
    if (ro)
        HF(sceKernelMunmap(va, 2 * PG));
    else
        HF(sceKernelMunmap(va, PG));
    release_all(pa, 3);
}

static void run_cg() {
    say("== CG query copy before a fault: bytes written for size / writable bytes before the fault");
    cg_case("CG1", "size 18, 0C writable (unmapped)", 0x0C, 0x18, false);
    cg_case("CG2", "size 14, 12 writable (unmapped)", 0x12, 0x14, false);
    cg_case("CG3", "size 14, 10 writable (unmapped)", 0x10, 0x14, false);
    cg_case("CG4", "size 14, 11 writable (unmapped)", 0x11, 0x14, false);
    cg_case("CG5", "size 18, 10 writable (unmapped)", 0x10, 0x18, false);
    cg_case("CG6", "size 14, 12 writable (read-only)", 0x12, 0x14, true);
}

// ---- VQ: what VirtualQuery reports for pool memory (offset, memory type, separate reservations,
//      name). Addresses are printed relative to the reservation. -----------------------------------

static void vq_field(Line& l, uint64_t at, uint64_t rel_to) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery((void*)at, 0, vi, 0x48);
    if (r != 0) {
        l.c(code(r));
        return;
    }
    uint64_t st = 0, en = 0, off = 0;
    for (int k = 7; k >= 0; k--) {
        st = (st << 8) | vi[k];
        en = (en << 8) | vi[8 + k];
        off = (off << 8) | vi[0x10 + k];
    }
    const uint32_t mt = (uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8) |
                        ((uint32_t)vi[0x1E] << 16) | ((uint32_t)vi[0x1F] << 24);
    l.hex(st - rel_to).c('-').hex(en - rel_to).s(" off=").hex(off).s(" type=").hex(mt);
    l.s(" prot=").hex(vi[0x18]).s(" flags=").hex(vi[0x20]);
}

static void vq_name(Line& l, uint64_t at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0) {
        l.s("?");
        return;
    }
    // A name made from a code address ("anon:" and 12 lower-case hex digits) is printed as
    // anon:<12x>: where the code is loaded is layout, so the name itself goes to the notes. Any
    // other name, one of another form included, is printed as it is.
    bool addr_name = vi[0x21] == 'a' && vi[0x22] == 'n' && vi[0x23] == 'o' && vi[0x24] == 'n' &&
                     vi[0x25] == ':' && vi[0x26 + 12] == 0;
    for (int k = 0; addr_name && k < 12; k++) {
        const unsigned char c = vi[0x26 + k];
        addr_name = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    }
    if (addr_name) {
        l.s("anon:<12x>");
        l.lay().c(' ').s((const char*)vi + 0x21).beh();
        return;
    }
    for (int k = 0; k < 32 && vi[0x21 + k]; k++)
        l.c(vi[0x21 + k] >= 0x20 && vi[0x21 + k] < 0x7F ? (char)vi[0x21 + k] : '?');
}

// " rel=" and the name's "anon:" address minus fn, or " rel=-" when the name is not of that form;
// then " site=" and which code address the name is (round 128, so that the number need not be
// interpreted): C inside fn, the function that made the call (the call's own return address), P
// the return address of fn itself (the address in fn's caller; pass it as parent_ret), ? neither.
// rel is the same on the PS4 and an emulator, which run the same executable.
static void vq_rel(Line& l, uint64_t at, uint64_t fn, uint64_t parent_ret = 0) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    l.s(" rel=");
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0 || vi[0x21] != 'a' || vi[0x22] != 'n' ||
        vi[0x23] != 'o' || vi[0x24] != 'n' || vi[0x25] != ':') {
        l.c('-');
        return;
    }
    uint64_t v = 0;
    for (int k = 0x26; k < 0x41 && vi[k]; k++) {
        const unsigned char c = vi[k];
        v = (v << 4) | (uint64_t)(c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0');
    }
    l.shex((long long)(v - fn));
    // P is an exact address and is tested first; C is "within 0x100 bytes after fn's start"
    l.s(" site=").c(parent_ret && v == parent_ret ? 'P' : v > fn && v - fn < 0x100 ? 'C' : '?');
}

// one creator per kind of mapping for VQ7 (they call the real functions, so the names are their own)
#pragma push_macro("sceKernelMapFlexibleMemory")
#undef sceKernelMapFlexibleMemory
#pragma push_macro("sceKernelMapDirectMemory")
#undef sceKernelMapDirectMemory
#pragma push_macro("sceKernelMmap")
#undef sceKernelMmap
__attribute__((noinline)) static int32_t vq_mk_flex(void** out) {
    *out = 0;
    return sceKernelMapFlexibleMemory(out, 0x4000, 0x3, 0);
}
__attribute__((noinline)) static int32_t vq_mk_direct(long pa, void** out) {
    *out = 0;
    return sceKernelMapDirectMemory(out, 0x4000, 0x3, 0, pa, 0x4000);
}
__attribute__((noinline)) static int32_t vq_mk_anon(void** out) {
    *out = 0;
    return sceKernelMmap(0, 0x4000, 0x3, 0x1002, -1, 0, out);
}
__attribute__((noinline)) static int32_t vq_mk_file(int fd, void** out) {
    *out = 0;
    return sceKernelMmap(0, 0x4000, 0x1, 0x1, fd, 0, out);
}
#pragma pop_macro("sceKernelMapFlexibleMemory")
#pragma pop_macro("sceKernelMapDirectMemory")
#pragma pop_macro("sceKernelMmap")

// one call site for every reservation VQ4/VQ6 make; it calls the real function, not the tracer,
// so the reservation is named after this function
#pragma push_macro("sceKernelMemoryPoolReserve")
#undef sceKernelMemoryPoolReserve
__attribute__((noinline)) static int32_t vq_reserve(void* hint, int32_t flags, void** out) {
    *out = hint;
    return sceKernelMemoryPoolReserve(hint, 0x200000, 0, flags, out);
}
#pragma pop_macro("sceKernelMemoryPoolReserve")

static void mf_make_10k(char* path);

static void run_vq() {
    say("== VQ VirtualQuery of pool memory; ranges relative to the reservation");
    const uint64_t blk = 0x10000;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 4 * blk, blk, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0) {
        say("VQ1  SKIP reserve");
        return;
    }
    const uint64_t R = (uint64_t)rv;
    HF(sceKernelMemoryPoolCommit(rv, blk, 0, 0x3, 0));
    {
        Line l = head("VQ1", "commit at start: committed | rest");
        vq_field(l, R, R);
        l.s(" | ");
        vq_field(l, R + blk, R);
        l.end();
    }
    HF(sceKernelMemoryPoolCommit((void*)(R + 2 * blk), blk, 3, 0x1, 0));
    {
        Line l = head("VQ2", "type-3 commit in the middle: gap | it | rest");
        vq_field(l, R + blk, R);
        l.s(" | ");
        vq_field(l, R + 2 * blk, R);
        l.s(" | ");
        vq_field(l, R + 3 * blk, R);
        l.end();
    }
    HF(sceKernelMemoryPoolDecommit(rv, blk, 0));
    {
        Line l = head("VQ3", "first commit decommitted: start");
        vq_field(l, R, R);
        l.end();
    }
    {
        Line l = head("VQ5", "middle commit mtypeprotect type 0: it");
        l.c(code(sceKernelMtypeprotect((void*)(R + 2 * blk), blk, 0, 0x3))).c(' ');
        vq_field(l, R + 2 * blk, R);
        l.end();
    }
    HF(sceKernelMunmap(rv, 0x200000));
    // VQ4: two adjacent reservations from the same call site; VQ6: names and the call site
    void* a = 0;
    void* b = 0;
    if (vq_reserve(0, 0, &a) != 0) {
        say("VQ4  SKIP reserve");
        return;
    }
    const uint64_t A = (uint64_t)a;
    const int32_t rb = vq_reserve((void*)(A + 0x200000), 0x90, &b);
    {
        Line l = head("VQ4", "same call site, adjacent: 2nd | 1st");
        l.c(code(rb)).c(' ');
        if (rb == 0) {
            vq_field(l, A + 0x200000, A);
            l.s(" | ");
            vq_field(l, A, A);
        }
        l.end();
    }
    {
        Line l = head("VQ6", "names: 1st, 2nd, name-fn, site");
        l.lay().s("fn=").hex((uint64_t)&vq_reserve).beh();
        vq_name(l, A);
        l.s(" ");
        if (rb == 0)
            vq_name(l, A + 0x200000);
        vq_rel(l, A, (uint64_t)&vq_reserve);
        l.end();
    }
    if (rb == 0)
        HF(sceKernelMunmap(b, 0x200000));
    HF(sceKernelMunmap(a, 0x200000));
    // VQ8: names of a reservation's parts after a commit and a decommit
    {
        Line l8 = head("VQ8", "names rel: decommitted | reserved rest | committed");
        void* c = 0;
        if (vq_reserve(0, 0, &c) == 0) {
            uint8_t* C = (uint8_t*)c;
            HF(sceKernelMemoryPoolCommit(C, 0x10000, 0, 0x3, 0));
            HF(sceKernelMemoryPoolDecommit(C, 0x10000, 0));
            HF(sceKernelMemoryPoolCommit(C + 0x20000, 0x10000, 0, 0x3, 0));
            vq_rel(l8, (uint64_t)C, (uint64_t)&vq_reserve);
            vq_rel(l8, (uint64_t)C + 0x10000, (uint64_t)&vq_reserve);
            vq_rel(l8, (uint64_t)C + 0x20000, (uint64_t)&vq_reserve);
            HF(sceKernelMunmap(c, 0x200000));
        } else {
            l8.s("SKIP");
        }
        l8.end();
    }
    // VQ7: names of other kinds of mapping, each made from its own function
    Line l = head("VQ7", "names: flexible | direct | mmap anon | mmap file");
    void* m = 0;
    if (vq_mk_flex(&m) == 0) {
        vq_name(l, (uint64_t)m);
        vq_rel(l, (uint64_t)m, (uint64_t)&vq_mk_flex);
        HF(sceKernelMunmap(m, 0x4000));
    }
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    l.s(" | ");
    if (pa >= 0 && vq_mk_direct(pa, &m) == 0) {
        vq_name(l, (uint64_t)m);
        vq_rel(l, (uint64_t)m, (uint64_t)&vq_mk_direct);
        HF(sceKernelMunmap(m, 0x4000));
    }
    release_all(pa, 1);
    l.s(" | ");
    if (vq_mk_anon(&m) == 0) {
        vq_name(l, (uint64_t)m);
        vq_rel(l, (uint64_t)m, (uint64_t)&vq_mk_anon);
        HF(sceKernelMunmap(m, 0x4000));
    }
    l.s(" | ");
    char path[64];
    mf_make_10k(path);
    const int fd = sceKernelOpen(path, 0x0000, 0777);
    if (fd >= 0) {
        if (vq_mk_file(fd, &m) == 0) {
            vq_name(l, (uint64_t)m);
            vq_rel(l, (uint64_t)m, (uint64_t)&vq_mk_file);
            HF(sceKernelMunmap(m, 0x4000));
        }
        sceKernelClose(fd);
    }
    l.end();
}

// ---- K: address space layout for non-fixed and fixed mappings -------------------------------

static void vq_walk(const char* id, uint64_t from, uint64_t to, int max_rows) {
    uint64_t at = from;
    for (int n = 0; n < max_rows && at < to; n++) {
        unsigned char vi[0x60];
        out_prefill(vi, sizeof(vi));
        if (sceKernelVirtualQuery((void*)at, 1, vi, 0x48) != 0) {
            Line l;
            l.s("LY ").s(id).s(" end of map after ").hex(at).end();
            return;
        }
        uint64_t st = 0, en = 0;
        for (int k = 7; k >= 0; k--) {
            st = (st << 8) | vi[k];
            en = (en << 8) | vi[8 + k];
        }
        Line l;
        l.s("LY ").s(id).c(' ').hex(st).c('-').hex(en).s(" prot=").hex(vi[0x18]).s(" flags=");
        l.hex(vi[0x20]).s(" name=");
        for (int k = 0; k < 20 && vi[0x21 + k]; k++)
            l.c(vi[0x21 + k] >= 0x20 && vi[0x21 + k] < 0x7F ? (char)vi[0x21 + k] : '?');
        l.end();
        if (en <= at)
            return;
        at = en;
    }
}

static void run_k() {
    say("== K  address space: placement, ceiling, fixed maps, what is mapped above");
    const uint64_t rsv = 0x200000;
    int32_t rr = 0;
    {
        static const uint64_t hints[] = {0, 0x10000000ull, 0x300000000ull, 0x7F0000000ull,
                                         0x900000000ull, 0x10000000000ull};
        // per hint: what is visible there before (occ), code, where it went (where)
        Line l = head("K1", "rsv hint 0,1000,3000,7F00,9000,10000(M): occ code where");
        for (uint64_t hnt : hints) {
            void* v = 0;
            if (hnt)
                l.c('@').c(occ(hnt, rsv));
            const int32_t r = sceKernelMemoryPoolReserve((void*)hnt, rsv, 0, 0, &v);
            l.c(code(r));
            if (r == 0) {
                where(l, "at", (uint64_t)v, hnt);
                HF(sceKernelMunmap(v, rsv));
            }
            l.c(' ');
        }
        l.end();
    }
    {
        const long pa = alloc(1, 3, &rr);
        // free: what is visible in the two pages at FF0000000 (where a moved mapping goes)
        Line l = head("K1b", "dmem / flex hint 9000(M), 10000(M): code where");
        l.s("FF0000000:@").c(occ(0xFF0000000ull, 2 * PG)).c(' ');
        static const uint64_t hints[] = {0x900000000ull, 0x10000000000ull};
        for (uint64_t hnt : hints) {
            void* d = (void*)hnt;
            const int32_t a = pa >= 0 ? sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, PG) : -1;
            l.s("d:").c(code(a));
            if (a == 0) {
                where(l, "d", (uint64_t)d, hnt);
                HF(sceKernelMunmap(d, PG));
            }
            void* f = (void*)hnt;
            const int32_t b = sceKernelMapFlexibleMemory(&f, PG, 0x3, 0);
            l.s(" f:").c(code(b));
            if (b == 0) {
                where(l, "f", (uint64_t)f, hnt);
                HF(sceKernelMunmap(f, PG));
            }
            l.c(' ');
        }
        l.end();
        release_all(pa, 1);
    }
    {
        // K1c (round 127): K1b shows a direct mapping searched from 900000000 placed at FF0000000 from
        // SDK 2.50 (flexible at the hint). Where that rule starts and ends: direct, one page unless
        // noted, hint 7EFFF8000 | 7EFFFC000 | 7EFFFC000 two pages (reaches 7F0000000) | 7F0000000 |
        // FEFFFC000 | FF0000000; flexible at 7F0000000 | FEFFFC000; Map2 at 900000000.
        // vq: VirtualQuery (flags 0) at the hint before the map: o mapped, A free or hidden.
        // Printed (round 128): first what is visible in the two pages at FF0000000 (occ), then per
        // case vq, code and where it went: = at the hint, F at FF0000000, else the region letter.
        const long pa = alloc(2, 3, &rr);
        Line l = head("K1c", "dmem hint 7EFFF8 7EFFFC 7EFFFCx2 7F0000 FEFFFC FF0000 | flex 7F0000 "
                             "FEFFFC | map2 900000: vq code where");
        l.s("FF0000000:@").c(occ(0xFF0000000ull, 2 * PG)).c(' ');
        struct Case {
            uint64_t hint;
            int pages;
            int kind; // 0 direct, 1 flexible, 2 Map2
        };
        static const Case cases[] = {{0x7EFFF8000ull, 1, 0}, {0x7EFFFC000ull, 1, 0},
                                     {0x7EFFFC000ull, 2, 0}, {0x7F0000000ull, 1, 0},
                                     {0xFEFFFC000ull, 1, 0}, {0xFF0000000ull, 1, 0},
                                     {0x7F0000000ull, 1, 1}, {0xFEFFFC000ull, 1, 1},
                                     {0x900000000ull, 1, 2}};
        int k = 0;
        for (const Case& c : cases) {
            if (k == 6 || k == 8)
                l.s("| ");
            k++;
            unsigned char vi[0x48];
            out_prefill(vi, sizeof(vi));
            l.c(code(sceKernelVirtualQuery((void*)c.hint, 0, vi, 0x48)));
            void* m = (void*)c.hint;
            const size_t len = (size_t)c.pages * PG;
            int32_t r = -1;
            if (c.kind == 1)
                r = sceKernelMapFlexibleMemory(&m, len, 0x3, 0);
            else if (pa >= 0 && c.kind == 0)
                r = sceKernelMapDirectMemory(&m, len, 0x3, 0, pa, PG);
            else if (pa >= 0)
                r = sceKernelMapDirectMemory2(&m, len, 3, 0x3, 0, pa, PG);
            l.c(code(r));
            if (r == 0) {
                where(l, "at", (uint64_t)m, c.hint);
                HF(sceKernelMunmap(m, len));
            }
            l.c(' ');
        }
        l.end();
        release_all(pa, 2);
    }
    {
        // fill the space below the ceiling with reservations, then try dmem and flex mappings
        void* held[8];
        uint64_t held_size[8];
        int nh = 0;
        // the reservations (address/size, in MiB) are layout: in the notes
        Line l = head("K2", "fill with rsv, then d/f: code where");
        for (; nh < 8; nh++) {
            const uint64_t m = max_reserve(1ull << 40);
            if (!m || sceKernelMemoryPoolReserve(0, m, 0, 0, &held[nh]) != 0)
                break;
            held_size[nh] = m;
            l.lay().c(' ').hex((uint64_t)held[nh] >> 20).c('/').hex(m >> 20).beh();
            if (m < 2 * rsv) {
                nh++;
                break;
            }
        }
        const long pa = alloc(1, 3, &rr);
        void* d = 0;
        const int32_t a = pa >= 0 ? sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, PG) : -1;
        l.s("d:").c(code(a));
        if (a == 0) {
            where(l, "d", (uint64_t)d, 0);
            HF(sceKernelMunmap(d, PG));
        }
        void* f = 0;
        const int32_t b = sceKernelMapFlexibleMemory(&f, PG, 0x3, 0);
        l.s(" f:").c(code(b));
        if (b == 0) {
            where(l, "f", (uint64_t)f, 0);
            HF(sceKernelMunmap(f, PG));
        }
        l.end();
        release_all(pa, 1);
        for (int i = 0; i < nh; i++)
            HF(sceKernelMunmap(held[i], held_size[i]));
    }
    say("K4   regions from 700000000 upward (find-next): in the LY K4 lines");
    vq_walk("K4", 0x700000000ull, 0x10000000000ull, 24);
    say("K6   every region from 0 (find-next, up to 64): in the LY K6 lines");
    vq_walk("K6", 0, 0x10000000000ull, 64);
    {
        static const uint64_t addrs[] = {0x7F0000000ull, 0x800000000ull, 0x1000000000ull,
                                         0xFC00000000ull};
        const long pa = alloc(1, 3, &rr);
        Line l = head("K3", "fixed+no-ovr dmem 7F0,800,1000,FC00 M");
        for (uint64_t at : addrs) {
            void* d = (void*)at;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&d, PG, 0x3, 0x90, pa, PG) : -1;
            l.c(code(r));
            if (r == 0) {
                l.c(d == (void*)at ? '=' : '!');
                HF(sceKernelMunmap(d, PG));
            }
            l.c(' ');
        }
        l.end();
        release_all(pa, 1);
    }
    {
        static const uint64_t aligns[] = {0x4000000ull, 0x40000000ull, 0x100000000ull};
        Line l = head("K5", "rsv align 64M, 1G, 4G: code, = aligned, region");
        for (uint64_t al : aligns) {
            void* v = 0;
            const int32_t r = sceKernelMemoryPoolReserve(0, rsv, al, 0, &v);
            l.c(code(r));
            if (r == 0) {
                l.c((uint64_t)v % al == 0 ? '=' : '!');
                where(l, "at", (uint64_t)v, 0);
                HF(sceKernelMunmap(v, rsv));
            }
            l.c(' ');
        }
        l.end();
    }
}

// ---- MF5-MF8: file mapping contents, read-write vs read-only fd, writes after mapping -----------

static void mf_path(char* path) {
    const char* dir = g_log_path[1] == 'd' ? "/data/" : "/temp0/";
    int n = 0;
    for (const char* c = dir; *c; c++)
        path[n++] = *c;
    for (const char* c = "dmem_mf2.bin"; *c; c++)
        path[n++] = *c;
    path[n] = 0;
}

static void run_mf2() {
    say("== MFC file mapping contents: read-write fd and read-only fd, then a write after mapping");
    char path[64];
    mf_path(path);
    {
        // 64 KiB with byte k = (k * 7) & 0xFF
        const int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd < 0)
            return say("MF5  SKIP create");
        static unsigned char buf[0x4000];
        for (int part = 0; part < 4; part++) {
            for (int k = 0; k < 0x4000; k++)
                buf[k] = (unsigned char)(((part * 0x4000 + k) * 7) & 0xFF);
            sceKernelWrite(fd, buf, sizeof(buf));
        }
        sceKernelClose(fd);
    }
    auto content_ok = [](const unsigned char* m) {
        for (int k = 0; k < 64; k++)
            if (m[k] != (unsigned char)((k * 7) & 0xFF))
                return false;
        return m[0x8001] == (unsigned char)((0x8001 * 7) & 0xFF);
    };
    const int fd_rw = sceKernelOpen(path, 0x0002, 0777);
    const int fd_ro = sceKernelOpen(path, 0x0000, 0777);
    void* m_rw = 0;
    void* m_ro = 0;
    const int32_t a = fd_rw >= 0 ? sceKernelMmap(0, 0x10000, 0x1, 0x1, fd_rw, 0, &m_rw) : -1;
    const int32_t b = fd_ro >= 0 ? sceKernelMmap(0, 0x10000, 0x1, 0x1, fd_ro, 0, &m_ro) : -1;
    {
        Line l = head("MF5", "rw fd, read-only map: ret/content");
        l.c(code(a));
        if (a == 0)
            l.s(" content=").c(content_ok((const unsigned char*)m_rw) ? '1' : '0');
        l.end();
    }
    {
        Line l = head("MF6", "ro fd, read-only map: ret/content");
        l.c(code(b));
        if (b == 0)
            l.s(" content=").c(content_ok((const unsigned char*)m_ro) ? '1' : '0');
        l.end();
    }
    // write 0xA5 at offset 0 through a fresh write-only fd
    const int fd_w = sceKernelOpen(path, 0x0001, 0777);
    if (fd_w >= 0) {
        const unsigned char v = 0xA5;
        sceKernelWrite(fd_w, &v, 1);
        sceKernelClose(fd_w);
    }
    {
        Line l = head("MF7", "rw-fd map sees later write: byte0");
        if (a == 0)
            l.hex(*(volatile unsigned char*)m_rw);
        else
            l.s("SKIP");
        l.end();
    }
    {
        Line l = head("MF8", "ro-fd map sees later write: byte0");
        if (b == 0)
            l.hex(*(volatile unsigned char*)m_ro);
        else
            l.s("SKIP");
        l.end();
    }
    if (a == 0)
        HF(sceKernelMunmap(m_rw, 0x10000));
    if (b == 0)
        HF(sceKernelMunmap(m_ro, 0x10000));
    if (fd_rw >= 0)
        sceKernelClose(fd_rw);
    if (fd_ro >= 0)
        sceKernelClose(fd_ro);
    {
        // MF9: close the fd while the mapping is live
        const int fd = sceKernelOpen(path, 0x0000, 0777);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x10000, 0x1, 0x1, fd, 0, &m) : -1;
        if (fd >= 0)
            sceKernelClose(fd);
        Line l = head("MF9", "close fd while mapped: ret/byte 8001");
        l.c(code(r));
        if (r == 0) {
            l.s(" byte=").hex(((volatile unsigned char*)m)[0x8001]);
            HF(sceKernelMunmap(m, 0x10000));
        }
        l.end();
    }
    {
        // MF10: map, unmap, close, reopen and map the same file again
        int32_t r1 = -1, r2 = -1;
        bool same = false;
        int fd = sceKernelOpen(path, 0x0002, 0777);
        void* m = 0;
        if (fd >= 0) {
            r1 = sceKernelMmap(0, 0x10000, 0x1, 0x1, fd, 0, &m);
            if (r1 == 0)
                HF(sceKernelMunmap(m, 0x10000));
            sceKernelClose(fd);
        }
        fd = sceKernelOpen(path, 0x0002, 0777);
        if (fd >= 0) {
            r2 = sceKernelMmap(0, 0x10000, 0x1, 0x1, fd, 0, &m);
            if (r2 == 0) {
                same = ((volatile unsigned char*)m)[0x8001] ==
                       (unsigned char)((0x8001 * 7) & 0xFF);
                HF(sceKernelMunmap(m, 0x10000));
            }
            sceKernelClose(fd);
        }
        Line l = head("MF10", "map/close/reopen/map: rets, content");
        l.c(code(r1)).c(code(r2)).s(" content=").c(same ? '1' : '0').end();
    }
    {
        // MF11: an empty file through a read-only fd; the mapping is never touched
        char empty[64];
        mf_path(empty);
        int n = 0;
        while (empty[n])
            n++;
        empty[n - 4] = 'e';
        empty[n - 3] = 'm';
        empty[n - 2] = 'p';
        empty[n - 1] = 't';
        int fd = sceKernelOpen(empty, 0x0602, 0777);
        if (fd >= 0)
            sceKernelClose(fd);
        fd = sceKernelOpen(empty, 0x0000, 0777);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x10000, 0x1, 0x1, fd, 0, &m) : -1;
        Line l = head("MF11", "empty file, ro fd, read-only map");
        l.c(code(r)).end();
        if (r == 0)
            HF(sceKernelMunmap(m, 0x10000));
        if (fd >= 0)
            sceKernelClose(fd);
    }
}

// ---- MF12-MF16: mapping past the end of a file --------------------------------------------------

static void mf_named(char* path, const char* name) {
    const char* dir = g_log_path[1] == 'd' ? "/data/" : "/temp0/";
    int n = 0;
    for (const char* c = dir; *c; c++)
        path[n++] = *c;
    for (const char* c = name; *c; c++)
        path[n++] = *c;
    path[n] = 0;
}

static void mf_sized(const char* id, const char* name, int open_flags, uint64_t file_size,
                     uint64_t map_len, long offset) {
    char path[64];
    mf_named(path, "dmem_mf3.bin");
    int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd >= 0) {
        static unsigned char ones[0x4000];
        for (uint64_t k = 0; k < sizeof(ones); k++)
            ones[k] = 0x5A;
        for (uint64_t done = 0; done < file_size;) {
            const uint64_t chunk =
                file_size - done < sizeof(ones) ? file_size - done : (uint64_t)sizeof(ones);
            sceKernelWrite(fd, ones, chunk);
            done += chunk;
        }
        sceKernelClose(fd);
    }
    fd = sceKernelOpen(path, open_flags, 0777);
    void* m = 0;
    const int32_t r = fd >= 0 ? sceKernelMmap(0, map_len, 0x1, 0x1, fd, offset, &m) : -1;
    Line l = head(id, name);
    l.c(code(r));
    if (r == 0) {
        // only the first page is read, which lies inside the file whenever the file is not empty
        if (file_size > (uint64_t)offset)
            l.s(" byte0=").hex(*(volatile unsigned char*)m);
        HF(sceKernelMunmap(m, map_len));
    }
    l.end();
    if (fd >= 0)
        sceKernelClose(fd);
}

static void run_mf3() {
    say("== MFE mapping past the end of a file (16 KiB file unless noted)");
    mf_sized("MF12", "ro fd, map 64K of a 16K file", 0x0000, 0x4000, 0x10000, 0);
    mf_sized("MF13", "rw fd, map 64K of a 16K file", 0x0002, 0x4000, 0x10000, 0);
    mf_sized("MF14", "ro fd, map 16K of a 16K file", 0x0000, 0x4000, 0x4000, 0);
    mf_sized("MF15", "ro fd, offset 32K past 16K EOF", 0x0000, 0x4000, 0x4000, 0x8000);
    // a file that does not end on a page boundary
    mf_sized("MF17", "ro fd, 10K file, map 16K", 0x0000, 0x2800, 0x4000, 0);
    mf_sized("MF18", "ro fd, 10K file, map 32K", 0x0000, 0x2800, 0x8000, 0);
    mf_sized("MF19", "ro fd, 20K file, map 32K", 0x0000, 0x5000, 0x8000, 0);
    mf_sized("MF20", "ro fd, 20K file, offset 16K, map 16K", 0x0000, 0x5000, 0x4000, 0x4000);
    {
        // MF22: a byte past the end of a 10 KiB file, inside its last page; MF23: the fd's file
        // position across a mapping into that last page
        char path[64];
        mf_named(path, "dmem_mf3.bin");
        int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd >= 0) {
            static unsigned char ones[0x2800];
            for (uint64_t k = 0; k < sizeof(ones); k++)
                ones[k] = 0x5A;
            sceKernelWrite(fd, ones, sizeof(ones));
            sceKernelClose(fd);
        }
        fd = sceKernelOpen(path, 0x0000, 0777);
        Line l = head("MF22", "10K file, map 16K: bytes 0, 27FF, 2800, 3FFF");
        if (fd >= 0) {
            sceKernelLseek(fd, 0x123, 0);
            void* m = 0;
            const int32_t r = sceKernelMmap(0, 0x4000, 0x1, 0x1, fd, 0, &m);
            l.c(code(r));
            const long pos = sceKernelLseek(fd, 0, 1);
            if (r == 0) {
                const volatile unsigned char* b = (const volatile unsigned char*)m;
                l.c(' ').hex(b[0]).c(' ').hex(b[0x27FF]).c(' ').hex(b[0x2800]).c(' ').hex(b[0x3FFF]);
                HF(sceKernelMunmap(m, 0x4000));
            }
            l.end();
            Line l2 = head("MF23", "fd position after that mmap (set 123)");
            l2.hex((uint64_t)pos).end();
            sceKernelClose(fd);
        } else {
            l.s("SKIP").end();
        }
    }
}

// ---- MG: end-of-file grid. One line per file size; for offsets 0/16K/32K and lengths
//      16K/32K/48K/64K: o = mapped and contents right, ! = mapped but contents wrong, else the
//      error code. Only bytes inside the file's last 16 KiB page are read. --------------------------

static void mf_grid_line(const char* id, uint64_t file_size, bool writable = false) {
    char path[64];
    mf_named(path, "dmem_mf4.bin");
    int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd >= 0) {
        static unsigned char fill[0x4000];
        for (uint64_t k = 0; k < sizeof(fill); k++)
            fill[k] = 0x5A;
        for (uint64_t done = 0; done < file_size;) {
            const uint64_t chunk =
                file_size - done < sizeof(fill) ? file_size - done : (uint64_t)sizeof(fill);
            sceKernelWrite(fd, fill, chunk);
            done += chunk;
        }
        sceKernelClose(fd);
    }
    fd = sceKernelOpen(path, writable ? 0x0002 : 0x0000, 0777);
    Line l = head(id, writable ? "eof grid, read-write" : "eof grid");
    l.s("size=").hex(file_size).c(' ');
    if (fd < 0) {
        l.s("SKIP open").end();
        return;
    }
    const uint64_t page_end = (file_size + 0x3FFF) & ~0x3FFFull;
    static const uint64_t offs[] = {0, 0x4000, 0x8000};
    static const uint64_t lens[] = {0x4000, 0x8000, 0xC000, 0x10000};
    for (uint64_t off : offs) {
        l.dec((long long)(off >> 10)).s("K:");
        for (uint64_t len : lens) {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, len, writable ? 0x3 : 0x1, 0x1, fd, (long)off, &m);
            if (r != 0) {
                l.c(code(r));
                continue;
            }
            const volatile unsigned char* b = (const volatile unsigned char*)m;
            bool ok = true;
            // first byte of the mapping, if it is inside the file
            if (off < file_size)
                ok = ok && b[0] == 0x5A;
            // last byte of the file, if it is inside the mapping
            if (file_size > off && file_size - 1 < off + len)
                ok = ok && b[file_size - 1 - off] == 0x5A;
            // first byte after the end of the file, if it is inside the mapping and the last page
            if (file_size >= off && file_size < off + len && file_size < page_end)
                ok = ok && b[file_size - off] == 0;
            l.c(ok ? 'o' : '!');
            HF(sceKernelMunmap(m, len));
        }
        l.c(' ');
    }
    l.end();
    sceKernelClose(fd);
}

static const uint64_t mg_sizes[] = {1,      0xFFF,  0x1000, 0x1001, 0x2000, 0x3FFF, 0x4000,
                                    0x4001, 0x6000, 0x7FFF, 0x8000, 0x8001, 0xC000, 0x10000};

static void grid_id(char* id, char a, char b, int n) {
    id[0] = a;
    id[1] = b;
    if (n < 10) {
        id[2] = (char)('0' + n);
        id[3] = 0;
    } else {
        id[2] = (char)('0' + n / 10);
        id[3] = (char)('0' + n % 10);
        id[4] = 0;
    }
}

// MW (at the end): the same grid mapped read-write through a read-write fd
static void run_mfw() {
    say("== MW end-of-file grid, read-write: same sizes, offsets and lengths as MG");
    char id[8] = {};
    for (int i = 0; i < 14; i++) {
        grid_id(id, 'M', 'W', i + 1);
        mf_grid_line(id, mg_sizes[i], true);
    }
}

static void run_mfg() {
    say("== MG end-of-file grid: per size, offsets 0K/16K/32K x lengths 16K/32K/48K/64K");
    char id[8] = {};
    for (int i = 0; i < 14; i++) {
        grid_id(id, 'M', 'G', i + 1);
        mf_grid_line(id, mg_sizes[i]);
    }
}

// last of all: an empty file through a read-write fd
static void run_mf16() {
    say("MF16 starting");
    mf_sized("MF16", "rw fd, empty file, map 64K", 0x0002, 0, 0x10000, 0);
}

// a 10 KiB file of 0x5A at dmem_mf3.bin
static void mf_make_10k(char* path) {
    mf_named(path, "dmem_mf3.bin");
    const int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd >= 0) {
        static unsigned char ones[0x2800];
        for (uint64_t k = 0; k < sizeof(ones); k++)
            ones[k] = 0x5A;
        sceKernelWrite(fd, ones, sizeof(ones));
        sceKernelClose(fd);
    }
}

// MF25: a read-only mapping into the partly filled last page, then a write to the file
static void run_mf25() {
    char path[64];
    mf_make_10k(path);
    const int fd = sceKernelOpen(path, 0x0000, 0777);
    Line l = head("MF25", "ro 16K map of 10K file, later write: byte0");
    void* m = 0;
    const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x1, 0x1, fd, 0, &m) : -1;
    l.c(code(r));
    if (r == 0) {
        const int fw = sceKernelOpen(path, 0x0001, 0777);
        if (fw >= 0) {
            const unsigned char v = 0x44;
            sceKernelWrite(fw, &v, 1);
            sceKernelClose(fw);
        }
        l.c(' ').hex(*(volatile unsigned char*)m);
        HF(sceKernelMunmap(m, 0x4000));
    }
    l.end();
    if (fd >= 0)
        sceKernelClose(fd);
}

// ---- coverage batch 6 (analysis/COVERAGE.md): MemoryManager edges -------------------------------
// PC1 (a function of its own from round 135: run_cov6 calls it; so did round 135's SWEEP part)
static void pc1_probe() {
    // PC1: pool commit with write-only protection (2): prot read back
    Line l = head("PC1", "pool commit prot 2: code, qprot");
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0) {
        l.s("SKIP").end();
    } else {
        const int32_t r = sceKernelMemoryPoolCommit(rv, 0x10000, 0, 0x2, 0);
        l.c(code(r));
        void *s0 = 0, *e0 = 0;
        int p = -1;
        if (r == 0 && sceKernelQueryMemoryProtection(rv, &s0, &e0, &p) == 0)
            l.c(':').hex((uint32_t)p);
        l.end();
        HF(sceKernelMunmap(rv, 0x200000));
    }
}

static void run_cov6() {
    say("== coverage batch 6: direct map past dmem, bad addresses, queries, file mmap access");
    void* hole = 0;
    if (sceKernelReserveVirtualRange(&hole, PG, 0, 0) == 0)
        HF(sceKernelMunmap(hole, PG));
    {
        // MP1: MapDirectMemory at the end of direct memory | across it
        Line l = head("MP1", "map direct: phys = dmem end | dmem end - 4000, len 8000");
        void* m = 0;
        int32_t r = sceKernelMapDirectMemory(&m, PG, 0x3, 0, (long)g_dmem, PG);
        l.c(code(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMapDirectMemory(&m, 2 * PG, 0x3, 0, (long)g_dmem - (long)PG, PG);
        l.c(code(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 2 * PG));
        l.end();
    }
    {
        // MP2: fixed flexible mapping at 7FFFFFFFC000 | 800000000000; UM1: munmap there and at 2000
        Line l = head("MP2", "fixed flex at 7FFFFFFFC000 | 800000000000 | munmap: those | 2000");
        static const uint64_t at[] = {0x7FFFFFFFC000ull, 0x800000000000ull};
        for (uint64_t a : at) {
            void* m = (void*)a;
            const int32_t r = sceKernelMapFlexibleMemory(&m, PG, 0x3, 0x10);
            l.c(code(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        }
        l.s(" | ");
        l.c(code(sceKernelMunmap((void*)0x7FFFFFFFC000ull, PG)));
        l.c(code(sceKernelMunmap((void*)0x800000000000ull, PG)));
        l.c(code(sceKernelMunmap((void*)0x2000ull, PG)));
        l.end();
    }
    {
        // QP1: QueryMemoryProtection of free memory | at 4000; IsStack of free memory
        Line l = head("QP1", "qprot: free | 4000 | IsStack: free");
        void *s0 = 0, *e0 = 0;
        int p = 0;
        l.c(hole ? code(sceKernelQueryMemoryProtection(hole, &s0, &e0, &p)) : '-');
        l.c(code(sceKernelQueryMemoryProtection((void*)0x4000ull, &s0, &e0, &p)));
        l.s(" | ").c(hole ? code(sceKernelIsStack(hole, &s0, &e0)) : '-');
        l.end();
    }
    {
        // RL3: checked release of an own page with len 0 (D14 has the unchecked one); MT0:
        // mtypeprotect with size 0 and valid arguments (J4 fails on the type and prot first)
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        void* m = 0;
        Line l = head("RL3", "chk release len 0: code, still allocated | MT0 mtypeprotect size 0 t0 rw");
        if (pa < 0 || sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG) != 0) {
            l.s("SKIP").end();
        } else {
            l.c(code(sceKernelCheckedReleaseDirectMemory(pa, 0))).c(allocated(pa) ? 'y' : 'n');
            l.s(" | ").c(code(sceKernelMtypeprotect(m, 0, 0, 0x3))).end();
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
    }
    {
        pc1_probe();
    }
    {
        // MFT1: the bytes kept past the end of a file (MF24), after the file was closed and opened
        // again | after a write made the file grow over them: byte at 3000, file size
        Line l = head("MFT1", "10K file, 66 at 3000 past EOF: reopened: byte size | grown to 4000: byte");
        char path[64];
        mf_named(path, "dmem_mft1.bin");
        int fd = sceKernelOpen(path, 0x0602, 0777);
        static unsigned char buf[0x2800];
        for (int i = 0; i < 0x2800; i++)
            buf[i] = 0x5A;
        void* m = 0;
        if (fd < 0 || sceKernelWrite(fd, buf, sizeof(buf)) != (long)sizeof(buf) ||
            sceKernelMmap(0, PG, 0x3, 0x1, fd, 0, &m) != 0) {
            l.s("SKIP setup").end();
        } else {
            ((uint8_t*)m)[0x3000] = 0x66;
            HF(sceKernelMunmap(m, PG));
            sceKernelClose(fd);
            fd = sceKernelOpen(path, 0x0002, 0);
            m = 0;
            if (fd >= 0 && sceKernelMmap(0, PG, 0x1, 0x1, fd, 0, &m) == 0) {
                l.hex((uint32_t)((uint8_t*)m)[0x3000]).c(' ');
                HF(sceKernelMunmap(m, PG));
            } else {
                l.c('-');
            }
            l.hex((uint64_t)sceKernelLseek(fd, 0, 2)).s(" | ");
            // put the byte past the end again, then grow the file to 16K with a write at 3FFF
            m = 0;
            if (sceKernelMmap(0, PG, 0x3, 0x1, fd, 0, &m) == 0) {
                ((uint8_t*)m)[0x3000] = 0x66;
                HF(sceKernelMunmap(m, PG));
            }
            sceKernelLseek(fd, 0x3FFF, 0);
            const unsigned char one = 0x11;
            sceKernelWrite(fd, &one, 1);
            m = 0;
            if (sceKernelMmap(0, PG, 0x1, 0x1, fd, 0, &m) == 0) {
                l.hex((uint32_t)((uint8_t*)m)[0x3000]);
                HF(sceKernelMunmap(m, PG));
            } else {
                l.c('-');
            }
            l.end();
            sceKernelClose(fd);
        }
        sceKernelUnlink(path);
    }
    {
        // FZ1: flexible memory written, unmapped and mapped again at the same address: contents
        // (shadPS4 zeroes flexible memory when it is unmapped; the PS4 rule is not measured)
        Line l = head("FZ1", "flex: write 5A, unmap, map again at the same address: byte0, last byte");
        void* f = 0;
        if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) != 0) {
            l.s("SKIP").end();
        } else {
            uint8_t* b = (uint8_t*)f;
            for (int i = 0; i < (int)PG; i++)
                b[i] = 0x5A;
            HF(sceKernelMunmap(f, PG));
            void* g = f;
            const int32_t r = sceKernelMapFlexibleMemory(&g, PG, 0x3, 0x10);
            l.c(code(r));
            if (r == 0) {
                l.c(g == f ? '=' : '!').c(' ').hex((uint32_t)((uint8_t*)g)[0]).c(' ');
                l.hex((uint32_t)((uint8_t*)g)[PG - 1]);
                HF(sceKernelMunmap(g, PG));
            }
            l.end();
        }
    }
    {
        // MPR1: mprotect of reserved, uncommitted pool memory (code, qprot after) | entirely below
        // 400000 (at 2000) | past the address space (800000000000) | across its end (7FFFFFFFC000,
        // two pages)
        Line l = head("MPR1", "mprotect: pool reserved (code qprot) | at 2000 | 800000000000 | across end");
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            l.c(code(sceKernelMprotect(rv, 0x10000, 0x3)));
            void *s0 = 0, *e0 = 0;
            int p = -1;
            if (sceKernelQueryMemoryProtection(rv, &s0, &e0, &p) == 0)
                l.c(':').hex((uint32_t)p);
            HF(sceKernelMunmap(rv, 0x200000));
        } else {
            l.c('-');
        }
        l.s(" | ").c(code(sceKernelMprotect((void*)0x2000ull, PG, 0x3)));
        l.s(" | ").c(code(sceKernelMprotect((void*)0x800000000000ull, PG, 0x3)));
        l.s(" | ").c(code(sceKernelMprotect((void*)0x7FFFFFFFC000ull, 2 * PG, 0x3)));
        l.end();
    }
    {
        // SH1: a search hint below 400000 (where shadPS4's address space starts; N6: the PS4 maps from
        // 4000): non-fixed 16K reservations with hint 4000 | 100000; '=' at the hint, else the address
        // per hint: what is visible there before (occ), code, = at the hint or the region
        Line l = head("SH1", "rsv hint 4000 | 100000 (not fixed): occ code where");
        static const uint64_t hints[] = {0x4000ull, 0x100000ull};
        for (uint64_t h : hints) {
            void* v = (void*)h;
            l.c('@').c(occ(h, PG));
            const int32_t r = sceKernelReserveVirtualRange(&v, PG, 0, 0);
            l.c(code(r));
            if (r == 0) {
                where(l, "at", (uint64_t)v, h);
                HF(sceKernelMunmap(v, PG));
            }
            l.c(' ');
        }
        l.end();
    }
    {
        // DQ2: GetDirectMemoryType and DirectMemoryQuery (flags 0 and 1) at the end of direct memory
        Line l = head("DQ2", "at dmem end: get type | query 0 | query 1");
        int32_t t = 0;
        long rs = 0, re = 0;
        l.c(code(sceKernelGetDirectMemoryType((long)g_dmem, &t, &rs, &re)));
        DmemInfo q;
        l.c(code(sceKernelDirectMemoryQuery((long)g_dmem, 0, &q, sizeof(q))));
        l.c(code(sceKernelDirectMemoryQuery((long)g_dmem, 1, &q, sizeof(q))));
        l.end();
    }
    {
        // FM9: file mmap: ro fd shared rw | ro fd private rw | wo fd read | a directory | fixed
        // no-overwrite over a flexible mapping | fixed at 800000000000
        Line l = head("FM9", "file: ro shared rw | ro private rw | wo read | dir | fixed noovw | 8000..");
        char path[64];
        mf_named(path, "dmem_cov6.bin");
        int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd < 0) {
            l.s("SKIP create").end();
            return;
        }
        static unsigned char buf[0x4000];
        for (int i = 0; i < 0x4000; i++)
            buf[i] = 0x5A;
        sceKernelWrite(fd, buf, sizeof(buf));
        sceKernelClose(fd);
        auto mm = [&](void* a, int32_t prot, int32_t flags, int f) {
            void* m = 0;
            const int32_t r = sceKernelMmap(a, PG, prot, flags, f, 0, &m);
            l.c(code(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        };
        const int ro = sceKernelOpen(path, 0x0000, 0);
        const int wo = sceKernelOpen(path, 0x0001, 0);
        if (ro >= 0) {
            mm(0, 0x3, 0x1, ro);
            mm(0, 0x3, 0x2, ro);
        }
        l.c(' ');
        if (wo >= 0)
            mm(0, 0x1, 0x1, wo);
        l.c(' ');
        const int dfd = sceKernelOpen(g_log_path[1] == 'd' ? "/data" : "/temp0", 0x20000, 0);
        // d: the directory opened; x: it did not (the code goes to ?=)
        l.c(dfd >= 0 ? 'd' : 'x');
        if (dfd < 0 && g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)dfd;
        if (dfd >= 0) {
            mm(0, 0x1, 0x1, dfd);
            sceKernelClose(dfd);
        }
        l.c(' ');
        void* f = 0;
        if (ro >= 0 && sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) == 0) {
            mm(f, 0x1, 0x1 | 0x10 | 0x80, ro);
            HF(sceKernelMunmap(f, PG));
        }
        if (ro >= 0)
            mm((void*)0x800000000000ull, 0x1, 0x1 | 0x10, ro);
        if (ro >= 0)
            sceKernelClose(ro);
        if (wo >= 0)
            sceKernelClose(wo);
        sceKernelUnlink(path);
        l.end();
    }
}

// MF24 (after MF21): a writable mapping into the partly filled last page: write inside the file
// and past its end, make it read-only, unmap; then the file size and what a new mapping shows
static void run_mf24() {
    char path[64];
    mf_make_10k(path);
    const int fd = sceKernelOpen(path, 0x0002, 0777);
    say("MF24 starting");
    Line l = head("MF24", "rw tail map: mprotect, size, byte0, 3000");
    void* m = 0;
    const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x1, fd, 0, &m) : -1;
    l.c(code(r));
    if (r == 0) {
        volatile unsigned char* b = (volatile unsigned char*)m;
        b[0] = 0x77;
        b[0x3000] = 0x66;
        l.s(" mprotect=").c(code(sceKernelMprotect(m, 0x4000, 0x1)));
        HF(sceKernelMunmap(m, 0x4000));
        l.s(" size=").hex((uint64_t)sceKernelLseek(fd, 0, 2));
        void* m2 = 0;
        if (sceKernelMmap(0, 0x4000, 0x1, 0x1, fd, 0, &m2) == 0) {
            const volatile unsigned char* c = (const volatile unsigned char*)m2;
            l.s(" byte0=").hex(c[0]).s(" 3000=").hex(c[0x3000]);
            HF(sceKernelMunmap(m2, 0x4000));
        }
    }
    l.end();
    if (fd >= 0)
        sceKernelClose(fd);
}

// after MF16: a writable mapping into the partly filled last page of a 10 KiB file
static void run_mf21() {
    char path[64];
    mf_named(path, "dmem_mf3.bin");
    int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd >= 0) {
        static unsigned char ones[0x2800];
        for (uint64_t k = 0; k < sizeof(ones); k++)
            ones[k] = 0x5A;
        sceKernelWrite(fd, ones, sizeof(ones));
        sceKernelClose(fd);
    }
    fd = sceKernelOpen(path, 0x0002, 0777);
    say("MF21 starting");
    void* m = 0;
    const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x1, fd, 0, &m) : -1;
    Line l = head("MF21", "rw fd, 10K file, map 16K read-write");
    l.c(code(r));
    if (r == 0) {
        l.s(" byte0=").hex(*(volatile unsigned char*)m);
        HF(sceKernelMunmap(m, 0x4000));
    }
    l.end();
    if (fd >= 0)
        sceKernelClose(fd);
}

// ---- NU (at the end): edge cases of every call: length 0, unaligned address or length, ranges
//      over a hole or over two kinds of mapping, repeated calls, use after release. Page state is
//      the protection read back, or u when the page is unmapped. -----------------------------------

// NU codes: the letter, and any code without one is listed at the end of the line
static char ncode(int32_t r) {
    return code(r);
}
static Line& unk(Line& l) {
    if (g_nunk) {
        l.s(" ?=");
        for (int k = 0; k < g_nunk; k++)
            l.hex(g_unk[k]).c(k + 1 < g_nunk ? ',' : ' ');
    }
    g_nunk = 0;
    return l;
}

static void nu_page(Line& l, const void* at) {
    void* st = 0;
    void* en = 0;
    int32_t prot = 0;
    if (sceKernelQueryMemoryProtection((void*)at, &st, &en, &prot) != 0)
        l.c('u');
    else
        l.hex((uint32_t)prot);
}

// two fresh pages of flexible memory, read-write; nullptr if none
static uint8_t* nu_flex2() {
    void* f = 0;
    return sceKernelMapFlexibleMemory(&f, 2 * PG, 0x3, 0) == 0 ? (uint8_t*)f : nullptr;
}

static void nu_munmap() {
    say("NU1 starting");
    Line l = head("NU1", "munmap: 0 | +1000 | 4001 | +hole | twice | wrap");
    uint8_t* f = nu_flex2();
    if (!f)
        return unk(l.s("SKIP")).end();
    l.c(ncode(sceKernelMunmap(f, 0))).c(':');
    nu_page(l, f);
    l.s(" | ").c(ncode(sceKernelMunmap(f + 0x1000, PG))).c(':');
    nu_page(l, f);
    l.c(',');
    nu_page(l, f + PG);
    HF(sceKernelMunmap(f, 2 * PG));
    if ((f = nu_flex2())) {
        l.s(" | ").c(ncode(sceKernelMunmap(f, 0x4001))).c(':');
        nu_page(l, f);
        l.c(',');
        nu_page(l, f + PG);
        HF(sceKernelMunmap(f, 2 * PG));
    }
    if ((f = nu_flex2())) {
        HF(sceKernelMunmap(f + PG, PG));
        l.s(" | ").c(ncode(sceKernelMunmap(f, 2 * PG))).c(':');
        nu_page(l, f);
    }
    if ((f = nu_flex2())) {
        l.s(" | ").c(ncode(sceKernelMunmap(f, 2 * PG)));
        l.c(ncode(sceKernelMunmap(f, 2 * PG)));
    }
    l.s(" | ").c(ncode(sceKernelMunmap((void*)0xFFFFFFFFFFFFC000ull, 0x8000)));
    unk(l).end();
}

static void nu_mprotect() {
    say("NU2 starting");
    Line l = head("NU2", "mprotect: 0 | +1000 | 4001 | +hole | flex+dmem | wo | 40,100");
    uint8_t* f = nu_flex2();
    if (!f)
        return unk(l.s("SKIP")).end();
    l.c(ncode(sceKernelMprotect(f, 0, 0x1))).c(':');
    nu_page(l, f);
    l.s(" | ").c(ncode(sceKernelMprotect(f + 0x1000, 0x1000, 0x1))).c(':');
    nu_page(l, f);
    l.c(',');
    nu_page(l, f + PG);
    HF(sceKernelMunmap(f, 2 * PG));
    if ((f = nu_flex2())) {
        l.s(" | ").c(ncode(sceKernelMprotect(f, 0x4001, 0x1))).c(':');
        nu_page(l, f);
        l.c(',');
        nu_page(l, f + PG);
        HF(sceKernelMunmap(f, 2 * PG));
    }
    if ((f = nu_flex2())) {
        HF(sceKernelMunmap(f + PG, PG));
        l.s(" | ").c(ncode(sceKernelMprotect(f, 2 * PG, 0x1))).c(':');
        nu_page(l, f);
        HF(sceKernelMunmap(f, PG));
    }
    // a flexible page followed by a direct page
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    if (pa >= 0 && (f = nu_flex2())) {
        HF(sceKernelMunmap(f + PG, PG));
        void* d = f + PG;
        const int32_t rd = sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG);
        l.s(" | ");
        if (rd == 0 && d == f + PG) {
            l.c(ncode(sceKernelMprotect(f, 2 * PG, 0x1))).c(':');
            nu_page(l, f);
            l.c(',');
            nu_page(l, f + PG);
            HF(sceKernelMunmap(f + PG, PG));
        } else {
            l.s("map ").c(ncode(rd));
        }
        HF(sceKernelMunmap(f, PG));
    }
    release_all(pa, 1);
    if ((f = nu_flex2())) {
        l.s(" | ").c(ncode(sceKernelMprotect(f, PG, 0x2))).c(':');
        nu_page(l, f);
        l.s(" | ").c(ncode(sceKernelMprotect(f + PG, PG, 0x41))).c(ncode(
            sceKernelMprotect(f + PG, PG, 0x101))).c(':');
        nu_page(l, f + PG);
        HF(sceKernelMunmap(f, 2 * PG));
    }
    unk(l).end();
}

static void nu_mtypeprotect() {
    say("NU3 starting");
    Line l = head("NU3", "mtypeprotect: +1000 | +hole | flexible | pool reserved");
    int32_t rr = 0;
    const long pa = alloc(2, 3, &rr);
    uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
    if (!va) {
        release_all(pa, 2);
        return unk(l.s("SKIP")).end();
    }
    l.c(ncode(sceKernelMtypeprotect(va + 0x1000, PG, 0, 0x3)));
    HF(sceKernelMunmap(va + PG, PG));
    l.s(" | ").c(ncode(sceKernelMtypeprotect(va, 2 * PG, 0, 0x3)));
    HF(sceKernelMunmap(va, PG));
    release_all(pa, 2);
    uint8_t* f = nu_flex2();
    if (f) {
        l.s(" | ").c(ncode(sceKernelMtypeprotect(f, PG, 0, 0x3)));
        HF(sceKernelMunmap(f, 2 * PG));
    }
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x10000, 0x10000, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
        l.s(" | ").c(ncode(sceKernelMtypeprotect(rv, 0x10000, 0, 0x3)));
        HF(sceKernelMunmap(rv, 0x200000));
    }
    unk(l).end();
}

static void nu_release() {
    say("NU4 starting");
    Line l = head("NU4", "release: chk twice | rel twice | +1000 | 4001");
    int32_t rr = 0;
    long pa = alloc(1, 3, &rr);
    if (pa >= 0) {
        l.c(ncode(sceKernelCheckedReleaseDirectMemory(pa, PG)));
        l.c(ncode(sceKernelCheckedReleaseDirectMemory(pa, PG)));
    }
    pa = alloc(1, 3, &rr);
    if (pa >= 0) {
        l.s(" | ").c(ncode(sceKernelReleaseDirectMemory(pa, PG)));
        l.c(ncode(sceKernelReleaseDirectMemory(pa, PG)));
    }
    pa = alloc(2, 3, &rr);
    if (pa >= 0) {
        l.s(" | ").c(ncode(sceKernelReleaseDirectMemory(pa + 0x1000, PG))).c(':');
        l.c(allocated(pa) ? 'a' : 'f').c(allocated(pa + PG) ? 'a' : 'f');
        release_all(pa, 2);
    }
    pa = alloc(2, 3, &rr);
    if (pa >= 0) {
        l.s(" | ").c(ncode(sceKernelReleaseDirectMemory(pa, 0x4001))).c(':');
        l.c(allocated(pa) ? 'a' : 'f').c(allocated(pa + PG) ? 'a' : 'f');
        release_all(pa, 2);
    }
    unk(l).end();
    {
        // RL1: checked release with an unaligned start (+1000) and an unaligned length (4001);
        // NU4 covers the unchecked release only
        int32_t r1 = 0;
        const long p1 = alloc(2, 3, &r1);
        Line l1 = head("RL1", "chk release: start +1000 | len 4001");
        if (p1 < 0) {
            l1.s("SKIP alloc").end();
        } else {
            l1.c(ncode(sceKernelCheckedReleaseDirectMemory(p1 + 0x1000, PG))).s(" | ");
            l1.c(ncode(sceKernelCheckedReleaseDirectMemory(p1, 0x4001)));
            l1.s(" | still allocated: ").c(allocated(p1) ? 'y' : 'n').end();
            release_all(p1, 2);
        }
    }
    {
        // RL2: a negative length (1<<63) for release and checked release, starting at the end of
        // direct memory, where nothing of the test is allocated
        Line l2 = head("RL2", "rel / chk release len 1<<63 at dmem end");
        l2.c(ncode(sceKernelReleaseDirectMemory((long)g_dmem, 0x8000000000000000ull))).c(' ');
        l2.c(ncode(sceKernelCheckedReleaseDirectMemory((long)g_dmem, 0x8000000000000000ull)));
        l2.end();
    }
}

static void nu_pool() {
    say("NU5 starting");
    Line l = head("NU5", "pool: commit twice | decommit twice | half | 0 | +4000 | 4000 | outside | 2 rsv");
    const uint64_t blk = 0x10000, rsv = 0x200000;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 4 * blk, blk, &px));
    void* r1 = 0;
    if (sceKernelMemoryPoolReserve(0, rsv, 0, 0, &r1) != 0)
        return unk(l.s("SKIP")).end();
    uint8_t* R = (uint8_t*)r1;
    l.c(ncode(sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0)));
    l.c(ncode(sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolDecommit(R, blk, 0)));
    l.c(ncode(sceKernelMemoryPoolDecommit(R, blk, 0)));
    HF(sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0));
    l.s(" | ").c(ncode(sceKernelMemoryPoolDecommit(R, 2 * blk, 0))).c(' ');
    stats(l);
    l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R, 0, 0, 0x3, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R + 0x4000, blk, 0, 0x3, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R + blk, 0x4000, 0, 0x3, 0)));
    uint8_t* f = nu_flex2();
    if (f) {
        l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(f, blk, 0, 0x3, 0)));
        HF(sceKernelMunmap(f, 2 * PG));
    }
    void* r2 = R + rsv;
    const int32_t rb = sceKernelMemoryPoolReserve(r2, rsv, 0, 0x90, &r2);
    l.s(" | ");
    if (rb == 0) {
        const int32_t rc = sceKernelMemoryPoolCommit(R + rsv - blk, 2 * blk, 0, 0x3, 0);
        l.c(ncode(rc));
        if (rc == 0)
            HF(sceKernelMemoryPoolDecommit(R + rsv - blk, 2 * blk, 0));
        HF(sceKernelMunmap(r2, rsv));
    } else {
        l.s("rsv ").c(ncode(rb));
    }
    HF(sceKernelMunmap(R, rsv));
    unk(l).end();
}

static void nu_file() {
    say("NU6 starting");
    Line l = head("NU6", "file mmap: len 0 | off 1000 | closed fd | fixed +1000");
    char path[64];
    mf_make_10k(path);
    int fd = sceKernelOpen(path, 0x0000, 0777);
    if (fd < 0)
        return unk(l.s("SKIP")).end();
    void* m = 0;
    int32_t r = sceKernelMmap(0, 0, 0x1, 0x1, fd, 0, &m);
    l.c(ncode(r));
    if (r == 0)
        HF(sceKernelMunmap(m, PG));
    r = sceKernelMmap(0, PG, 0x1, 0x1, fd, 0x1000, &m);
    l.s(" | ").c(ncode(r));
    if (r == 0)
        HF(sceKernelMunmap(m, PG));
    uint8_t* f = nu_flex2();
    if (f) {
        m = f + 0x1000;
        r = sceKernelMmap(f + 0x1000, PG, 0x1, 0x11, fd, 0, &m);
        l.s(" | fixed ").c(ncode(r));
        HF(sceKernelMunmap(f, 2 * PG));
    }
    sceKernelClose(fd);
    r = sceKernelMmap(0, PG, 0x1, 0x1, fd, 0, &m);
    l.s(" | closed ").c(ncode(r));
    if (r == 0)
        HF(sceKernelMunmap(m, PG));
    unk(l).end();
}

static void nu_query() {
    say("NU7 starting");
    Line l = head("NU7", "query mid-area: dmem +1001 | vq +1234 | vq hole");
    int32_t rr = 0;
    const long pa = alloc_guarded(2, 3, &rr);
    uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
    if (!va) {
        release_all(pa, 2);
        return unk(l.s("SKIP")).end();
    }
    unsigned char info[0x18];
    out_prefill(info, sizeof(info));
    int32_t r = sceKernelDirectMemoryQuery(pa + 0x1001, 0, info, sizeof(info));
    l.c(ncode(r));
    if (r == 0) {
        uint64_t st = 0, en = 0;
        for (int k = 7; k >= 0; k--) {
            st = (st << 8) | info[k];
            en = (en << 8) | info[8 + k];
        }
        l.c(' ').shex((long long)(st - (uint64_t)pa)).c('-').shex((long long)(en - (uint64_t)pa));
    }
    l.s(" | ");
    vq_field(l, (uint64_t)va + 0x1234, (uint64_t)va);
    HF(sceKernelMunmap(va + PG, PG));
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    l.s(" | ").c(ncode(sceKernelVirtualQuery(va + PG, 0, vi, 0x48)));
    HF(sceKernelMunmap(va, PG));
    release_all(pa, 2);
    unk(l).end();
}

static int32_t nu_vtype(uint64_t at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0)
        return -1;
    return (int32_t)((uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8) | ((uint32_t)vi[0x1E] << 16) |
                     ((uint32_t)vi[0x1F] << 24));
}

static void nu_protbits() {
    say("NU8 starting");
    Line l = head("NU8", "mprotect 1|bit read back: 8 40 80 100 200 400");
    uint8_t* f = nu_flex2();
    if (!f)
        return unk(l.s("SKIP")).end();
    static const int32_t bits[] = {0x8, 0x40, 0x80, 0x100, 0x200, 0x400};
    for (int32_t b : bits) {
        HF(sceKernelMprotect(f, PG, 0x3));
        l.c(ncode(sceKernelMprotect(f, PG, 0x1 | b))).c(':');
        nu_page(l, f);
        l.c(' ');
    }
    HF(sceKernelMunmap(f, 2 * PG));
    unk(l).end();
}

static void nu_rounding() {
    say("NU9 starting");
    Line l = head("NU9", "+1000 len 4000: mprotect pages | mtypeprotect types");
    uint8_t* f = nu_flex2();
    if (f) {
        l.c(ncode(sceKernelMprotect(f + 0x1000, PG, 0x1))).c(':');
        nu_page(l, f);
        l.c(',');
        nu_page(l, f + PG);
        HF(sceKernelMunmap(f, 2 * PG));
    }
    int32_t rr = 0;
    const long pa = alloc(2, 3, &rr);
    uint8_t* va = pa >= 0 ? map(pa, 2, &rr) : nullptr;
    if (va) {
        l.s(" | ").c(ncode(sceKernelMtypeprotect(va + 0x1000, PG, 0, 0x3))).c(':');
        l.dec(nu_vtype((uint64_t)va)).c(',').dec(nu_vtype((uint64_t)va + PG));
        HF(sceKernelMunmap(va, 2 * PG));
    }
    release_all(pa, 2);
    unk(l).end();
}

static void nu_poolorder() {
    say("NU10 starting");
    Line l = head("NU10", "commit +4000 len0 | len0 t7 | len0 exec | decommit len0 | +4000");
    const uint64_t blk = 0x10000;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0)
        return unk(l.s("SKIP")).end();
    uint8_t* R = (uint8_t*)rv;
    l.c(ncode(sceKernelMemoryPoolCommit(R + 0x4000, 0, 0, 0x3, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R, 0, 7, 0x3, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R, 0, 0, 0x7, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolDecommit(R, 0, 0)));
    l.s(" | ").c(ncode(sceKernelMemoryPoolDecommit(R + 0x4000, blk, 0)));
    HF(sceKernelMunmap(rv, 0x200000));
    unk(l).end();
}

// NU11/NU12 helpers: reservations to commit single blocks into, released at the end
struct NuPool {
    uint8_t* r[6] = {};
    int nr = 0;
    uint64_t used[6] = {};
    // what the last commit() came to: 'o', the code letter of the commit, 'r' the reservation for
    // it failed (its code goes to ?=), '-' nothing left to use. Round 128: printed in place of
    // o / x, which did not say what failed.
    char last = '-';
    // commits one 64 KiB block of the given type somewhere; false when nothing is left to use
    bool commit(int32_t type, uint64_t len = 0x10000) {
        last = '-';
        for (int i = 0; i < 6; i++) {
            if (i == nr) {
                void* rv = 0;
                const int32_t rr = sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv);
                if (rr != 0) {
                    if (g_nunk < 16)
                        g_unk[g_nunk++] = (uint32_t)rr;
                    last = 'r';
                    return false;
                }
                r[nr++] = (uint8_t*)rv;
            }
            if (used[i] + len <= 0x200000) {
                const int32_t c = sceKernelMemoryPoolCommit(r[i] + used[i], len, type,
                                                            type == 10 ? 0x1 : 0x3, 0);
                used[i] += len;
                last = code(c);
                return c == 0;
            }
        }
        return false;
    }
    void release() {
        for (int i = 0; i < nr; i++)
            HF(sceKernelMunmap(r[i], 0x200000));
        nr = 0;
    }
};

static void nu_fewblocks() {
    say("NU11 starting");
    Line l = head("NU11", "15G reservation with fewer than 15 blocks: code, stats");
    NuPool np;
    for (int k = 0; k < 160; k++) {
        const PoolStats st = tr_read();
        if (st.avail_flushed + st.avail_cached < 10)
            break;
        if (!np.commit(0))
            break;
    }
    const PoolStats b = tr_read();
    l.s("avail=").hex((uint32_t)(b.avail_flushed + b.avail_cached)).c(' ');
    void* rv = 0;
    const int32_t r = sceKernelMemoryPoolReserve(0, 0x3C0000000ull, 0, 0, &rv);
    l.c(ncode(r)).c(' ');
    stats(l);
    if (r == 0)
        HF(sceKernelMunmap(rv, 0x3C0000000ull));
    np.release();
    unk(l).end();
}

static void nu_flushedout() {
    say("NU12 starting");
    Line l = head("NU12", "no flushed left: t3 1blk | t10 2blk | 1 flushed left: t10 2blk");
    NuPool np;
    for (int k = 0; k < 160 && tr_read().avail_flushed > 0; k++)
        if (!np.commit(3))
            break;
    PoolStats b = tr_read();
    l.s("af=").hex((uint32_t)b.avail_flushed).c(' ');
    np.commit(3);
    l.c(np.last).c(' ');
    stats(l);
    l.s(" | ");
    if (tr_read().avail_flushed == 0) {
        np.commit(10, 0x20000);
        l.c(np.last).c(' ');
        stats(l);
    } else {
        l.s("af>0");
    }
    l.s(" | ");
    for (int k = 0; k < 160 && tr_read().avail_flushed > 1; k++)
        if (!np.commit(3))
            break;
    b = tr_read();
    l.s("af=").hex((uint32_t)b.avail_flushed).c(' ');
    if (b.avail_flushed == 1) {
        np.commit(10, 0x20000);
        l.c(np.last).c(' ');
        stats(l);
    }
    np.release();
    unk(l).end();
}

// NU13: with no flushed block left and exactly T cached blocks available, does one commit turn the
// cached blocks into flushed ones? Every available block is first committed as type 0; decommitting
// T of those gives exactly T cached blocks and no flushed one.
struct NuStock {
    uint8_t* r[8] = {};
    int nr = 0;
    uint8_t* free_[256] = {}; // unused 64 KiB slots
    int nf = 0;
    uint8_t* t0[256] = {}; // committed type 0 blocks
    int n0 = 0;
    bool init() {
        for (; nr < 8; nr++) {
            void* rv = 0;
            if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0)
                break;
            r[nr] = (uint8_t*)rv;
            for (int k = 31; k >= 0; k--)
                free_[nf++] = r[nr] + k * 0x10000;
        }
        return nr > 0;
    }
    // as NuPool::last: 'o', the commit's code letter, '-' no slot left
    char last = '-';
    bool commit(int32_t type) {
        last = '-';
        if (nf == 0)
            return false;
        uint8_t* at = free_[--nf];
        const int32_t c = sceKernelMemoryPoolCommit(at, 0x10000, type, type == 10 ? 0x1 : 0x3, 0);
        last = code(c);
        if (c != 0) {
            free_[nf++] = at;
            return false;
        }
        if (type == 0)
            t0[n0++] = at;
        return true;
    }
    bool give_cached() {
        if (n0 == 0)
            return false;
        uint8_t* at = t0[--n0];
        if (sceKernelMemoryPoolDecommit(at, 0x10000, 0) != 0)
            return false;
        free_[nf++] = at;
        return true;
    }
    void release() {
        for (int i = 0; i < nr; i++)
            HF(sceKernelMunmap(r[i], 0x200000));
        nr = 0;
    }
};

static void nu_stats4(Line& l, const PoolStats& s) {
    l.hex((uint32_t)s.avail_flushed).c('/').hex((uint32_t)s.avail_cached).c('/');
    l.hex((uint32_t)s.alloc_flushed).c('/').hex((uint32_t)s.alloc_cached);
}

static void nu_threshold_one(NuStock& ns, int32_t type, int t) {
    Line l = head("NU13", "no flushed left, ac=T, one commit");
    l.s("t").dec(type).s(" T=").dec(t).c(' ');
    for (int k = 0; k < 512; k++) {
        const PoolStats st = tr_read();
        if (st.avail_flushed + st.avail_cached == 0 || !ns.commit(0))
            break;
    }
    for (int k = 0; k < 512 && tr_read().avail_cached < t; k++)
        if (!ns.give_cached())
            break;
    const PoolStats b = tr_read();
    if (b.avail_flushed != 0 || b.avail_cached != t) {
        l.s("SKIP ");
        nu_stats4(l, b);
        l.end();
        return;
    }
    nu_stats4(l, b);
    ns.commit(type);
    l.s(" -> ").c(ns.last).c(' ');
    const PoolStats a = tr_read();
    nu_stats4(l, a);
    l.s(a.avail_flushed > 0 ? " converted" : " kept");
    l.end();
}

static void nu_threshold() {
    say("NU13 starting");
    const char* saved = g_trace;
    g_trace = nullptr;
    NuStock ns;
    if (ns.init()) {
        static const int t3[] = {22, 24, 26, 28, 30, 31, 32, 33, 34, 35};
        for (int t : t3)
            nu_threshold_one(ns, 3, t);
        static const int t10[] = {21, 26, 30, 35};
        for (int t : t10)
            nu_threshold_one(ns, 10, t);
    } else {
        say("NU13 SKIP reserve");
    }
    ns.release();
    g_trace = saved;
}

// NU15: a second type change on the same reserved block; the counter changes show in TR
static void nu_mtype_reserved_twice() {
    say("NU15 starting");
    Line l = head("NU15", "reserved block: t0 then t3 | t0 then t0");
    const uint64_t blk = 0x10000;
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0)
        return unk(l.s("SKIP")).end();
    uint8_t* R = (uint8_t*)rv;
    l.c(ncode(sceKernelMtypeprotect(R, blk, 0, 0x3)));
    l.c(ncode(sceKernelMtypeprotect(R, blk, 3, 0x3)));
    l.s(" | ").c(ncode(sceKernelMtypeprotect(R + blk, blk, 0, 0x3)));
    l.c(ncode(sceKernelMtypeprotect(R + blk, blk, 0, 0x3)));
    HF(sceKernelMunmap(rv, 0x200000));
    unk(l).end();
}

// NU14: mtypeprotect on reserved, uncommitted pool memory; the counter changes show in TR
static void nu_mtype_reserved() {
    say("NU14 starting");
    Line l = head("NU14", "mtypeprotect on reserved: t0 | t3 | t10 | t0 2blk | t0 half");
    const uint64_t blk = 0x10000;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 2 * blk, blk, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0)
        return unk(l.s("SKIP")).end();
    uint8_t* R = (uint8_t*)rv;
    l.c(ncode(sceKernelMtypeprotect(R, blk, 0, 0x3)));
    l.s(" | ").c(ncode(sceKernelMtypeprotect(R + blk, blk, 3, 0x3)));
    l.s(" | ").c(ncode(sceKernelMtypeprotect(R + 2 * blk, blk, 10, 0x1)));
    l.s(" | ").c(ncode(sceKernelMtypeprotect(R + 3 * blk, 2 * blk, 0, 0x3)));
    l.s(" | ");
    if (sceKernelMemoryPoolCommit(R + 5 * blk, blk, 3, 0x3, 0) == 0)
        l.c(ncode(sceKernelMtypeprotect(R + 5 * blk, 2 * blk, 0, 0x3)));
    else
        l.s("commit failed");
    HF(sceKernelMunmap(rv, 0x200000));
    unk(l).end();
}

static void run_nu() {
    say("== NU edge cases of every call (codes; page state = protection or u)");
    g_trace = "nu";
    nu_munmap();
    nu_mprotect();
    nu_mtypeprotect();
    nu_release();
    nu_pool();
    nu_file();
    nu_query();
    nu_protbits();
    nu_rounding();
    nu_poolorder();
    nu_fewblocks();
    nu_flushedout();
    nu_mtype_reserved();
    nu_mtype_reserved_twice();
    nu_threshold();
    g_trace = nullptr;
}

// ---- RV, NM, FL, BM, PB, PX, MS (after NU): functions the earlier sections never call ---------------

// RV: sceKernelReserveVirtualRange
__attribute__((noinline)) static int32_t rv_mk(void** out, size_t len, int32_t flags, size_t align) {
    return sceKernelReserveVirtualRange(out, len, flags, align);
}

static void rv_try(Line& l, void* hint, size_t len, int32_t flags, size_t align) {
    void* v = hint;
    const int32_t r = sceKernelReserveVirtualRange(&v, len, flags, align);
    l.c(ncode(r));
    if (r == 0) {
        if (hint)
            l.c(v == hint ? '=' : '!');
        // a zero-length success has nothing of its own to unmap
        if (len)
            HF(sceKernelMunmap(v, len));
    }
}

static void rv_prot(Line& l, const void* at) {
    void* s = 0;
    void* e = 0;
    int32_t p = 0;
    l.c(ncode(sceKernelQueryMemoryProtection((void*)at, &s, &e, &p))).c(':').hex((uint32_t)p);
}

static void run_rv() {
    say("== RV ReserveVirtualRange; ranges relative to the reservation");
    const size_t rsv = 0x200000;
    {
        say("RV1 starting");
        Line l = head("RV1", "reserve 2M: code | query | prot | name");
        void* v = 0;
        const int32_t r = rv_mk(&v, rsv, 0, 0);
        l.c(ncode(r));
        if (r == 0) {
            l.s(" | ");
            vq_field(l, (uint64_t)v, (uint64_t)v);
            l.s(" | ");
            rv_prot(l, v);
            vq_rel(l, (uint64_t)v, (uint64_t)&rv_mk);
            HF(sceKernelMunmap(v, rsv));
        }
        unk(l).end();
    }
    {
        say("RV2 starting");
        Line l = head("RV2", "len0|len1000|al6000|al8000|fl1|fixed|fixed+4000|fixed noovw");
        rv_try(l, 0, 0, 0, 0);
        l.c(' ');
        rv_try(l, 0, 0x1000, 0, 0);
        l.c(' ');
        rv_try(l, 0, rsv, 0, 0x6000);
        l.c(' ');
        rv_try(l, 0, rsv, 0, 0x8000);
        l.c(' ');
        rv_try(l, 0, rsv, 0x1, 0);
        l.c(' ');
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, rsv, 0, 0) == 0) {
            HF(sceKernelMunmap(a, rsv));
            rv_try(l, a, rsv, 0x10, 0);
            l.c(' ');
            rv_try(l, (uint8_t*)a + 0x4000, rsv, 0x10, 0);
        }
        l.c(' ');
        uint8_t* f = nu_flex2();
        if (f) {
            rv_try(l, f, 2 * PG, 0x90, 0);
            HF(sceKernelMunmap(f, 2 * PG));
        }
        unk(l).end();
    }
    int32_t rr = 0;
    {
        say("RV3 starting");
        Line l = head("RV3", "direct fixed in middle: code | before | it | after | unmap it | it");
        void* v = 0;
        const long pa = alloc(1, 3, &rr);
        if (pa >= 0 && sceKernelReserveVirtualRange(&v, rsv, 0, 0) == 0) {
            uint8_t* R = (uint8_t*)v;
            void* d = R + 0x10000;
            const int32_t r = sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG);
            l.c(ncode(r)).s(" | ");
            vq_field(l, (uint64_t)R, (uint64_t)R);
            l.s(" | ");
            vq_field(l, (uint64_t)R + 0x10000, (uint64_t)R);
            l.s(" | ");
            vq_field(l, (uint64_t)R + 0x14000, (uint64_t)R);
            if (r == 0) {
                l.s(" | ").c(ncode(sceKernelMunmap(R + 0x10000, PG))).s(" | ");
                vq_field(l, (uint64_t)R + 0x10000, (uint64_t)R);
            }
            HF(sceKernelMunmap(v, rsv));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("RV4 starting");
        Line l = head("RV4", "munmap first 16K: code | there | rest | mprotect | flex fixed");
        void* v = 0;
        if (sceKernelReserveVirtualRange(&v, rsv, 0, 0) == 0) {
            uint8_t* R = (uint8_t*)v;
            l.c(ncode(sceKernelMunmap(R, PG))).s(" | ");
            vq_field(l, (uint64_t)R, (uint64_t)R);
            l.s(" | ");
            vq_field(l, (uint64_t)R + PG, (uint64_t)R);
            l.s(" | ").c(ncode(sceKernelMprotect(R + PG, PG, 0x3))).c(' ');
            rv_prot(l, R + PG);
            void* fx = R + 2 * PG;
            const int32_t rf = sceKernelMapFlexibleMemory(&fx, PG, 0x3, 0x10);
            l.s(" | ").c(ncode(rf));
            if (rf == 0)
                l.c(fx == R + 2 * PG ? '=' : '!');
            HF(sceKernelMunmap(R + PG, rsv - PG));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
}

// NM: named mappings and SetVirtualRangeName. A name prints as its length and first 4 characters.
static void nm_show(Line& l, uint64_t at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery((void*)at, 0, vi, 0x48) != 0) {
        l.s("?");
        return;
    }
    int n = 0;
    while (n < 32 && vi[0x21 + n])
        n++;
    l.dec(n).c('"');
    for (int k = 0; k < n && k < 4; k++)
        l.c(vi[0x21 + k] >= 0x20 && vi[0x21 + k] < 0x7F ? (char)vi[0x21 + k] : '?');
    l.c('"');
}

static void run_nm() {
    say("== NM names: named mappings and SetVirtualRangeName (length\"first 4\")");
    char n31[32], n32[33];
    for (int k = 0; k < 31; k++)
        n31[k] = 'a';
    n31[31] = 0;
    for (int k = 0; k < 32; k++)
        n32[k] = 'b';
    n32[32] = 0;
    const char* names[] = {"abc", n31, n32, "", nullptr};
    int32_t rr = 0;
    {
        say("NM1 starting");
        Line l = head("NM1", "named direct: abc | 31 | 32 | empty | null");
        const long pa = alloc(1, 3, &rr);
        for (const char* nm : names) {
            void* m = 0;
            const int32_t r =
                pa >= 0 ? sceKernelMapNamedDirectMemory(&m, PG, 0x3, 0, pa, PG, nm) : -1;
            l.c(ncode(r));
            if (r == 0) {
                l.c(':');
                nm_show(l, (uint64_t)m);
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("NM2 starting");
        Line l = head("NM2", "named flexible: abc | 31 | 32 | empty | null");
        for (const char* nm : names) {
            void* m = 0;
            const int32_t r = sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, nm);
            l.c(ncode(r));
            if (r == 0) {
                l.c(':');
                nm_show(l, (uint64_t)m);
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        unk(l).end();
    }
    {
        say("NM3 starting");
        Line l = head("NM3", "set name: flex | half (both pages) | 32 | len0 | hole");
        uint8_t* f = nu_flex2();
        if (f) {
            l.c(ncode(sceKernelSetVirtualRangeName(f, 2 * PG, "nm3a"))).c(':');
            nm_show(l, (uint64_t)f);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(f, PG, "nm3b"))).c(':');
            nm_show(l, (uint64_t)f);
            l.c(',');
            nm_show(l, (uint64_t)f + PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(f, PG, n32))).c(':');
            nm_show(l, (uint64_t)f);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(f, 0, "nm3c"))).c(':');
            nm_show(l, (uint64_t)f);
            HF(sceKernelMunmap(f + PG, PG));
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(f + PG, PG, "nm3d")));
            HF(sceKernelMunmap(f, PG));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("NM4 starting");
        Line l = head("NM4", "set name: direct | pool reserved (it, next block)");
        const long pa = alloc(1, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
        if (va) {
            l.c(ncode(sceKernelSetVirtualRangeName(va, PG, "nm4a"))).c(':');
            nm_show(l, (uint64_t)va);
            HF(sceKernelMunmap(va, PG));
        }
        release_all(pa, 1);
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x10000, 0x10000, &px));
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(rv, 0x10000, "nm4b"))).c(':');
            nm_show(l, (uint64_t)rv);
            l.c(',');
            nm_show(l, (uint64_t)rv + 0x10000);
            HF(sceKernelMunmap(rv, 0x200000));
        }
        unk(l).end();
    }
}

// FL: flexible memory accounting and ReleaseFlexibleMemory
static void run_fl() {
    say("== FL flexible memory: available size, ReleaseFlexibleMemory");
    {
        say("FL1 starting");
        Line l = head("FL1", "avail: -map64K | +unmap | release 16K of 32K: code, avail, pages");
        size_t a0 = 0, a1 = 0, a2 = 0;
        HF(sceKernelAvailableFlexibleMemorySize(&a0));
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, 0x10000, 0x3, 0) == 0) {
            HF(sceKernelAvailableFlexibleMemorySize(&a1));
            HF(sceKernelMunmap(m, 0x10000));
            HF(sceKernelAvailableFlexibleMemorySize(&a2));
            l.hex((uint64_t)(a0 - a1)).s(" | ").hex((uint64_t)(a2 - a1));
        }
        uint8_t* f = nu_flex2();
        if (f) {
            size_t b0 = 0, b1 = 0;
            HF(sceKernelAvailableFlexibleMemorySize(&b0));
            l.s(" | ").c(ncode(sceKernelReleaseFlexibleMemory(f, PG)));
            HF(sceKernelAvailableFlexibleMemorySize(&b1));
            l.s(" +").hex((uint64_t)(b1 - b0)).c(' ');
            nu_page(l, f);
            l.c(',');
            nu_page(l, f + PG);
            HF(sceKernelMunmap(f, 2 * PG));
        }
        unk(l).end();
    }
    {
        say("FL2 starting");
        Line l = head("FL2", "release: direct | hole | len0 | +1000");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
        if (va) {
            l.c(ncode(sceKernelReleaseFlexibleMemory(va, PG)));
            HF(sceKernelMunmap(va, PG));
        }
        release_all(pa, 1);
        uint8_t* f = nu_flex2();
        if (f) {
            HF(sceKernelMunmap(f + PG, PG));
            l.s(" | ").c(ncode(sceKernelReleaseFlexibleMemory(f + PG, PG)));
            l.s(" | ").c(ncode(sceKernelReleaseFlexibleMemory(f, 0)));
            l.s(" | ").c(ncode(sceKernelReleaseFlexibleMemory(f + 0x1000, PG))).c(':');
            nu_page(l, f);
            HF(sceKernelMunmap(f, PG));
        }
        unk(l).end();
    }
}

// BM: sceKernelBatchMap / BatchMap2 (entry layout as shadPS4 defines it)
struct BmEntry {
    void* start;
    uint64_t offset;
    uint64_t length;
    char protection;
    char type;
    int16_t reserved;
    int32_t operation;
};

static void run_bm() {
    say("== BM BatchMap: code, entries processed, state after");
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    void* v = 0;
    if (pa < 0 || sceKernelReserveVirtualRange(&v, 0x200000, 0, 0) != 0) {
        say("BM   SKIP");
        release_all(pa, 1);
        return;
    }
    uint8_t* R = (uint8_t*)v;
    {
        say("BM1 starting");
        Line l = head("BM1", "map direct, protect r, typeprotect 3, unmap: code n | state");
        BmEntry e[4] = {{R, (uint64_t)pa, PG, 0x3, 0, 0, 0},
                        {R, 0, PG, 0x1, 0, 0, 2},
                        {R, 0, PG, 0x3, 3, 0, 4},
                        {R, 0, PG, 0, 0, 0, 1}};
        int32_t n = -1;
        l.c(ncode(sceKernelBatchMap(e, 4, &n))).c(' ').dec(n).s(" | ");
        rv_prot(l, R);
        unk(l).end();
    }
    {
        say("BM3 starting");
        Line l = head("BM3", "map flexible op | BatchMap2 flags 0, flags 10: code n");
        BmEntry ef[2] = {{R, 0, PG, 0x3, 0, 0, 3}, {R, 0, PG, 0, 0, 0, 1}};
        int32_t n = -1;
        l.c(ncode(sceKernelBatchMap(ef, 2, &n))).c(' ').dec(n);
        BmEntry e2[2] = {{R, (uint64_t)pa, PG, 0x3, 0, 0, 0}, {R, 0, PG, 0, 0, 0, 1}};
        n = -1;
        l.s(" | ").c(ncode(sceKernelBatchMap2(e2, 2, &n, 0))).c(' ').dec(n);
        n = -1;
        l.s(" | ").c(ncode(sceKernelBatchMap2(e2, 2, &n, 0x10))).c(' ').dec(n);
        HF(sceKernelMunmap(R, PG));
        unk(l).end();
    }
    HF(sceKernelMunmap(v, 0x200000));
    release_all(pa, 1);
}

// PB: sceKernelMemoryPoolBatch (entry layout as shadPS4 defines it)
struct PbEntry {
    uint32_t opcode;
    uint32_t flags;
    void* addr;    // dest_addr for move
    uint64_t len;  // src_addr for move
    uint64_t rest; // prot (byte 0), type (byte 1); len for move
};

static PbEntry pb(uint32_t op, void* a, uint64_t len, uint8_t prot, uint8_t type) {
    PbEntry e;
    my_memset(&e, 0, sizeof(e));
    e.opcode = op;
    e.addr = a;
    e.len = len;
    e.rest = (uint64_t)prot | ((uint64_t)type << 8);
    return e;
}

static void run_pb() {
    say("== PB MemoryPoolBatch: code, entries processed, counters before -> after");
    const uint64_t blk = 0x10000;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 4 * blk, blk, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0) {
        say("PB   SKIP");
        return;
    }
    uint8_t* R = (uint8_t*)rv;
    {
        say("PB1 starting");
        Line l = head("PB1", "commit, protect r, typeprotect 3, decommit");
        PbEntry e[4] = {pb(1, R, blk, 0x3, 0), pb(3, R, blk, 0x1, 0), pb(4, R, blk, 0x3, 3),
                        pb(2, R, blk, 0, 0)};
        int32_t n = -1;
        const PoolStats b = tr_read();
        l.c(ncode(sceKernelMemoryPoolBatch(e, 4, &n, 0))).c(' ').dec(n).c(' ');
        nu_stats4(l, b);
        l.s(" -> ");
        nu_stats4(l, tr_read());
        unk(l).end();
    }
    {
        say("PB2 starting");
        Line l = head("PB2", "commit, opcode 9, decommit: code n | state");
        PbEntry e[3] = {pb(1, R, blk, 0x3, 0), pb(9, R, blk, 0, 0), pb(2, R, blk, 0, 0)};
        int32_t n = -1;
        l.c(ncode(sceKernelMemoryPoolBatch(e, 3, &n, 0))).c(' ').dec(n).s(" | ");
        rv_prot(l, R);
        HF(sceKernelMemoryPoolDecommit(R, blk, 0));
        unk(l).end();
    }
    HF(sceKernelMunmap(rv, 0x200000));
}

// ---- coverage batch 4 (analysis/COVERAGE.md): pool argument checks and moves --------------------
static void run_cov4() {
    say("== coverage batch 4: MemoryPoolExpand/Reserve/Decommit/Batch arguments, moves");
    const uint64_t blk = 0x10000;
    {
        // PE1: expand with start -10000 | end <= start | len 0 | len 4000 | align 4000 (null out: PE2)
        Line l = head("PE1", "expand: start<0 | end<=start | len0 | len4000 | al4000");
        uint64_t p = 0;
        // the address returned when the PS4 accepts (round 118: start -10000 and len 0 are ok)
        // and whether the pool grew: d = change of the available blocks (round 125)
        auto ex = [&](uint64_t s0, uint64_t e0, uint64_t len, uint64_t al, uint64_t* out) {
            if (out)
                *out = 0xDEAD0000ull;
            const PoolStats b = tr_read();
            const int32_t r = sceKernelMemoryPoolExpand(s0, e0, len, al, out);
            const PoolStats a = tr_read();
            l.c(code(r));
            if (r == 0 && out)
                l.c(':').hex(*out);
            l.s(" d=").dec((a.avail_flushed + a.avail_cached) - (b.avail_flushed + b.avail_cached));
            l.c(' ');
        };
        ex((uint64_t)-0x10000LL, g_dmem, blk, blk, &p);
        ex(g_dmem, g_dmem, blk, blk, &p);
        ex(0, g_dmem, 0, blk, &p);
        ex(0, g_dmem, 0x4000, blk, &p);
        ex(0, g_dmem, blk, 0x4000, &p);
        l.end();
    }
    {
        // PR1: reserve len 0
        Line l = head("PR1", "pool reserve len 0");
        void* r = 0;
        l.c(code(sceKernelMemoryPoolReserve(0, 0, 0, 0, &r))).end();
    }
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 4 * blk, blk, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0) {
        say("PD1  SKIP reserve");
        return;
    }
    uint8_t* R = (uint8_t*)rv;
    void* f = 0;
    HF(sceKernelMapFlexibleMemory(&f, PG, 0x3, 0));
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    void* d = 0;
    if (pa >= 0)
        HF(sceKernelMapDirectMemory(&d, PG, 0x3, 0, pa, PG));
    {
        // PD1: decommit len 4000 of a committed block | flexible memory | direct memory
        Line l = head("PD1", "decommit: len 4000 | flexible | direct");
        if (sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0) == 0) {
            l.c(code(sceKernelMemoryPoolDecommit(R, 0x4000, 0)));
            HF(sceKernelMemoryPoolDecommit(R, blk, 0));
        } else {
            l.c('-');
        }
        l.s(" | ").c(f ? code(sceKernelMemoryPoolDecommit(f, PG, 0)) : '-');
        l.s(" | ").c(d ? code(sceKernelMemoryPoolDecommit(d, PG, 0)) : '-');
        l.end();
    }
    {
        // PB9: moves that cannot be done, one entry each. Block 0 committed (source), block 1
        // reserved (destination), block 2 committed; src / dest: unmapped VA, flexible memory,
        // reserved pool memory, committed pool memory.
        Line l = head("PB9", "move src unmapped|flex|reserved, dest unmapped|committed|flex: code n");
        const bool c0 = sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0) == 0;
        const bool c2 = sceKernelMemoryPoolCommit(R + 2 * blk, blk, 0, 0x3, 0) == 0;
        void* hole = 0;
        if (sceKernelReserveVirtualRange(&hole, PG, 0, 0) == 0)
            HF(sceKernelMunmap(hole, PG));
        auto mv = [&](void* dest, void* src) {
            PbEntry e;
            my_memset(&e, 0, sizeof(e));
            e.opcode = 5;
            e.addr = dest;
            e.len = (uint64_t)src;
            e.rest = blk;
            int32_t n = -1;
            l.c(code(sceKernelMemoryPoolBatch(&e, 1, &n, 0))).dec(n).c(' ');
        };
        if (!c0 || !c2 || !hole || !f) {
            l.s("SKIP setup");
        } else {
            mv(R + blk, hole);
            mv(R + blk, f);
            mv(R + 3 * blk, R + blk);
            l.s("| ");
            mv(hole, R);
            mv(R + 2 * blk, R);
            mv(f, R);
        }
        l.end();
    }
    {
        // PB6: move to a destination 4000 into a reserved block (null processed count: PB7)
        Line l = head("PB6", "batch: move to dest +4000");
        PbEntry e;
        my_memset(&e, 0, sizeof(e));
        e.opcode = 5;
        e.addr = R + 4 * blk + 0x4000;
        e.len = (uint64_t)R;
        e.rest = blk;
        int32_t n = -1;
        l.c(code(sceKernelMemoryPoolBatch(&e, 1, &n, 0))).dec(n);
        l.end();
    }
    HF(sceKernelMunmap(R, 0x200000));
    if (f)
        HF(sceKernelMunmap(f, PG));
    if (d)
        HF(sceKernelMunmap(d, PG));
    release_all(pa, 1);
}

// PX: the POSIX variants; failures print -1 and errno
static uint64_t g_px1_ret = 0;
__attribute__((noinline)) static void* px_mk() {
    g_px1_ret = (uint64_t)__builtin_return_address(0);
    return mmap(0, 0x4000, 0x3, 0x1002, -1, 0);
}

static void px_ret(Line& l, long r) {
    if (r == -1)
        l.s("-1/").hex((uint32_t)*__error());
    else
        l.hex((uint64_t)r);
}

static void run_px() {
    say("== PX POSIX mmap, munmap, mprotect, msync, mlock, munlock: result or -1/errno");
    {
        say("PX1 starting");
        // site: C the name is the return address of the mmap call (inside px_mk), P the return
        // address of px_mk itself (the function that called mmap), as PX3
        Line l = head("PX1", "mmap anon: result, name rel site | munmap");
        void* m = px_mk();
        if (m == (void*)-1) {
            px_ret(l, -1);
        } else {
            l.s("ok");
            vq_rel(l, (uint64_t)m, (uint64_t)&px_mk, g_px1_ret);
            l.s(" | ");
            px_ret(l, munmap(m, 0x4000));
        }
        l.end();
    }
    {
        say("PX2 starting");
        Line l = head("PX2", "munmap len0 | mprotect hole | msync | msync hole | mlock | munlock");
        uint8_t* f = nu_flex2();
        if (f) {
            px_ret(l, munmap(f, 0));
            HF(sceKernelMunmap(f + PG, PG));
            l.s(" | ");
            px_ret(l, mprotect(f + PG, PG, 0x1));
            l.s(" | ");
            px_ret(l, msync(f, PG, 0));
            l.s(" | ");
            px_ret(l, msync(f + PG, PG, 0));
            l.s(" | ");
            px_ret(l, mlock(f, PG));
            l.s(" | ");
            px_ret(l, munlock(f, PG));
            HF(sceKernelMunmap(f, PG));
        } else {
            l.s("SKIP");
        }
        l.end();
    }
}

// MS: MapDirectMemory2, AllocateMainDirectMemory, IsStack, Mlock/Munlock, GetPrtAperture
static void run_ms() {
    say("== MS MapDirectMemory2, AllocateMainDirectMemory, IsStack, Mlock, PRT apertures");
    int32_t rr = 0;
    {
        say("MS1 starting");
        Line l = head("MS1", "MapDirectMemory2 type 3 on type 0: code | type | vq type");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        const int32_t r = pa >= 0 ? sceKernelMapDirectMemory2(&m, PG, 3, 0x3, 0, pa, PG) : -1;
        l.c(ncode(r));
        if (r == 0) {
            int32_t t = -1;
            long s = 0, e = 0;
            l.s(" | ").c(ncode(sceKernelGetDirectMemoryType(pa, &t, &s, &e))).c(':').dec(t);
            l.s(" | ").dec(nu_vtype((uint64_t)m));
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("MS2 starting");
        Line l = head("MS2", "AllocateMainDirectMemory 16K: code, then release");
        long pa = -1;
        const int32_t r = sceKernelAllocateMainDirectMemory(PG, PG, 0, &pa);
        l.c(ncode(r));
        if (r == 0)
            l.c(ncode(sceKernelReleaseDirectMemory(pa, PG)));
        unk(l).end();
    }
    {
        say("MS3 starting");
        Line l = head("MS3", "IsStack: local var (code, inside) | flexible");
        volatile int local = 0;
        void* s = 0;
        void* e = 0;
        const int32_t r = sceKernelIsStack((void*)&local, &s, &e);
        l.c(ncode(r)).c(' ').c(r == 0 && s <= (void*)&local && (void*)&local < e ? 'y' : 'n');
        uint8_t* f = nu_flex2();
        if (f) {
            s = e = 0;
            l.s(" | ").c(ncode(sceKernelIsStack(f, &s, &e))).c(' ').c(s ? 'y' : 'n');
            HF(sceKernelMunmap(f, 2 * PG));
        }
        unk(l).end();
    }
    {
        say("MS4 starting");
        Line l = head("MS4", "Mlock, Munlock: mapping | hole");
        uint8_t* f = nu_flex2();
        if (f) {
            l.c(ncode(sceKernelMlock(f, PG))).c(ncode(sceKernelMunlock(f, PG)));
            HF(sceKernelMunmap(f + PG, PG));
            l.s(" | ").c(ncode(sceKernelMlock(f + PG, PG))).c(ncode(sceKernelMunlock(f + PG, PG)));
            HF(sceKernelMunmap(f, PG));
        }
        unk(l).end();
    }
    {
        say("MS5 starting");
        Line l = head("MS5", "GetPrtAperture 0..2: code size");
        for (int32_t id = 0; id < 3; id++) {
            void* a = 0;
            size_t sz = 0;
            l.c(ncode(sceKernelGetPrtAperture(id, &a, &sz))).c(':').hex((uint64_t)sz).c(' ');
        }
        unk(l).end();
    }
}

// ---- PG, RV5, FL3, PX3 (after MS): follow-ups to RV/FL/PX/EX ---------------------------------------

// PX3: POSIX mmap called from a function that records its own return address; name - that = 0 if the
// name is the return address read through the frame pointer of the function that called mmap
static uint64_t g_px3_ret = 0;
__attribute__((noinline)) static void* px3_mk() {
    g_px3_ret = (uint64_t)__builtin_return_address(0);
    return mmap(0, 0x4000, 0x3, 0x1002, -1, 0);
}

static void run_followups() {
    say("== PG pool protection read back, RV5 reserve flags, FL3 touched flexible pages, PX3");
    {
        say("PG1 starting");
        Line l = head("PG1", "pool: commit 1 | commit 3 | mprotect 1 | 13 | 30");
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x20000, 0x10000, &px));
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            uint8_t* R = (uint8_t*)rv;
            l.c(ncode(sceKernelMemoryPoolCommit(R, 0x10000, 0, 0x1, 0))).c(' ');
            rv_prot(l, R);
            l.s(" | ").c(ncode(sceKernelMemoryPoolCommit(R + 0x10000, 0x10000, 0, 0x3, 0))).c(' ');
            rv_prot(l, R + 0x10000);
            static const int32_t prots[] = {0x1, 0x13, 0x30};
            for (int32_t p : prots) {
                l.s(" | ").c(ncode(sceKernelMprotect(R + 0x10000, 0x10000, p))).c(' ');
                rv_prot(l, R + 0x10000);
            }
            HF(sceKernelMunmap(rv, 0x200000));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("PG3 starting");
        Line l = head("PG3", "pool vq: commit 1 | commit 3, mprotect 1 (no writes)");
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x20000, 0x10000, &px));
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            uint8_t* R = (uint8_t*)rv;
            if (sceKernelMemoryPoolCommit(R, 0x10000, 0, 0x1, 0) == 0)
                vq_field(l, (uint64_t)R, (uint64_t)R);
            l.s(" | ");
            if (sceKernelMemoryPoolCommit(R + 0x10000, 0x10000, 0, 0x3, 0) == 0 &&
                sceKernelMprotect(R + 0x10000, 0x10000, 0x1) == 0)
                vq_field(l, (uint64_t)R + 0x10000, (uint64_t)R);
            HF(sceKernelMunmap(rv, 0x200000));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("RV5 starting");
        Line l = head("RV5", "reserve flags: 2 4 8 20 40 100 400 1000 2000");
        static const int32_t fl[] = {0x2, 0x4, 0x8, 0x20, 0x40, 0x100, 0x400, 0x1000, 0x2000};
        for (int32_t f : fl) {
            rv_try(l, 0, 0x200000, f, 0);
            l.c(' ');
        }
        unk(l).end();
    }
    {
        say("RV6 starting");
        Line l = head("RV6", "reserve flags: 800 4000 8000 10000 20000 40000 80000 100000 200000 400000");
        static const int32_t fl[] = {0x800,   0x4000,  0x8000,   0x10000,  0x20000,
                                     0x40000, 0x80000, 0x100000, 0x200000, 0x400000};
        for (int32_t f : fl) {
            rv_try(l, 0, 0x200000, f, 0);
            l.c(' ');
        }
        unk(l).end();
    }
    {
        say("NU16 starting");
        Line l = head("NU16", "mprotect 1|bit read back: 800 1000 2000 4000 10000");
        uint8_t* f = nu_flex2();
        if (f) {
            static const int32_t bits[] = {0x800, 0x1000, 0x2000, 0x4000, 0x10000};
            for (int32_t b : bits) {
                HF(sceKernelMprotect(f, PG, 0x3));
                l.c(ncode(sceKernelMprotect(f, PG, 0x1 | b))).c(':');
                nu_page(l, f);
                l.c(' ');
            }
            HF(sceKernelMunmap(f, 2 * PG));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("FL3 starting");
        Line l = head("FL3", "64K flexible touched: avail -map, -touch | release 16K: avail, value");
        size_t a0 = 0, a1 = 0, a2 = 0, a3 = 0;
        HF(sceKernelAvailableFlexibleMemorySize(&a0));
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, 0x10000, 0x3, 0) == 0) {
            HF(sceKernelAvailableFlexibleMemorySize(&a1));
            for (int k = 0; k < 4; k++)
                *(volatile uint32_t*)((uint8_t*)m + k * PG) = 0xABCD0000u + k;
            HF(sceKernelAvailableFlexibleMemorySize(&a2));
            l.hex((uint64_t)(a0 - a1)).s(" ").hex((uint64_t)(a1 - a2));
            l.s(" | ").c(ncode(sceKernelReleaseFlexibleMemory(m, PG)));
            HF(sceKernelAvailableFlexibleMemorySize(&a3));
            l.s(" +").hex((uint64_t)(a3 - a2)).c(' ');
            void* s = 0;
            void* e = 0;
            int32_t p = 0;
            if (sceKernelQueryMemoryProtection(m, &s, &e, &p) == 0 && (p & 0x1))
                l.hex(*(volatile uint32_t*)m);
            else
                l.s("unreadable");
            HF(sceKernelMunmap(m, 0x10000));
        }
        unk(l).end();
    }
    {
        say("VQ9 starting");
        Line l = head("VQ9", "fixed dmem at: occ map | vq0 | vq1 | qprot");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        void* a0 = 0;
        const bool have_low = sceKernelReserveVirtualRange(&a0, PG, 0, 0) == 0;
        if (have_low)
            HF(sceKernelMunmap(a0, PG));
        const uint64_t at[] = {have_low ? (uint64_t)a0 : 0, 0x7EEC00000ull, 0x7EF000000ull,
                               0x880000000ull, 0x900000000ull, 0x1000000000ull, 0x3F00000000ull};
        for (uint64_t x : at) {
            if (!x || pa < 0)
                continue;
            void* m = (void*)x;
            // the first address is where a search placed a page (layout): "search"; before each,
            // what is visible there (occ)
            const char pre = occ(x, PG);
            const int32_t r = sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG);
            if (have_low && x == (uint64_t)a0) {
                l.s("search:");
                l.lay().s("search=").hex(x).beh();
            } else {
                l.hex(x >> 20).s("M:");
            }
            l.c('@').c(pre).c(ncode(r));
            if (r == 0) {
                unsigned char vi[0x60];
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
                l.c(ncode(sceKernelVirtualQuery(m, 1, vi, 0x48)));
                void* s0 = 0;
                void* e0 = 0;
                int32_t p = 0;
                l.c(ncode(sceKernelQueryMemoryProtection(m, &s0, &e0, &p)));
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("FL4 starting");
        // the sizes are layout (what the system uses of the budget); behaviour is the change
        Line l = head("FL4", "avail flexible: code | change by 16M map + touch | after unmap = before");
        size_t a0 = 0, a1 = 0, a2 = 0;
        l.c(ncode(sceKernelAvailableFlexibleMemorySize(&a0)));
        l.lay().s("before=").hex((uint64_t)a0).beh();
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, 0x1000000, 0x3, 0) == 0) {
            *(volatile uint32_t*)m = 1;
            HF(sceKernelAvailableFlexibleMemorySize(&a1));
            l.s(" | ").shex((long long)a1 - (long long)a0);
            HF(sceKernelMunmap(m, 0x1000000));
            HF(sceKernelAvailableFlexibleMemorySize(&a2));
            l.s(" | ").c(a2 == a0 ? '=' : '!');
            l.lay().s(" after map=").hex((uint64_t)a1).s(" after unmap=").hex((uint64_t)a2).beh();
        } else {
            l.s(" | map failed");
        }
        unk(l).end();
    }
    {
        say("VQ10 starting");
        Line l = head("VQ10", "addr(M): map | vq0 vq1 mapped | vq0 vq1 free");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        const uint64_t at[] = {0x7F0000000ull, 0x8C0000000ull, 0x8F0000000ull, 0x900000000ull,
                               0x940000000ull, 0x980000000ull, 0xA00000000ull, 0xC00000000ull,
                               0xF00000000ull, 0xFC0000000ull, 0x1000000000ull,
                               0x8000000000ull, 0x10000000000ull};
        for (uint64_t x : at) {
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            l.hex(x >> 20).s("M:");
            void* m = (void*)x;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
            l.c(ncode(r));
            if (r == 0) {
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
                l.c(ncode(sceKernelVirtualQuery(m, 1, vi, 0x48)));
                HF(sceKernelMunmap(m, PG));
            } else {
                l.s("--");
            }
            // the same address with nothing mapped there
            out_prefill(vi, sizeof(vi));
            l.c(ncode(sceKernelVirtualQuery((void*)x, 0, vi, 0x48)));
            l.c(ncode(sceKernelVirtualQuery((void*)x, 1, vi, 0x48)));
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("FL5 starting");
        Line l = head("FL5", "avail drop: 64K 1M 2M 2M+16K 4M 4M+16K (hex)");
        static const uint64_t sizes[] = {0x10000, 0x100000, 0x200000, 0x204000, 0x400000, 0x404000};
        for (uint64_t sz : sizes) {
            size_t a0 = 0, a1 = 0;
            HF(sceKernelAvailableFlexibleMemorySize(&a0));
            void* m = 0;
            if (sceKernelMapFlexibleMemory(&m, sz, 0x3, 0) == 0) {
                *(volatile uint32_t*)m = 1;
                HF(sceKernelAvailableFlexibleMemorySize(&a1));
                l.hex((uint64_t)(a0 - a1));
                HF(sceKernelMunmap(m, sz));
            } else {
                l.s("x");
            }
            l.c(' ');
        }
        unk(l).end();
    }
    {
        say("VQ11 starting");
        Line l = head("VQ11", "fixed dmem, vq0 when mapped: FC00 FD00 FE00 FF00 FF80 FFC0 FFF0 FFFFC (x1M) 10000");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        const uint64_t at[] = {0xFC0000000ull, 0xFD0000000ull, 0xFE0000000ull, 0xFF0000000ull,
                               0xFF8000000ull, 0xFFC000000ull, 0xFFF000000ull, 0xFFFFFC000ull,
                               0x1000000000ull};
        for (uint64_t x : at) {
            void* m = (void*)x;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
            l.c(ncode(r));
            if (r == 0) {
                unsigned char vi[0x60];
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("VQ12 starting");
        Line l = head("VQ12", "fixed dmem, map+vq0: FD40 FD80 FDC0 FDF0 FDFF FE00 FE80 FEFF FF00 (x1M)");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        const uint64_t at[] = {0xFD4000000ull, 0xFD8000000ull, 0xFDC000000ull,
                               0xFDF000000ull, 0xFDFFFC000ull, 0xFE0000000ull,
                               0xFE8000000ull, 0xFEFFFC000ull, 0xFF0000000ull};
        for (uint64_t x : at) {
            void* m = (void*)x;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
            l.c(ncode(r));
            if (r == 0) {
                unsigned char vi[0x60];
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("VQ13 starting");
        Line l = head("VQ13", "fixed dmem, map+vq0: 7EF04 7EF40 7EF80 7EFC0 7EFFC 7F000 (x64K)");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        const uint64_t at[] = {0x7EF004000ull, 0x7EF400000ull, 0x7EF800000ull,
                               0x7EFC00000ull, 0x7EFFFC000ull, 0x7F0000000ull};
        for (uint64_t x : at) {
            void* m = (void*)x;
            const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
            l.c(ncode(r));
            if (r == 0) {
                unsigned char vi[0x60];
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        // what sits in 0x7F0000000-0xFF0000000, where VirtualQuery refuses even our own mappings:
        // every module's first segment, the main thread's TLS (errno), a stack variable, our code,
        // and the GnmDriver area at 0xFE0000000; each as address:vq-code
        say("VQ14 starting");
        // Round 128: the line has the VirtualQuery code of each and, for the modules, how many are
        // listed and how many of them VirtualQuery reports; names and addresses are in the notes.
        Line l = head("VQ14", "modules listed/visible, TLS, stack, our code, FE0000000: vq code");
        auto vq_at = [&](const void* a) {
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            const char c = ncode(sceKernelVirtualQuery((void*)a, 0, vi, 0x48));
            l.c(c).c(' ');
            l.lay().hex((uint64_t)a).c(':').c(c).c(' ').beh();
            return c;
        };
        static int32_t handles[64];
        size_t n = 0;
        const int32_t r = sceKernelGetModuleList(handles, 64, &n);
        int visible = 0;
        for (size_t i = 0; r == 0 && i < n && i < 64; i++) {
            static DtModuleInfo info;
            my_memset(&info, 0, sizeof(info));
            info.size = sizeof(info);
            if (sceKernelGetModuleInfo(handles[i], &info) != 0 || info.segment_count == 0) {
                l.lay().s("? ").beh();
                continue;
            }
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            const int32_t rq = sceKernelVirtualQuery(info.segment[0].address, 0, vi, 0x48);
            visible += rq == 0;
            l.lay();
            for (int k = 0; k < 24 && info.name[k]; k++)
                l.c(info.name[k]);
            l.c('=').hex((uint64_t)info.segment[0].address).c(':').c(ncode(rq)).c(' ').beh();
        }
        l.s("list ").c(ncode(r)).s(" n=").dec((long long)n).s(" visible=").dec(visible);
        l.lay().s("| ").beh();
        int stack_var = 0;
        l.s(" | tls=");
        vq_at(__error());
        l.s("stack=");
        vq_at(&stack_var);
        l.s("code=");
        vq_at((const void*)&run_followups);
        l.s("gnm=");
        vq_at((const void*)0xFE0000000ull);
        unk(l).end();
    }
    {
        // VirtualQuery with flag 1 (the next mapping) from just below 0x7F0000000, where the next
        // mapping lies inside the refused range: a) a system module, b) our own page at 0x7F0000000
        say("VQ15 starting");
        Line l = head("VQ15", "vq1 from 7EFFFC000: vq0 there | a) next=module | b) own page at 7F0000000");
        auto vq1 = [&](uint64_t at) {
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            const int32_t r = sceKernelVirtualQuery((void*)at, 1, vi, 0x48);
            l.c(ncode(r));
            if (r == 0) {
                uint64_t st = 0;
                for (int k = 7; k >= 0; k--)
                    st = (st << 8) | vi[k];
                l.c(':');
                where(l, "next", st, 0);
            }
        };
        unsigned char v0[0x60];
        out_prefill(v0, sizeof(v0));
        l.c(ncode(sceKernelVirtualQuery((void*)0x7EFFFC000ull, 0, v0, 0x48))).s(" | ");
        vq1(0x7EFFFC000ull);
        l.s(" | ");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        void* m = (void*)0x7F0000000ull;
        const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
        l.c(ncode(r)).c(' ');
        if (r == 0) {
            vq1(0x7EFFFC000ull);
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("FL6 starting");
        Line l = head("FL6", "avail drop: 16 maps of 64K | one 1M | 17 maps of 64K");
        static void* maps[17];
        size_t a0 = 0, a1 = 0;
        static const int counts[] = {16, 0, 17};
        for (int n : counts) {
            HF(sceKernelAvailableFlexibleMemorySize(&a0));
            int made = 0;
            void* one = 0;
            if (n == 0) {
                made = okc(sceKernelMapFlexibleMemory(&one, 0x100000, 0x3, 0));
            } else {
                for (int i = 0; i < n; i++)
                    made += okc(sceKernelMapFlexibleMemory(&maps[i], 0x10000, 0x3, 0));
            }
            HF(sceKernelAvailableFlexibleMemorySize(&a1));
            l.dec(made).c(':').hex((uint64_t)(a0 - a1)).c(' ');
            if (n == 0) {
                if (one)
                    HF(sceKernelMunmap(one, 0x100000));
            } else {
                for (int i = 0; i < n; i++)
                    if (maps[i])
                        HF(sceKernelMunmap(maps[i], 0x10000));
            }
            for (int i = 0; i < 17; i++)
                maps[i] = 0;
        }
        unk(l).end();
    }
    {
        say("PX3 starting");
        // rel is against px3_mk, the function calling mmap (until round 127 against its return
        // address); site C: the name is the mmap call's return address, P: px3_mk's own
        Line l = head("PX3", "POSIX mmap name: rel to the function calling mmap, site");
        void* m = px3_mk();
        if (m == (void*)-1) {
            px_ret(l, -1);
        } else {
            l.s("ok");
            vq_rel(l, (uint64_t)m, (uint64_t)&px3_mk, g_px3_ret);
            munmap(m, 0x4000);
        }
        l.end();
    }
}

// ---- RG: the dmem_regprig homebrew, step by step, with every result read back. The JIT stub (the
//      homebrew's "call [rip+1]; ret; <function pointer>") runs only if execute reads back. ------------
static volatile int g_rg_called = 0;
__attribute__((noinline)) static void rg_target() {
    g_rg_called = 1;
}

struct __attribute__((packed)) RgCall {
    uint16_t callq; // FF 15
    uint32_t offset;
    uint8_t ret; // C3
    void* ptr;
};

static void rg_jit(Line& l, uint8_t* m) {
    const int32_t p = sb_read_prot(m);
    l.s(" prot=").hex((uint32_t)p);
    if (p < 0 || (p & 0x4) == 0 || (p & 0x2) == 0) {
        l.s(" no-run");
        return;
    }
    RgCall c;
    c.callq = 0x15FF;
    c.offset = 0x01;
    c.ret = 0xC3;
    c.ptr = (void*)&rg_target;
    const uint8_t* src = (const uint8_t*)&c;
    for (unsigned k = 0; k < sizeof(c); k++)
        m[k] = src[k];
    Line run = head("RG", "running the homebrew's call stub");
    run.end();
    g_rg_called = 0;
    ((void (*)())m)();
    l.s(" called=").dec(g_rg_called);
}

static void run_rg() {
    say("== RG dmem_regprig: alloc WB_ONION, map RW+GPU RW, mprotect +exec, query, JIT stub");
    int32_t rr = 0;
    {
        say("RG1 starting");
        Line l = head("RG1", "sceKernelMprotect 0x37: code | vq | stub");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x33, 0, pa, PG) == 0) {
            l.c(ncode(sceKernelMprotect(m, PG, 0x37))).s(" | ");
            vq_field(l, (uint64_t)m, (uint64_t)m);
            l.s(" |");
            rg_jit(l, (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("RG2 starting");
        Line l = head("RG2", "POSIX mprotect 0x37 (the commented-out path): ret | stub");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x33, 0, pa, PG) == 0) {
            px_ret(l, mprotect(m, PG, 0x37));
            l.s(" |");
            rg_jit(l, (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        l.end();
    }
    {
        say("RG3 starting");
        Line l = head("RG3", "the same on flexible memory: code | vq | stub");
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, PG, 0x33, 0) == 0) {
            l.c(ncode(sceKernelMprotect(m, PG, 0x37))).s(" | ");
            vq_field(l, (uint64_t)m, (uint64_t)m);
            l.s(" |");
            rg_jit(l, (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
}

// BM2 and PB3 run after EX, last of all: shadPS4 stops on an unknown BatchMap operation and on the
// MemoryPoolBatch move, which it does not implement.
static void run_last() {
    say("== BM2, PB3 (last)");
    int32_t rr = 0;
    {
        const long pa = alloc(1, 3, &rr);
        void* v = 0;
        if (pa >= 0 && sceKernelReserveVirtualRange(&v, 0x200000, 0, 0) == 0) {
            uint8_t* R = (uint8_t*)v;
        {
            say("BM2 starting");
            Line l = head("BM2", "map direct, op 7, unmap: code n | state");
            BmEntry e[3] = {{R, (uint64_t)pa, PG, 0x3, 0, 0, 0}, {R, 0, PG, 0, 0, 0, 7}, {R, 0, PG, 0, 0, 0, 1}};
            int32_t n = -1;
            l.c(ncode(sceKernelBatchMap(e, 3, &n))).c(' ').dec(n).s(" | ");
            rv_prot(l, R);
            HF(sceKernelMunmap(R, PG));
            unk(l).end();
        }
            HF(sceKernelMunmap(v, 0x200000));
        }
        release_all(pa, 1);
    }
    {
        const uint64_t blk = 0x10000;
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 2 * blk, blk, &px));
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            uint8_t* R = (uint8_t*)rv;
        {
            say("PB3 starting");
            Line l = head("PB3", "move committed block: code n | dest prot, value | src prot");
            if (sceKernelMemoryPoolCommit(R, blk, 0, 0x3, 0) == 0) {
                *(volatile uint32_t*)R = 0x12345678;
                PbEntry e;
                my_memset(&e, 0, sizeof(e));
                e.opcode = 5;
                e.addr = R + blk;
                e.len = (uint64_t)R;
                e.rest = blk;
                int32_t n = -1;
                l.c(ncode(sceKernelMemoryPoolBatch(&e, 1, &n, 0))).c(' ').dec(n).s(" | ");
                void* s = 0;
                void* en = 0;
                int32_t p = 0;
                const int32_t q = sceKernelQueryMemoryProtection(R + blk, &s, &en, &p);
                l.c(ncode(q)).c(':').hex((uint32_t)p);
                if (q == 0 && (p & 0x1))
                    l.c(' ').hex(*(volatile uint32_t*)(R + blk));
                l.s(" | ");
                rv_prot(l, R);
            } else {
                l.s("SKIP");
            }
            unk(l).end();
        }
        {
            // the state of source and destination after a move: VirtualQuery type/prot/flags of
            // both, the data, the pool counters before and after
            say("PB4 starting");
            Line l = head("PB4", "move: counters | code n | counters | src vq, data | dest vq, data");
            uint8_t* src = R + 2 * blk;
            uint8_t* dst = R + 3 * blk;
            if (sceKernelMemoryPoolCommit(src, blk, 0, 0x3, 0) == 0) {
                *(volatile uint32_t*)src = 0x9ABCDEF0;
                stats(l).s(" | ");
                PbEntry e;
                my_memset(&e, 0, sizeof(e));
                e.opcode = 5;
                e.addr = dst;
                e.len = (uint64_t)src;
                e.rest = blk;
                int32_t n = -1;
                l.c(ncode(sceKernelMemoryPoolBatch(&e, 1, &n, 0))).c(' ').dec(n).s(" | ");
                stats(l).s(" | ");
                uint8_t* const ends[] = {src, dst};
                for (uint8_t* at : ends) {
                    vq_field(l, (uint64_t)at, (uint64_t)R);
                    if (sb_read_vprot(at) & 0x1)
                        l.c(' ').hex(*(volatile uint32_t*)at);
                    l.s(at == src ? " | " : "");
                }
            } else {
                l.s("SKIP");
            }
            unk(l).end();
        }
        {
            // move errors: a source that is not committed, a destination already committed, a
            // destination not 64 KiB aligned
            say("PB5 starting");
            Line l = head("PB5", "move: src reserved | dest committed | dest+4000: code n");
            uint8_t* a = R + 4 * blk;
            uint8_t* b = R + 5 * blk;
            uint8_t* c = R + 6 * blk;
            auto mv = [&](void* dst, void* src) {
                PbEntry e;
                my_memset(&e, 0, sizeof(e));
                e.opcode = 5;
                e.addr = dst;
                e.len = (uint64_t)src;
                e.rest = blk;
                int32_t n = -1;
                l.c(ncode(sceKernelMemoryPoolBatch(&e, 1, &n, 0))).c(' ').dec(n).s(" | ");
            };
            mv(b, a); // a is only reserved
            if (sceKernelMemoryPoolCommit(a, blk, 0, 0x3, 0) == 0 &&
                sceKernelMemoryPoolCommit(b, blk, 0, 0x3, 0) == 0) {
                mv(b, a);              // b is committed
                mv(c + 0x4000, a);     // not aligned
            }
            unk(l).end();
        }
            HF(sceKernelMunmap(rv, 0x200000));
        }
    }
}

// ---- BP (first of all, on an empty pool): the devs' blockpool homebrew, call by call. Each step
//      prints its result and the pool counters and compares both with their hardware log (blog.txt).
static void bp_step(const char* id, const char* name, int32_t r, int32_t want_r, const char* want_st) {
    Line l = head(id, name);
    l.c(ncode(r)).c(' ');
    PoolStats st = tr_read();
    char got[48];
    int n = 0;
    auto put = [&](uint32_t v) {
        char tmp[12];
        int k = 0;
        do {
            const uint32_t d = v & 0xF;
            tmp[k++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
            v >>= 4;
        } while (v);
        while (k)
            got[n++] = tmp[--k];
    };
    put((uint32_t)st.avail_flushed);
    got[n++] = '/';
    put((uint32_t)st.avail_cached);
    got[n++] = '/';
    put((uint32_t)st.alloc_flushed);
    got[n++] = '/';
    put((uint32_t)st.alloc_cached);
    got[n] = 0;
    l.s("stats=").s(got);
    bool same = r == want_r;
    if (want_st) {
        int k = 0;
        while (want_st[k] && got[k] == want_st[k])
            k++;
        same = same && want_st[k] == 0 && got[k] == 0;
    }
    l.s(same ? " = blog" : " DIFFERS from blog: ");
    if (!same) {
        l.c(ncode(want_r));
        if (want_st)
            l.c(' ').s(want_st);
    }
    unk(l).end();
}

static void run_bp() {
    say("== BP blockpool homebrew (devs' blog.txt), on an empty pool: result, counters, = blog");
    const int32_t OK = 0, ENOMEM_ = (int32_t)0x8002000C, EACCES_ = (int32_t)0x8002000D,
                  ENOENT_ = (int32_t)0x80020002;
    const uint64_t blk = 0x10000;
    {
        Line l = head("BP0", "counters before");
        stats(l).end();
    }
    uint64_t px1 = 0, px2 = 0;
    bp_step("BP1", "expand 20000 from 20000", sceKernelMemoryPoolExpand(0x20000, g_dmem, 0x20000, 0, &px1), OK, "2/0/0/0");
    void* a1 = 0;
    bp_step("BP2", "reserve 2M", sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &a1), OK, "1/0/0/1");
    uint8_t* bp = (uint8_t*)a1;
    bp_step("BP3", "commit bp+0 t0 rw", sceKernelMemoryPoolCommit(bp, blk, 0, 0x3, 0), OK, "0/0/0/2");
    bp_step("BP4", "commit bp+10000 t0 rw", sceKernelMemoryPoolCommit(bp + blk, blk, 0, 0x3, 0), ENOMEM_, "0/0/0/2");
    bp_step("BP5", "expand 20000 again", sceKernelMemoryPoolExpand(0x20000, g_dmem, 0x20000, 0, &px2), OK, "2/0/0/2");
    void* a2 = 0;
    bp_step("BP6", "reserve 2M again", sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &a2), OK, "1/0/0/3");
    uint8_t* bp2 = (uint8_t*)a2;
    bp_step("BP7", "commit bp2+0 t3 r", sceKernelMemoryPoolCommit(bp2, blk, 3, 0x1, 0), OK, nullptr);
    bp_step("BP8", "commit bp2+10000 t3 r", sceKernelMemoryPoolCommit(bp2 + blk, blk, 3, 0x1, 0), ENOMEM_, "0/0/1/3");
    {
        Line l = head("BPX", "expand results (blog: 20000, 40000)");
        l.hex(px1).c(' ').hex(px2).end();
    }
    void* m = 0;
    bp_step("BP9", "map direct the pool block", sceKernelMapDirectMemory(&m, blk, 0x3, 0, (long)px1, 0), EACCES_, nullptr);
    long pa = -1;
    // the log prints only the result of this call (0x60000), not its arguments
    bp_step("BP10", "allocate 64K (args not in the log)", sceKernelAllocateDirectMemory(0, g_dmem, blk, blk, 0, &pa), OK, nullptr);
    bp_step("BP11", "checked release the pool block", sceKernelCheckedReleaseDirectMemory((long)px1, blk), ENOENT_, nullptr);
    unsigned char info[0x18];
    out_prefill(info, sizeof(info));
    bp_step("BP12", "dmem query 0 the pool block", sceKernelDirectMemoryQuery((long)px1, 0, info, sizeof(info)), EACCES_, nullptr);
    bp_step("BP13", "dmem query 1 the pool block", sceKernelDirectMemoryQuery((long)px1, 1, info, sizeof(info)), EACCES_, nullptr);
    int32_t t = 0;
    long s0 = 0, e0 = 0;
    bp_step("BP14", "get type the pool block", sceKernelGetDirectMemoryType((long)px1, &t, &s0, &e0), ENOENT_, nullptr);
    bp_step("BP15", "decommit bp+0", sceKernelMemoryPoolDecommit(bp, blk, 0), OK, "0/1/1/2");
    bp_step("BP16", "munmap bp", sceKernelMunmap(bp, 0x200000), OK, "0/2/1/1");
    bp_step("BP17", "commit bp2+10000 t3 r", sceKernelMemoryPoolCommit(bp2 + blk, blk, 3, 0x1, 0), OK, "0/1/2/1");
    {
        Line l = head("BPQ", "vq bp2 after commits: +0 | +10000 | +20000");
        vq_field(l, (uint64_t)bp2, (uint64_t)bp2);
        l.s(" | ");
        vq_field(l, (uint64_t)bp2 + blk, (uint64_t)bp2);
        l.s(" | ");
        vq_field(l, (uint64_t)bp2 + 2 * blk, (uint64_t)bp2);
        l.end();
    }
    bp_step("BP18", "mtypeprotect bp2 2M t3 rw", sceKernelMtypeprotect(bp2, 0x200000, 3, 0x3), OK, "0/1/2/1");
    bp_step("BP19", "mprotect bp2 2M rw+gpu rw", sceKernelMprotect(bp2, 0x200000, 0x33), OK, "0/1/2/1");
    bp_step("BP20", "munmap bp2-10000 2M+10000", sceKernelMunmap(bp2 - blk, 0x200000 + blk), OK, "2/2/0/0");
    if (pa >= 0)
        HF(sceKernelReleaseDirectMemory(pa, blk));
}

// ---- BT (near the end): every bit of every flags/protection parameter, every value of every type
//      parameter and every power-of-two alignment, one call each. Each line holds one result code per
//      bit or value, lowest first; codes without a letter are listed in hex at the end. Protection,
//      type and name changes the call made silently show as SB lines (section bt). --------------------
static void bt_bits(const char* id, const char* name, int count, int32_t (*call)(int idx)) {
    say(id);
    Line l = head(id, name);
    for (int i = 0; i < count; i++) {
        l.c(ncode(call(i)));
        if (i % 8 == 7 && i + 1 < count)
            l.c('.');
    }
    unk(l).end();
}

static long g_bt_pa = -1;
static uint8_t* g_bt_flex = nullptr;
static uint8_t* g_bt_dmem = nullptr;
static uint8_t* g_bt_pool = nullptr;

static int32_t bt_unmap_ret(int32_t r, void* m, uint64_t len) {
    if (r == 0 && m)
        HF(sceKernelMunmap(m, len));
    return r;
}

static void run_bt() {
    say("== BT every bit / value / alignment, one call each (bit 0 first, '.' every 8)");
    int32_t rr = 0;
    g_bt_pa = alloc(1, 0, &rr);
    {
        void* f = 0;
        g_bt_flex = sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) == 0 ? (uint8_t*)f : nullptr;
    }
    {
        const long pd = alloc(1, 0, &rr);
        g_bt_dmem = pd >= 0 ? map(pd, 1, &rr) : nullptr;
    }
    // enough pool blocks that the pool sweeps are not decided by running out of them
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x80000, 0x10000, &px));
    {
        void* rv = 0;
        g_bt_pool = sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0 ? (uint8_t*)rv : nullptr;
        if (g_bt_pool && sceKernelMemoryPoolCommit(g_bt_pool, 0x10000, 0, 0x3, 0) != 0)
            g_bt_pool = nullptr;
    }
    bt_bits("BT1", "ReserveVirtualRange flags bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelReserveVirtualRange(&v, 0x200000, (int32_t)(1u << b), 0), v, 0x200000);
    });
    bt_bits("BT2", "ReserveVirtualRange alignment 1<<k", 40, [](int k) {
        void* v = 0;
        return bt_unmap_ret(sceKernelReserveVirtualRange(&v, 0x200000, 0, 1ull << k), v, 0x200000);
    });
    bt_bits("BT3", "MapFlexibleMemory flags bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMapFlexibleMemory(&v, PG, 0x3, (int32_t)(1u << b)), v, PG);
    });
    bt_bits("BT4", "MapFlexibleMemory prot bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMapFlexibleMemory(&v, PG, (int32_t)(1u << b), 0), v, PG);
    });
    bt_bits("BT5", "MapDirectMemory flags bit", 32, [](int b) {
        void* v = 0;
        return g_bt_pa < 0 ? -1 : bt_unmap_ret(sceKernelMapDirectMemory(&v, PG, 0x3, (int32_t)(1u << b), g_bt_pa, PG), v, PG);
    });
    bt_bits("BT6", "MapDirectMemory prot bit", 32, [](int b) {
        void* v = 0;
        return g_bt_pa < 0 ? -1 : bt_unmap_ret(sceKernelMapDirectMemory(&v, PG, (int32_t)(1u << b), 0, g_bt_pa, PG), v, PG);
    });
    bt_bits("BT7", "MapDirectMemory alignment 1<<k", 40, [](int k) {
        void* v = 0;
        return g_bt_pa < 0 ? -1 : bt_unmap_ret(sceKernelMapDirectMemory(&v, PG, 0x3, 0, g_bt_pa, 1ull << k), v, PG);
    });
    bt_bits("BT8", "MapDirectMemory2 type value", 32, [](int t) {
        void* v = 0;
        return g_bt_pa < 0 ? -1 : bt_unmap_ret(sceKernelMapDirectMemory2(&v, PG, t, 0x3, 0, g_bt_pa, PG), v, PG);
    });
    bt_bits("BT9", "mmap anon: flags 1002|bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMmap(0, PG, 0x3, 0x1002 | (int32_t)(1u << b), -1, 0, &v), v, PG);
    });
    bt_bits("BT10", "mmap anon: prot bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMmap(0, PG, (int32_t)(1u << b), 0x1002, -1, 0, &v), v, PG);
    });
    bt_bits("BT11", "mprotect flexible: prot bit", 32, [](int b) {
        if (!g_bt_flex)
            return -1;
        const int32_t r = sceKernelMprotect(g_bt_flex, PG, (int32_t)(1u << b));
        HF(sceKernelMprotect(g_bt_flex, PG, 0x3));
        return r;
    });
    bt_bits("BT12", "mprotect direct: prot bit", 32, [](int b) {
        if (!g_bt_dmem)
            return -1;
        const int32_t r = sceKernelMprotect(g_bt_dmem, PG, (int32_t)(1u << b));
        HF(sceKernelMprotect(g_bt_dmem, PG, 0x3));
        return r;
    });
    bt_bits("BT13", "mprotect pool committed: prot bit", 32, [](int b) {
        if (!g_bt_pool)
            return -1;
        const int32_t r = sceKernelMprotect(g_bt_pool, 0x10000, (int32_t)(1u << b));
        HF(sceKernelMprotect(g_bt_pool, 0x10000, 0x3));
        return r;
    });
    bt_bits("BT14", "mtypeprotect direct t0: prot bit", 32, [](int b) {
        if (!g_bt_dmem)
            return -1;
        const int32_t r = sceKernelMtypeprotect(g_bt_dmem, PG, 0, (int32_t)(1u << b));
        HF(sceKernelMtypeprotect(g_bt_dmem, PG, 0, 0x3));
        return r;
    });
    bt_bits("BT15", "mtypeprotect direct rw: type value", 32, [](int t) {
        if (!g_bt_dmem)
            return -1;
        const int32_t r = sceKernelMtypeprotect(g_bt_dmem, PG, t, 0x3);
        HF(sceKernelMtypeprotect(g_bt_dmem, PG, 0, 0x3));
        return r;
    });
    bt_bits("BT16", "PoolReserve flags bit", 32, [](int b) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMemoryPoolReserve(0, 0x200000, 0, (int32_t)(1u << b), &v), v, 0x200000);
    });
    bt_bits("BT17", "PoolReserve alignment 1<<k", 40, [](int k) {
        void* v = 0;
        return bt_unmap_ret(sceKernelMemoryPoolReserve(0, 0x200000, 1ull << k, 0, &v), v, 0x200000);
    });
    bt_bits("BT18", "PoolCommit flags bit", 32, [](int b) {
        if (!g_bt_pool)
            return -1;
        const int32_t r = sceKernelMemoryPoolCommit(g_bt_pool + 0x10000, 0x10000, 0, 0x3, (int32_t)(1u << b));
        if (r == 0)
            HF(sceKernelMemoryPoolDecommit(g_bt_pool + 0x10000, 0x10000, 0));
        return r;
    });
    bt_bits("BT19", "PoolCommit t0: prot bit", 32, [](int b) {
        if (!g_bt_pool)
            return -1;
        const int32_t r = sceKernelMemoryPoolCommit(g_bt_pool + 0x10000, 0x10000, 0, (int32_t)(1u << b), 0);
        if (r == 0)
            HF(sceKernelMemoryPoolDecommit(g_bt_pool + 0x10000, 0x10000, 0));
        return r;
    });
    bt_bits("BT20", "PoolCommit read: type value", 32, [](int t) {
        if (!g_bt_pool)
            return -1;
        const int32_t r = sceKernelMemoryPoolCommit(g_bt_pool + 0x10000, 0x10000, t, 0x1, 0);
        if (r == 0)
            HF(sceKernelMemoryPoolDecommit(g_bt_pool + 0x10000, 0x10000, 0));
        return r;
    });
    bt_bits("BT21", "PoolDecommit flags bit", 32, [](int b) {
        if (!g_bt_pool || sceKernelMemoryPoolCommit(g_bt_pool + 0x10000, 0x10000, 0, 0x3, 0) != 0)
            return -1;
        const int32_t r = sceKernelMemoryPoolDecommit(g_bt_pool + 0x10000, 0x10000, (int32_t)(1u << b));
        if (r != 0)
            HF(sceKernelMemoryPoolDecommit(g_bt_pool + 0x10000, 0x10000, 0));
        return r;
    });
    bt_bits("BT22", "AllocateDirectMemory: type value", 32, [](int t) {
        long p = -1;
        const int32_t r = sceKernelAllocateDirectMemory(0, g_dmem, PG, PG, t, &p);
        if (r == 0)
            HF(sceKernelReleaseDirectMemory(p, PG));
        return r;
    });
    bt_bits("BT23", "AllocateDirectMemory: alignment 1<<k", 40, [](int k) {
        long p = -1;
        const int32_t r = sceKernelAllocateDirectMemory(0, g_dmem, PG, 1ull << k, 0, &p);
        if (r == 0)
            HF(sceKernelReleaseDirectMemory(p, PG));
        return r;
    });
    bt_bits("BT24", "VirtualQuery flags bit", 32, [](int b) {
        unsigned char vi[0x60];
        out_prefill(vi, sizeof(vi));
        return g_bt_flex ? sceKernelVirtualQuery(g_bt_flex, (int32_t)(1u << b), vi, 0x48) : -1;
    });
    bt_bits("BT25", "DirectMemoryQuery flags bit", 32, [](int b) {
        unsigned char info[0x18];
        out_prefill(info, sizeof(info));
        return g_bt_pa < 0 ? -1 : sceKernelDirectMemoryQuery(g_bt_pa, (int32_t)(1u << b), info, sizeof(info));
    });
    bt_bits("BT26", "BatchMap2 (one protect entry) flags bit", 32, [](int b) {
        if (!g_bt_flex)
            return -1;
        BmEntry e = {g_bt_flex, 0, PG, 0x3, 0, 0, 2};
        int32_t n = -1;
        return sceKernelBatchMap2(&e, 1, &n, (int32_t)(1u << b));
    });
    bt_bits("BT27", "MemoryPoolBatch (one protect entry) flags bit", 32, [](int b) {
        if (!g_bt_pool)
            return -1;
        PbEntry e = pb(3, g_bt_pool, 0x10000, 0x3, 0);
        int32_t n = -1;
        return sceKernelMemoryPoolBatch(&e, 1, &n, (int32_t)(1u << b));
    });
    bt_bits("BT28", "AvailableDirectMemorySize alignment 1<<k", 40, [](int k) {
        long p = 0;
        size_t sz = 0;
        return sceKernelAvailableDirectMemorySize(0, g_dmem, 1ull << k, &p, &sz);
    });
    {
        // POSIX mmap: the errno of each failing call as a letter
        say("BT29");
        Line l = head("BT29", "POSIX mmap anon: flags 1002|bit (errno)");
        for (int b = 0; b < 32; b++) {
            void* v = mmap(0, PG, 0x3, 0x1002 | (int)(1u << b), -1, 0);
            if (v == (void*)-1) {
                const int e = *__error();
                l.c(e == 22 ? 'I' : e == 12 ? 'M' : e == 13 ? 'A' : e == 14 ? 'F' : e == 9 ? 'B' : '?');
            } else {
                l.c('o');
                munmap(v, PG);
            }
            if (b % 8 == 7 && b < 31)
                l.c('.');
        }
        l.end();
    }
    if (g_bt_pool)
        HF(sceKernelMunmap(g_bt_pool, 0x200000));
    if (g_bt_dmem)
        HF(sceKernelMunmap(g_bt_dmem, PG));
    if (g_bt_flex)
        HF(sceKernelMunmap(g_bt_flex, PG));
    release_all(g_bt_pa, 1);
}

// ---- SF: findings of the OpenOrbis-Unit-Tests memory_test homebrew (test_100.cpp, MapMemoryTest),
//      retested here on both machines. Each line names the finding (file:line) it checks; codes
//      without a letter are listed in hex at the end. -----------------------------------------------

// VirtualQuery protection and flags of one address, as "p<prot>/f<flags>"
static void sf_vq(Line& l, const void* at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery((void*)at, 0, vi, 0x48);
    if (r != 0) {
        l.s("vq").c(ncode(r));
        return;
    }
    l.c('p').hex(vi[0x18]).s("/f").hex(vi[0x20]);
}

static void run_sf() {
    say("== SF memory_test (MapMemoryTest) findings: test_100.cpp line in each name");
    {
        say("SF1 starting");
        Line l = head("SF1", ":27 flexible size 2000 | 6000");
        void* m = 0;
        int32_t r = sceKernelMapFlexibleMemory(&m, 0x2000, 0x3, 0);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 0x4000));
        m = 0;
        r = sceKernelMapFlexibleMemory(&m, 0x6000, 0x3, 0);
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 0x8000));
        unk(l).end();
    }
    char path[64];
    mf_make_10k(path);
    const int fd = sceKernelOpen(path, 0x0002, 0777);
    {
        say("SF2 starting");
        Line l = head("SF2", ":178 len0 | :183 anon+off | anon+fd | void+off | void");
        void* m = 0;
        l.c(ncode(sceKernelMmap(0, 0, 0x3, 0x1002, -1, 0, &m)));
        m = 0;
        int32_t r = sceKernelMmap(0, PG, 0x3, 0x1002, -1, 0x4000, &m);
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = fd >= 0 ? sceKernelMmap(0, PG, 0x3, 0x1002, fd, 0, &m) : -1;
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMmap(0, PG, 0x3, 0x102, -1, 0x4000, &m);
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMmap(0, PG, 0x3, 0x102, -1, 0, &m);
        l.s(" | ").c(ncode(r));
        if (r == 0) {
            l.c(' ');
            sf_vq(l, m); // :626 void forces prot 0
            HF(sceKernelMunmap(m, PG));
        }
        unk(l).end();
    }
    {
        say("SF3 starting");
        Line l = head("SF3", ":206 stack r | stack+fd | stack rw | :226 >FC00000000 | :240 over");
        void* m = 0;
        int32_t r = sceKernelMmap(0, PG, 0x1, 0x1402, -1, 0, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = fd >= 0 ? sceKernelMmap(0, PG, 0x3, 0x0402, fd, 0, &m) : -1;
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMmap(0, PG, 0x3, 0x1402, -1, 0, &m);
        l.s(" | ").c(ncode(r));
        if (r == 0) {
            l.c(' ');
            sf_vq(l, m);
            HF(sceKernelMunmap(m, PG));
        }
        void* hi = (void*)0xFC00000000ull;
        m = hi;
        r = sceKernelMmap(hi, PG, 0x3, 0x1412, -1, 0, &m);
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        uint8_t* f = nu_flex2();
        if (f) {
            m = f;
            r = sceKernelMmap(f, PG, 0x3, 0x1412, -1, 0, &m);
            l.s(" | ").c(ncode(r));
            l.c(' ');
            nu_page(l, f);
            HF(sceKernelMunmap(f, 2 * PG));
        }
        unk(l).end();
    }
    {
        say("SF4 starting");
        Line l = head("SF4", ":257 fixed file, addr offset != file offset | :419 directory");
        uint8_t* f = nu_flex2();
        if (f && fd >= 0) {
            HF(sceKernelMunmap(f, 2 * PG));
            void* m = f + 0x1000;
            const int32_t r = sceKernelMmap(f + 0x1000, PG, 0x1, 0x11, fd, 0, &m);
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        }
        const int dfd = sceKernelOpen("/data", 0x0000, 0);
        l.s(" | open ").c(dfd >= 0 ? 'o' : ncode(dfd));
        if (dfd >= 0) {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, PG, 0x1, 0x1, dfd, 0, &m);
            l.c(' ').c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
            sceKernelClose(dfd);
        }
        unk(l).end();
    }
    if (fd >= 0)
        sceKernelClose(fd);
    {
        // :548-:905 each named anon flag: result, VirtualQuery protection/flags, 2 MiB aligned, and a
        // write read back when the mapping reads back writable
        say("SF5 starting");
        // a: whether a flag makes the address 2 MiB aligned. Round 128: a one-page flexible mapping
        // is held during the probe and a plain anonymous mapping made first ("plain="), so the
        // column means something only where plain is '-' (until round 127 the search alone put
        // every mapping at an aligned address on shadPS4 and at an unaligned one on the PS4).
        Line l = head("SF5", ":548 anon flag: code p/f a(2M aligned) w(write ok)");
        static const int32_t flags[] = {0x1,    0x2,     0x200,   0x800,    0x2000,  0x4000,
                                        0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x800000};
        void* spacer = 0;
        HF(sceKernelMapFlexibleMemory(&spacer, PG, 0x3, 0));
        {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, PG, 0x3, 0x1002, -1, 0, &m);
            l.s("plain=").c(r != 0 ? ncode(r) : ((uint64_t)m & 0x1FFFFF) == 0 ? 'a' : '-').c(' ');
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        }
        for (int32_t fl : flags) {
            void* m = 0;
            const int32_t base = (fl == 0x1 || fl == 0x2) ? 0x1000 : 0x1002;
            const int32_t r = sceKernelMmap(0, PG, 0x3, base | fl, -1, 0, &m);
            l.hex((uint32_t)fl).c(':').c(ncode(r));
            if (r == 0) {
                l.c(' ');
                sf_vq(l, m);
                l.s(((uint64_t)m & 0x1FFFFF) == 0 ? " a" : " -");
                if ((sb_read_prot(m) & 0x3) == 0x3) {
                    *(volatile uint32_t*)m = 0xA5A5A5A5;
                    l.c(*(volatile uint32_t*)m == 0xA5A5A5A5 ? 'w' : 'x');
                }
                HF(sceKernelMunmap(m, PG));
            }
            l.c(' ');
        }
        if (spacer)
            HF(sceKernelMunmap(spacer, PG));
        unk(l).end();
    }
    {
        // the sys_mmap_dmem notes after :951, through sceKernelMapDirectMemory2
        say("SF6 starting");
        Line l = head("SF6", "MapDirectMemory2: al c000|100|100000000|1000 addr+2000 phys-2000 len2000 len0 fl1");
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        if (pa >= 0) {
            void* a0 = 0;
            HF(sceKernelReserveVirtualRange(&a0, PG, 0, 0));
            HF(sceKernelMunmap(a0, PG));
            auto mk = [&](uint64_t at, size_t len, int32_t flags, long phys, size_t align) {
                void* m = (void*)at;
                const int32_t r = sceKernelMapDirectMemory2(&m, len, 0, 0x1, flags, phys, align);
                if (r == 0)
                    HF(sceKernelMunmap(m, len ? len : PG));
                return r;
            };
            const uint64_t A = (uint64_t)a0;
            l.c(ncode(mk(A, PG, 0, pa, 0xc000))).c(ncode(mk(A, PG, 0, pa, 0x100)));
            l.c(ncode(mk(A, PG, 0, pa, 0x100000000ull))).c(ncode(mk(A, PG, 0, pa, 0x1000))).c(' ');
            l.c(ncode(mk(A + 0x2000, PG, 0, pa, 0))).c(ncode(mk(A, PG, 0, pa - 0x2000, 0)));
            l.c(ncode(mk(A, 0x2000, 0, pa, 0))).c(ncode(mk(A, 0, 0, pa, 0))).c(ncode(mk(A, PG, 1, pa, 0)));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("SF7 starting");
        Line l = head("SF7", ":1015 MapDirectMemory2 type -1 (type kept) | -2 | 10 | :1019 overlap");
        int32_t rr = 0;
        const long pa = alloc(1, 3, &rr);
        if (pa >= 0) {
            void* m = 0;
            int32_t r = sceKernelMapDirectMemory2(&m, PG, -1, 0x3, 0, pa, PG);
            l.c(ncode(r));
            if (r == 0) {
                int32_t t = -1;
                long s0 = 0, e0 = 0;
                HF(sceKernelGetDirectMemoryType(pa, &t, &s0, &e0));
                l.s(" t=").dec(t);
                // overlap: the same physical page mapped a second time
                void* m2 = 0;
                const int32_t r2 = sceKernelMapDirectMemory2(&m2, PG, 3, 0x3, 0, pa, PG);
                l.s(" | overlap ").c(ncode(r2));
                if (r2 == 0)
                    HF(sceKernelMunmap(m2, PG));
                HF(sceKernelMunmap(m, PG));
            }
            m = 0;
            r = sceKernelMapDirectMemory2(&m, PG, -2, 0x3, 0, pa, PG);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
            m = 0;
            r = sceKernelMapDirectMemory2(&m, PG, 10, 0x1, 0, pa, PG);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
}

// SF8 (after EX): :1023 sceKernelEnableDmemAliasing, then the overlap again. Aliasing stays on for
// the rest of the process, so nothing after this may depend on it being off.
static void run_sf8() {
    say("SF8 starting");
    Line l = head("SF8", ":1023 EnableDmemAliasing | :1027 overlap now");
    int32_t rr = 0;
    const long pa = alloc(1, 0, &rr);
    l.c(ncode(sceKernelEnableDmemAliasing()));
    if (pa >= 0) {
        void* m = 0;
        void* m2 = 0;
        const int32_t r = sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG);
        const int32_t r2 = r == 0 ? sceKernelMapDirectMemory(&m2, PG, 0x3, 0, pa, PG) : -1;
        l.s(" | ").c(ncode(r)).c(ncode(r2));
        if (r2 == 0)
            HF(sceKernelMunmap(m2, PG));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
    }
    release_all(pa, 1);
    unk(l).end();
}

// ---- AV / AL: memory_test AvailableDirectMemoryTest (test_100.cpp :1270) and
//      AllocateDirectMemoryTest (:1388) findings, inside a 4 MiB free area R that each probe makes
//      itself; addresses print relative to R. ----------------------------------------------------------

// a 2 MiB aligned 4 MiB area of free direct memory, or -1
static long av_free_area() {
    long r = -1;
    if (sceKernelAllocateDirectMemory(0, g_dmem, 0x400000, 0x200000, 0, &r) != 0)
        return -1;
    HF(sceKernelReleaseDirectMemory(r, 0x400000));
    return r;
}

static void av_line(Line& l, long R, long s, long e, size_t align) {
    long p = 0;
    size_t sz = 0;
    const int32_t r = sceKernelAvailableDirectMemorySize(s, e, align, &p, &sz);
    l.c(ncode(r));
    if (r == 0)
        l.c(':').shex((long long)(p - R)).c('+').hex((uint64_t)sz);
    l.c(' ');
}

static void run_av_al() {
    say("== AV/AL memory_test available/allocate findings, relative to a free 4 MiB area R");
    const long R = av_free_area();
    if (R < 0) {
        say("AV   SKIP no free area");
        return;
    }
    {
        say("AV1 starting");
        Line l = head("AV1", ":1298 align 1 | 3 | 6000 | :1350 2000 (window R..R+40000)");
        av_line(l, R, R, R + 0x40000, 0x1);
        av_line(l, R, R, R + 0x40000, 0x3);
        av_line(l, R, R, R + 0x40000, 0x6000);
        av_line(l, R, R + 0x2000, R + 0x40000, 0x2000);
        unk(l).end();
    }
    {
        say("AV2 starting");
        Line l = head("AV2", ":1307 start>end | :1311 outside dmem | :1338 start+6000 | :1344 end+6000");
        av_line(l, R, R + 0x40000, R, 0x4000);
        av_line(l, R, (long)g_dmem, (long)g_dmem + 0x400000, 0x4000);
        av_line(l, R, R + 0x6000, R + 0x40000, 0x4000);
        av_line(l, R, R, R + 0x6000, 0x4000);
        unk(l).end();
    }
    {
        say("AV3 starting");
        Line l = head("AV3", ":1357 align 20000 from R+4000 | :1363 largest area after a middle allocation");
        av_line(l, R, R + 0x4000, R + 0x400000, 0x20000);
        long mid = -1;
        if (sceKernelAllocateDirectMemory(R + 0x100000, R + 0x104000, 0x4000, 0x4000, 0, &mid) == 0) {
            av_line(l, R, R, R + 0x400000, 0x4000);
            HF(sceKernelReleaseDirectMemory(mid, 0x4000));
            av_line(l, R, R, R + 0x400000, 0x4000); // :1381 after the release
        }
        unk(l).end();
    }
    auto al = [&](Line& l, long s, long e, size_t len, size_t align, int32_t type) {
        long p = -1;
        const int32_t r = sceKernelAllocateDirectMemory(s, e, len, align, type, &p);
        l.c(ncode(r));
        if (r == 0) {
            int32_t t = 0;
            long rs = 0, re = 0;
            HF(sceKernelGetDirectMemoryType(p, &t, &rs, &re));
            l.c(':').shex((long long)(p - R)).c('+').hex((uint64_t)(re - rs));
            HF(sceKernelReleaseDirectMemory(p, len));
        }
        l.c(' ');
    };
    {
        say("AL1 starting");
        Line l = head("AL1", ":1404 start<0 end<0 | :1411 len0 | :1415 al c000 | :1420 al 2000 len 2000 | :1426 t11 t-1");
        al(l, -0x4000, R + 0x40000, 0x4000, 0x4000, 0);
        al(l, R, -0x4000, 0x4000, 0x4000, 0);
        al(l, R, R + 0x40000, 0, 0x4000, 0);
        al(l, R, R + 0x40000, 0x4000, 0xc000, 0);
        al(l, R, R + 0x40000, 0x4000, 0x2000, 0);
        al(l, R, R + 0x40000, 0x2000, 0x4000, 0);
        al(l, R, R + 0x40000, 0x4000, 0x4000, 11);
        al(l, R, R + 0x40000, 0x4000, 0x4000, -1);
        unk(l).end();
    }
    {
        say("AL2 starting");
        Line l = head("AL2", ":1434 end<=start | :1438 end<len | :1442 end-len<start");
        al(l, R + 0x4000, R + 0x4000, 0x4000, 0x4000, 0);
        al(l, 0, 0x4000, 0x8000, 0x4000, 0);
        al(l, R, R + 0x4000, 0x8000, 0x4000, 0);
        unk(l).end();
    }
    {
        say("AL3 starting");
        Line l = head("AL3", ":1458 align 20000 from R+4000 | :1487 start R+8000 | :1496 R taken, align 20000");
        al(l, R + 0x4000, R + 0x400000, 0x4000, 0x20000, 0);
        al(l, R + 0x8000, R + 0x400000, 0x4000, 0x4000, 0);
        long first = -1;
        if (sceKernelAllocateDirectMemory(R, R + 0x4000, 0x4000, 0x4000, 0, &first) == 0) {
            al(l, R, R + 0x400000, 0x4000, 0x20000, 0);
            HF(sceKernelReleaseDirectMemory(first, 0x4000));
        }
        unk(l).end();
    }
}

// ---- DF (after EX): memory_test DeviceFileTest (test_100.cpp :1056) findings: /dev/dmem1 and /dev/gc
//      mappings and the flexible budget. Nothing is written into device memory. -------------------------
static void df_vq(Line& l, const void* at, uint64_t rel_to) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery((void*)at, 0, vi, 0x48);
    l.c(ncode(r));
    if (r != 0)
        return;
    uint64_t off = 0;
    for (int k = 7; k >= 0; k--)
        off = (off << 8) | vi[0x10 + k];
    const uint32_t mt = (uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8);
    l.s(" off=").shex((long long)(off - rel_to)).s(" p=").hex(vi[0x18]).s(" t=").hex(mt);
    l.s(" f=").hex(vi[0x20]);
}

static void run_df() {
    say("== DF memory_test device file findings (no writes into device memory)");
    const int32_t dfd = sceKernelOpen("/dev/dmem1", 0x2, 0777);
    {
        say("DF1 starting");
        Line l = head("DF1", ":1061 /dev/dmem1 t10 r: open | map | vq | :1098 release, vq");
        l.c(dfd > 0 ? 'o' : ncode(dfd));
        long pa = -1;
        if (dfd > 0 && sceKernelAllocateMainDirectMemory(0x10000, 0x10000, 10, &pa) == 0) {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, 0x10000, 0x1, 0x1, dfd, pa, &m);
            l.s(" | ").c(ncode(r));
            if (r == 0) {
                l.s(" | ");
                df_vq(l, m, (uint64_t)pa);
                l.s(" | ").c(ncode(sceKernelReleaseDirectMemory(pa, 0x10000))).c(' ');
                unsigned char vi[0x60];
                out_prefill(vi, sizeof(vi));
                l.c(ncode(sceKernelVirtualQuery(m, 0, vi, 0x48)));
            } else {
                HF(sceKernelReleaseDirectMemory(pa, 0x10000));
            }
        }
        unk(l).end();
    }
    {
        say("DF2 starting");
        Line l = head("DF2", ":1102 wb garlic 800001, prot 1 (vq) | 2 | 3 | 10 | 20 | 30");
        long pa = -1;
        if (dfd > 0 && sceKernelAllocateMainDirectMemory(0x10000, 0x10000, 10, &pa) == 0) {
            static const int32_t prots[] = {0x1, 0x2, 0x3, 0x10, 0x20, 0x30};
            for (int32_t p : prots) {
                void* m = 0;
                const int32_t r = sceKernelMmap(0, 0x10000, p, 0x800001, dfd, pa, &m);
                l.hex((uint32_t)p).c(':').c(ncode(r));
                if (r == 0) {
                    if (p == 0x1) {
                        l.c(' ');
                        df_vq(l, m, (uint64_t)pa);
                    }
                    HF(sceKernelMunmap(m, 0x10000));
                }
                l.c(' ');
            }
            HF(sceKernelReleaseDirectMemory(pa, 0x10000));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    if (dfd > 0)
        sceKernelClose(dfd);
    const int32_t gfd = sceKernelOpen("/dev/gc", 0x602, 0666);
    {
        say("DF3 starting");
        Line l = head("DF3", ":1165 /dev/gc rw: open | map | vq | :1208 private");
        l.c(gfd > 0 ? 'o' : ncode(gfd));
        if (gfd > 0) {
            void* m = 0;
            int32_t r = sceKernelMmap(0, 0x4000, 0x3, 0, gfd, 0, &m);
            l.s(" | ").c(ncode(r));
            if (r == 0) {
                l.s(" | ");
                df_vq(l, m, 0);
                HF(sceKernelMunmap(m, 0x4000));
            }
            m = 0;
            r = sceKernelMmap(0, 0x4000, 0x3, 0x2, gfd, 0, &m);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, 0x4000));
        }
        unk(l).end();
    }
    {
        // :1215 with the whole flexible budget used, a device mapping and a mapping of a system file
        // still work
        say("DF4 starting");
        Line l = head("DF4", ":1231 budget used: avail | :1237 /dev/gc map | :1247 system libc.sprx map");
        static void* maps[2048];
        static uint64_t lens[2048];
        int n = 0;
        static const uint64_t chunks[] = {0x1000000ull, 0x4000ull};
        for (uint64_t chunk : chunks) {
            while (n < 2048) {
                void* m = 0;
                if (sceKernelMapFlexibleMemory(&m, chunk, 0x3, 0) != 0)
                    break;
                maps[n] = m;
                lens[n++] = chunk;
            }
        }
        size_t avail = 1;
        HF(sceKernelAvailableFlexibleMemorySize(&avail));
        l.s("maps=").dec(n).s(" avail=").hex((uint64_t)avail);
        if (gfd > 0) {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, 0x4000, 0x3, 0, gfd, 0, &m);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, 0x4000));
        }
        char path[96];
        const char* word = sceKernelGetFsSandboxRandomWord();
        int k = 0;
        path[k++] = '/';
        for (const char* c = word; c && *c && k < 40; c++)
            path[k++] = *c;
        for (const char* c = "/common/lib/libc.sprx"; *c; c++)
            path[k++] = *c;
        path[k] = 0;
        const int32_t sfd = sceKernelOpen(path, 0, 0666);
        l.s(" | open ").c(sfd >= 0 ? 'o' : ncode(sfd));
        if (sfd >= 0) {
            void* m = 0;
            const int32_t r = sceKernelMmap(0, 0x4000, 0x3, 0, sfd, 0, &m);
            l.c(' ').c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, 0x4000));
            sceKernelClose(sfd);
        }
        for (int i = 0; i < n; i++)
            HF(sceKernelMunmap(maps[i], lens[i]));
        unk(l).end();
    }
    if (gfd > 0)
        sceKernelClose(gfd);
}

// ---- FM / FX: memory_test FileMappingTest (test_100.cpp :1604) and FlexibleTest (:1895) findings ---

// a 128 KiB file of byte k = (k * 7) & 0xFF, opened read-write
static int fm_file(char* path) {
    mf_named(path, "dmem_fm.bin");
    const int fd = sceKernelOpen(path, 0x0602, 0777);
    if (fd < 0)
        return fd;
    static unsigned char buf[0x4000];
    for (int part = 0; part < 8; part++) {
        for (int k = 0; k < 0x4000; k++)
            buf[k] = (unsigned char)(((part * 0x4000 + k) * 7) & 0xFF);
        sceKernelWrite(fd, buf, sizeof(buf));
    }
    return fd;
}

static int fm_read_at(int fd, long off, unsigned char* out, unsigned long n) {
    sceKernelLseek(fd, off, 0);
    return (int)sceKernelRead(fd, out, n);
}

static void run_fm_fx() {
    say("== FM/FX memory_test file mapping and flexible findings");
    char path[64];
    {
        say("FM1 starting");
        Line l = head("FM1", ":1616 flags 0 rw: map | mem write | :1644 file unchanged");
        const int fd = fm_file(path);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0, fd, 0, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            volatile unsigned char* b = (volatile unsigned char*)m;
            for (int k = 0; k < 16; k++)
                b[k] = 0;
            l.s(" | ").c(b[0] == 0 ? 'y' : 'n');
            unsigned char got[16];
            fm_read_at(fd, 0, got, 16);
            l.s(" | ").c(got[1] == 7 ? 'y' : 'n');
            HF(sceKernelMunmap(m, 0x4000));
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
    {
        say("FM2 starting");
        Line l = head("FM2", ":1667 off 5000 len C000: page off | vq range | vq off | byte0 = file[5000]");
        const int fd = fm_file(path);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0xC000, 0x1, 0x1, fd, 0x5000, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            const uint64_t a = (uint64_t)m;
            const uint64_t base = a & ~(uint64_t)0x3FFF;
            l.s(" ").hex(a & 0x3FFF).s(" | ");
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            if (sceKernelVirtualQuery((void*)base, 0, vi, 0x48) == 0) {
                uint64_t st = 0, en = 0, off = 0;
                for (int k = 7; k >= 0; k--) {
                    st = (st << 8) | vi[k];
                    en = (en << 8) | vi[8 + k];
                    off = (off << 8) | vi[0x10 + k];
                }
                l.shex((long long)(st - base)).c('-').shex((long long)(en - base)).s(" | ").hex(off);
            }
            l.s(" | ").c(*(volatile unsigned char*)m == (unsigned char)((0x5000 * 7) & 0xFF) ? 'y' : 'n');
            HF(sceKernelMunmap((void*)base, 0x10000));
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
    {
        say("FM3 starting");
        Line l = head("FM3", ":1841 shared rw: map | mem write | file has it");
        const int fd = fm_file(path);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x1, fd, 0, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            volatile unsigned char* b = (volatile unsigned char*)m;
            for (int k = 0; k < 16; k++)
                b[k] = 0;
            l.s(" | ").c(b[1] == 0 ? 'y' : 'n');
            HF(sceKernelMunmap(m, 0x4000));
            unsigned char got[16];
            fm_read_at(fd, 0, got, 16);
            l.s(" | ").c(got[1] == 0 ? 'y' : 'n');
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
    {
        // :1920-:1958 and :2077-:2132, with 1 MiB mappings (their measuring size)
        say("FX1 starting");
        Line l = head("FX1", "budget drop for 1M: flex | anon | stack | void | 64K /data file");
        auto drop = [&](int32_t (*mk)(void**)) {
            size_t a0 = 0, a1 = 0;
            HF(sceKernelAvailableFlexibleMemorySize(&a0));
            void* m = 0;
            const int32_t r = mk(&m);
            l.c(ncode(r));
            if (r == 0) {
                HF(sceKernelAvailableFlexibleMemorySize(&a1));
                l.c(':').hex((uint64_t)(a0 - a1));
            }
            return m;
        };
        void* m = drop([](void** o) { return sceKernelMapFlexibleMemory(o, 0x100000, 0x3, 0); });
        if (m) HF(sceKernelMunmap(m, 0x100000));
        l.s(" | ");
        m = drop([](void** o) { return sceKernelMmap(0, 0x100000, 0x3, 0x1002, -1, 0, o); });
        if (m) HF(sceKernelMunmap(m, 0x100000));
        l.s(" | ");
        m = drop([](void** o) { return sceKernelMmap(0, 0x100000, 0x3, 0x1402, -1, 0, o); });
        if (m) HF(sceKernelMunmap(m, 0x100000));
        l.s(" | ");
        m = drop([](void** o) { return sceKernelMmap(0, 0x100000, 0x0, 0x102, -1, 0, o); });
        if (m) HF(sceKernelMunmap(m, 0x100000));
        l.s(" | ");
        const int fd = fm_file(path);
        if (fd >= 0) {
            size_t a0 = 0, a1 = 0;
            HF(sceKernelAvailableFlexibleMemorySize(&a0));
            void* f = 0;
            const int32_t r = sceKernelMmap(0, 0x10000, 0x1, 0x1, fd, 0, &f);
            l.c(ncode(r));
            if (r == 0) {
                HF(sceKernelAvailableFlexibleMemorySize(&a1));
                l.c(':').hex((uint64_t)(a0 - a1));
                HF(sceKernelMunmap(f, 0x10000));
            }
            sceKernelClose(fd);
        }
        unk(l).end();
    }
    {
        say("FX2 starting");
        Line l = head("FX2", ":1993 flexible 16K rw: vq");
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, PG, 0x3, 0) == 0) {
            vq_field(l, (uint64_t)m, (uint64_t)m);
            HF(sceKernelMunmap(m, PG));
        }
        unk(l).end();
    }
    {
        say("FX3 starting");
        Line l = head("FX3", ":2031 unmap middle: rest kept | :2047 fixed remap has old | :2056 overwrite has old");
        void* v = 0;
        if (sceKernelMapFlexibleMemory(&v, 3 * PG, 0x3, 0) == 0) {
            uint8_t* m = (uint8_t*)v;
            for (int p = 0; p < 3; p++)
                *(volatile uint32_t*)(m + p * PG) = 0x11111111;
            HF(sceKernelMunmap(m + PG, PG));
            const bool kept = *(volatile uint32_t*)m == 0x11111111 &&
                              *(volatile uint32_t*)(m + 2 * PG) == 0x11111111;
            l.c(kept ? 'y' : 'n');
            void* h = m + PG;
            const int32_t r = sceKernelMapFlexibleMemory(&h, PG, 0x3, 0x10);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                l.c(' ').c(*(volatile uint32_t*)(m + PG) == 0x11111111 ? 'y' : 'n');
            for (int p = 0; p < 3; p++)
                *(volatile uint32_t*)(m + p * PG) = 0x11111111;
            void* w = m;
            const int32_t r2 = sceKernelMapFlexibleMemory(&w, 3 * PG, 0x3, 0x10);
            l.s(" | ").c(ncode(r2));
            if (r2 == 0)
                l.c(' ').c(*(volatile uint32_t*)m == 0x11111111 ? 'y' : 'n');
            HF(sceKernelMunmap(m, 3 * PG));
        }
        unk(l).end();
    }
}

// ---- DT: memory_test DirectTest (test_100.cpp :2138) findings, inside a free 4 MiB area R. A
//      direct memory area prints as t<type>:<start>-<end> relative to R. ---------------------------------

static void dt_area(Line& l, long R, long at) {
    int32_t t = -1;
    long s = 0, e = 0;
    const int32_t r = sceKernelGetDirectMemoryType(at, &t, &s, &e);
    if (r != 0) {
        l.c(ncode(r));
        return;
    }
    l.c('t').dec(t).c(':').shex((long long)(s - R)).c('-').shex((long long)(e - R));
}

static long dt_alloc_at(long at, int32_t type) {
    long p = -1;
    return sceKernelAllocateDirectMemory(at, at + PG, PG, PG, type, &p) == 0 ? p : -1;
}

static void run_dt() {
    say("== DT memory_test DirectTest findings, relative to a free 4 MiB area R");
    const long R = av_free_area();
    if (R < 0) {
        say("DT   SKIP no free area");
        return;
    }
    {
        say("DT1 starting");
        Line l = head("DT1", ":2149 MapDirectMemory2 unallocated | :2184 vq of a direct map (off rel phys)");
        void* m = 0;
        int32_t r = sceKernelMapDirectMemory2(&m, PG, 0, 0x3, 0, R, PG);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        const long p = dt_alloc_at(R, 0);
        m = 0;
        if (p >= 0 && sceKernelMapDirectMemory(&m, PG, 0x3, 0, p, PG) == 0) {
            l.s(" | ");
            vq_field(l, (uint64_t)m, (uint64_t)m);
            unsigned char vi[0x60];
            out_prefill(vi, sizeof(vi));
            HF(sceKernelVirtualQuery(m, 0, vi, 0x48));
            uint64_t off = 0;
            for (int k = 7; k >= 0; k--)
                off = (off << 8) | vi[0x10 + k];
            l.s(" off-phys=").shex((long long)(off - (uint64_t)p));
            HF(sceKernelMunmap(m, PG));
        }
        if (p >= 0)
            HF(sceKernelReleaseDirectMemory(p, PG));
        unk(l).end();
    }
    {
        say("DT2 starting");
        Line l = head("DT2", ":2194 same phys twice: map2 | mirror | :2208 chk release: both u | :2223 contents after");
        const long p = dt_alloc_at(R, 0);
        void* a = 0;
        void* b = 0;
        if (p >= 0 && sceKernelMapDirectMemory(&a, PG, 0x3, 0, p, PG) == 0) {
            *(volatile uint32_t*)a = 0x5A5A1234;
            const int32_t r2 = sceKernelMapDirectMemory(&b, PG, 0x3, 0, p, PG);
            l.c(ncode(r2));
            if (r2 == 0)
                l.s(" | ").c(*(volatile uint32_t*)b == 0x5A5A1234 ? 'y' : 'n');
            l.s(" | ").c(ncode(sceKernelCheckedReleaseDirectMemory(p, PG))).c(' ');
            nu_page(l, a);
            if (r2 == 0) {
                l.c(',');
                nu_page(l, b);
            }
            const long q = dt_alloc_at(p, 0);
            void* c = 0;
            if (q == p && sceKernelMapDirectMemory(&c, PG, 0x3, 0, q, PG) == 0) {
                l.s(" | ").c(*(volatile uint32_t*)c == 0x5A5A1234 ? 'y' : 'n');
                HF(sceKernelMunmap(c, PG));
            }
            if (q >= 0)
                HF(sceKernelReleaseDirectMemory(q, PG));
        } else {
            l.s("SKIP");
            if (p >= 0)
                HF(sceKernelReleaseDirectMemory(p, PG));
        }
        unk(l).end();
    }
    {
        say("DT3 starting");
        Line l = head("DT3", ":2227 release middle page: pages | :2252 remap all: map | map2");
        long p = -1;
        void* m = 0;
        if (sceKernelAllocateDirectMemory(R, R + 3 * PG, 3 * PG, PG, 0, &p) == 0 &&
            sceKernelMapDirectMemory(&m, 3 * PG, 0x3, 0, p, PG) == 0) {
            HF(sceKernelReleaseDirectMemory(p + PG, PG));
            uint8_t* b = (uint8_t*)m;
            nu_page(l, b);
            l.c(',');
            nu_page(l, b + PG);
            l.c(',');
            nu_page(l, b + 2 * PG);
            HF(sceKernelMunmap(m, 3 * PG));
            void* m1 = 0;
            int32_t r = sceKernelMapDirectMemory(&m1, 3 * PG, 0x3, 0, p, PG);
            l.s(" | ").c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m1, 3 * PG));
            m1 = 0;
            r = sceKernelMapDirectMemory2(&m1, 3 * PG, -1, 0x3, 0, p, PG);
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m1, 3 * PG));
            HF(sceKernelReleaseDirectMemory(p, 3 * PG));
        } else {
            l.s("SKIP");
            if (p >= 0)
                HF(sceKernelReleaseDirectMemory(p, 3 * PG));
        }
        unk(l).end();
    }
    {
        say("DT4 starting");
        Line l = head("DT4", ":2264 backing for types 0-10: write, unmap, remap, same data");
        for (int32_t t = 0; t <= 10; t++) {
            const long p = dt_alloc_at(R, t);
            if (p < 0) {
                l.c('x');
                continue;
            }
            void* m = 0;
            const int32_t prot = t == 10 ? 0x1 : 0x3;
            if (sceKernelMapDirectMemory(&m, PG, prot, 0, p, PG) == 0) {
                if (t == 10) {
                    l.c('-'); // type 10 cannot be written by the CPU
                } else {
                    *(volatile uint32_t*)m = 0xC0DE0000u + (uint32_t)t;
                    HF(sceKernelMunmap(m, PG));
                    m = 0;
                    if (sceKernelMapDirectMemory(&m, PG, prot, 0, p, PG) == 0)
                        l.c(*(volatile uint32_t*)m == 0xC0DE0000u + (uint32_t)t ? 'y' : 'n');
                    else
                        l.c('m');
                }
                if (m)
                    HF(sceKernelMunmap(m, PG));
            } else {
                l.c('m');
            }
            HF(sceKernelReleaseDirectMemory(p, PG));
        }
        unk(l).end();
    }
    {
        say("DT5 starting");
        Line l = head("DT5", ":2323 map2 t3 on t0 page next to t3 page: areas | :2342 after munmap");
        const long a = dt_alloc_at(R, 0);
        const long b = dt_alloc_at(R + PG, 3);
        if (a >= 0 && b >= 0) {
            void* m = 0;
            const int32_t r = sceKernelMapDirectMemory2(&m, PG, 3, 0x3, 0, a, PG);
            l.c(ncode(r)).c(' ');
            dt_area(l, R, a);
            l.c(' ');
            dt_area(l, R, b);
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
            l.s(" | ");
            dt_area(l, R, a);
        } else {
            l.s("SKIP");
        }
        if (a >= 0)
            HF(sceKernelReleaseDirectMemory(a, PG));
        if (b >= 0)
            HF(sceKernelReleaseDirectMemory(b, PG));
        unk(l).end();
    }
    {
        say("DT6 starting");
        Line l = head("DT6", ":2370 type 10: map rw | r | gpu w | :2413 map2 to t10 with rw");
        const long p = dt_alloc_at(R, 10);
        static const int32_t prots[] = {0x3, 0x1, 0x20};
        for (int32_t pr : prots) {
            void* m = 0;
            const int32_t r = p >= 0 ? sceKernelMapDirectMemory(&m, PG, pr, 0, p, PG) : -1;
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        }
        if (p >= 0)
            HF(sceKernelReleaseDirectMemory(p, PG));
        const long q = dt_alloc_at(R, 0);
        void* m = 0;
        const int32_t r = q >= 0 ? sceKernelMapDirectMemory2(&m, PG, 10, 0x3, 0, q, PG) : -1;
        l.s(" | ").c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        if (q >= 0)
            HF(sceKernelReleaseDirectMemory(q, PG));
        unk(l).end();
    }
    {
        // DT9: DT6's type 10 with MAP_WRITABLE_WB_GARLIC (0x800000), the flag that lets the dmem
        // device map WB garlic memory with GPU write (fpPS4 kern dmem_map_set_mtype; DmemTest DF2
        // through /dev/dmem1): whether libkernel's functions pass it on. MapDirectMemory,
        // MapNamedDirectMemory and MapDirectMemory2 (type 10), prot 2 (CPU write), 20 (GPU write),
        // 30 (GPU read/write), 1 (read), each with flags 0 and 800000.
        say("DT9 starting");
        Line l = head("DT9", "type 10, prot 2 20 30 1, flags 0/800000: map | named | map2");
        static const int32_t prots[] = {0x2, 0x20, 0x30, 0x1};
        static const int32_t flagset[] = {0, 0x800000};
        long p = dt_alloc_at(R, 10);
        for (int api = 0; api < 3; api++) {
            if (api)
                l.s(" | ");
            if (api == 2 && p >= 0) {
                // MapDirectMemory2 sets the type itself: the same page again, allocated as type 0
                HF(sceKernelReleaseDirectMemory(p, PG));
                p = -1;
            }
            const long q = api == 2 ? dt_alloc_at(R, 0) : p;
            for (int32_t fl : flagset) {
                for (int32_t pr : prots) {
                    void* m = 0;
                    int32_t r = -1;
                    if (q >= 0) {
                        if (api == 0)
                            r = sceKernelMapDirectMemory(&m, PG, pr, fl, q, PG);
                        else if (api == 1)
                            r = sceKernelMapNamedDirectMemory(&m, PG, pr, fl, q, PG, "dt9");
                        else
                            r = sceKernelMapDirectMemory2(&m, PG, 10, pr, fl, q, PG);
                    }
                    l.c(ncode(r));
                    if (r == 0)
                        HF(sceKernelMunmap(m, PG));
                }
                l.c(' ');
            }
            if (api == 2 && q >= 0)
                HF(sceKernelReleaseDirectMemory(q, PG));
        }
        if (p >= 0)
            HF(sceKernelReleaseDirectMemory(p, PG));
        unk(l).end();
    }
    {
        // :2492 a t0 page whose type map2 makes 3, a t3 page, a gap, a t3 page; then a t3 allocation in
        // the gap: which areas merge
        say("DT7 starting");
        Line l = head("DT7", ":2492 areas after filling the gap: R | R+4000 | R+8000 | R+C000");
        const long a1 = dt_alloc_at(R, 0);
        const long a2 = dt_alloc_at(R + PG, 3);
        const long a4 = dt_alloc_at(R + 3 * PG, 3);
        void* m = 0;
        if (a1 >= 0 && sceKernelMapDirectMemory2(&m, PG, 3, 0x3, 0, a1, PG) == 0)
            HF(sceKernelMunmap(m, PG));
        const long a3 = dt_alloc_at(R + 2 * PG, 3);
        for (int i = 0; i < 4; i++) {
            dt_area(l, R, R + i * PG);
            l.c(' ');
        }
        // :2483 a checked release over all of them
        l.s("| ").c(ncode(sceKernelCheckedReleaseDirectMemory(R, 4 * PG)));
        (void)a2;
        (void)a3;
        (void)a4;
        HF(sceKernelReleaseDirectMemory(R, 4 * PG));
        unk(l).end();
    }
    {
        say("DT8 starting");
        Line l = head("DT8", ":2569 two unmerged t3 areas, one map2 -1 | :2587 one map2 t3: areas");
        const long a = dt_alloc_at(R, 0);
        const long b = dt_alloc_at(R + PG, 3);
        void* m = 0;
        if (a >= 0 && sceKernelMapDirectMemory2(&m, PG, 3, 0x3, 0, a, PG) == 0)
            HF(sceKernelMunmap(m, PG));
        if (a >= 0 && b >= 0) {
            m = 0;
            int32_t r = sceKernelMapDirectMemory2(&m, 2 * PG, -1, 0x3, 0, a, PG);
            l.c(ncode(r)).c(' ');
            dt_area(l, R, R);
            l.c(' ');
            dt_area(l, R, R + PG);
            if (r == 0)
                HF(sceKernelMunmap(m, 2 * PG));
            m = 0;
            r = sceKernelMapDirectMemory2(&m, 2 * PG, 3, 0x3, 0, a, PG);
            l.s(" | ").c(ncode(r)).c(' ');
            dt_area(l, R, R);
            l.c(' ');
            dt_area(l, R, R + PG);
            if (r == 0)
                HF(sceKernelMunmap(m, 2 * PG));
        } else {
            l.s("SKIP");
        }
        HF(sceKernelReleaseDirectMemory(R, 2 * PG));
        unk(l).end();
    }
}

// ---- CO: memory_test CoalescingTest (test_100.cpp :2610) findings. For each kind of mapping: two
//      outer pieces and two inner ones, then the middle one (outside-in), then a rename, an mprotect and
//      an mlock of the whole range. After each step the areas VirtualQuery reports inside the range
//      print as <start>-<end> in units of 0x1000 relative to the range. -------------------------------

static void co_scan(Line& l, uint64_t base, uint64_t size) {
    uint64_t cur = base;
    int n = 0;
    while (cur < base + size && n < 12) {
        unsigned char vi[0x60];
        out_prefill(vi, sizeof(vi));
        if (sceKernelVirtualQuery((void*)cur, 1, vi, 0x48) != 0)
            break;
        uint64_t st = 0, en = 0;
        for (int k = 7; k >= 0; k--) {
            st = (st << 8) | vi[k];
            en = (en << 8) | vi[8 + k];
        }
        if (st >= base + size)
            break;
        if (n)
            l.c(',');
        const uint64_t s0 = st < base ? base : st;
        const uint64_t e0 = en > base + size ? base + size : en;
        l.hex((s0 - base) >> 12).c('-').hex((e0 - base) >> 12);
        cur = en;
        n++;
    }
    if (n == 0)
        l.c('-');
}

// one kind: map(i) maps piece i (0..4) at its fixed place; pieces are mapped 0, 4, 1, 3, then 2
static void co_kind(const char* id, const char* name, uint64_t piece, int32_t (*map)(uint64_t at, int i),
                    int32_t mprot) {
    say(id);
    Line l = head(id, name);
    void* a = 0;
    if (sceKernelReserveVirtualRange(&a, 5 * piece, 0, 0) != 0) {
        l.s("SKIP").end();
        return;
    }
    const uint64_t base = (uint64_t)a;
    static const int order[] = {0, 4, 1, 3};
    for (int i : order)
        l.c(ncode(map(base + i * piece, i)));
    l.c(' ');
    co_scan(l, base, 5 * piece);
    l.s(" | ").c(ncode(map(base + 2 * piece, 2))).c(' ');
    co_scan(l, base, 5 * piece);
    l.s(" | name ").c(ncode(sceKernelSetVirtualRangeName((void*)base, 5 * piece, "Mapping"))).c(' ');
    co_scan(l, base, 5 * piece);
    l.s(" | prot ").c(ncode(sceKernelMprotect((void*)base, 5 * piece, mprot))).c(' ');
    co_scan(l, base, 5 * piece);
    l.s(" | mlock ").c(ncode(sceKernelMlock((void*)base, 5 * piece))).c(' ');
    co_scan(l, base, 5 * piece);
    HF(sceKernelMunmap((void*)base, 5 * piece));
    unk(l).end();
}

static int g_co_fd = -1;
static long g_co_R = -1;

static void run_co() {
    say("== CO memory_test coalescing findings: areas after each step, in 0x1000 units");
    co_kind("CO1", ":2683 anon 1010 p33", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0x33, 0x1010, -1, 0, &o);
    }, 0x3);
    co_kind("CO2", ":2860 reserve 111 (void+shared)", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0, 0x111, -1, 0, &o);
    }, 0x3);
    co_kind("CO3", ":2929 reserve 110 (void, no shared)", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0, 0x110, -1, 0, &o);
    }, 0x3);
    g_co_R = av_free_area();
    if (g_co_R >= 0) {
        co_kind("CO4", ":2986 direct 10 p33 (neighbouring phys)", 0x20000, [](uint64_t at, int i) {
            long p = -1;
            const long want = g_co_R + i * 0x20000;
            int32_t r = sceKernelAllocateDirectMemory(want, want + 0x20000, 0x20000, 0x20000, 0, &p);
            if (r != 0)
                return r;
            void* o = (void*)at;
            r = sceKernelMapDirectMemory(&o, 0x20000, 0x33, 0x10, p, 0);
            if (r != 0)
                HF(sceKernelReleaseDirectMemory(p, 0x20000));
            return r;
        }, 0x3);
        HF(sceKernelReleaseDirectMemory(g_co_R, 5 * 0x20000));
    }
    char path[64];
    mf_named(path, "dmem_co.bin");
    g_co_fd = sceKernelOpen(path, 0x0602, 0777);
    if (g_co_fd >= 0) {
        static unsigned char buf[0x4000];
        for (int k = 0; k < 0x4000; k++)
            buf[k] = (unsigned char)k;
        for (int part = 0; part < 0x40000 / 0x4000; part++)
            sceKernelWrite(g_co_fd, buf, sizeof(buf));
        co_kind("CO5", ":3169 file 10 rw (no shared)", 0x4000, [](uint64_t at, int i) {
            void* o = 0;
            return sceKernelMmap((void*)at, 0x4000, 0x3, 0x10, g_co_fd, 0x20000 + i * 0x4000, &o);
        }, 0x1);
        co_kind("CO6", ":3344 file 11 rw (shared)", 0x4000, [](uint64_t at, int i) {
            void* o = 0;
            return sceKernelMmap((void*)at, 0x4000, 0x3, 0x11, g_co_fd, 0x20000 + i * 0x4000, &o);
        }, 0x1);
        co_kind("CO7", ":3392 file 10 r (no shared)", 0x4000, [](uint64_t at, int i) {
            void* o = 0;
            return sceKernelMmap((void*)at, 0x4000, 0x1, 0x10, g_co_fd, 0x20000 + i * 0x4000, &o);
        }, 0x1);
        sceKernelClose(g_co_fd);
    }
    // CO1 and CO4 again with CPU-only protection: does the GPU protection keep them apart?
    co_kind("CO9", "CO1 with p3: anon 1010", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0x3, 0x1010, -1, 0, &o);
    }, 0x1);
    g_co_R = av_free_area();
    if (g_co_R >= 0) {
        co_kind("CO10", "CO4 with p3: direct 10 (neighbouring phys)", 0x20000, [](uint64_t at, int i) {
            long p = -1;
            const long want = g_co_R + i * 0x20000;
            int32_t r = sceKernelAllocateDirectMemory(want, want + 0x20000, 0x20000, 0x20000, 0, &p);
            if (r != 0)
                return r;
            void* o = (void*)at;
            r = sceKernelMapDirectMemory(&o, 0x20000, 0x3, 0x10, p, 0);
            if (r != 0)
                HF(sceKernelReleaseDirectMemory(p, 0x20000));
            return r;
        }, 0x1);
        HF(sceKernelReleaseDirectMemory(g_co_R, 5 * 0x20000));
    }
    // reservations in the middle of a larger range (pieces 1-5 of 7): left to right (1, 2), right to
    // left (5, 4), then the middle (3); the areas after each step
    for (int shared = 1; shared >= 0; shared--) {
        say(shared ? "CO11" : "CO12");
        Line l = head(shared ? "CO11" : "CO12",
                      shared ? "void 111 in a 7-piece range: 1,2 | 5,4 | 3" : "void 110 in a 7-piece range: 1,2 | 5,4 | 3");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 7 * 0x20000, 0, 0) == 0) {
            const uint64_t b = (uint64_t)a;
            const int32_t fl = shared ? 0x111 : 0x110;
            auto put = [&](int i) {
                void* o = 0;
                l.c(ncode(sceKernelMmap((void*)(b + i * 0x20000), 0x20000, 0, fl, -1, 0, &o)));
            };
            put(1);
            put(2);
            l.c(' ');
            co_scan(l, b, 7 * 0x20000);
            l.s(" | ");
            put(5);
            put(4);
            l.c(' ');
            co_scan(l, b, 7 * 0x20000);
            l.s(" | ");
            put(3);
            l.c(' ');
            co_scan(l, b, 7 * 0x20000);
            HF(sceKernelMunmap(a, 7 * 0x20000));
        }
        unk(l).end();
    }
    // does a reservation ending at the end of the reserved range merge? a) 5-piece range: piece 4
    // (the end) then 3; b) a new 5-piece range: 3 then 4; c) a 7-piece range: 3 then 4 (not at the end)
    for (int shared = 1; shared >= 0; shared--) {
        say(shared ? "CO13" : "CO14");
        Line l = head(shared ? "CO13" : "CO14",
                      shared ? "void 111: a) 5 pieces: 4,3 | b) 5 pieces: 3,4 | c) 7 pieces: 3,4"
                             : "void 110: a) 5 pieces: 4,3 | b) 5 pieces: 3,4 | c) 7 pieces: 3,4");
        const int32_t fl = shared ? 0x111 : 0x110;
        struct Case {
            int pieces, first, second;
        };
        static const Case cases[] = {{5, 4, 3}, {5, 3, 4}, {7, 3, 4}};
        for (const Case& c : cases) {
            void* a = 0;
            if (sceKernelReserveVirtualRange(&a, c.pieces * 0x20000, 0, 0) != 0) {
                l.s("SKIP | ");
                continue;
            }
            const uint64_t b = (uint64_t)a;
            const int order[] = {c.first, c.second};
            for (int i : order) {
                void* o = 0;
                l.c(ncode(sceKernelMmap((void*)(b + i * 0x20000), 0x20000, 0, fl, -1, 0, &o)));
            }
            l.c(' ');
            co_scan(l, b, c.pieces * 0x20000);
            l.s(" | ");
            HF(sceKernelMunmap(a, c.pieces * 0x20000));
        }
        unk(l).end();
    }
    // :3441 NoCoalesce reservations, the middle one without the flag
    co_kind("CO8", ":3441 reserve 400111, middle 111", 0x20000, [](uint64_t at, int i) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0, i == 2 ? 0x111 : 0x400111, -1, 0, &o);
    }, 0x3);
}

// ---- PT / TP: memory_test ProtectTest (test_100.cpp :3568) and TypeProtectTest (:4054) findings. No
//      GPU protection is ever given to reserved memory (:3689: that hangs the whole PS4). Areas print as
//      in CO. -----------------------------------------------------------------------------------------

static void run_pt_tp() {
    say("== PT/TP memory_test protect / type protect findings");
    {
        say("PT1 starting");
        Line l = head("PT1", ":3663 reserved: mprotect piece 2 rw | pieces 1,3 rw | whole 0 (areas, prot of piece 2)");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 5 * 0x20000, 0, 0) == 0) {
            const uint64_t b = (uint64_t)a;
            l.c(ncode(sceKernelMprotect((void*)(b + 2 * 0x20000), 0x20000, 0x3))).c(' ');
            co_scan(l, b, 5 * 0x20000);
            l.s(" p=").hex((uint32_t)sb_read_vprot((void*)(b + 2 * 0x20000)));
            l.s(" | ").c(ncode(sceKernelMprotect((void*)(b + 0x20000), 0x20000, 0x3)));
            l.c(ncode(sceKernelMprotect((void*)(b + 3 * 0x20000), 0x20000, 0x3))).c(' ');
            co_scan(l, b, 5 * 0x20000);
            l.s(" | ").c(ncode(sceKernelMprotect((void*)b, 5 * 0x20000, 0x0))).c(' ');
            co_scan(l, b, 5 * 0x20000);
            HF(sceKernelMunmap(a, 5 * 0x20000));
        }
        unk(l).end();
    }
    {
        // :3899 one mprotect over a flexible, a direct and an anon mapping with a free gap and spare
        // space after them
        say("PT2 starting");
        Line l = head("PT2", ":3899 mprotect r over flex, direct, gap, anon: prot of each | areas");
        void* a = 0;
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        if (pa >= 0 && sceKernelReserveVirtualRange(&a, 5 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            HF(sceKernelMunmap(a, 5 * PG));
            void* f = b;
            void* d = b + PG;
            void* n = b + 3 * PG;
            HF(sceKernelMapFlexibleMemory(&f, PG, 0x3, 0x10));
            HF(sceKernelMapDirectMemory(&d, PG, 0x3, 0x10, pa, PG));
            HF(sceKernelMmap(b + 3 * PG, PG, 0x3, 0x1012, -1, 0, &n));
            l.c(ncode(sceKernelMprotect(b, 5 * PG, 0x1))).c(' ');
            for (int i = 0; i < 4; i++) {
                nu_page(l, b + i * PG);
                l.c(i < 3 ? ',' : ' ');
            }
            l.s("| ");
            co_scan(l, (uint64_t)b, 5 * PG);
            HF(sceKernelMunmap(b, 5 * PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        // :3996 mprotect alignment: from +3000 for 10000, and from +1000 for F000; pages 0-5 after
        say("PT4 starting");
        Line l = head("PT4", ":4011 mprotect r +3000 len 10000: pages 0-5 | :4033 +1000 len F000");
        void* v = 0;
        if (sceKernelMapFlexibleMemory(&v, 6 * PG, 0x3, 0) == 0) {
            uint8_t* b = (uint8_t*)v;
            l.c(ncode(sceKernelMprotect(b + 0x3000, 0x10000, 0x1))).c(' ');
            for (int i = 0; i < 6; i++)
                nu_page(l, b + i * PG);
            HF(sceKernelMprotect(b, 6 * PG, 0x3));
            l.s(" | ").c(ncode(sceKernelMprotect(b + 0x1000, 0xF000, 0x1))).c(' ');
            for (int i = 0; i < 6; i++)
                nu_page(l, b + i * PG);
            HF(sceKernelMunmap(b, 6 * PG));
        }
        unk(l).end();
    }
    {
        say("TP1 starting");
        Line l = head("TP1", ":4183 mtypeprotect t10 r | mprotect rw | :4196 mtypeprotect t0 rw | type");
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG) == 0) {
            l.c(ncode(sceKernelMtypeprotect(m, PG, 10, 0x1)));
            l.s(" | ").c(ncode(sceKernelMprotect(m, PG, 0x3)));
            l.s(" | ").c(ncode(sceKernelMtypeprotect(m, PG, 0, 0x3)));
            int32_t t = -1;
            long s0 = 0, e0 = 0;
            HF(sceKernelGetDirectMemoryType(pa, &t, &s0, &e0));
            l.s(" | t").dec(t);
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        // :4205 one direct mapping of 3 pages, type 3 on the middle page, then type 1 on all
        say("TP2 starting");
        Line l = head("TP2", ":4213 middle t3: vm areas, dmem areas | :4261 all t1: vm areas, dmem areas");
        const long R = av_free_area();
        long p = -1;
        void* m = 0;
        if (R >= 0 && sceKernelAllocateDirectMemory(R, R + 3 * PG, 3 * PG, PG, 0, &p) == 0 &&
            sceKernelMapDirectMemory(&m, 3 * PG, 0x3, 0, p, PG) == 0) {
            uint8_t* b = (uint8_t*)m;
            l.c(ncode(sceKernelMtypeprotect(b + PG, PG, 3, 0x3))).c(' ');
            co_scan(l, (uint64_t)b, 3 * PG);
            l.c(' ');
            for (int i = 0; i < 3; i++) {
                dt_area(l, R, p + i * PG);
                l.c(i < 2 ? ',' : ' ');
            }
            l.s("| ").c(ncode(sceKernelMtypeprotect(b, 3 * PG, 1, 0x3))).c(' ');
            co_scan(l, (uint64_t)b, 3 * PG);
            l.c(' ');
            for (int i = 0; i < 3; i++) {
                dt_area(l, R, p + i * PG);
                l.c(i < 2 ? ',' : ' ');
            }
            HF(sceKernelMunmap(m, 3 * PG));
        } else {
            l.s("SKIP");
        }
        if (p >= 0)
            HF(sceKernelReleaseDirectMemory(p, 3 * PG));
        unk(l).end();
    }
    {
        say("TP3 starting");
        Line l = head("TP3", ":4301 flex t11 | flex t0 | :4316 reserved t0 | :4323 free t0");
        void* f = 0;
        if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) == 0) {
            l.c(ncode(sceKernelMtypeprotect(f, PG, 11, 0x3)));
            l.c(ncode(sceKernelMtypeprotect(f, PG, 0, 0x3)));
            HF(sceKernelMunmap(f, PG));
        }
        void* r = 0;
        if (sceKernelReserveVirtualRange(&r, PG, 0, 0) == 0) {
            l.c(ncode(sceKernelMtypeprotect(r, PG, 0, 0x3)));
            HF(sceKernelMunmap(r, PG));
            l.c(ncode(sceKernelMtypeprotect(r, PG, 0, 0x3)));
        }
        unk(l).end();
    }
}

// ---- FW / TL / TF: memory_test per-SDK findings (test_170..test_550.cpp) at our SDK version, the
//      TLOU2 pattern (test_550.cpp :148, scaled from 4 GiB to 64 MiB) and TestFileMappings (:242). -----

// FW6: five creators at five call sites, calling the real function (not through SB), so their mappings
// get five different caller names
#pragma push_macro("sceKernelMmap")
#undef sceKernelMmap
__attribute__((noinline)) static int32_t fw6_a(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x3, 0x1012, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fw6_b(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x3, 0x1012, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fw6_c(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x3, 0x1012, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fw6_d(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x3, 0x1012, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fw6_e(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x3, 0x1012, -1, 0, &o);
}
#pragma pop_macro("sceKernelMmap")

// FW7-FW9: the same creators as FW6 do (the real functions, not through SB), for mappings that do
// not count against the budget: a direct mapping and an inaccessible anonymous one, each from two
// call sites (fw7_a / fw7_b, fw9_a / fw9_b), so the two pages get different callers
#pragma push_macro("sceKernelMapDirectMemory")
#pragma push_macro("sceKernelMmap")
#undef sceKernelMapDirectMemory
#undef sceKernelMmap
__attribute__((noinline)) static int32_t fw7_a(void* at, long pa) {
    void* o = at;
    return sceKernelMapDirectMemory(&o, PG, 0x3, 0x10, pa, PG);
}
__attribute__((noinline)) static int32_t fw7_b(void* at, long pa) {
    void* o = at;
    return sceKernelMapDirectMemory(&o, PG, 0x3, 0x10, pa, PG);
}
__attribute__((noinline)) static int32_t fw9_a(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x0, 0x1012, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fw9_b(void* at) {
    void* o = 0;
    return sceKernelMmap(at, PG, 0x0, 0x1012, -1, 0, &o);
}
// FR (round 127): two call sites with the prot and flags given, for the rename / mprotect matrix
__attribute__((noinline)) static int32_t fr_a(void* at, int32_t prot, int32_t flags) {
    void* o = 0;
    return sceKernelMmap(at, PG, prot, flags, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fr_b(void* at, int32_t prot, int32_t flags) {
    void* o = 0;
    return sceKernelMmap(at, PG, prot, flags, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fr_c(void* at, int32_t prot, int32_t flags) {
    void* o = 0;
    return sceKernelMmap(at, PG, prot, flags, -1, 0, &o);
}
__attribute__((noinline)) static int32_t fr_d(void* at, int32_t prot, int32_t flags) {
    void* o = 0;
    return sceKernelMmap(at, PG, prot, flags, -1, 0, &o);
}
// The name of the page at `at`, as one of: a, b, c, d the call site name ("anon:" and an address
// inside fr_a, fr_b, fr_c, fr_d), M "Mapping" (what the FR probes rename to), 0 no name, - not reported
// by VirtualQuery, otherwise the name in quotes (a call site name of another function as
// "anon:<12x>").
static void fr_name(Line& l, const void* at) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    if (sceKernelVirtualQuery(at, 0, vi, 0x48) != 0) {
        l.c('-');
        return;
    }
    const char* nm = (const char*)vi + 0x21;
    if (nm[0] == 0) {
        l.c('0');
        return;
    }
    const char* mp = "Mapping";
    int k = 0;
    while (mp[k] && nm[k] == mp[k])
        k++;
    if (mp[k] == 0 && nm[k] == 0) {
        l.c('M');
        return;
    }
    bool addr = nm[0] == 'a' && nm[1] == 'n' && nm[2] == 'o' && nm[3] == 'n' && nm[4] == ':' &&
                nm[17] == 0;
    uint64_t v = 0;
    for (k = 5; addr && k < 17; k++) {
        const char ch = nm[k];
        addr = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
        v = (v << 4) | (uint64_t)(ch >= 'a' ? ch - 'a' + 10 : ch - '0');
    }
    if (addr) {
        // The function whose start is the nearest below the address. (Round 129 took the first
        // of the three within 0x100 bytes: they are small and lie one after another, so every
        // call site printed as 'a'.)
        static int32_t (*const fns[4])(void*, int32_t, int32_t) = {fr_a, fr_b, fr_c, fr_d};
        int best = -1;
        for (int i = 0; i < 4; i++) {
            const uint64_t f = (uint64_t)fns[i];
            if (v > f && v - f < 0x100 && (best < 0 || f > (uint64_t)fns[best]))
                best = i;
        }
        if (best >= 0) {
            l.c((char)('a' + best));
            return;
        }
        l.s("\"anon:<12x>\"");
        l.lay().c(' ').s(nm).beh();
        return;
    }
    l.c('"');
    for (k = 0; k < 32 && nm[k]; k++)
        l.c(nm[k] >= 0x20 && nm[k] < 0x7F ? nm[k] : '?');
    l.c('"');
}
#pragma pop_macro("sceKernelMmap")
#pragma pop_macro("sceKernelMapDirectMemory")

// the whole flexible budget used up: 16 MiB pieces, then 16 KiB pieces; returns the count
static int fw_use_budget(void** maps, uint64_t* lens, int cap) {
    int n = 0;
    static const uint64_t chunks[] = {0x1000000ull, 0x4000ull};
    for (uint64_t chunk : chunks) {
        while (n < cap) {
            void* m = 0;
            if (sceKernelMapFlexibleMemory(&m, chunk, 0x3, 0) != 0)
                break;
            maps[n] = m;
            lens[n++] = chunk;
        }
    }
    return n;
}

// FR13-FR18: one of the six orders (see run_fw_tl_tf). A function of its own from round 135: the
// short run of round 135 called it for the orders whose result changes above SDK 5.50.
static void fr3_probe(int t) {
    static const char* const ids3[6] = {"FR13", "FR14", "FR15", "FR16", "FR17", "FR18"};
    static const char* const names3[6] = {"noacc 3 sites, order L M R", "noacc 3 sites, order R M L",
                                          "noacc 3 sites, order M R L", "noacc 3 sites, order M L R",
                                          "noacc 3 sites, order L R M", "noacc 3 sites, order R L M"};
    // page index (0 L, 1 M, 2 R) in creation order
    static const int order3[6][3] = {{0, 1, 2}, {2, 1, 0}, {1, 2, 0},
                                     {1, 0, 2}, {0, 2, 1}, {2, 0, 1}};
    static int32_t (*const site3[3])(void*, int32_t, int32_t) = {fr_a, fr_b, fr_c};
    Line l = head(ids3[t], names3[t]);
    void* a = 0;
    if (sceKernelReserveVirtualRange(&a, 3 * PG, 0, 0) != 0) {
        l.s("SKIP").end();
        return;
    }
    uint8_t* b = (uint8_t*)a;
    // page i is always made from site i (L from fr_a, M from fr_b, R from fr_c)
    for (int k = 0; k < 3; k++) {
        const int pg = order3[t][k];
        l.c(ncode(site3[pg](b + pg * PG, 0x0, 0x1012)));
    }
    auto names3p = [&]() {
        l.s(" n=");
        for (int k = 0; k < 3; k++)
            fr_name(l, b + k * PG);
    };
    l.c(' ');
    co_scan(l, (uint64_t)b, 3 * PG);
    names3p();
    l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 3 * PG, "Mapping"))).c(' ');
    co_scan(l, (uint64_t)b, 3 * PG);
    names3p();
    HF(sceKernelMunmap(b, 3 * PG));
    l.end();
}

// FR21-FR33: the cases and the probe (see run_fw_tl_tf for what each line separates). At file
// scope from round 135: that round's short run called the probe for single cases.
struct FrCase {
    const char* id;
    const char* name;
    int32_t prot, flags;
    int margin; // reserved pages kept on each side of the pages
    int n;
    int order[4];
    int nren;
    int ren[3][2]; // first page, pages
};
static const FrCase g_fr2[13] = {
    {"FR21", "noacc 4 sites, order B C D A, rename all", 0x0, 0x1012, 0, 4, {1, 2, 3, 0}, 1,
     {{0, 4}}},
    {"FR22", "noacc 4 sites, order B C D A, rename B-D", 0x0, 0x1012, 0, 4, {1, 2, 3, 0}, 1,
     {{1, 3}}},
    {"FR23", "noacc 3 sites, order B C D (A not mapped), rename B-D", 0x0, 0x1012, 0, 4,
     {1, 2, 3, -1}, 1, {{1, 3}}},
    {"FR24", "noacc 4 sites, order A C B D, rename all", 0x0, 0x1012, 0, 4, {0, 2, 1, 3}, 1,
     {{0, 4}}},
    {"FR25", "noacc order M R L, rename R, then M, then L", 0x0, 0x1012, 0, 3,
     {1, 2, 0, -1}, 3, {{2, 1}, {1, 1}, {0, 1}}},
    {"FR26", "noacc order M R L, rename L, then M, then R", 0x0, 0x1012, 0, 3,
     {1, 2, 0, -1}, 3, {{0, 1}, {1, 1}, {2, 1}}},
    {"FR27", "noacc order M R L, rename M-R, then L", 0x0, 0x1012, 0, 3, {1, 2, 0, -1}, 2,
     {{1, 2}, {0, 1}}},
    {"FR28", "noacc order M R L, a reserved page on each side, rename all", 0x0, 0x1012, 1,
     3, {1, 2, 0, -1}, 1, {{0, 3}}},
    {"FR29", "noacc order R L, a reserved page on each side, rename both", 0x0, 0x1012, 1, 2,
     {1, 0, -1, -1}, 1, {{0, 2}}},
    {"FR30", "void+shared 2 sites, left first, rename both", 0x0, 0x111, 0, 2,
     {0, 1, -1, -1}, 1, {{0, 2}}},
    {"FR31", "void+shared 2 sites, right first, rename both", 0x0, 0x111, 0, 2,
     {1, 0, -1, -1}, 1, {{0, 2}}},
    {"FR32", "void 3 sites, order M R L, rename all", 0x0, 0x110, 0, 3, {1, 2, 0, -1}, 1,
     {{0, 3}}},
    {"FR33", "void 3 sites, order R M L, rename all", 0x0, 0x110, 0, 3, {2, 1, 0, -1}, 1,
     {{0, 3}}},
};
static void fr_case_probe(const FrCase& fc) {
    static int32_t (*const site4[4])(void*, int32_t, int32_t) = {fr_a, fr_b, fr_c, fr_d};
    Line l = head(fc.id, fc.name);
    const int total = fc.n + 2 * fc.margin;
    void* a = 0;
    if (sceKernelReserveVirtualRange(&a, (size_t)total * PG, 0, 0) != 0) {
        l.s("SKIP").end();
        return;
    }
    uint8_t* b = (uint8_t*)a + (size_t)fc.margin * PG;
    for (int k = 0; k < 4 && fc.order[k] >= 0; k++) {
        const int pg = fc.order[k];
        l.c(ncode(site4[pg](b + (size_t)pg * PG, fc.prot, fc.flags)));
    }
    auto state = [&]() {
        l.c(' ');
        co_scan(l, (uint64_t)b, (uint64_t)fc.n * PG);
        l.s(" n=");
        for (int k = 0; k < fc.n; k++)
            fr_name(l, b + (size_t)k * PG);
    };
    state();
    for (int k = 0; k < fc.nren; k++) {
        l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b + (size_t)fc.ren[k][0] * PG,
                                                        (size_t)fc.ren[k][1] * PG,
                                                        "Mapping")));
        state();
    }
    HF(sceKernelMunmap(a, (size_t)total * PG));
    l.end();
}

static void run_fw_tl_tf() {
    say("== FW/TL/TF memory_test per-SDK findings at our SDK version, TLOU2 pattern, file mappings");
    {
        say("FW1 starting");
        Line l = head("FW1", "170:21 null+fixed: mmap | flex | direct | pool reserve | reserve range");
        void* m = 0;
        int32_t r = sceKernelMmap(0, PG, 0x3, 0x1012, -1, 0, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMapFlexibleMemory(&m, PG, 0x3, 0x10);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        m = 0;
        r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x10, pa, PG) : -1;
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        release_all(pa, 1);
        m = 0;
        r = sceKernelMemoryPoolReserve(0, 0x200000, 0, 0x10, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 0x200000));
        m = 0;
        r = sceKernelReserveVirtualRange(&m, 0x200000, 0x10, 0);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 0x200000));
        unk(l).end();
    }
    {
        say("FW2 starting");
        Line l = head("FW2", "200:118 one dmem map of 4 pages: areas | mprotect p1 r: areas, qp range | back | mtype p1 t3 | back");
        const long R = av_free_area();
        long p = -1;
        void* m = 0;
        if (R >= 0 && sceKernelAllocateDirectMemory(R, R + 4 * PG, 4 * PG, PG, 0, &p) == 0 &&
            sceKernelMapDirectMemory(&m, 4 * PG, 0x3, 0, p, PG) == 0) {
            const uint64_t b = (uint64_t)m;
            co_scan(l, b, 4 * PG);
            l.s(" | ").c(ncode(sceKernelMprotect((void*)(b + PG), PG, 0x1))).c(' ');
            co_scan(l, b, 4 * PG);
            void* s0 = 0;
            void* e0 = 0;
            int32_t pr = 0;
            if (sceKernelQueryMemoryProtection((void*)(b + PG), &s0, &e0, &pr) == 0)
                l.s(" qp ").hex(((uint64_t)s0 - b) >> 12).c('-').hex(((uint64_t)e0 + 1 - b) >> 12);
            l.s(" | ").c(ncode(sceKernelMprotect((void*)(b + PG), PG, 0x3))).c(' ');
            co_scan(l, b, 4 * PG);
            l.s(" | ").c(ncode(sceKernelMtypeprotect((void*)(b + PG), PG, 3, 0x3))).c(' ');
            co_scan(l, b, 4 * PG);
            l.s(" | ").c(ncode(sceKernelMtypeprotect((void*)(b + PG), PG, 0, 0x3))).c(' ');
            co_scan(l, b, 4 * PG);
            HF(sceKernelMunmap(m, 4 * PG));
        } else {
            l.s("SKIP");
        }
        if (p >= 0)
            HF(sceKernelReleaseDirectMemory(p, 4 * PG));
        unk(l).end();
    }
    {
        say("FW3 starting");
        Line l = head("FW3", "250:24 page mapped, again: direct | named | direct+stack | named+stack");
        int32_t rr = 0;
        const long pa = alloc(1, 0, &rr);
        void* first = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&first, PG, 0x3, 0, pa, PG) == 0) {
            void* m[4] = {0, 0, 0, 0};
            int32_t r[4];
            r[0] = sceKernelMapDirectMemory(&m[0], PG, 0x3, 0, pa, PG);
            r[1] = sceKernelMapNamedDirectMemory(&m[1], PG, 0x3, 0, pa, PG, "fw3");
            r[2] = sceKernelMapDirectMemory(&m[2], PG, 0x3, 0x400, pa, PG);
            r[3] = sceKernelMapNamedDirectMemory(&m[3], PG, 0x3, 0x400, pa, PG, "fw3");
            for (int i = 0; i < 4; i++) {
                l.c(ncode(r[i]));
                if (r[i] == 0)
                    HF(sceKernelMunmap(m[i], PG));
            }
            HF(sceKernelMunmap(first, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("FW4 starting");
        Line l = head("FW4", "300:41 anon fixed over FC00000000 | :69 anon hint above | :94 direct fixed over | hint above");
        void* m = (void*)(0xFC00000000ull - PG);
        int32_t r = sceKernelMmap(m, 2 * PG, 0x3, 0x1012, -1, 0, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, 2 * PG));
        m = 0;
        r = sceKernelMmap((void*)0xFC00000000ull, PG, 0x3, 0x1002, -1, 0, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        int32_t rr = 0;
        const long pa = alloc(2, 0, &rr);
        if (pa >= 0) {
            m = (void*)(0xFC00000000ull - PG);
            r = sceKernelMapDirectMemory(&m, 2 * PG, 0x3, 0x10, pa, PG);
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, 2 * PG));
            m = (void*)0xFC00000000ull;
            r = sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG);
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 2);
        unk(l).end();
    }
    {
        say("FW5 starting");
        Line l = head("FW5", "350:19 budget used: flex 16K | anon 16K | /data file 16K");
        static void* maps[2048];
        static uint64_t lens[2048];
        const int n = fw_use_budget(maps, lens, 2048);
        void* m = 0;
        int32_t r = sceKernelMapFlexibleMemory(&m, PG, 0x3, 0);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        m = 0;
        r = sceKernelMmap(0, PG, 0x3, 0x1002, -1, 0, &m);
        l.c(ncode(r));
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        char path[64];
        mf_make_10k(path);
        const int fd = sceKernelOpen(path, 0, 0);
        if (fd >= 0) {
            m = 0;
            r = sceKernelMmap(0, PG, 0x1, 0x1, fd, 0, &m);
            l.c(ncode(r));
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
            sceKernelClose(fd);
        }
        for (int i = 0; i < n; i++)
            HF(sceKernelMunmap(maps[i], lens[i]));
        unk(l).end();
    }
    {
        say("FW6 starting");
        Line l = head("FW6", "550:82 five anon maps, five call sites: areas | renamed: areas");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 5 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fw6_a(b))).c(ncode(fw6_b(b + PG))).c(ncode(fw6_c(b + 2 * PG)));
            l.c(ncode(fw6_d(b + 3 * PG))).c(ncode(fw6_e(b + 4 * PG))).c(' ');
            co_scan(l, (uint64_t)b, 5 * PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 5 * PG, "Mapping"))).c(' ');
            co_scan(l, (uint64_t)b, 5 * PG);
            HF(sceKernelMunmap(b, 5 * PG));
        }
        unk(l).end();
    }
    // FW7-FW9: two mappings at two call sites, renamed to one name. fpPS4 kern vm_map_simplify_entry
    // compares the caller (anon_addr) below SDK 5.50 only and the name always: FW6's mappings never
    // merge (they count against the budget), these do not.
    {
        say("FW7 starting");
        Line l = head("FW7", "two direct maps, two call sites: areas | renamed: areas");
        int32_t rr = 0;
        const long pa = alloc(2, 3, &rr);
        void* a = 0;
        if (pa >= 0 && sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fw7_a(b, pa))).c(ncode(fw7_b(b + PG, pa + PG))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping"))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            HF(sceKernelMunmap(b, 2 * PG));
        }
        release_all(pa, 2);
        unk(l).end();
    }
    {
        say("FW8 starting");
        Line l = head("FW8", "two direct maps, one call site: areas | renamed: areas");
        int32_t rr = 0;
        const long pa = alloc(2, 3, &rr);
        void* a = 0;
        if (pa >= 0 && sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fw7_a(b, pa))).c(ncode(fw7_a(b + PG, pa + PG))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping"))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            HF(sceKernelMunmap(b, 2 * PG));
        }
        release_all(pa, 2);
        unk(l).end();
    }
    {
        say("FW9 starting");
        Line l = head("FW9", "two no-access anon maps, two call sites: areas | renamed: areas");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fw9_a(b))).c(ncode(fw9_b(b + PG))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping"))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            HF(sceKernelMunmap(b, 2 * PG));
        }
        unk(l).end();
    }
    {
        // FW10: FW9 in the other order, the right page first, then the left one (two call sites).
        // FW9's pages merge once renamed, CO3 and CO16's do not (round 124): whether a new anonymous
        // mapping extends only its left neighbour (then these two stay apart), as a vm object would
        say("FW10 starting");
        Line l = head("FW10", "FW9 right page first: areas | renamed: areas");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) == 0) {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fw9_b(b + PG))).c(ncode(fw9_a(b))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping"))).c(' ');
            co_scan(l, (uint64_t)b, 2 * PG);
            HF(sceKernelMunmap(b, 2 * PG));
        }
        unk(l).end();
    }
    {
        // FR1-FR12 (round 127): what decides whether two adjacent pages that stayed apart at creation
        // merge later. FW9 (left page first, two call sites) merges after a rename at every SDK,
        // FW10 (right first) only from 5.50, CO3 and CO16 (one call site, kept apart by the creation
        // rules) never. Two pages in a reserved range; type: no-access anonymous (0x1012 prot 0) |
        // anonymous rw (0x1012 prot 3) | void reservation (0x110); call sites: one (fr_a twice) | two
        // (fr_a, fr_b); order: left page first | right page first. Each line: areas after creation |
        // after a rename of both || a fresh pair: areas after creation | after mprotect of both to
        // the same protection. Round 128: after each areas list " n=" and the name of the left and
        // the right page (fr_name: a, b the call site, M the new name), so that what kept two pages
        // apart, or let them merge, is on the line.
        struct Kind {
            int32_t prot, flags;
        };
        static const Kind kinds[3] = {{0x0, 0x1012}, {0x3, 0x1012}, {0x0, 0x110}};
        static const char* const ids[12] = {"FR1", "FR2", "FR3", "FR4",  "FR5",  "FR6",
                                            "FR7", "FR8", "FR9", "FR10", "FR11", "FR12"};
        static const char* const names[12] = {
            "noacc, 1 site, left first", "noacc, 1 site, right first",
            "noacc, 2 sites, left first", "noacc, 2 sites, right first",
            "anon rw, 1 site, left first", "anon rw, 1 site, right first",
            "anon rw, 2 sites, left first", "anon rw, 2 sites, right first",
            "void, 1 site, left first", "void, 1 site, right first",
            "void, 2 sites, left first", "void, 2 sites, right first"};
        for (int t = 0; t < 3; t++) {
            for (int v = 0; v < 4; v++) {
                const bool two_sites = v >= 2, right_first = (v & 1) != 0;
                Line l = head(ids[t * 4 + v], names[t * 4 + v]);
                const Kind kd = kinds[t];
                // make one pair; returns its base or 0
                auto pair = [&]() -> uint8_t* {
                    void* a = 0;
                    if (sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) != 0)
                        return nullptr;
                    uint8_t* b = (uint8_t*)a;
                    uint8_t* first = right_first ? b + PG : b;
                    uint8_t* second = right_first ? b : b + PG;
                    const int32_t r1 = fr_a(first, kd.prot, kd.flags);
                    const int32_t r2 = two_sites ? fr_b(second, kd.prot, kd.flags)
                                                 : fr_a(second, kd.prot, kd.flags);
                    l.c(ncode(r1)).c(ncode(r2)).c(' ');
                    return b;
                };
                uint8_t* b = pair();
                if (!b) {
                    l.s("SKIP").end();
                    continue;
                }
                auto names2 = [&](uint8_t* at) {
                    l.s(" n=");
                    fr_name(l, at);
                    fr_name(l, at + PG);
                };
                co_scan(l, (uint64_t)b, 2 * PG);
                names2(b);
                l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping"))).c(' ');
                co_scan(l, (uint64_t)b, 2 * PG);
                names2(b);
                HF(sceKernelMunmap(b, 2 * PG));
                l.s(" || ");
                b = pair();
                if (!b) {
                    l.s("SKIP").end();
                    continue;
                }
                co_scan(l, (uint64_t)b, 2 * PG);
                names2(b);
                l.s(" | ").c(ncode(sceKernelMprotect(b, 2 * PG, kd.prot))).c(' ');
                co_scan(l, (uint64_t)b, 2 * PG);
                names2(b);
                HF(sceKernelMunmap(b, 2 * PG));
                l.end();
            }
        }
    }
    {
        // FR13-FR20 (round 128): the order rule of FR3/FR4 on three pages. Round 127: two no-access
        // pages from two call sites stay apart at creation (their names differ); a rename of both
        // merges them at every SDK when the left page was made first, and only from SDK 5.50 when
        // the right page was made first. If that is "below 5.50 two neighbours merge only when the
        // younger one is the right one", three pages L, M, R from three call sites (a, b, c), made
        // in the order given and then renamed together, end as: LMR 0-C; RML below 5.50 0-4,4-8,8-C;
        // MRL below 5.50 0-4,4-C; MLR below 5.50 0-4,4-C or 0-C; LRM, RLM to be seen; from 5.50
        // every order 0-C. FR19, FR20: no-access pages renamed one at a time, right then left, and
        // left then right (two pages, made left first | made right first).
        // Each line: creation codes, areas, names | rename code, areas, names.
        for (int t = 0; t < 6; t++)
            fr3_probe(t);
        for (int t = 0; t < 2; t++) {
            Line l = head(t == 0 ? "FR19" : "FR20",
                          t == 0 ? "noacc 2 sites, left first: rename R, L | rename L, R"
                                 : "noacc 2 sites, right first: rename R, L | rename L, R");
            for (int ord = 0; ord < 2; ord++) {
                void* a = 0;
                if (sceKernelReserveVirtualRange(&a, 2 * PG, 0, 0) != 0) {
                    l.s("SKIP ");
                    continue;
                }
                uint8_t* b = (uint8_t*)a;
                if (t == 0) {
                    l.c(ncode(fr_a(b, 0x0, 0x1012))).c(ncode(fr_b(b + PG, 0x0, 0x1012)));
                } else {
                    l.c(ncode(fr_b(b + PG, 0x0, 0x1012))).c(ncode(fr_a(b, 0x0, 0x1012)));
                }
                uint8_t* first = ord == 0 ? b + PG : b;
                uint8_t* second = ord == 0 ? b : b + PG;
                l.c(' ').c(ncode(sceKernelSetVirtualRangeName(first, PG, "Mapping"))).c(' ');
                co_scan(l, (uint64_t)b, 2 * PG);
                l.c(' ').c(ncode(sceKernelSetVirtualRangeName(second, PG, "Mapping"))).c(' ');
                co_scan(l, (uint64_t)b, 2 * PG);
                l.s(" n=");
                fr_name(l, b);
                fr_name(l, b + PG);
                HF(sceKernelMunmap(b, 2 * PG));
                if (ord == 0)
                    l.s(" | ");
            }
            l.end();
        }
        // FR21-FR33 (round 131). Round 130 on the PS4, no-access pages from one call site each,
        // renamed together (areas after the rename; pages L M R, creation order given):
        //   order      SDK up to 5.05   5.50          12.00
        //   L R        0-8              0-8           0-8          (FR3)
        //   R L        0-4,4-8          0-8           0-8          (FR4)
        //   L M R      0-C              0-C           0-C          (FR13)
        //   R M L      0-4,4-8,8-C      0-C           0-C          (FR14)
        //   M R L      0-4,4-8,8-C      0-4,4-8,8-C   0-4,4-C      (FR15)
        //   M L R      0-4,4-8,8-C      0-4,4-8,8-C   0-4,4-C      (FR16)
        //   L R M      0-8,8-C          0-8,8-C       0-8,8-C      (FR17)
        //   R L M      0-8,8-C          0-8,8-C       0-8,8-C      (FR18)
        // One rule that gives all of these, not confirmed: (1) a page made right after an existing
        // page (its left neighbour) belongs with it, any other page stands alone; pages that
        // belong together merge once they have one name; pages standing alone merge with each
        // other only from 5.50. (2) A rename of a range merges, up to 5.50, only into the run
        // that starts at the first page of the range; at 12.00 each page with the one before it.
        // What each line separates (areas after each rename):
        //   FR21 B C D A, rename all: (2) "first page of the range" gives 4 areas up to 5.50; a
        //        rule that only skips one pair after a failed merge gives 0-4,4-8,8-10
        //   FR22 the same, rename B-D only: (1) and (2) give 0-4,4-10 at every SDK
        //   FR23 B C D with A never mapped, rename B-D: as FR22 if the page made last on the left
        //        plays no part
        //   FR24 A C B D, rename all: A-B and C-D belong together: 0-8,8-C,C-10 up to 5.50,
        //        0-8,8-10 at 12.00
        //   FR25-FR27 M R L (as FR15) renamed in steps: R, M, L | L, M, R | M-R, then L
        //   FR28 M R L with one reserved page left on each side of the three, rename all: whether
        //        FR15 depends on the pages touching the ends of the reserved range
        //   FR29 R L (as FR4) with one reserved page on each side, rename both: the same for FR4
        //   FR30, FR31 void reservation with MAP_SHARED (0x111), two call sites, left first |
        //        right first, rename both: FR11, FR12 with MAP_SHARED, and what such a reservation
        //        is named
        //   FR32, FR33 void reservation (0x110): M R L | R M L, rename all: FR15, FR14 for
        //        reservations
        // Each line: creation codes, areas, names | per rename: code, areas, names.
        // Page i is made from call site i (a, b, c, d); -1 in the order: no further page.
        for (const FrCase& fc : g_fr2)
            fr_case_probe(fc);
    }
    {
        // test_550.cpp :148, 64 MiB and 16 pieces instead of 4 GiB and 48+10
        say("TL1 starting");
        Line l = head("TL1", "550:148 big dmem map, move 16 1M pieces | move 4 back | checked release");
        long p = -1;
        void* A = 0;
        void* B = 0;
        if (sceKernelAllocateMainDirectMemory(0x4000000, 0x10000, 0, &p) == 0 &&
            sceKernelReserveVirtualRange(&B, 0x1000000, 0, 0x200000) == 0) {
            HF(sceKernelMunmap(B, 0x1000000));
            const int32_t rm = sceKernelMapDirectMemory(&A, 0x4000000, 0x3, 0, p, 0x200000);
            l.c(ncode(rm)).c(' ');
            if (rm == 0) {
                int ok = 0;
                for (int i = 0; i < 16; i++) {
                    HF(sceKernelMunmap((uint8_t*)A + i * 0x100000, 0x100000));
                    void* t = (uint8_t*)B + i * 0x100000;
                    ok += okc(sceKernelMapDirectMemory(&t, 0x100000, 0x3, 0x90, p + i * 0x100000,
                                                       0x100000));
                }
                l.dec(ok).s("/16 | ");
                l.c(ncode(sceKernelMunmap((uint8_t*)B + 12 * 0x100000, 4 * 0x100000))).c(' ');
                ok = 0;
                for (int i = 12; i < 16; i++) {
                    void* t = (uint8_t*)A + i * 0x100000;
                    ok += okc(sceKernelMapDirectMemory(&t, 0x100000, 0x3, 0x90, p + i * 0x100000,
                                                       0x100000));
                }
                l.dec(ok).s("/4 | ");
            }
            l.c(ncode(sceKernelCheckedReleaseDirectMemory(p, 0x4000000))).c(' ');
            // whatever is still mapped was unmapped by the release
            l.c('A');
            nu_page(l, A);
            l.c('B');
            nu_page(l, B);
        } else {
            l.s("SKIP");
            if (p >= 0)
                HF(sceKernelReleaseDirectMemory(p, 0x4000000));
        }
        unk(l).end();
    }
    {
        say("NP1 starting");
        Line l = head("NP1", "100:20 getpagesize | 100:2879 qprot on reserve range | :2947 on void mmap");
        l.hex((uint64_t)getpagesize()).s(" | ");
        void* r = 0;
        void* s0 = 0;
        void* e0 = 0;
        int32_t pr = 0;
        if (sceKernelReserveVirtualRange(&r, PG, 0, 0) == 0) {
            l.c(ncode(sceKernelQueryMemoryProtection(r, &s0, &e0, &pr)));
            HF(sceKernelMunmap(r, PG));
        }
        l.s(" | ");
        void* v = 0;
        if (sceKernelMmap(0, PG, 0, 0x110, -1, 0, &v) == 0 || sceKernelMmap(0, PG, 0, 0x102, -1, 0, &v) == 0) {
            l.c(ncode(sceKernelQueryMemoryProtection(v, &s0, &e0, &pr)));
            HF(sceKernelMunmap(v, PG));
        }
        unk(l).end();
    }
    // ---- TF: test_550.cpp :242 TestFileMappings. A 16 KiB scratch file of byte 1. No write is ever
    //      made through a shared mapping of a file opened read-only (that corrupts data, :1843).
    char path[64];
    mf_named(path, "dmem_tf.bin");
    static unsigned char ones[0x4000], twos[0x4000], rd[0x4000];
    for (int k = 0; k < 0x4000; k++) {
        ones[k] = 1;
        twos[k] = 2;
    }
    auto reset_file = [&]() {
        const int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd >= 0) {
            sceKernelWrite(fd, ones, sizeof(ones));
            sceKernelClose(fd);
        }
    };
    auto file_is = [&](int fd, unsigned char v) {
        sceKernelLseek(fd, 0, 0);
        const long n = sceKernelRead(fd, rd, sizeof(rd));
        sceKernelLseek(fd, 0, 0);
        return n == 0x4000 && rd[0] == v && rd[0x3FFF] == v ? 'y' : 'n';
    };
    auto file_write = [&](int fd, const unsigned char* data) {
        sceKernelLseek(fd, 0, 0);
        sceKernelWrite(fd, data, 0x4000);
        sceKernelLseek(fd, 0, 0);
    };
    auto mem_is = [](void* m, unsigned char v) {
        return ((volatile unsigned char*)m)[0] == v && ((volatile unsigned char*)m)[0x3FFF] == v ? 'y' : 'n';
    };
    auto mem_write = [](void* m, unsigned char v) {
        for (int k = 0; k < 0x4000; k += 0x1000)
            ((volatile unsigned char*)m)[k] = v;
        ((volatile unsigned char*)m)[0] = v;
        ((volatile unsigned char*)m)[0x3FFF] = v;
    };
    {
        say("TF1 starting");
        Line l = head("TF1", ":273 rw file, shared rw: map | mem 2 -> file 2 | file 1 -> mem 1");
        reset_file();
        const int fd = sceKernelOpen(path, 0x2, 0);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x1, fd, 0, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            mem_write(m, 2);
            l.s(" | ").c(file_is(fd, 2));
            file_write(fd, ones);
            l.s(" | ").c(mem_is(m, 1));
            HF(sceKernelMunmap(m, 0x4000));
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
    {
        say("TF2 starting");
        Line l = head("TF2", ":308 rw file, private rw: map | file 2 -> mem still 1 | mem 2 -> file still 2");
        reset_file();
        const int fd = sceKernelOpen(path, 0x2, 0);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x2, fd, 0, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            file_write(fd, twos);
            l.s(" | ").c(mem_is(m, 1));
            mem_write(m, 1);
            l.s(" | ").c(file_is(fd, 2));
            HF(sceKernelMunmap(m, 0x4000));
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
    {
        say("TF3 starting");
        Line l = head("TF3", ":346 write-only file, shared: rw | w | r | none | mprotect rw, mem 1 | file 2 -> mem 2 | private none, mprotect rw, mem 1");
        reset_file();
        const int fd = sceKernelOpen(path, 0x1, 0);
        if (fd >= 0) {
            static const int32_t prots[] = {0x3, 0x2, 0x1};
            for (int32_t p : prots) {
                void* m = 0;
                const int32_t r = sceKernelMmap(0, 0x4000, p, 0x1, fd, 0, &m);
                l.c(ncode(r));
                if (r == 0)
                    HF(sceKernelMunmap(m, 0x4000));
            }
            void* m = 0;
            const int32_t r = sceKernelMmap(0, 0x4000, 0x0, 0x1, fd, 0, &m);
            l.s(" | ").c(ncode(r));
            if (r == 0) {
                const int32_t rp = sceKernelMprotect(m, 0x4000, 0x3);
                l.s(" | ").c(ncode(rp));
                if (rp == 0 && (sb_read_prot(m) & 0x1)) {
                    l.c(' ').c(mem_is(m, 1));
                    file_write(fd, twos);
                    l.s(" | ").c(mem_is(m, 2));
                }
                HF(sceKernelMunmap(m, 0x4000));
            }
            m = 0;
            const int32_t r2 = sceKernelMmap(0, 0x4000, 0x0, 0x2, fd, 0, &m);
            l.s(" | ").c(ncode(r2));
            if (r2 == 0) {
                const int32_t rp = sceKernelMprotect(m, 0x4000, 0x3);
                l.c(ncode(rp));
                if (rp == 0 && (sb_read_prot(m) & 0x1))
                    l.c(' ').c(mem_is(m, 2));
                HF(sceKernelMunmap(m, 0x4000));
            }
            sceKernelClose(fd);
        }
        unk(l).end();
    }
    {
        say("TF4 starting");
        Line l = head("TF4", ":435 ro file: rw sh|pr|none, w sh, r sh|pr|none | sh r, mprotect rw (no write) | :483 pr r, mprotect rw, write: file still 1");
        reset_file();
        const int fd = sceKernelOpen(path, 0x0, 0);
        if (fd >= 0) {
            struct Case {
                int32_t prot, flags;
            };
            static const Case cases[] = {{0x3, 0x1}, {0x3, 0x2}, {0x3, 0x0}, {0x2, 0x1},
                                         {0x1, 0x1}, {0x1, 0x2}, {0x1, 0x0}};
            for (const Case& c : cases) {
                void* m = 0;
                const int32_t r = sceKernelMmap(0, 0x4000, c.prot, c.flags, fd, 0, &m);
                l.c(ncode(r));
                if (r == 0)
                    HF(sceKernelMunmap(m, 0x4000));
            }
            void* m = 0;
            if (sceKernelMmap(0, 0x4000, 0x1, 0x1, fd, 0, &m) == 0) {
                l.s(" | ").c(ncode(sceKernelMprotect(m, 0x4000, 0x3))).s(" p=");
                l.hex((uint32_t)sb_read_vprot(m));
                HF(sceKernelMunmap(m, 0x4000));
            }
            m = 0;
            if (sceKernelMmap(0, 0x4000, 0x1, 0x2, fd, 0, &m) == 0) {
                const int32_t rp = sceKernelMprotect(m, 0x4000, 0x3);
                l.s(" | ").c(ncode(rp));
                if (rp == 0 && (sb_read_prot(m) & 0x2)) {
                    mem_write(m, 2);
                    l.c(' ').c(file_is(fd, 1));
                }
                HF(sceKernelMunmap(m, 0x4000));
            }
            sceKernelClose(fd);
        }
        unk(l).end();
    }
    {
        // a read-only file mapped private and read-write right away: is it writable (the kernel copies
        // one byte into it: EFAULT if not), and does the file stay as it was? Private only: on the PS4
        // a private mapping never writes to its file.
        say("TF5 starting");
        Line l = head("TF5", "ro file, private rw: map | kernel write into it | file still 1");
        reset_file();
        const int fd = sceKernelOpen(path, 0x0, 0);
        void* m = 0;
        const int32_t r = fd >= 0 ? sceKernelMmap(0, 0x4000, 0x3, 0x2, fd, 0, &m) : -1;
        l.c(ncode(r));
        if (r == 0) {
            l.s(" vprot=").hex((uint32_t)sb_read_vprot(m));
            int w = -1;
            if (g_xc_fd >= 0) {
                sceKernelLseek(g_xc_fd, 0, 0);
                w = sceKernelRead(g_xc_fd, m, 1) == 1 ? 1 : 0;
            }
            l.s(" | ").c(w == 1 ? 'y' : w == 0 ? 'n' : '-');
            l.s(" | ").c(file_is(fd, 1));
            HF(sceKernelMunmap(m, 0x4000));
        }
        if (fd >= 0)
            sceKernelClose(fd);
        unk(l).end();
    }
}

// ---- XR (last of all): does code really run? Each case writes "mov eax, 42; ret", sets the protection
//      and calls it. A fault cannot be caught on the PS4 (it ends the process), so only cases known to
//      run are kept, as a check that they still do. Measured: flexible and direct memory run code
//      (direct while hiding execute); pool memory and a file mapping given execute do not (the process
//      is ended), so those are not run again. -------------------------------------------------------
static void xr_run(Line& l, const char* id, uint8_t* code) {
    l.s(" vprot=").hex((uint32_t)sb_read_vprot(code)).s(" qprot=").hex((uint32_t)sb_read_prot(code));
    Line run = head(id, "running the stub");
    run.end();
    const uint32_t r = (uint32_t)((int (*)())code)();
    if (r == 42)
        l.s(" ran");
    else
        l.s(" other=").hex(r);
}

static const unsigned char g_xr_code[] = {0xB8, 0x2A, 0x00, 0x00, 0x00, 0xC3};

static void xr_write(uint8_t* m) {
    for (unsigned k = 0; k < sizeof(g_xr_code); k++)
        m[k] = g_xr_code[k];
}

// ---- round 128: what a query writes; the system library area rule of MapDirectMemory2 -------------

// Which bytes of `n` a call wrote: the call is made on a buffer of FF and on a buffer of 00; a byte
// that is the same after both was written (w), one that differs was left alone (-).
static void written_mask(Line& l, const unsigned char* ff, const unsigned char* zz, int n) {
    for (int i = 0; i < n; i++) {
        if (i && i % 8 == 0)
            l.c('.');
        l.c(ff[i] == zz[i] ? 'w' : '-');
    }
}

static void run_r128() {
    say("== R128 bytes a query writes; MapDirectMemory2 and the system library area; search past a "
        "taken address");
    int32_t rr = 0;
    {
        // VQ18: sceKernelVirtualQuery of a named flexible page with size 0x48 on a 0x60 byte
        // buffer: the written bytes (8 per group; 0x48 are the result), then the fields past the
        // addresses: protection and memory type as 32-bit values, the flags byte, the name.
        // Then a query of free memory: code, and how many bytes of the FF buffer changed.
        Line l = head("VQ18", "VirtualQuery writes: mask | prot type flags name tail | free: code "
                              "changed");
        void* m = 0;
        void* hole = 0;
        if (sceKernelReserveVirtualRange(&hole, PG, 0, 0) == 0)
            HF(sceKernelMunmap(hole, PG));
        if (sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, "vq18") != 0) {
            l.s("SKIP map");
        } else {
            static unsigned char ff[0x60], zz[0x60];
            my_memset(ff, 0xFF, sizeof(ff));
            my_memset(zz, 0x00, sizeof(zz));
            const int32_t r1 = sceKernelVirtualQuery(m, 0, ff, 0x48);
            const int32_t r2 = sceKernelVirtualQuery(m, 0, zz, 0x48);
            l.c(code(r1)).c(code(r2)).c(' ');
            written_mask(l, ff, zz, 0x60);
            auto u32 = [&](int o) {
                return (uint32_t)ff[o] | ((uint32_t)ff[o + 1] << 8) | ((uint32_t)ff[o + 2] << 16) |
                       ((uint32_t)ff[o + 3] << 24);
            };
            l.s(" | ").hex(u32(0x18)).c(' ').hex(u32(0x1C)).c(' ').hex(ff[0x20]).s(" \"");
            for (int k = 0; k < 32 && ff[0x21 + k] && ff[0x21 + k] != 0xFF; k++)
                l.c(ff[0x21 + k] >= 0x20 && ff[0x21 + k] < 0x7F ? (char)ff[0x21 + k] : '?');
            l.c('"');
            // round 130: the bytes 0x26-0x47 of the FF buffer (the name after "vq18" and its end,
            // and the seven bytes after the name), two hex digits each: round 129 showed the PS4
            // writes them, not what it writes
            l.s(" tail=");
            for (int k = 0x26; k < 0x48; k++) {
                static const char hx[] = "0123456789ABCDEF";
                l.c(hx[ff[k] >> 4]).c(hx[ff[k] & 15]);
            }
            HF(sceKernelMunmap(m, PG));
        }
        l.s(" | ");
        if (hole) {
            static unsigned char ff[0x60];
            my_memset(ff, 0xFF, sizeof(ff));
            l.c(code(sceKernelVirtualQuery(hole, 0, ff, 0x48))).c(' ');
            int changed = 0;
            for (int i = 0; i < 0x60; i++)
                changed += ff[i] != 0xFF;
            l.dec(changed);
        } else {
            l.s("SKIP");
        }
        l.end();
    }
    {
        // VQ19 (round 131): VQ18 for other kinds of area. Round 130: for a named flexible page the
        // PS4 writes all 0x48 bytes, the ones after the name's end as 0. Per kind: code, the
        // number of bytes written (hex; the FF and the 00 buffer compared as in VQ18), and for the
        // bytes from the name's end to 0x47: z all 0, or x and those bytes.
        //   direct mapping | ReserveVirtualRange | the stack | this code
        Line l = head("VQ19", "VirtualQuery writes, other kinds: direct | reserved | stack | code");
        const long pa = alloc(1, 3, &rr);
        int32_t rm = 0;
        uint8_t* dm = pa >= 0 ? map((uint64_t)pa, 1, &rm) : nullptr;
        void* rv = 0;
        if (sceKernelReserveVirtualRange(&rv, PG, 0, 0) != 0)
            rv = 0;
        unsigned char on_stack = 0;
        const void* const at[4] = {dm, rv, &on_stack, (const void*)&written_mask};
        for (int k = 0; k < 4; k++) {
            if (k)
                l.s(" | ");
            if (!at[k]) {
                l.c('-');
                continue;
            }
            static unsigned char ff[0x60], zz[0x60];
            my_memset(ff, 0xFF, sizeof(ff));
            my_memset(zz, 0x00, sizeof(zz));
            const int32_t r1 = sceKernelVirtualQuery(at[k], 0, ff, 0x48);
            const int32_t r2 = sceKernelVirtualQuery(at[k], 0, zz, 0x48);
            l.c(code(r1)).c(code(r2));
            if (r1 != 0 || r2 != 0)
                continue;
            int written = 0;
            for (int i = 0; i < 0x60; i++)
                written += ff[i] != 0xFF || zz[i] != 0x00;
            l.c(' ').hex((uint64_t)written).c(' ');
            // the name's end: the first 0 from 0x21 on (0x41 when the name fills its 32 bytes)
            int e = 0x21;
            while (e < 0x41 && ff[e] != 0)
                e++;
            bool zero = true;
            for (int i = e; i < 0x48; i++)
                zero = zero && ff[i] == 0;
            if (zero) {
                l.c('z');
            } else {
                l.c('x');
                for (int i = e; i < 0x48; i++) {
                    static const char hx[] = "0123456789ABCDEF";
                    l.c(hx[ff[i] >> 4]).c(hx[ff[i] & 15]);
                }
            }
        }
        if (rv)
            HF(sceKernelMunmap(rv, PG));
        unmap_all(dm, 1);
        release_all(pa, 1);
        l.end();
    }
    {
        // DQ3: the same for sceKernelDirectMemoryQuery (size 0x18 on a 0x30 byte buffer) of an
        // allocated page, and for a query that fails (an offset past the direct memory)
        Line l = head("DQ3", "DirectMemoryQuery writes: mask | type | fails: code changed");
        const long pa = alloc(1, 3, &rr);
        if (pa < 0) {
            l.s("SKIP alloc");
        } else {
            static unsigned char ff[0x30], zz[0x30];
            my_memset(ff, 0xFF, sizeof(ff));
            my_memset(zz, 0x00, sizeof(zz));
            const int32_t r1 = sceKernelDirectMemoryQuery(pa, 0, ff, 0x18);
            const int32_t r2 = sceKernelDirectMemoryQuery(pa, 0, zz, 0x18);
            l.c(code(r1)).c(code(r2)).c(' ');
            written_mask(l, ff, zz, 0x30);
            l.s(" | ").hex((uint32_t)ff[0x10] | ((uint32_t)ff[0x11] << 8) |
                           ((uint32_t)ff[0x12] << 16) | ((uint32_t)ff[0x13] << 24));
            my_memset(ff, 0xFF, sizeof(ff));
            l.s(" | ").c(code(sceKernelDirectMemoryQuery((long)g_dmem + 0x100000, 0, ff, 0x18)));
            int changed = 0;
            for (int i = 0; i < 0x30; i++)
                changed += ff[i] != 0xFF;
            l.c(' ').dec(changed);
        }
        release_all(pa, 1);
        l.end();
    }
    {
        // K1d: sceKernelMapDirectMemory2 (type 3) and the system library area 7F0000000-FF0000000,
        // at every SDK version (K1c: MapDirectMemory moves a searched mapping that reaches the area
        // to FF0000000 from SDK 2.50, when it maps through this function; Map2 itself moved its one
        // case at every SDK). One page unless noted. Searched (flags 0), hint 7EFFF8000 | 7EFFFC000 |
        // 7EFFFC000 two pages | 7F0000000 | 900000000 | FEFFFC000 | FF0000000; then fixed with
        // no-overwrite (0x90) at 7EFFF8000 | 7EFFFC000 | 7F0000000 | 900000000 | FEFFFC000 |
        // FF0000000 | 1000000000; then MapDirectMemory with MAP_STACK (0x400), which does not go
        // through Map2: searched 900000000 | fixed no-overwrite 900000000.
        // Per case: what is visible at the address before (occ), code, where it went.
        const long pa = alloc(2, 3, &rr);
        Line l = head("K1d", "Map2 search 7EFFF8 7EFFFC 7EFFFCx2 7F0000 900000 FEFFFC FF0000 | fixed "
                             "7EFFF8 7EFFFC 7F0000 900000 FEFFFC FF0000 1000000 | stack flag 900000 "
                             "search, fixed: occ code where");
        struct Case {
            uint64_t at;
            int pages;
            int32_t flags;
            int kind; // 0 Map2, 1 MapDirectMemory
        };
        static const Case cases[] = {
            {0x7EFFF8000ull, 1, 0, 0},     {0x7EFFFC000ull, 1, 0, 0},    {0x7EFFFC000ull, 2, 0, 0},
            {0x7F0000000ull, 1, 0, 0},     {0x900000000ull, 1, 0, 0},    {0xFEFFFC000ull, 1, 0, 0},
            {0xFF0000000ull, 1, 0, 0},     {0x7EFFF8000ull, 1, 0x90, 0}, {0x7EFFFC000ull, 1, 0x90, 0},
            {0x7F0000000ull, 1, 0x90, 0},  {0x900000000ull, 1, 0x90, 0}, {0xFEFFFC000ull, 1, 0x90, 0},
            {0xFF0000000ull, 1, 0x90, 0},  {0x1000000000ull, 1, 0x90, 0},
            {0x900000000ull, 1, 0x400, 1}, {0x900000000ull, 1, 0x490, 1}};
        l.s("FF0000000:@").c(occ(0xFF0000000ull, 2 * PG)).c(' ');
        int k = 0;
        for (const Case& c : cases) {
            if (k == 7 || k == 14)
                l.s("| ");
            k++;
            const size_t len = (size_t)c.pages * PG;
            l.c('@').c(occ(c.at, len));
            void* m = (void*)c.at;
            int32_t r = -1;
            if (pa >= 0 && c.kind == 0)
                r = sceKernelMapDirectMemory2(&m, len, 3, 0x3, c.flags, pa, PG);
            else if (pa >= 0)
                r = sceKernelMapDirectMemory(&m, len, 0x3, c.flags, pa, PG);
            l.c(code(r));
            if (r == 0) {
                where(l, "at", (uint64_t)m, c.at);
                HF(sceKernelMunmap(m, len));
            }
            l.c(' ');
        }
        l.end();
        release_all(pa, 2);
    }
    {
        // K1e: a search that starts below the system library area and reaches it because the
        // address asked for is taken (not measured until round 128; K1c's hints were free). The
        // three pages 7EFFF0000-7EFFFC000 are reserved by the test (fixed, no-overwrite; "rsv" is
        // what was visible there before and the code), then with hint 7EFFF0000, one page each:
        // MapDirectMemory | MapDirectMemory2 | flexible | a reservation. Per mapping: code, where.
        // The next free page is 7EFFFC000, the one ending exactly at 7F0000000.
        Line l = head("K1e", "hint 7EFFF0000 taken: rsv | dmem | map2 | flex | rsv: code where");
        const long pa = alloc(1, 3, &rr);
        const uint64_t at = 0x7EFFF0000ull;
        const char pre = occ(at, 4 * PG);
        void* held = (void*)at;
        const int32_t rh = sceKernelReserveVirtualRange(&held, 3 * PG, 0x90, 0);
        l.s("rsv=@").c(pre).c(code(rh));
        l.s(" FF0000000:@").c(occ(0xFF0000000ull, PG));
        if (rh != 0 || pa < 0) {
            l.s(" SKIP");
        } else {
            for (int kind = 0; kind < 4; kind++) {
                void* m = (void*)at;
                int32_t r = -1;
                if (kind == 0)
                    r = sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG);
                else if (kind == 1)
                    r = sceKernelMapDirectMemory2(&m, PG, 3, 0x3, 0, pa, PG);
                else if (kind == 2)
                    r = sceKernelMapFlexibleMemory(&m, PG, 0x3, 0);
                else
                    r = sceKernelReserveVirtualRange(&m, PG, 0, 0);
                l.s(" | ").c(code(r));
                if (r == 0) {
                    if ((uint64_t)m == at + 3 * PG)
                        l.s("next"); // 7EFFFC000, directly after the reserved pages
                    else
                        where(l, kind == 0 ? "dmem" : kind == 1 ? "map2" : kind == 2 ? "flex" : "rsv",
                              (uint64_t)m, at);
                    HF(sceKernelMunmap(m, PG));
                }
            }
        }
        if (rh == 0)
            HF(sceKernelMunmap(held, 3 * PG));
        release_all(pa, 1);
        l.end();
    }
}

static void run_xr() {
    say("== XR does code run (cases known to run)");
    int32_t rr = 0;
    {
        say("XR1 starting");
        Line l = head("XR1", "flexible rw, mprotect rwx");
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, PG, 0x3, 0) == 0) {
            xr_write((uint8_t*)m);
            l.c(ncode(sceKernelMprotect(m, PG, 0x7)));
            xr_run(l, "XR1", (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        }
        l.end();
    }
    {
        say("XR2 starting");
        Line l = head("XR2", "direct rw+gpu rw, mprotect +x (0x37, dmem_regprig)");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x33, 0, pa, PG) == 0) {
            xr_write((uint8_t*)m);
            l.c(ncode(sceKernelMprotect(m, PG, 0x37)));
            xr_run(l, "XR2", (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
        l.end();
    }
    {
        say("XR3 starting");
        Line l = head("XR3", "direct rw, mprotect rwx (0x7)");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x3, 0, pa, PG) == 0) {
            xr_write((uint8_t*)m);
            l.c(ncode(sceKernelMprotect(m, PG, 0x7)));
            xr_run(l, "XR3", (uint8_t*)m);
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
        l.end();
    }
}

// PT3 (near the end): its mprotect of a file mapping to execute stopped shadPS4 before
static void run_pt3() {
    {
        // :3852 a file holding "mov eax, 256; ret": mmap r+x, then mprotect r+x; the code runs only if
        // execute reads back
        say("PT3 starting");
        Line l = head("PT3", ":3861 file mmap r+x: prot, ran | :3873 mprotect r+x: prot, ran");
        char path[64];
        mf_named(path, "dmem_pt.bin");
        const int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd >= 0) {
            static unsigned char code[0x4000];
            const unsigned char fn[] = {0xB8, 0x00, 0x01, 0x00, 0x00, 0xC3};
            for (unsigned k = 0; k < sizeof(fn); k++)
                code[k] = fn[k];
            sceKernelWrite(fd, code, sizeof(code));
            void* m = 0;
            const int32_t r = sceKernelMmap(0, PG, 0x5, 0x1, fd, 0, &m);
            l.c(ncode(r));
            auto run = [&]() {
                const int32_t p = sb_read_prot(m);
                l.s(" p=").hex((uint32_t)p);
                if (p >= 0 && (p & 0x4))
                    l.s(((int (*)())m)() == 256 ? " 256" : " bad");
                else
                    l.s(" no-run");
            };
            if (r == 0) {
                run();
                l.s(" | ").c(ncode(sceKernelMprotect(m, PG, 0x5)));
                run();
                HF(sceKernelMunmap(m, PG));
            }
            sceKernelClose(fd);
        }
        unk(l).end();
    }
}

// ---- CV: CarveTest (Kravickas/PS4-apps branch carve, build carve-3), ported. Physical ranges split by
//      aliases (EnableDmemAliasing), then mtypeprotect / munmap / release / checked release; partly
//      released pool memory; pool commit of every type and protection; VirtualQuery regions. IDs are
//      CV0-CV103 (C0-C103 there). Its own helpers stay in namespace carve; calls go through the SB
//      checker like every other section. Runs before SF8: CV0 measures before/after enabling aliasing.
namespace carve {

// ---- memory helpers ---------------------------------------------------------------------------

static const uint64_t PG = 0x4000;
static const int NP = 8; // pages per test block
static uint64_t g_dmem = 0;

struct DmemInfo { // OrbisQueryInfo
    uint64_t start, end;
    int32_t mtype, pad;
};

static bool allocated(long pa) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    // as the main test's: free memory is EACCES; another failure's code goes to ?=
    const int32_t r = sceKernelDirectMemoryQuery(pa, 0, &q, sizeof(q));
    if (r != 0) {
        if ((uint32_t)r != 0x8002000D && g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return false;
    }
    return q.start <= (uint64_t)pa && (uint64_t)pa < q.end;
}

static bool mapped(const void* va, int32_t* prot) {
    void* s = 0;
    void* e = 0;
    int32_t p = 0;
    const int32_t r = sceKernelQueryMemoryProtection((void*)va, &s, &e, &p);
    if (r != 0) {
        if ((uint32_t)r != 0x8002000D && g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return false;
    }
    if (prot)
        *prot = p;
    return true;
}

static uint64_t le64(const unsigned char* b) {
    uint64_t v = 0;
    for (int k = 7; k >= 0; k--)
        v = (v << 8) | b[k];
    return v;
}

// VirtualQuery of one page: physical address it reports for va (-1 if none), memory type (-1)
static void vq_page(const void* va, long* phys, int32_t* type) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    *phys = -1;
    *type = -1;
    // called for pages QueryMemoryProtection reports mapped: a failure here is not "no physical
    // address", so its code goes to ?= (round 128)
    const int32_t r = sceKernelVirtualQuery(va, 0, vi, 0x48);
    if (r != 0) {
        if (g_nunk < 16)
            g_unk[g_nunk++] = (uint32_t)r;
        return;
    }
    *type = (int32_t)((uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8) | ((uint32_t)vi[0x1E] << 16) |
                      ((uint32_t)vi[0x1F] << 24));
    if (vi[0x20] & 0x0A) // direct or pooled
        *phys = (long)(le64(vi + 0x10) + ((uint64_t)va - le64(vi)));
}

static void stamp(uint8_t* va, int pages, uint32_t tag) {
    for (int i = 0; i < pages; i++)
        *(volatile uint32_t*)(va + i * PG) = tag + (uint32_t)i;
}

static char hexc(uint32_t v) {
    v &= 0xF;
    return (char)(v < 10 ? '0' + v : 'A' + v - 10);
}

static void unmap_pages(uint8_t* va, int pages) {
    if (!va)
        return;
    for (int i = 0; i < pages; i++)
        if (mapped(va + i * PG, nullptr))
            HF(sceKernelMunmap(va + i * PG, PG));
}

static void release_pages(long pa, int pages) {
    if (pa < 0)
        return;
    for (int i = 0; i < pages; i++)
        if (allocated(pa + (long)i * (long)PG))
            HF(sceKernelReleaseDirectMemory(pa + (long)i * (long)PG, PG));
}

// ---- readback strings -------------------------------------------------------------------------

static Line& rel_page(Line& l, long addr, long base) {
    const long d = addr - base;
    if (d < 0)
        l.c('-');
    const long a = d < 0 ? -d : d;
    l.dec(a / (long)PG);
    if (a % (long)PG)
        l.c('+').hex((uint64_t)(a % (long)PG));
    return l;
}

// One token per run of pages that the query reports alike.
static Line& region_str(Line& l, const char* tag, long pa, int pages, bool gt) {
    l.s(tag).c('[');
    bool first = true;
    int32_t pr = 0, pt = 0;
    long ps = 0, pe = 0;
    for (int i = 0; i < pages; i++) {
        const long at = pa + (long)i * (long)PG;
        int32_t r, t = 0;
        long s = 0, e = 0;
        if (gt) {
            r = sceKernelGetDirectMemoryType(at, &t, &s, &e);
        } else {
            DmemInfo q;
            my_memset(&q, 0, sizeof(q));
            r = sceKernelDirectMemoryQuery(at, 0, &q, sizeof(q));
            s = (long)q.start;
            e = (long)q.end;
            t = q.mtype;
        }
        if (r != 0) {
            s = e = 0;
            t = 0;
        }
        if (i > 0 && r == pr && s == ps && e == pe && t == pt)
            continue;
        if (!first)
            l.c(' ');
        first = false;
        if (r != 0) {
            l.dec(i).c('!').hex((uint32_t)r);
        } else {
            rel_page(l, s, pa).c('-');
            if (e == 0)
                l.c('z'); // end not reported
            else
                rel_page(l, e, pa);
            l.c(':').hex((uint32_t)t);
        }
        pr = r;
        ps = s;
        pe = e;
        pt = t;
    }
    return l.c(']');
}

static Line& phys_part(Line& l, long pa, int pages) {
    l.s("phys=[");
    for (int i = 0; i < pages; i++)
        l.c(allocated(pa + (long)i * (long)PG) ? 'A' : 'F');
    l.s("] ");
    region_str(l, "gt", pa, pages, true).c(' ');
    return region_str(l, "dq", pa, pages, false);
}

// va maps pages starting at pa_first; released: pages whose backing must not be read (bit i)
static Line& va_part(Line& l, const char* tag, uint8_t* va, long pa_first, int pages,
                     uint32_t stamp_first, bool check_alloc, uint32_t released) {
    l.s(tag).s("=[");
    for (int i = 0; i < pages; i++) {
        uint8_t* p = va + i * PG;
        int32_t prot = 0;
        char c;
        if (!va || !mapped(p, &prot))
            c = '.';
        else if (((released >> i) & 1) ||
                 (check_alloc && !allocated(pa_first + (long)i * (long)PG)))
            c = 'r';
        else if (!(prot & 1))
            c = 'n';
        else
            c = *(volatile uint32_t*)p == stamp_first + (uint32_t)i ? 'M' : 'm';
        l.c(c);
    }
    l.s("] ").s(tag).s("o=[");
    for (int i = 0; i < pages; i++) {
        long ph = -1;
        int32_t t = -1;
        if (va && mapped(va + i * PG, nullptr))
            vq_page(va + i * PG, &ph, &t);
        l.c(ph < 0 ? '-' : ph == pa_first + (long)i * (long)PG ? '=' : '#');
    }
    l.s("] ").s(tag).s("t=[");
    for (int i = 0; i < pages; i++) {
        long ph = -1;
        int32_t t = -1;
        if (va && mapped(va + i * PG, nullptr))
            vq_page(va + i * PG, &ph, &t);
        l.c(t < 0 ? '-' : hexc((uint32_t)t));
    }
    l.s("] ").s(tag).s("p=[");
    for (int i = 0; i < pages; i++) {
        int32_t prot = 0;
        if (va && mapped(va + i * PG, &prot))
            l.c(hexc((uint32_t)prot >> 4)).c(hexc((uint32_t)prot));
        else
            l.s("--");
    }
    return l.c(']');
}


// ---- probe definitions ------------------------------------------------------------------------

enum Kind {
    K_DIRECT,
    K_ALIAS_GATE,
    K_FLEX,
    K_POOL,
    K_PCOMMIT,
    K_PUNMAP,
    K_PREL,
    K_PQUERY,
    K_SPAN_ALIAS,
    K_VQ_REGION
};

// what splits the block's physical range behind A
enum Creator {
    C_NONE,         // nothing
    C_KEEP,         // alias mapped, left mapped
    C_UNMAP,        // alias mapped, then unmapped
    C_MTYPE_SAME,   // alias mapped, then mtypeprotect to type 3 (the block's type)
    C_MTYPE_OTHER,  // alias mapped, then mtypeprotect to type 0
    C_MAP2,         // alias mapped with MapDirectMemory2 (type b_type), left mapped
    C_NAMED_UNMAP,  // alias mapped with MapNamedDirectMemory, then unmapped
    C_THREE,        // three one-page aliases mapped, then all three unmapped
    C_POOL_REL1,    // pool: release the second page of the committed block
    C_POOL_RELALL,  // pool: release the whole committed block
    C_KEEP_UNMAP_A, // alias mapped and left mapped, then all of A unmapped
    C_DISJOINT,     // A pages 4-7 unmapped, B maps those pages: two mappings, no page shared
    C_MAP2_UNMAP,   // alias mapped with MapDirectMemory2 (type b_type), then unmapped
};

enum Op { O_NONE, O_MTYPE, O_MUNMAP, O_RELEASE, O_CHECKED, O_MPROTECT, O_SPAN, O_DECOMMIT };

struct Spec {
    const char* id;
    const char* name;
    int kind, creator, b_first, b_pages, op, op_first, op_pages;
    int on_b = 0;      // the operation applies to B instead of A
    int mtype = 3;     // type given to mtypeprotect
    int prot = -1;     // protection given to mtypeprotect / mprotect (-1: A's own)
    int b_type = 3;    // type given to MapDirectMemory2
    int adj_type = -1; // pages 4-7 are a second allocation of this type (-1: one allocation)
};

static const Spec SPECS[] = {
    // In this test aliasing is already on when CV0 runs (B11): "before" is not a mapping without
    // aliasing. B10, B12 and TW1-TW6 measure that.
    {"CV0", "alias (aliasing on since B11); enable again", K_ALIAS_GATE, 0, 0, 0, 0, 0, 0},
    {"CV1", "no alias; mtype A 0-7", K_DIRECT, C_NONE, 0, 0, O_MTYPE, 0, 8},
    {"CV2", "no alias; munmap A 0-7", K_DIRECT, C_NONE, 0, 0, O_MUNMAP, 0, 8},
    {"CV3", "no alias; munmap A 2-4", K_DIRECT, C_NONE, 0, 0, O_MUNMAP, 2, 3},
    {"CV4", "no alias; rel 0-7", K_DIRECT, C_NONE, 0, 0, O_RELEASE, 0, 8},
    {"CV5", "no alias; chk 0-7", K_DIRECT, C_NONE, 0, 0, O_CHECKED, 0, 8},
    {"CV6", "no alias; mtype A 2-4", K_DIRECT, C_NONE, 0, 0, O_MTYPE, 2, 3},
    {"CV7", "alias 3-4 kept; munmap A 0-7", K_DIRECT, C_KEEP, 3, 2, O_MUNMAP, 0, 8},
    {"CV8", "flexible 4 pages, munmap 1, then 0+2-3", K_FLEX, 0, 0, 0, 0, 0, 0},
    {"CV9", "no alias; mtype A+C (A 0-7, C 4p)", K_DIRECT, C_NONE, 0, 0, O_SPAN, 0, 12},
    {"CV10", "alias 3-4 unmapped; munmap A 0-1", K_DIRECT, C_UNMAP, 3, 2, O_MUNMAP, 0, 2},
    {"CV11", "alias 3-4 unmapped; mtype A 0-1", K_DIRECT, C_UNMAP, 3, 2, O_MTYPE, 0, 2},
    {"CV12", "alias 3-4 unmapped; mprotect A 0-7", K_DIRECT, C_UNMAP, 3, 2, O_MPROTECT, 0, 8},
    {"CV20", "alias 3-4 unmapped; munmap A 0-7", K_DIRECT, C_UNMAP, 3, 2, O_MUNMAP, 0, 8},
    {"CV21", "alias 3-4 mtype 3; munmap A 0-7", K_DIRECT, C_MTYPE_SAME, 3, 2, O_MUNMAP, 0, 8},
    {"CV22", "alias 3-4 mtype 0; munmap A 0-7", K_DIRECT, C_MTYPE_OTHER, 3, 2, O_MUNMAP, 0, 8},
    {"CV23", "map2 alias 3-4 kept; munmap A 0-7", K_DIRECT, C_MAP2, 3, 2, O_MUNMAP, 0, 8},
    {"CV24", "named alias 3-4 unmapped; munmap A", K_DIRECT, C_NAMED_UNMAP, 3, 2, O_MUNMAP, 0, 8},
    {"CV25", "alias 0-1 unmapped; munmap A 0-7", K_DIRECT, C_UNMAP, 0, 2, O_MUNMAP, 0, 8},
    {"CV26", "alias 6-7 unmapped; munmap A 0-7", K_DIRECT, C_UNMAP, 6, 2, O_MUNMAP, 0, 8},
    {"CV27", "aliases 5,6,7 unmapped; munmap A 0-7", K_DIRECT, C_THREE, 5, 3, O_MUNMAP, 0, 8},
    {"CV30", "alias 3-4 unmapped; mtype A 0-7", K_DIRECT, C_UNMAP, 3, 2, O_MTYPE, 0, 8},
    {"CV31", "alias 3-4 unmapped; munmap A 2-4", K_DIRECT, C_UNMAP, 3, 2, O_MUNMAP, 2, 3},
    {"CV32", "alias 3-4 unmapped; rel 0-7", K_DIRECT, C_UNMAP, 3, 2, O_RELEASE, 0, 8},
    {"CV33", "alias 3-4 unmapped; chk 0-7", K_DIRECT, C_UNMAP, 3, 2, O_CHECKED, 0, 8},
    {"CV34", "alias 3-4 unmapped; mtype A 2-4", K_DIRECT, C_UNMAP, 3, 2, O_MTYPE, 2, 3},
    {"CV35", "alias 3-4 unmapped; mtype A+C", K_DIRECT, C_UNMAP, 3, 2, O_SPAN, 0, 12},
    {"CV40", "pool commit 64K of 128K; decommit", K_POOL, C_NONE, 0, 0, O_DECOMMIT, 0, 4},
    {"CV41", "pool commit, rel page 1; decommit", K_POOL, C_POOL_REL1, 0, 0, O_DECOMMIT, 0, 4},
    {"CV42", "pool commit, rel all; decommit", K_POOL, C_POOL_RELALL, 0, 0, O_DECOMMIT, 0, 4},
    {"CV43", "pool commit, rel page 1; mtype", K_POOL, C_POOL_REL1, 0, 0, O_MTYPE, 0, 4},
    {"CV44", "pool commit, rel page 1; munmap", K_POOL, C_POOL_REL1, 0, 0, O_MUNMAP, 0, 4},
    {"CV45", "pool commit; munmap", K_POOL, C_NONE, 0, 0, O_MUNMAP, 0, 4},
    {"CV50", "alias 3-4 kept; mtype A 0-7", K_DIRECT, C_KEEP, 3, 2, O_MTYPE, 0, 8},
    {"CV51", "alias 3-4 kept; mtype B prot 1", K_DIRECT, C_KEEP, 3, 2, O_MTYPE, 0, 2, 1, 3, 0x1},
    {"CV52", "alias 3-4 kept; mtype A 0-1", K_DIRECT, C_KEEP, 3, 2, O_MTYPE, 0, 2},
    {"CV53", "alias 3-4 kept, A unmapped; mtype B", K_DIRECT, C_KEEP_UNMAP_A, 3, 2, O_MTYPE, 0, 2,
     1},
    {"CV54", "map2 alias 3-4 type 0; munmap A 0-7", K_DIRECT, C_MAP2, 3, 2, O_MUNMAP, 0, 8, 0, 3, -1,
     0},
    {"CV55", "alias 3-4 kept; mprotect B 1", K_DIRECT, C_KEEP, 3, 2, O_MPROTECT, 0, 2, 1},
    {"CV56", "alias 3-4 kept; mtype B type 0", K_DIRECT, C_KEEP, 3, 2, O_MTYPE, 0, 2, 1, 0},
    {"CV57", "A 0-3 + B 4-7, no page shared; mtype A", K_DIRECT, C_DISJOINT, 4, 4, O_MTYPE, 0, 4},
    {"CV58", "A 0-3 + B 4-7, no page shared; mtype B", K_DIRECT, C_DISJOINT, 4, 4, O_MTYPE, 0, 4, 1},
    {"CV60", "no alias; mtype A 2-4 type 0", K_DIRECT, C_NONE, 0, 0, O_MTYPE, 2, 3, 0, 0},
    {"CV61", "two allocs 0-3 + 4-7 type 3; munmap A 4-7", K_DIRECT, C_NONE, 0, 0, O_MUNMAP, 4, 4, 0,
     3, -1, 3, 3},
    {"CV62", "two allocs 0-3 type 3 + 4-7 type 0; none", K_DIRECT, C_NONE, 0, 0, O_NONE, 0, 0, 0, 3,
     -1, 3, 0},
    // round 128: a release while the alias is still mapped (CV32, CV33 release after the alias is
    // unmapped), and a Map2 alias of type 0 unmapped again (CV54 keeps it): does the type stay
    {"CV63", "alias 3-4 kept; rel 0-7", K_DIRECT, C_KEEP, 3, 2, O_RELEASE, 0, 8},
    {"CV64", "alias 3-4 kept; chk 0-7", K_DIRECT, C_KEEP, 3, 2, O_CHECKED, 0, 8},
    {"CV65", "alias 3-4 kept; rel 2-4", K_DIRECT, C_KEEP, 3, 2, O_RELEASE, 2, 3},
    {"CV66", "map2 alias 3-4 type 0 unmapped; none", K_DIRECT, C_MAP2_UNMAP, 3, 2, O_NONE, 0, 0, 0,
     3, -1, 0},
    {"CV70", "pool commit type 0, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 0, 3},
    {"CV71", "pool commit type 1, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 1, 3},
    {"CV72", "pool commit type 2, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 2, 3},
    {"CV73", "pool commit type 3, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 3},
    {"CV74", "pool commit type 4, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 4, 3},
    {"CV75", "pool commit type 5, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 5, 3},
    {"CV76", "pool commit type 6, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 6, 3},
    {"CV77", "pool commit type 7, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 7, 3},
    {"CV78", "pool commit type 8, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 8, 3},
    {"CV79", "pool commit type 9, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 9, 3},
    {"CV80", "pool commit type 10, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 10, 3},
    {"CV81", "pool commit type 3, prot 0", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x0},
    {"CV82", "pool commit type 3, prot 1", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x1},
    {"CV83", "pool commit type 3, prot 2", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x2},
    {"CV84", "pool commit type 3, prot 3", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x3},
    {"CV85", "pool commit type 3, prot 10", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x10},
    {"CV86", "pool commit type 3, prot 20", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x20},
    {"CV87", "pool commit type 3, prot 30", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x30},
    {"CV88", "pool commit type 3, prot 33", K_PCOMMIT, 0, 0, 0, 0, 0, 0, 0, 3, 0x33},
    {"CV90", "pool munmap empty reservation", K_PUNMAP, 0, 0, 0, 0, 0, 0},
    {"CV91", "pool munmap committed 64K", K_PUNMAP, 1, 0, 0, 0, 0, 0},
    {"CV92", "pool munmap 2M with 64K committed", K_PUNMAP, 2, 0, 0, 0, 0, 0},
    {"CV93", "pool munmap uncommitted part", K_PUNMAP, 3, 0, 0, 0, 0, 0},
    {"CV94", "pool munmap 2M after decommit", K_PUNMAP, 4, 0, 0, 0, 0, 0},
    {"CV95", "pool rel never committed", K_PREL, 0, 0, 0, 0, 0, 0},
    {"CV96", "pool chk never committed", K_PREL, 1, 0, 0, 0, 0, 0},
    {"CV97", "pool rel after decommit+munmap", K_PREL, 2, 0, 0, 0, 0, 0},
    {"CV98", "pool find-next query", K_PQUERY, 0, 0, 0, 0, 0, 0},
    {"CV99", "A + alias in one mtype call", K_SPAN_ALIAS, 0, 0, 0, 0, 0, 0},
    {"CV100", "VQ: two allocs type 3 + 0", K_VQ_REGION, 0, 0, 0, 0, 0, 0},
    {"CV101", "VQ: map2 alias 3-4 type 0", K_VQ_REGION, 1, 0, 0, 0, 0, 0},
    {"CV102", "VQ: mtype A 2-4 type 0", K_VQ_REGION, 2, 0, 0, 0, 0, 0},
    {"CV103", "VQ: alias 3-4 kept, same type", K_VQ_REGION, 3, 0, 0, 0, 0, 0},
};
static const int NSPECS = (int)(sizeof(SPECS) / sizeof(SPECS[0]));

static uint32_t tag_of(int idx) {
    return 0x43500000u | ((uint32_t)idx << 8);
}

// ---- block: NP test pages between two free pages ----------------------------------------------

struct Block {
    long pa = -1;
    int32_t r_alloc = 0, r_guard_lo = 0, r_guard_hi = 0;
};

static bool block_new(Block& b, int pages) {
    long base = -1;
    b.r_alloc = sceKernelAllocateDirectMemory(0, (long)g_dmem, (pages + 2) * PG, PG, 3, &base);
    if (b.r_alloc != 0)
        return false;
    b.r_guard_lo = sceKernelReleaseDirectMemory(base, PG);
    b.r_guard_hi = sceKernelReleaseDirectMemory(base + (long)(pages + 1) * (long)PG, PG);
    b.pa = base + (long)PG;
    return b.r_guard_lo == 0 && b.r_guard_hi == 0;
}

static uint8_t* map_at(void* fixed, long pa, int pages, int32_t prot, int32_t* r) {
    void* va = fixed;
    *r = sceKernelMapDirectMemory(&va, pages * PG, prot, fixed ? 0x10 : 0, pa, PG);
    return *r == 0 ? (uint8_t*)va : nullptr;
}

struct Alias {
    uint8_t* va = nullptr;
    int first = 0, pages = 0;
};

// ---- direct-memory probes ---------------------------------------------------------------------

static void op_run(Line& l, const Spec& s, uint8_t* target, long pa, uint8_t* span, int32_t prot) {
    if (s.op == O_NONE) {
        l.s("op=none ");
        return;
    }
    uint8_t* at = target + s.op_first * PG;
    const uint64_t len = (uint64_t)s.op_pages * PG;
    const int32_t op_prot = s.prot >= 0 ? s.prot : prot;
    int32_t r = 0;
    switch (s.op) {
    case O_MTYPE:
        r = sceKernelMtypeprotect(at, len, s.mtype, op_prot);
        break;
    case O_MUNMAP:
        r = sceKernelMunmap(at, len);
        break;
    case O_RELEASE:
        r = sceKernelReleaseDirectMemory(pa + s.op_first * (long)PG, len);
        break;
    case O_CHECKED:
        r = sceKernelCheckedReleaseDirectMemory(pa + s.op_first * (long)PG, len);
        break;
    case O_MPROTECT:
        r = sceKernelMprotect(at, len, s.prot >= 0 ? s.prot : 0x1);
        break;
    case O_SPAN:
        r = sceKernelMtypeprotect(span, len, s.mtype, op_prot);
        break;
    }
    l.ret("op", r);
}

static Line& aliases_part(Line& l, const Alias* al, int n, long pa, uint32_t tag) {
    for (int k = 0; k < n; k++) {
        char name[3] = {'B', 0, 0};
        if (k)
            name[1] = (char)('1' + k);
        l.s(" | ");
        va_part(l, name, al[k].va, pa + al[k].first * (long)PG, al[k].pages,
                tag + (uint32_t)al[k].first, true, 0);
    }
    return l;
}

static void run_direct(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    const bool span = s.op == O_SPAN;
    const int32_t prot = span ? 0x33 : 0x3;

    // span: C's block first, so P's guard pages stay free
    Block cblk;
    if (span && !block_new(cblk, 4)) {
        Line l = head(s.id, s.name);
        l.s("SKIP block C ").ret("alloc", cblk.r_alloc).ret("lo", cblk.r_guard_lo);
        l.ret("hi", cblk.r_guard_hi).end();
        if (cblk.pa > 0)
            release_pages(cblk.pa, 4);
        return;
    }
    Block blk;
    if (!block_new(blk, NP)) {
        Line l = head(s.id, s.name);
        l.s("SKIP block ").ret("alloc", blk.r_alloc).ret("lo", blk.r_guard_lo);
        l.ret("hi", blk.r_guard_hi).end();
        if (blk.pa > 0)
            release_pages(blk.pa, NP);
        if (span)
            release_pages(cblk.pa, 4);
        return;
    }

    // span: A 0-7 and C (the second block) side by side in one reservation
    uint8_t* rsv = nullptr;
    const long cpa = span ? cblk.pa : -1;
    uint8_t* c = nullptr;
    int32_t r_rsv = 0, r_c = 0;
    if (span) {
        void* v = nullptr;
        r_rsv = sceKernelReserveVirtualRange(&v, (NP + 4) * PG, 0, PG);
        rsv = r_rsv == 0 ? (uint8_t*)v : nullptr;
    }

    int32_t r_adj_rel = 0, r_adj = 0;
    if (s.adj_type >= 0) {
        long q = -1;
        const long half = blk.pa + 4 * (long)PG;
        r_adj_rel = sceKernelReleaseDirectMemory(half, 4 * PG);
        r_adj =
            sceKernelAllocateDirectMemory(half, half + 4 * (long)PG, 4 * PG, PG, s.adj_type, &q);
        if (r_adj_rel != 0 || r_adj != 0 || q != half) {
            Line l = head(s.id, s.name);
            l.s("SKIP second alloc ").ret("rel", r_adj_rel).ret("alloc", r_adj);
            l.s("at=");
            rel_page(l, q, blk.pa).end();
            release_pages(blk.pa, NP);
            return;
        }
    }

    int32_t r_a = 0;
    uint8_t* a = (span && !rsv) ? nullptr : map_at(rsv, blk.pa, NP, prot, &r_a);
    if (span && a && cpa >= 0)
        c = map_at(rsv + NP * PG, cpa, 4, prot, &r_c);
    if (!a || (span && !c)) {
        Line l = head(s.id, s.name);
        l.s("SKIP setup ").ret("mapA", r_a);
        if (span)
            l.ret("rsv", r_rsv).ret("mapC", r_c);
        l.end();
        unmap_pages(a, NP);
        unmap_pages(c, 4);
        if (rsv)
            HF(sceKernelMunmap(rsv, (NP + 4) * PG));
        release_pages(blk.pa, NP);
        release_pages(cpa, 4);
        return;
    }
    stamp(a, NP, tag);
    if (c)
        stamp(c, 4, tag + 0x80);

    // creator
    Alias al[3];
    int nal = 0;
    Line pre = head(s.id, s.name);
    pre.s("pre ");
    if (s.adj_type >= 0)
        pre.ret("rel4-7", r_adj_rel).ret("alloc4-7", r_adj);
    const long bpa = blk.pa + s.b_first * (long)PG;
    switch (s.creator) {
    case C_NONE:
        break;
    case C_KEEP:
    case C_UNMAP:
    case C_MTYPE_SAME:
    case C_MTYPE_OTHER: {
        int32_t r = 0;
        al[0].va = map_at(nullptr, bpa, s.b_pages, 0x3, &r);
        al[0].first = s.b_first;
        al[0].pages = s.b_pages;
        nal = 1;
        pre.ret("mapB", r);
        if (al[0].va && s.creator == C_UNMAP)
            pre.ret("unmapB", sceKernelMunmap(al[0].va, s.b_pages * PG));
        else if (al[0].va && s.creator == C_MTYPE_SAME)
            pre.ret("mtypeB", sceKernelMtypeprotect(al[0].va, s.b_pages * PG, 3, 0x3));
        else if (al[0].va && s.creator == C_MTYPE_OTHER)
            pre.ret("mtypeB", sceKernelMtypeprotect(al[0].va, s.b_pages * PG, 0, 0x3));
        break;
    }
    case C_KEEP_UNMAP_A: {
        int32_t r = 0;
        al[0].va = map_at(nullptr, bpa, s.b_pages, 0x3, &r);
        al[0].first = s.b_first;
        al[0].pages = s.b_pages;
        nal = 1;
        pre.ret("mapB", r).ret("unmapA", sceKernelMunmap(a, NP * PG));
        break;
    }
    case C_DISJOINT: {
        pre.ret("unmapA", sceKernelMunmap(a + s.b_first * PG, s.b_pages * PG));
        int32_t r = 0;
        al[0].va = map_at(nullptr, bpa, s.b_pages, 0x3, &r);
        al[0].first = s.b_first;
        al[0].pages = s.b_pages;
        nal = 1;
        pre.ret("mapB", r);
        if (al[0].va)
            stamp(al[0].va, s.b_pages, tag + (uint32_t)s.b_first);
        break;
    }
    case C_MAP2:
    case C_MAP2_UNMAP: {
        void* v = nullptr;
        const int32_t r = sceKernelMapDirectMemory2(&v, s.b_pages * PG, s.b_type, 0x3, 0, bpa, PG);
        al[0].va = r == 0 ? (uint8_t*)v : nullptr;
        al[0].first = s.b_first;
        al[0].pages = s.b_pages;
        nal = 1;
        pre.ret("map2B", r);
        if (al[0].va && s.creator == C_MAP2_UNMAP)
            pre.ret("unmapB", sceKernelMunmap(al[0].va, s.b_pages * PG));
        break;
    }
    case C_NAMED_UNMAP: {
        void* v = nullptr;
        const int32_t r =
            sceKernelMapNamedDirectMemory(&v, s.b_pages * PG, 0x3, 0, bpa, PG, "carve");
        al[0].va = r == 0 ? (uint8_t*)v : nullptr;
        al[0].first = s.b_first;
        al[0].pages = s.b_pages;
        nal = 1;
        pre.ret("namedB", r);
        if (al[0].va)
            pre.ret("unmapB", sceKernelMunmap(al[0].va, s.b_pages * PG));
        break;
    }
    case C_THREE: {
        static const char* const map_tag[3] = {"mapB", "mapB2", "mapB3"};
        static const char* const unmap_tag[3] = {"unmapB", "unmapB2", "unmapB3"};
        for (int k = 0; k < 3; k++) {
            int32_t r = 0;
            al[k].va = map_at(nullptr, bpa + k * (long)PG, 1, 0x3, &r);
            al[k].first = s.b_first + k;
            al[k].pages = 1;
            pre.ret(map_tag[k], r);
        }
        nal = 3;
        for (int k = 0; k < 3; k++)
            if (al[k].va)
                pre.ret(unmap_tag[k], sceKernelMunmap(al[k].va, PG));
        break;
    }
    }
    pre.s("| ");
    phys_part(pre, blk.pa, NP).s(" | ");
    va_part(pre, "A", a, blk.pa, NP, tag, true, 0);
    aliases_part(pre, al, nal, blk.pa, tag);
    if (c) {
        pre.s(" | ");
        va_part(pre, "C", c, cpa, 4, tag + 0x80, true, 0);
    }
    pre.end();

    Line post = head(s.id, s.name);
    if (s.on_b && !al[0].va)
        post.s("SKIP no B ");
    else
        op_run(post, s, s.on_b ? al[0].va : a, blk.pa, rsv, prot);
    post.s("| ");
    phys_part(post, blk.pa, NP).s(" | ");
    va_part(post, "A", a, blk.pa, NP, tag, true, 0);
    aliases_part(post, al, nal, blk.pa, tag);
    if (c) {
        post.s(" | ");
        va_part(post, "C", c, cpa, 4, tag + 0x80, true, 0);
        post.s(" ");
        phys_part(post, cpa, 4);
    }
    post.end();

    unmap_pages(a, NP);
    for (int k = 0; k < nal; k++)
        unmap_pages(al[k].va, al[k].pages);
    unmap_pages(c, 4);
    if (rsv)
        HF(sceKernelMunmap(rsv, (NP + 4) * PG));
    release_pages(blk.pa, NP);
    release_pages(cpa, 4);
}

// ---- C0: can the same memory be mapped twice, before and after enabling aliasing -------------

static void run_alias_gate(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    long pa = -1;
    const int32_t ra = sceKernelAllocateDirectMemory(0, (long)g_dmem, 2 * PG, PG, 3, &pa);
    Line l = head(s.id, s.name);
    if (ra != 0) {
        l.s("SKIP ").ret("alloc", ra).ret("enable", sceKernelEnableDmemAliasing()).end();
        return;
    }
    int32_t r1 = 0, r2 = 0, r3 = 0;
    uint8_t* v1 = map_at(nullptr, pa, 2, 0x3, &r1);
    if (v1)
        stamp(v1, 2, tag);
    uint8_t* v2 = map_at(nullptr, pa, 2, 0x3, &r2);
    const int32_t re = sceKernelEnableDmemAliasing();
    uint8_t* v3 = map_at(nullptr, pa, 2, 0x3, &r3);
    l.ret("map1", r1).ret("before", r2).ret("enable", re).ret("after", r3).s("| ");
    va_part(l, "V1", v1, pa, 2, tag, true, 0).s(" | ");
    va_part(l, "V2", v2, pa, 2, tag, true, 0).s(" | ");
    va_part(l, "V3", v3, pa, 2, tag, true, 0).end();
    unmap_pages(v1, 2);
    unmap_pages(v2, 2);
    unmap_pages(v3, 2);
    release_pages(pa, 2);
}

// ---- C8: flexible memory, the other branch of the physical-area unmap -------------------------

static void run_flex(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    void* v = nullptr;
    const int32_t rm = sceKernelMapFlexibleMemory(&v, 4 * PG, 0x3, 0);
    uint8_t* f = rm == 0 ? (uint8_t*)v : nullptr;
    if (!f) {
        Line l = head(s.id, s.name);
        l.s("SKIP ").ret("map", rm).end();
        return;
    }
    stamp(f, 4, tag);
    Line pre = head(s.id, s.name);
    pre.s("pre ").ret("map", rm).ret("unmap1", sceKernelMunmap(f + PG, PG)).s("| ");
    va_part(pre, "F", f, -1, 4, tag, false, 0).end();
    Line post = head(s.id, s.name);
    post.ret("unmap0", sceKernelMunmap(f, PG)).ret("unmap23", sceKernelMunmap(f + 2 * PG, 2 * PG));
    post.s("| ");
    va_part(post, "F", f, -1, 4, tag, false, 0).end();
    unmap_pages(f, 4);
}

// ---- C40-C44: pool -----------------------------------------------------------------------------

static void run_pool(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    const uint64_t blk = 0x10000, rsv = 0x200000;
    const int pages = (int)(blk / PG);
    uint64_t pp = 0;
    const int32_t re = sceKernelMemoryPoolExpand(0, g_dmem, 2 * blk, blk, &pp);
    void* v = nullptr;
    const int32_t rr = re == 0 ? sceKernelMemoryPoolReserve(0, rsv, 0, 0, &v) : -1;
    const int32_t rc = rr == 0 ? sceKernelMemoryPoolCommit(v, blk, 3, 0x3, 0) : -1;
    uint8_t* va = rc == 0 ? (uint8_t*)v : nullptr;
    if (!va) {
        Line l = head(s.id, s.name);
        l.s("SKIP ").ret("expand", re).ret("reserve", rr).ret("commit", rc).end();
        if (rr == 0)
            HF(sceKernelMunmap(v, rsv));
        if (re == 0)
            HF(sceKernelReleaseDirectMemory((long)pp, 2 * blk));
        return;
    }
    stamp(va, pages, tag);
    const long pa = (long)pp;

    // VirtualQuery's address for the committed block is used only if it lies in the memory this
    // probe expanded, so a release never reaches anything else; the expanded range otherwise.
    long vq0 = -1, vq1 = -1;
    int32_t t0 = -1;
    vq_page(va, &vq0, &t0);
    vq_page(va + PG, &vq1, &t0);
    const bool use_vq = vq0 >= pa && vq0 + (long)blk <= pa + 2 * (long)blk;
    const long blk_pa = use_vq ? vq0 : pa;

    Line pre = head(s.id, s.name);
    pre.s("pre ").ret("expand", re).ret("reserve", rr).ret("commit", rc).s("vq=");
    if (vq0 < 0)
        pre.c('-');
    else if (vq0 == 0)
        pre.c('0');
    else
        rel_page(pre, vq0, pa);
    pre.c(' ');
    uint32_t released = 0;
    if (s.creator == C_POOL_REL1) {
        const long p1 = blk_pa + (long)PG;
        pre.s(use_vq ? "rel1(vq) " : "rel1(expand) ");
        pre.ret("ret", sceKernelReleaseDirectMemory(p1, PG));
        released = 0x2;
    } else if (s.creator == C_POOL_RELALL) {
        pre.s(use_vq ? "relall(vq) " : "relall(expand) ");
        pre.ret("ret", sceKernelReleaseDirectMemory(blk_pa, blk));
        released = 0xF;
    }
    pre.s("| expand ");
    phys_part(pre, pa, 2 * pages);
    if (blk_pa != pa) {
        pre.s(" | block ");
        phys_part(pre, blk_pa, pages);
    }
    pre.s(" | ");
    va_part(pre, "V", va, blk_pa, pages, tag, false, released).end();

    Line post = head(s.id, s.name);
    int32_t ro = 0;
    if (s.op == O_DECOMMIT)
        ro = sceKernelMemoryPoolDecommit(va, blk, 0);
    else if (s.op == O_MTYPE)
        ro = sceKernelMtypeprotect(va, blk, 3, 0x3);
    else
        ro = sceKernelMunmap(va, blk);
    // decommitted memory is not read: PS4 still reports it readable and the read ends the app
    if (s.op == O_DECOMMIT)
        released = 0xF;
    post.ret("op", ro).s("| expand ");
    phys_part(post, pa, 2 * pages);
    if (blk_pa != pa) {
        post.s(" | block ");
        phys_part(post, blk_pa, pages);
    }
    post.s(" | ");
    va_part(post, "V", va, blk_pa, pages, tag, false, released).end();

    if (s.op == O_MTYPE)
        HF(sceKernelMemoryPoolDecommit(va, blk, 0));
    HF(sceKernelMunmap(va, rsv));
    HF(sceKernelReleaseDirectMemory(pa, 2 * blk));
}

// ---- C70-C103: pool sweeps, one mtypeprotect over a mapping and its alias, VirtualQuery regions

static const uint64_t POOL_BLK = 0x10000, POOL_RSV = 0x200000;

static Line& hex2(Line& l, uint32_t v) {
    return l.c(hexc(v >> 4)).c(hexc(v));
}

// Per page: VirtualQuery flags, memory type and protection, then QueryMemoryProtection. The memory
// itself is never read.
static Line& pool_va(Line& l, const char* tag, uint8_t* va, int pages) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    for (int pass = 0; pass < 4; pass++) {
        static const char* const field[4] = {"f=[", "t=[", "v=[", "p=["};
        l.s(pass ? "] " : "").s(tag).s(field[pass]);
        for (int i = 0; i < pages; i++) {
            if (pass == 3) {
                int32_t prot = 0;
                if (mapped(va + i * PG, &prot))
                    hex2(l, (uint32_t)prot);
                else
                    l.s("--");
                continue;
            }
            out_prefill(vi, sizeof(vi));
            // a page that is not mapped is EACCES; another failure's code goes to ?=
            const int32_t rq = sceKernelVirtualQuery(va + i * PG, 0, vi, 0x48);
            if (rq != 0) {
                if ((uint32_t)rq != 0x8002000D && g_nunk < 16)
                    g_unk[g_nunk++] = (uint32_t)rq;
                l.s(pass == 1 ? "-" : "--");
                continue;
            }
            if (pass == 0)
                hex2(l, vi[0x20]);
            else if (pass == 1)
                l.c(hexc(vi[0x1C]));
            else
                hex2(l, vi[0x18]);
        }
    }
    return l.c(']');
}

struct Pool {
    uint64_t pp = 0;
    uint8_t* va = nullptr;
    int32_t re = 0, rr = 0;
};

static bool pool_reserve(Pool& p) {
    p.re = sceKernelMemoryPoolExpand(0, g_dmem, 2 * POOL_BLK, POOL_BLK, &p.pp);
    void* v = nullptr;
    p.rr = p.re == 0 ? sceKernelMemoryPoolReserve(0, POOL_RSV, 0, 0, &v) : -1;
    p.va = p.rr == 0 ? (uint8_t*)v : nullptr;
    return p.va != nullptr;
}

static void pool_drop(Pool& p) {
    if (p.va) {
        HF(sceKernelMemoryPoolDecommit(p.va, POOL_BLK, 0));
        HF(sceKernelMunmap(p.va, POOL_RSV));
    }
    if (p.re == 0)
        HF(sceKernelReleaseDirectMemory((long)p.pp, 2 * POOL_BLK));
}

static void run_pcommit(int idx) {
    const Spec& s = SPECS[idx];
    Pool p;
    Line pre = head(s.id, s.name);
    if (!pool_reserve(p)) {
        pre.s("SKIP ").ret("expand", p.re).ret("reserve", p.rr).end();
        pool_drop(p);
        return;
    }
    const int32_t rc = sceKernelMemoryPoolCommit(p.va, POOL_BLK, s.mtype, s.prot, 0);
    pre.s("pre ").ret("commit", rc).s("| ");
    pool_va(pre, "V", p.va, 8).end();
    Line post = head(s.id, s.name);
    // round 128: when the commit failed there is nothing to decommit; until round 127 that printed
    // op=0, as a decommit that succeeded
    if (rc == 0)
        post.ret("op", sceKernelMemoryPoolDecommit(p.va, POOL_BLK, 0));
    else
        post.s("op=none ");
    post.s("| ");
    pool_va(post, "V", p.va, 8).end();
    pool_drop(p);
}

static void run_punmap(int idx) {
    const Spec& s = SPECS[idx];
    Pool p;
    Line pre = head(s.id, s.name);
    if (!pool_reserve(p)) {
        pre.s("SKIP ").ret("expand", p.re).ret("reserve", p.rr).end();
        pool_drop(p);
        return;
    }
    pre.s("pre ");
    if (s.creator != 0)
        pre.ret("commit", sceKernelMemoryPoolCommit(p.va, POOL_BLK, 3, 0x3, 0));
    if (s.creator == 4)
        pre.ret("decommit", sceKernelMemoryPoolDecommit(p.va, POOL_BLK, 0));
    pre.s("| ");
    pool_va(pre, "V", p.va, 8).end();
    int32_t r;
    if (s.creator == 1)
        r = sceKernelMunmap(p.va, POOL_BLK);
    else if (s.creator == 3)
        r = sceKernelMunmap(p.va + POOL_BLK, POOL_RSV - POOL_BLK);
    else
        r = sceKernelMunmap(p.va, POOL_RSV);
    Line post = head(s.id, s.name);
    post.ret("op", r).s("| ");
    pool_va(post, "V", p.va, 8).end();
    pool_drop(p);
}

static void run_prel(int idx) {
    const Spec& s = SPECS[idx];
    const int pages = (int)(2 * POOL_BLK / PG);
    uint64_t pp = 0;
    const int32_t re = sceKernelMemoryPoolExpand(0, g_dmem, 2 * POOL_BLK, POOL_BLK, &pp);
    Line pre = head(s.id, s.name);
    if (re != 0) {
        pre.s("SKIP ").ret("expand", re).end();
        return;
    }
    pre.s("pre ");
    if (s.creator == 2) {
        void* v = nullptr;
        const int32_t rr = sceKernelMemoryPoolReserve(0, POOL_RSV, 0, 0, &v);
        pre.ret("reserve", rr);
        if (rr == 0) {
            pre.ret("commit", sceKernelMemoryPoolCommit(v, POOL_BLK, 3, 0x3, 0));
            pre.ret("decommit", sceKernelMemoryPoolDecommit(v, POOL_BLK, 0));
            pre.ret("munmap", sceKernelMunmap(v, POOL_RSV));
        }
    }
    pre.s("| ");
    phys_part(pre, (long)pp, pages).end();
    const int32_t r = s.creator == 1 ? sceKernelCheckedReleaseDirectMemory((long)pp, 2 * POOL_BLK)
                                     : sceKernelReleaseDirectMemory((long)pp, 2 * POOL_BLK);
    uint64_t pp2 = 0;
    const int32_t re2 = sceKernelMemoryPoolExpand(0, g_dmem, 2 * POOL_BLK, POOL_BLK, &pp2);
    Line post = head(s.id, s.name);
    post.ret("op", r).ret("expand2", re2);
    if (re2 == 0) {
        post.s("at=");
        rel_page(post, (long)pp2, (long)pp);
    }
    post.s(" | ");
    phys_part(post, (long)pp, pages).end();
    HF(sceKernelReleaseDirectMemory((long)pp, 2 * POOL_BLK));
    if (re2 == 0)
        HF(sceKernelReleaseDirectMemory((long)pp2, 2 * POOL_BLK));
}

static Line& dq_next(Line& l, const char* tag, long at, long base) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    const int32_t r = sceKernelDirectMemoryQuery(at, 1, &q, sizeof(q));
    l.ret(tag, r);
    if (r == 0) {
        rel_page(l, (long)q.start, base).c('-');
        if (q.end == 0)
            l.c('z');
        else
            rel_page(l, (long)q.end, base);
        l.c(':').hex((uint32_t)q.mtype).c(' ');
    }
    return l;
}

static void run_pquery(int idx) {
    const Spec& s = SPECS[idx];
    Pool p;
    Line pre = head(s.id, s.name);
    if (!pool_reserve(p)) {
        pre.s("SKIP ").ret("expand", p.re).ret("reserve", p.rr).end();
        pool_drop(p);
        return;
    }
    pre.s("pre ");
    dq_next(pre, "next", (long)p.pp, (long)p.pp).end();
    Line post = head(s.id, s.name);
    post.ret("op", sceKernelMemoryPoolCommit(p.va, POOL_BLK, 3, 0x3, 0));
    dq_next(post, "next", (long)p.pp, (long)p.pp).end();
    pool_drop(p);
}
// BQ1: find-next from pool memory with an allocation right after it. BP13 and CV98 (EACCES) do not
// show whether pool memory ends a find-next search or is skipped like free memory: nothing
// allocated has to follow it there. Pool block P (64 KiB) and direct memory D (64 KiB, type 3)
// allocated right after it: find-next from P | from P's last page | exact query of D (the control).
static void run_bq() {
    const uint64_t blk = 0x10000;
    Line l = head("BQ1", "find-next from pool memory, D allocated right after it: P | P last | D");
    uint64_t p = 0;
    const int32_t re = sceKernelMemoryPoolExpand(0, g_dmem, blk, blk, &p);
    long d = -1;
    const int32_t ra = re == 0 ? sceKernelAllocateDirectMemory((long)(p + blk), (long)(p + 2 * blk),
                                                               blk, blk, 3, &d)
                               : -1;
    if (re != 0 || ra != 0 || d != (long)(p + blk)) {
        l.s("SKIP ").ret("expand", re).ret("alloc", ra).end();
        if (ra == 0)
            HF(sceKernelReleaseDirectMemory(d, blk));
        return;
    }
    dq_next(l, "P", (long)p, (long)p).s("| ");
    dq_next(l, "Plast", (long)(p + blk - PG), (long)p).s("| ");
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    const int32_t rq = sceKernelDirectMemoryQuery(d, 0, &q, sizeof(q));
    l.ret("D", rq);
    if (rq == 0)
        rel_page(l, (long)q.start, (long)p).c('-');
    if (rq == 0)
        rel_page(l, (long)q.end, (long)p);
    l.end();
    HF(sceKernelReleaseDirectMemory(d, blk));
}

static void run_span_alias(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    Block blk;
    if (!block_new(blk, NP)) {
        Line l = head(s.id, s.name);
        l.s("SKIP block ").ret("alloc", blk.r_alloc).end();
        if (blk.pa > 0)
            release_pages(blk.pa, NP);
        return;
    }
    void* v = nullptr;
    const int32_t r_rsv = sceKernelReserveVirtualRange(&v, (NP + 2) * PG, 0, PG);
    uint8_t* rsv = r_rsv == 0 ? (uint8_t*)v : nullptr;
    int32_t r_a = 0, r_b = 0;
    uint8_t* a = rsv ? map_at(rsv, blk.pa, NP, 0x3, &r_a) : nullptr;
    uint8_t* b = a ? map_at(rsv + NP * PG, blk.pa + 3 * (long)PG, 2, 0x3, &r_b) : nullptr;
    if (!b) {
        Line l = head(s.id, s.name);
        l.s("SKIP ").ret("rsv", r_rsv).ret("mapA", r_a).ret("mapB", r_b).end();
        unmap_pages(a, NP);
        if (rsv)
            HF(sceKernelMunmap(rsv, (NP + 2) * PG));
        release_pages(blk.pa, NP);
        return;
    }
    stamp(a, NP, tag);
    Line pre = head(s.id, s.name);
    pre.s("pre ").ret("mapA", r_a).ret("mapB", r_b).s("| ");
    phys_part(pre, blk.pa, NP).s(" | ");
    va_part(pre, "A", a, blk.pa, NP, tag, true, 0).s(" | ");
    va_part(pre, "B", b, blk.pa + 3 * (long)PG, 2, tag + 3, true, 0).end();
    Line post = head(s.id, s.name);
    post.ret("op", sceKernelMtypeprotect(rsv, (NP + 2) * PG, 0, 0x1)).s("| ");
    phys_part(post, blk.pa, NP).s(" | ");
    va_part(post, "A", a, blk.pa, NP, tag, true, 0).s(" | ");
    va_part(post, "B", b, blk.pa + 3 * (long)PG, 2, tag + 3, true, 0).end();
    unmap_pages(a, NP);
    unmap_pages(b, 2);
    HF(sceKernelMunmap(rsv, (NP + 2) * PG));
    release_pages(blk.pa, NP);
}

// VirtualQuery's region for every page of va, one token per run of pages it reports alike:
// start-end:type in pages from va
static Line& vq_region_str(Line& l, const char* tag, uint8_t* va, int pages) {
    l.s(tag).c('[');
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    uint64_t ps = 0, pe = 0;
    int32_t pr = 0, pt = 0;
    for (int i = 0; i < pages; i++) {
        out_prefill(vi, sizeof(vi));
        const int32_t r = sceKernelVirtualQuery(va + i * PG, 0, vi, 0x48);
        const uint64_t st = r == 0 ? le64(vi) : 0, en = r == 0 ? le64(vi + 8) : 0;
        // the whole 32-bit memory type (until round 127 its low byte)
        const int32_t t = r == 0 ? (int32_t)((uint32_t)vi[0x1C] | ((uint32_t)vi[0x1D] << 8) |
                                             ((uint32_t)vi[0x1E] << 16) | ((uint32_t)vi[0x1F] << 24))
                                 : 0;
        if (i > 0 && r == pr && st == ps && en == pe && t == pt)
            continue;
        if (i > 0)
            l.c(' ');
        if (r != 0)
            l.dec(i).c('!').hex((uint32_t)r);
        else {
            rel_page(l, (long)st, (long)va).c('-');
            rel_page(l, (long)en, (long)va).c(':').hex((uint32_t)t);
        }
        pr = r;
        ps = st;
        pe = en;
        pt = t;
    }
    return l.c(']');
}

static void run_vq_region(int idx) {
    const Spec& s = SPECS[idx];
    const uint32_t tag = tag_of(idx);
    Block blk;
    if (!block_new(blk, NP)) {
        Line l = head(s.id, s.name);
        l.s("SKIP block ").ret("alloc", blk.r_alloc).end();
        if (blk.pa > 0)
            release_pages(blk.pa, NP);
        return;
    }
    Line l = head(s.id, s.name);
    if (s.creator == 0) {
        long q = -1;
        const long half = blk.pa + 4 * (long)PG;
        l.ret("rel4-7", sceKernelReleaseDirectMemory(half, 4 * PG));
        l.ret("alloc4-7",
              sceKernelAllocateDirectMemory(half, half + 4 * (long)PG, 4 * PG, PG, 0, &q));
    }
    int32_t r_a = 0;
    uint8_t* a = map_at(nullptr, blk.pa, NP, 0x3, &r_a);
    l.ret("mapA", r_a);
    uint8_t* b = nullptr;
    if (a) {
        stamp(a, NP, tag);
        if (s.creator == 1) {
            void* v = nullptr;
            const int32_t r =
                sceKernelMapDirectMemory2(&v, 2 * PG, 0, 0x3, 0, blk.pa + 3 * (long)PG, PG);
            b = r == 0 ? (uint8_t*)v : nullptr;
            l.ret("map2B", r);
        } else if (s.creator == 2) {
            l.ret("mtypeA", sceKernelMtypeprotect(a + 2 * PG, 3 * PG, 0, 0x3));
        } else if (s.creator == 3) {
            int32_t r = 0;
            b = map_at(nullptr, blk.pa + 3 * (long)PG, 2, 0x3, &r);
            l.ret("mapB", r);
        }
        l.s("| ");
        phys_part(l, blk.pa, NP).s(" | ");
        vq_region_str(l, "Avq", a, NP).s(" ");
        va_part(l, "A", a, blk.pa, NP, tag, true, 0);
        if (b) {
            l.s(" | ");
            vq_region_str(l, "Bvq", b, 2);
        }
    }
    l.end();
    unmap_pages(a, NP);
    unmap_pages(b, 2);
    release_pages(blk.pa, NP);
}

// ---- main -------------------------------------------------------------------------------------

static void run_one(int idx) {
    switch (SPECS[idx].kind) {
    case K_ALIAS_GATE:
        run_alias_gate(idx);
        break;
    case K_FLEX:
        run_flex(idx);
        break;
    case K_POOL:
        run_pool(idx);
        break;
    case K_PCOMMIT:
        run_pcommit(idx);
        break;
    case K_PUNMAP:
        run_punmap(idx);
        break;
    case K_PREL:
        run_prel(idx);
        break;
    case K_PQUERY:
        run_pquery(idx);
        break;
    case K_SPAN_ALIAS:
        run_span_alias(idx);
        break;
    case K_VQ_REGION:
        run_vq_region(idx);
        break;
    default:
        run_direct(idx);
        break;
    }
}

} // namespace carve

static void run_carve() {
    carve::g_dmem = g_dmem;
    say("== CV CarveTest probes (carve branch, carve-3); IDs CV0-CV103");
    say("phys: A alloc F free | va: M ok m changed n no-read r backing freed . unmapped | "
        "o: = expected phys # other - none");
    for (int i = 0; i < carve::NSPECS; i++)
        carve::run_one(i);
    carve::run_bq();
}

// ---- XV: cross-verification probes. Rules taken from fpPS4's kern branch (reconstructed from the PS4
//      kernel) and widened versions of rules measured before; each line names its source. Runs after
//      CV (dmem aliasing is on). Areas print as in CO (0x1000 units). ---------------------------------
// code, then where the reported area starts: '=' at `own` (the page the probe mapped), otherwise
// the region letter: another mapping was found (its address is in the notes)
static void xv_vq(Line& l, uint64_t at, int32_t flags, uint64_t own) {
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery((void*)at, flags, vi, 0x48);
    l.c(ncode(r));
    if (r == 0) {
        uint64_t st = 0;
        for (int k = 7; k >= 0; k--)
            st = (st << 8) | vi[k];
        l.c(':');
        where(l, "start", st, own);
    }
}

// PG4 (a function of its own from round 135: run_xv calls it; so did round 135's SWEEP part)
static void pg4_probe() {
    // fpPS4 sys_query_memory_protection below SDK 10.00: the whole map entry (the reservation)
    say("PG4 starting");
    Line l = head("PG4", "qprot on a committed block (2nd of 2M): start-end rel reservation, prot");
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x20000, 0x10000, &px));
    void* rv = 0;
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
        uint8_t* R = (uint8_t*)rv;
        if (sceKernelMemoryPoolCommit(R + 0x10000, 0x10000, 0, 0x3, 0) == 0) {
            void* s0 = 0;
            void* e0 = 0;
            int32_t p = 0;
            const int32_t q = sceKernelQueryMemoryProtection(R + 0x10000, &s0, &e0, &p);
            l.c(ncode(q));
            if (q == 0)
                l.c(' ').shex((long long)((uint64_t)s0 - (uint64_t)R)).c('-').shex(
                    (long long)((uint64_t)e0 - (uint64_t)R)).s(" p=").hex((uint32_t)p);
        }
        HF(sceKernelMunmap(rv, 0x200000));
    }
    unk(l).end();
}

static void run_xv() {
    say("== XV cross-verification (fpPS4 kern rules, widened rules)");
    int32_t rr = 0;
    {
        // fpPS4 sys_virtual_query: find-next skips entries inside 7F0000000-FF0000000 and reports the
        // first one after them
        say("VQ16 starting");
        // before the map: what is visible from FF0000000 up to the page (@f: the probe's page is
        // the first area after the system library area)
        Line l = head("VQ16", "page at 1000000000; vq1 from 7EFFFC000 | from FD0000000 (free)");
        const long pa = alloc(1, 3, &rr);
        l.c('@').c(occ(0xFF0000000ull, 0x1000000000ull - 0xFF0000000ull)).c(' ');
        void* m = (void*)0x1000000000ull;
        const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, PG, 0x3, 0x90, pa, PG) : -1;
        l.c(ncode(r)).s(" | ");
        if (r == 0) {
            xv_vq(l, 0x7EFFFC000ull, 1, 0x1000000000ull);
            l.s(" | ");
            xv_vq(l, 0xFD0000000ull, 1, 0x1000000000ull);
            HF(sceKernelMunmap(m, PG));
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        // fpPS4: only entries lying entirely in the area are refused; one reaching below it is reported
        say("VQ17 starting");
        Line l = head("VQ17", "4 pages at 7EFFF8000 (straddling 7F0000000): map | vq0 at 7F0000000 | at 7EFFF8000");
        const long pa = alloc(4, 3, &rr);
        void* m = (void*)0x7EFFF8000ull;
        const int32_t r = pa >= 0 ? sceKernelMapDirectMemory(&m, 4 * PG, 0x3, 0x90, pa, PG) : -1;
        l.c(ncode(r)).s(" | ");
        if (r == 0) {
            xv_vq(l, 0x7F0000000ull, 0, 0x7EFFF8000ull);
            l.s(" | ");
            xv_vq(l, 0x7EFFF8000ull, 0, 0x7EFFF8000ull);
            HF(sceKernelMunmap(m, 4 * PG));
        }
        release_all(pa, 4);
        unk(l).end();
    }
    {
        pg4_probe();
    }
    {
        // fpPS4 sys_mmap maximum protection for files
        say("TF6 starting");
        Line l = head("TF6", "wo file sh p0, mprotect 33: vprot | ro file: sh 21 | pr 20 | sh 20");
        char path[64];
        mf_named(path, "dmem_tf.bin");
        int fd = sceKernelOpen(path, 0x0602, 0777);
        if (fd >= 0) {
            static unsigned char ones[0x4000];
            for (int k = 0; k < 0x4000; k++)
                ones[k] = 1;
            sceKernelWrite(fd, ones, sizeof(ones));
            sceKernelClose(fd);
        }
        fd = sceKernelOpen(path, 0x1, 0);
        if (fd >= 0) {
            void* m = 0;
            if (sceKernelMmap(0, 0x4000, 0x0, 0x1, fd, 0, &m) == 0) {
                l.c(ncode(sceKernelMprotect(m, 0x4000, 0x33))).c(' ').hex((uint32_t)sb_read_vprot(m));
                HF(sceKernelMunmap(m, 0x4000));
            }
            sceKernelClose(fd);
        }
        fd = sceKernelOpen(path, 0x0, 0);
        if (fd >= 0) {
            struct Case {
                int32_t prot, flags;
            };
            static const Case cases[] = {{0x21, 0x1}, {0x20, 0x2}, {0x20, 0x1}};
            for (const Case& c : cases) {
                void* m = 0;
                const int32_t r = sceKernelMmap(0, 0x4000, c.prot, c.flags, fd, 0, &m);
                l.s(" | ").c(ncode(r));
                if (r == 0)
                    HF(sceKernelMunmap(m, 0x4000));
            }
            sceKernelClose(fd);
        }
        unk(l).end();
    }
    // fpPS4 vm_map_simplify_entry: only anonymous entries charged to the budget (writable) never merge
    co_kind("CO15", "anon 1010 p1 (read-only)", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0x1, 0x1010, -1, 0, &o);
    }, 0x1);
    co_kind("CO16", "anon 1010 p0", 0x20000, [](uint64_t at, int) {
        void* o = 0;
        return sceKernelMmap((void*)at, 0x20000, 0x0, 0x1010, -1, 0, &o);
    }, 0x0);
    {
        // fpPS4 vm_map_type_protect on pool memory: 64 KiB aligned, within one entry
        say("TP4 starting");
        Line l = head("TP4", "pool mtype: +4000 len 10000 | two reservations | one, aligned");
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x20000, 0x10000, &px));
        void* a = 0;
        void* b = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &a) == 0 &&
            sceKernelMemoryPoolReserve((uint8_t*)a + 0x200000, 0x200000, 0, 0x90, &b) == 0) {
            uint8_t* A = (uint8_t*)a;
            l.c(ncode(sceKernelMtypeprotect(A + 0x4000, 0x10000, 3, 0x3))).s(" | ");
            l.c(ncode(sceKernelMtypeprotect(A + 0x1F0000, 0x20000, 3, 0x3))).s(" | ");
            l.c(ncode(sceKernelMtypeprotect(A + 0x10000, 0x10000, 3, 0x3)));
            HF(sceKernelMunmap(b, 0x200000));
            HF(sceKernelMunmap(a, 0x200000));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        // GetDirectMemoryType regions, widened: neighbouring allocations of other / the same type,
        // and split by a free gap
        say("GT1 starting");
        Line l = head("GT1", "t3|t0 areas | t3|t3 areas | t3 x3, middle released: first, last");
        const long R = av_free_area();
        // one free page at R first: the area before R (whatever ends this free area) cannot join
        const long G = R + (long)PG;
        if (R >= 0) {
            long a = dt_alloc_at(G, 3), b = dt_alloc_at(G + PG, 0);
            dt_area(l, G, G);
            l.c(',');
            dt_area(l, G, G + PG);
            HF(sceKernelReleaseDirectMemory(G, 2 * PG));
            a = dt_alloc_at(G, 3);
            b = dt_alloc_at(G + PG, 3);
            l.s(" | ");
            dt_area(l, G, G);
            HF(sceKernelReleaseDirectMemory(G, 2 * PG));
            long p = -1;
            if (sceKernelAllocateDirectMemory(G, G + 3 * PG, 3 * PG, PG, 3, &p) == 0) {
                HF(sceKernelReleaseDirectMemory(G + PG, PG));
                l.s(" | ");
                dt_area(l, G, G);
                l.c(',');
                dt_area(l, G, G + 2 * PG);
                HF(sceKernelReleaseDirectMemory(G, 3 * PG));
            }
            (void)a;
            (void)b;
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        // mlock on memory without CPU access is ENOMEM (reserved: CO2/CO3/CO8; anonymous p0: CO16);
        // direct memory with protection 0, 1 and 3
        say("ML1 starting");
        Line l = head("ML1", "mlock on direct p0 | p1 | p3");
        static const int32_t prots[] = {0x0, 0x1, 0x3};
        for (int32_t pr : prots) {
            int32_t r2 = 0;
            const long pa = alloc(1, 3, &r2);
            void* m = 0;
            if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, pr, 0, pa, PG) == 0) {
                l.c(ncode(sceKernelMlock(m, PG)));
                sceKernelMunlock(m, PG);
                HF(sceKernelMunmap(m, PG));
            } else {
                l.c('-');
            }
            release_all(pa, 1);
            l.s(pr == 0x3 ? "" : " | ");
        }
        unk(l).end();
    }
    {
        // EBUSY on aliased memory, widened: the range includes the aliased page at its end; stops just
        // before it; after the alias is unmapped
        say("EB1 starting");
        Line l = head("EB1", "A 8 pages, alias of 4-5: mtype A 2-4 | A 0-3 | alias gone: A 2-4");
        int32_t r2 = 0;
        const long pa = alloc(8, 3, &r2);
        void* A = 0;
        void* B = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&A, 8 * PG, 0x3, 0, pa, PG) == 0 &&
            sceKernelMapDirectMemory(&B, 2 * PG, 0x3, 0, pa + 4 * PG, PG) == 0) {
            uint8_t* a = (uint8_t*)A;
            l.c(ncode(sceKernelMtypeprotect(a + 2 * PG, 3 * PG, 3, 0x3))).s(" | ");
            l.c(ncode(sceKernelMtypeprotect(a, 4 * PG, 3, 0x3))).s(" | ");
            HF(sceKernelMunmap(B, 2 * PG));
            l.c(ncode(sceKernelMtypeprotect(a + 2 * PG, 3 * PG, 3, 0x3)));
            HF(sceKernelMunmap(A, 8 * PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 8);
        unk(l).end();
    }
}

// ---- EX (very last, after the cleanup): execute permission on each kind of memory. Each case
//      prints the result and the protection read back; only when both allow execution does it write
//      "mov eax, 42; ret" and call it. ------------------------------------------------------------

static void ex_try(Line& l, uint8_t* m, int32_t r, const char* id) {
    l.c(ncode(r));
    if (r != 0) {
        l.s(" -");
        return;
    }
    void* st = 0;
    void* en = 0;
    int32_t prot = 0;
    HF(sceKernelQueryMemoryProtection(m, &st, &en, &prot));
    l.s(" prot=").hex((uint32_t)prot);
    if ((prot & 0x4) == 0 || (prot & 0x2) == 0) {
        l.s(" no-run");
        return;
    }
    static const unsigned char stub[] = {0xB8, 0x2A, 0x00, 0x00, 0x00, 0xC3};
    for (unsigned k = 0; k < sizeof(stub); k++)
        m[k] = stub[k];
    Line run = head(id, "running the stub");
    run.end();
    const int ran = ((int (*)())m)();
    l.s(" ran=").dec(ran);
}

static void run_ex() {
    say("== EX execute permission: code, protection read back, result of running a stub");
    int32_t rr = 0;
    {
        say("EX1 starting");
        Line l = head("EX1", "dmem 0x33 then mprotect 0x37");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0 && sceKernelMapDirectMemory(&m, PG, 0x33, 0, pa, PG) == 0) {
            ex_try(l, (uint8_t*)m, sceKernelMprotect(m, PG, 0x37), "EX1");
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("EX2 starting");
        Line l = head("EX2", "dmem mapped 0x37");
        const long pa = alloc(1, 0, &rr);
        void* m = 0;
        if (pa >= 0) {
            const int32_t r = sceKernelMapDirectMemory(&m, PG, 0x37, 0, pa, PG);
            ex_try(l, (uint8_t*)m, r, "EX2");
            if (r == 0)
                HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        release_all(pa, 1);
        unk(l).end();
    }
    {
        say("EX3 starting");
        Line l = head("EX3", "flexible 0x3 then mprotect 0x7");
        void* m = 0;
        if (sceKernelMapFlexibleMemory(&m, PG, 0x3, 0) == 0) {
            ex_try(l, (uint8_t*)m, sceKernelMprotect(m, PG, 0x7), "EX3");
            HF(sceKernelMunmap(m, PG));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("EX4 starting");
        Line l = head("EX4", "flexible mapped 0x7");
        void* m = 0;
        const int32_t r = sceKernelMapFlexibleMemory(&m, PG, 0x7, 0);
        ex_try(l, (uint8_t*)m, r, "EX4");
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        unk(l).end();
    }
    {
        say("EX5 starting");
        Line l = head("EX5", "pool: commit 0x7 | commit 0x3 then mprotect 0x7");
        uint64_t px = 0;
        HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x20000, 0x10000, &px));
        void* rv = 0;
        if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) == 0) {
            uint8_t* R = (uint8_t*)rv;
            const int32_t rc = sceKernelMemoryPoolCommit(R, 0x10000, 0, 0x7, 0);
            l.c(ncode(rc)).s(" | ");
            if (sceKernelMemoryPoolCommit(R + 0x10000, 0x10000, 0, 0x3, 0) == 0)
                ex_try(l, R + 0x10000, sceKernelMprotect(R + 0x10000, 0x10000, 0x7), "EX5");
            HF(sceKernelMunmap(rv, 0x200000));
        } else {
            l.s("SKIP");
        }
        unk(l).end();
    }
    {
        say("EX6 starting");
        Line l = head("EX6", "mmap anon 0x7");
        void* m = 0;
        const int32_t r = sceKernelMmap(0, PG, 0x7, 0x1002, -1, 0, &m);
        ex_try(l, (uint8_t*)m, r, "EX6");
        if (r == 0)
            HF(sceKernelMunmap(m, PG));
        unk(l).end();
    }
}

// after the last test: remove the scratch files the mapping tests created
static void remove_scratch_files() {
    static const char* names[] = {"dmem_mf.bin",  "dmem_mf2.bin", "dmem_mf2empt", "dmem_mf3.bin",
                                  "dmem_mf4.bin", "dmem_fm.bin",  "dmem_co.bin",  "dmem_pt.bin",
                                  "dmem_tf.bin"};
    for (const char* name : names) {
        char path[64];
        mf_named(path, name);
        sceKernelUnlink(path);
    }
    // UL1: each scratch file reopened without creating it (N = gone, E = still there), then the
    // result of unlinking a file that does not exist
    Line l = head("UL1", "scratch files gone? / unlink missing");
    for (const char* name : names) {
        char path[64];
        mf_named(path, name);
        const int fd = sceKernelOpen(path, 0x0000, 0777);
        if (fd >= 0) {
            l.c('E');
            sceKernelClose(fd);
        } else {
            l.c(code(fd));
        }
    }
    char missing[64];
    mf_named(missing, "dmem_missing.bin");
    l.s(" unlink missing=").c(code(sceKernelUnlink(missing))).end();
}

// U12, last: query info pointing at unmapped memory
static void run_u12() {
    int32_t rr = 0;
    const long pa = alloc(1, 3, &rr);
    uint8_t* va = pa >= 0 ? map(pa, 1, &rr) : nullptr;
    if (!va)
        return say("U12  SKIP");
    unmap_all(va, 1);
    say("U12  starting");
    Line l = head("U12", "query info = unmapped VA");
    l.ret("ret", sceKernelDirectMemoryQuery(pa, 0, va, 0x18)).end();
    release_all(pa, 1);
}

// Window big enough for the length but with no aligned fit inside it; free space right after.
static void run_p54() {
    const uint64_t blk = 0x10000;
    int32_t r = 0;
    const long c = alloc_al(0, g_dmem, 12, blk, 3, &r);
    if (c < 0)
        return setup_failed("P54", "expand window", "alloc", r);
    HF(sceKernelReleaseDirectMemory(c + (long)PG, 11 * PG));
    uint64_t px = 0;
    const int32_t rx =
        sceKernelMemoryPoolExpand((uint64_t)c, (uint64_t)c + 0x14000, blk, blk, &px);
    Line l = head("P54", "expand, window 14000, no fit inside");
    l.ret("ret", rx);
    if (rx == 0)
        l.s("at=").shex((long long)(px - (uint64_t)c));
    l.end();
    release_all(c, 1);
}

// ---- R: positive oversized length on a real allocation ---------------------------------------

static void run_r() {
    say("== R  len 1<<62 from a page above the framebuffer; frees everything above it");
    const uint64_t floor = g_screen.fb_phys >= 0 ? g_screen.fb_phys + g_screen.fb_len : 0;
    int32_t r0 = 0, r1 = 0, r2 = 0;
    const long lo = alloc_in(floor, g_dmem, 1, 3, &r0);
    const long mid = alloc_in(floor, g_dmem, 1, 3, &r1);
    const long hi = alloc_in(floor, g_dmem, 1, 3, &r2);
    if (lo < 0 || mid < 0 || hi < 0) {
        Line l = head("R1", "rel  own page, len 1<<62");
        l.s("SKIP alloc ").ret("a", r0).ret("b", r1).ret("c", r2).end();
    } else {
        say("R1   starting");
        const int32_t r = sceKernelReleaseDirectMemory(mid, 1ull << 62);
        Line l = head("R1", "rel  own page, len 1<<62");
        l.ret("ret", r);
        l.s("first=").c(lo < mid ? '<' : '>').c(allocated(lo) ? 'A' : 'F');
        l.s(" self=").c(allocated(mid) ? 'A' : 'F');
        l.s(" third=").c(hi < mid ? '<' : '>').c(allocated(hi) ? 'A' : 'F').end();
    }
    release_all(lo, 1);
    release_all(mid, 1);
    release_all(hi, 1);
}

// ---- C: oversized length ---------------------------------------------------------------------

static void run_c() {
    say("== C  oversized length, BIG = FFFFFFFFFFFFC000 (C4 frees a real allocation)");
    const uint64_t last = g_dmem - PG;
    a_raw("C1", "rel  last page, len BIG", REL, last, BIG);
    a_raw("C2", "chk  last page, len BIG", CHK, last, BIG);
    a_raw("C3", "rel  last page, len 1<<32", REL, last, 0x100000000ull);
    a_raw("C5", "rel  last page, len 1<<63", REL, last, 0x8000000000000000ull);
    a_raw("C6", "rel  last page, end = 2^64-4000", REL, last, 0ull - 0x4000 - last);
    a_raw("C7", "rel  last page, end = 2^64 (wraps to 0)", REL, last, 0ull - last);
    static const int ladder[] = {33, 34, 35, 36, 40, 48, 56, 62};
    for (int i = 0; i < 8; i++) {
        char id[4] = {'L', (char)('1' + i), 0, 0};
        char name[32] = "rel  last page, len 1<<";
        name[23] = (char)('0' + ladder[i] / 10);
        name[24] = (char)('0' + ladder[i] % 10);
        name[25] = 0;
        a_raw(id, name, REL, last, 1ull << ladder[i]);
    }
    a_raw("C8", "rel  last page, len 7FFFFFFFFFFFC000", REL, last, 0x7FFFFFFFFFFFC000ull);
    a_raw("C9", "rel  last page, end = 2^63-4000", REL, last, 0x7FFFFFFFFFFFC000ull - last);
    a_raw("C10", "rel  last page, end = 2^63", REL, last, 0x8000000000000000ull - last);

    int32_t r0 = 0, r1 = 0, r2 = 0;
    const long lo = alloc(1, 3, &r0);
    const long mid = alloc(1, 3, &r1);
    const long hi = alloc(1, 3, &r2);
    if (lo < 0 || mid < 0 || hi < 0) {
        Line l = head("C4", "rel  own page, len BIG");
        l.s("SKIP alloc ").ret("a", r0).ret("b", r1).ret("c", r2).end();
    } else {
        say("C4   starting");
        const int32_t r = sceKernelReleaseDirectMemory(mid, BIG);
        Line l = head("C4", "rel  own page, len BIG");
        l.ret("ret", r);
        l.s("first=").c(lo < mid ? '<' : '>').c(allocated(lo) ? 'A' : 'F');
        l.s(" self=").c(allocated(mid) ? 'A' : 'F');
        l.s(" third=").c(hi < mid ? '<' : '>').c(allocated(hi) ? 'A' : 'F').end();
    }
    release_all(lo, 1);
    release_all(mid, 1);
    release_all(hi, 1);
}

// ---- SDK chain --------------------------------------------------------------------------------
// The package holds this program at every SDK version of sdk_chain.h. The next version to run is the
// first in the list whose results (dmem_results_<SDK>.txt) have no DONE line, so versions already
// run are not run again, also when the list changes. dmem_chain.state (next to the results) counts
// the attempts per version, for this list only (its signature): the attempt is counted before the
// hand-over, and a version is passed over after two attempts without DONE (an executable the system
// refuses ends the app, so does a run that hangs the app).

static const char* const g_chain_state_paths[] = {"/data/" DMEM_CHAIN_STATE,
                                                  "/temp0/" DMEM_CHAIN_STATE};
static const int g_chain_max_attempts = 2;

struct ChainState {
    uint32_t signature;
    unsigned char attempts[128];
};

static uint32_t chain_signature() {
    uint32_t h = 2166136261u;
    for (int i = 0; i < g_chain_n; i++) {
        h = (h ^ g_chain_sdks[i]) * 16777619u;
    }
    return h;
}

static int chain_index(uint32_t sdk) {
    for (int i = 0; i < g_chain_n; i++)
        if (g_chain_sdks[i] == sdk)
            return i;
    return -1;
}

static void chain_state_read(ChainState* st) {
    my_memset(st, 0, sizeof(*st));
    for (const char* path : g_chain_state_paths) {
        const int fd = sceKernelOpen(path, 0x0000, 0);
        if (fd < 0)
            continue;
        sceKernelRead(fd, st, sizeof(*st));
        sceKernelClose(fd);
        break;
    }
    if (st->signature != chain_signature()) {
        my_memset(st, 0, sizeof(*st));
        st->signature = chain_signature();
    }
}

static void chain_state_write(const ChainState* st) {
    for (const char* path : g_chain_state_paths) {
        const int fd = sceKernelOpen(path, 0x0601, 0777);
        if (fd < 0)
            continue;
        sceKernelWrite(fd, st, sizeof(*st));
        sceKernelFsync(fd);
        sceKernelClose(fd);
        return;
    }
}

static bool chain_run_done(int idx) {
    static const char* const dirs[] = {"/data/", "/temp0/"};
    for (const char* dir : dirs) {
        char path[64];
        int n = put_str(path, 0, dir);
        n = put_str(path, n, "dmem_results_");
        n = put_hex8(path, n, g_chain_sdks[idx]);
        put_str(path, n, ".txt");
        const int fd = sceKernelOpen(path, 0x0000, 0);
        if (fd < 0)
            continue;
        // The whole file: the null-pointer cases write after the DONE line (round 119: with only the
        // last 512 bytes searched, their lines hid it and the next start ran the SDK again)
        static const char done[] = "===== DONE =====";
        const int dn = (int)sizeof(done) - 1;
        static char buf[4096 + sizeof(done)];
        int keep = 0;
        bool found = false;
        for (;;) {
            const long got = sceKernelRead(fd, buf + keep, 4096);
            if (got <= 0)
                break;
            const int have = keep + (int)got;
            for (int k = 0; k + dn <= have && !found; k++) {
                bool same = true;
                for (int c = 0; c < dn && same; c++)
                    same = buf[k + c] == done[c];
                found = same;
            }
            if (found)
                break;
            // keep the last dn - 1 bytes: a DONE line split between two reads is still found
            keep = have < dn - 1 ? have : dn - 1;
            for (int c = 0; c < keep; c++)
                buf[c] = buf[have - keep + c];
        }
        sceKernelClose(fd);
        return found;
    }
    return false;
}

// The next chain entry to run, or -1 when every one is finished or has had its attempts.
static int chain_pick(const ChainState* st) {
    for (int k = 0; k < g_chain_n; k++)
        if (!chain_run_done(k) && st->attempts[k] < g_chain_max_attempts)
            return k;
    return -1;
}

static void chain_exe_path(char* out, int idx) {
    if (idx == 0) {
        put_str(out, 0, "/app0/eboot.bin");
        return;
    }
    int n = put_str(out, 0, "/app0/sdk/eboot_");
    n = put_hex8(out, n, g_chain_sdks[idx]);
    put_str(out, n, ".bin");
}

// Hands over to chain entry idx; returns only if the system refused.
static void chain_exec(int idx) {
    // The attempt is counted before LoadExec: the system can refuse the executable by ending the app
    // ("corrupted"), and then nothing here would run again to count it.
    ChainState st;
    chain_state_read(&st);
    if (st.attempts[idx] < 255)
        st.attempts[idx]++;
    chain_state_write(&st);
    char path[64];
    chain_exe_path(path, idx);
    const char* args[] = {nullptr};
    const int32_t r = sceSystemServiceLoadExec(path, args);
    Line l;
    l.s("SDK chain: LoadExec ").s(path).s(" failed ").hex((uint32_t)r);
    l.end();
}

static void idle_forever() {
    for (;;)
        sceKernelUsleep(1000000);
}

// ---- null-pointer cases, after DONE ------------------------------------------------------------
// A null pointer where a function writes its result (or reads its input) can end the app on the
// PS4: E18 did at SDK 1.00 and 12.00 (round 116, no line after E10). These cases run after DONE, at
// the last SDK of the chain only, one at a time: the index of the next case is saved before the
// call, so if a case ends the app, starting the app again continues with the one after it.
#ifdef DMEM_SDK10
#define DMEM_NULL_STATE "dmem_null10.state"
#else
#define DMEM_NULL_STATE "dmem_null.state"
#endif
static void null_state_path(char* path, const char* dir) {
    int n = 0;
    for (const char* c = dir; *c; c++)
        path[n++] = *c;
    for (const char* c = DMEM_NULL_STATE; *c; c++)
        path[n++] = *c;
    path[n] = 0;
}
// read before the results file is known (at start): /data/ first, then /temp0/, as the results
static int null_state_read() {
    static const char* const dirs[] = {"/data/", "/temp0/"};
    for (const char* dir : dirs) {
        char path[64];
        null_state_path(path, dir);
        const int fd = sceKernelOpen(path, 0x0000, 0);
        if (fd < 0)
            continue;
        unsigned char b = 0;
        const long r = sceKernelRead(fd, &b, 1);
        sceKernelClose(fd);
        return r == 1 ? b : 0;
    }
    return 0;
}
static void null_state_write(int next) {
    char path[64];
    null_state_path(path, g_log_path[1] == 't' ? "/temp0/" : "/data/");
    const int fd = sceKernelOpen(path, 0x0601, 0777);
    if (fd < 0)
        return;
    const unsigned char b = (unsigned char)next;
    sceKernelWrite(fd, &b, 1);
    sceKernelFsync(fd);
    sceKernelClose(fd);
}
static void nx_e18() {
    Line l = head("E18", "alloc, null phys out");
    l.ret("ret", sceKernelAllocateDirectMemory(0, (long)g_dmem, PG, PG, 3, nullptr)).end();
}
static void nx_rv8() {
    Line l = head("RV8", "reserve, null out");
    l.c(code(sceKernelReserveVirtualRange(nullptr, PG, 0, 0))).end();
}
static void nx_pe2() {
    Line l = head("PE2", "pool expand, null phys out: code, d (change of available blocks)");
    const PoolStats b = tr_read();
    l.c(code(sceKernelMemoryPoolExpand(0, g_dmem, 0x10000, 0x10000, nullptr)));
    const PoolStats a = tr_read();
    l.s(" d=").dec((a.avail_flushed + a.avail_cached) - (b.avail_flushed + b.avail_cached)).end();
}
static void nx_pb4() {
    Line l = head("PB8", "pool batch: null entries");
    int32_t n = -1;
    l.c(code(sceKernelMemoryPoolBatch(nullptr, 1, &n, 0))).c(' ').dec(n).end();
}
static void nx_pb7() {
    Line l = head("PB7", "pool batch: commit entry, null processed count");
    void* rv = 0;
    uint64_t px = 0;
    HF(sceKernelMemoryPoolExpand(0, g_dmem, 0x10000, 0x10000, &px));
    if (sceKernelMemoryPoolReserve(0, 0x200000, 0, 0, &rv) != 0)
        return l.s("SKIP reserve").end();
    PbEntry c = pb(1, rv, 0x10000, 0x3, 0);
    l.c(code(sceKernelMemoryPoolBatch(&c, 1, nullptr, 0))).end();
    HF(sceKernelMunmap(rv, 0x200000));
}
static void nx_bm1() {
    Line l = head("BM5", "BatchMap2: null entries | protect entry, null count out");
    int32_t n = -1;
    l.c(code(sceKernelBatchMap2(nullptr, 1, &n, 0))).c(' ').dec(n).s(" | ");
    void* fm = 0;
    if (sceKernelMapFlexibleMemory(&fm, PG, 0x3, 0) == 0) {
        BmEntry e;
        my_memset(&e, 0, sizeof(e));
        e.start = fm;
        e.length = PG;
        e.protection = 0x1;
        e.operation = 2;
        l.c(code(sceKernelBatchMap2(&e, 1, nullptr, 0)));
        HF(sceKernelMunmap(fm, PG));
    } else {
        l.c('-');
    }
    l.end();
}
static void nx_qp2() {
    Line l = head("QP2", "qprot null start|end|prot | IsStack null start|end");
    void* f = 0;
    if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) != 0)
        return l.s("SKIP").end();
    void *s0 = 0, *e0 = 0;
    int p = 0;
    l.c(code(sceKernelQueryMemoryProtection(f, nullptr, &e0, &p)));
    l.c(code(sceKernelQueryMemoryProtection(f, &s0, nullptr, &p)));
    l.c(code(sceKernelQueryMemoryProtection(f, &s0, &e0, nullptr)));
    int local = 0;
    l.s(" | ").c(code(sceKernelIsStack(&local, nullptr, &e0)));
    l.c(code(sceKernelIsStack(&local, &s0, nullptr)));
    l.end();
    HF(sceKernelMunmap(f, PG));
}
static void nx_cf2() {
    Line l = head("CF2", "ConfiguredFlexibleMemorySize: null out");
    void* fn = cov_libkernel_sym("sceKernelConfiguredFlexibleMemorySize", &l);
    if (!fn)
        return l.s("SKIP dlsym").end();
    l.c(code(((int32_t(*)(uint64_t*))fn)(nullptr))).end();
}
// PX4 (round 130): which address the name of a POSIX mmap mapping is. PX1 and PX3 (round 129, every
// SDK): on the PS4 it is the return address of the function that called mmap, not the return
// address of the mmap call. Functions here have frame pointers, so that address is also the word
// at rbp+8 when mmap is entered. PX4 tells the two apart: mmap is called with rbp pointing at a
// made-up frame {next frame, 0x111111111110}, the next one being {0, 0x222222222220}.
//   frame   the name is the word at rbp+8 (libkernel reads it through the frame pointer)
//   frame2  the word one frame further up
//   call    the return address of the mmap call itself (inside px4_call)
//   ?       none of them (the name is in the notes)
// Among the cases that may end the app: what libkernel does with a frame that is not on the
// stack is not known.
extern "C" {
__attribute__((used)) uint64_t g_px4_frame[2];
__attribute__((used)) uint64_t g_px4_frame2[2];
}
__attribute__((naked, noinline)) static void* px4_call() {
    __asm__("push %rbp\n"
            "lea g_px4_frame(%rip), %rbp\n"
            "xor %edi, %edi\n"
            "mov $0x4000, %esi\n"
            "mov $3, %edx\n"
            "mov $0x1002, %ecx\n"
            "mov $-1, %r8d\n"
            "xor %r9d, %r9d\n"
            "call mmap@PLT\n"
            "pop %rbp\n"
            "ret\n");
}
static void nx_px4() {
    Line l = head("PX4", "POSIX mmap, rbp at a made-up frame: the name is");
    g_px4_frame2[0] = 0;
    g_px4_frame2[1] = 0x222222222220ull;
    g_px4_frame[0] = (uint64_t)g_px4_frame2;
    g_px4_frame[1] = 0x111111111110ull;
    void* m = px4_call();
    if (m == (void*)-1 || m == nullptr)
        return l.s("SKIP mmap failed").end();
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery(m, 0, vi, 0x48);
    const char* nm = (const char*)vi + 0x21;
    bool addr = r == 0 && nm[0] == 'a' && nm[1] == 'n' && nm[2] == 'o' && nm[3] == 'n' &&
                nm[4] == ':' && nm[17] == 0;
    uint64_t v = 0;
    for (int k = 5; addr && k < 17; k++) {
        const char ch = nm[k];
        addr = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
        v = (v << 4) | (uint64_t)(ch >= 'a' ? ch - 'a' + 10 : ch - '0');
    }
    const uint64_t fn = (uint64_t)&px4_call;
    if (r != 0)
        l.s("vq ").c(code(r));
    else if (!addr)
        l.s("not an address name");
    else if (v == 0x111111111110ull)
        l.s("frame");
    else if (v == 0x222222222220ull)
        l.s("frame2");
    else if (v > fn && v - fn < 0x40)
        l.s("call");
    else
        l.c('?');
    if (r == 0)
        l.lay().s("name=").s(nm).beh();
    l.end();
    HF(sceKernelMunmap(m, 0x4000));
}
// ---- what a build runs ----------------------------------------------------------------------
// A build runs only what is needed. The PS4's results do not change between runs (same
// firmware, same probe code), so a probe whose PS4 result is recorded is not run on the PS4 again
// without a reason.
//   run_new()  the probes whose PS4 result is not known yet. Always runs, first, so they see the
//              same state in a short and in a full run.
//   legacy     every other section, unchanged since the round DMEM_LEGACY_ROUND. Runs only in a
//              full run. Its lines compare with the PS4's results of that round
//              (analysis/ps4_ref): analysis/compare_runs.py --ref.
// A run is full when DMEM_FULL_DEFAULT is 1 (set for a build whose legacy part the PS4 has to run
// again) or when a file named dmem_full lies next to the results (/data or /temp0): put it there
// for shadPS4, whose behaviour changes with every batch of fixes.
// When a probe of the legacy part is changed, DMEM_LEGACY_ROUND becomes that round and the PS4
// has to run that build full once.
#define DMEM_FULL_DEFAULT 0
#define DMEM_LEGACY_ROUND "131"
static bool g_full = DMEM_FULL_DEFAULT != 0;

// FR34, FR35 (round 133). The rule round 131 confirmed (FR1-FR4, FR9-FR33, CO2, CO3, CO16: 120
// result lines at SDK 1.00, 5.05, 5.50 and 12.00 follow from it): a no-access page made right
// after an existing one (its left neighbour) belongs with it, any other stands alone; pages that
// belong together merge whenever they have one name; pages standing alone merge with each other
// when one is made next to the other under the same name, and by a rename only from SDK 5.50; a
// page standing alone never merges with one that belongs with another. A rename of a range
// merges each page with the one before it, up to SDK 5.50 only until the first pair that does
// not merge. Two cases that rule does not decide:
//   FR34  M (site b), R (site c: belongs with M), then L made from site b too, so with M's name:
//         does L merge with M when it is made? Areas after L is made, names; then all renamed.
//   FR35  B, C (C belongs with B), A (alone), then C renamed, then A-B renamed: A and B do not
//         merge; does B still merge with C, the area after the range? (Up to 5.50 the walk has
//         stopped by then; at 12.00 it has not.)
static void run_new_fn();
static void run_new_fl();
static void run_new_nm();
static void run_new() {
    say("== NEW  probes whose PS4 result is not known yet");
    run_new_fn();
    run_new_fl();
    run_new_nm();
    {
        Line l = head("FR34", "noacc: M, R, then L under M's name; then rename all");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 3 * PG, 0, 0) != 0) {
            l.s("SKIP").end();
        } else {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fr_b(b + PG, 0x0, 0x1012)));
            l.c(ncode(fr_c(b + 2 * PG, 0x0, 0x1012)));
            l.c(ncode(fr_b(b, 0x0, 0x1012)));
            auto state = [&]() {
                l.c(' ');
                co_scan(l, (uint64_t)b, 3 * PG);
                l.s(" n=");
                for (int k = 0; k < 3; k++)
                    fr_name(l, b + (size_t)k * PG);
            };
            state();
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 3 * PG, "Mapping")));
            state();
            HF(sceKernelMunmap(a, 3 * PG));
            l.end();
        }
    }
    {
        Line l = head("FR35", "noacc: B, C, A; rename C, then A-B");
        void* a = 0;
        if (sceKernelReserveVirtualRange(&a, 3 * PG, 0, 0) != 0) {
            l.s("SKIP").end();
        } else {
            uint8_t* b = (uint8_t*)a;
            l.c(ncode(fr_b(b + PG, 0x0, 0x1012)));
            l.c(ncode(fr_c(b + 2 * PG, 0x0, 0x1012)));
            l.c(ncode(fr_a(b, 0x0, 0x1012)));
            auto state = [&]() {
                l.c(' ');
                co_scan(l, (uint64_t)b, 3 * PG);
                l.s(" n=");
                for (int k = 0; k < 3; k++)
                    fr_name(l, b + (size_t)k * PG);
            };
            state();
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b + 2 * PG, PG, "Mapping")));
            state();
            l.s(" | ").c(ncode(sceKernelSetVirtualRangeName(b, 2 * PG, "Mapping")));
            state();
            HF(sceKernelMunmap(a, 3 * PG));
            l.end();
        }
    }
}

// ---- round 136: find-next and type lookups at an allocation's end -----------------------------
// Q12 (find-next at A's end, a hole after A) returns A on the PS4, Q13 (one page further) returns
// the allocation after the hole; Q20 against Q26, Q27, Q33, Q34 differ only by what was done
// before. These say whether the boundary case depends on the lookup the call made before it (the
// direct memory map is a splay tree in shadPS4, as in the kernel), and what the other calls that
// look up one address do there.
static void fn_query(Line& l, long at, int32_t flags, long ref) {
    DmemInfo q;
    my_memset(&q, 0, sizeof(q));
    const int32_t r = sceKernelDirectMemoryQuery(at, flags, &q, sizeof(q));
    l.c(code(r));
    if (r == 0)
        l.c(':').shex((long long)(q.start - (uint64_t)ref)).c('-').shex((long long)(q.end - (uint64_t)ref)).c(
            ',').dec(q.mtype);
}
static void fn_type(Line& l, long at, long ref) {
    int32_t t = -1;
    long st = 0, en = 0;
    const int32_t r = sceKernelGetDirectMemoryType(at, &t, &st, &en);
    l.c(code(r));
    if (r == 0)
        l.c(':').shex((long long)(st - ref)).c('-').shex((long long)(en - ref)).c(',').dec(t);
}
static void run_new_fn() {
    {
        // [A t3][B t0][hole][D t3]: A and B touch and do not merge (other types). Offsets
        // relative to A.
        const int t[4] = {3, 0, -1, 3};
        long blk[4];
        const long c = build(4, t, blk, PG);
        Line l = head("FN1", "A|B touching: at B start q1 q0 type | at A end-4000 q0");
        if (c < 0) {
            l.s("SKIP layout");
        } else {
            const long b = c + (long)(4 * PG);
            fn_query(l, b, 1, c);
            l.c(' ');
            fn_query(l, b, 0, c);
            l.c(' ');
            fn_type(l, b, c);
            l.s(" | ");
            fn_query(l, b - (long)PG, 0, c);
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
        l.end();
    }
    {
        // [A t3][hole][B t3][wall t0]: the other calls at A's end (the hole's start)
        const int t[4] = {3, -1, 3, 0};
        long blk[4];
        const long c = build(4, t, blk, PG);
        Line l = head("FN2", "A end (hole start): q0 q1 type chk | A last page kept");
        if (c < 0) {
            l.s("SKIP layout");
        } else {
            const long e = c + (long)(4 * PG);
            fn_query(l, e, 0, c);
            l.c(' ');
            fn_query(l, e, 1, c);
            l.c(' ');
            fn_type(l, e, c);
            l.c(' ').c(code(sceKernelCheckedReleaseDirectMemory(e, PG)));
            l.s(" | ").c(allocated((uint64_t)(e - (long)PG)) ? 'y' : 'n');
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
        l.end();
    }
    {
        // FN3: the same find-next at A's end, each time right after a lookup somewhere else
        const int t[4] = {3, -1, 3, 0};
        long blk[4];
        const long c = build(4, t, blk, PG);
        Line l = head("FN3", "q1 at A end after q0 at: A | B | wall | A end-4000 | hole+4000");
        if (c < 0) {
            l.s("SKIP layout");
        } else {
            const long e = c + (long)(4 * PG);
            const long before[5] = {c, blk[2], blk[3], e - (long)PG, e + (long)PG};
            for (int k = 0; k < 5; k++) {
                DmemInfo q;
                my_memset(&q, 0, sizeof(q));
                const int32_t r0 = sceKernelDirectMemoryQuery(before[k], 0, &q, sizeof(q));
                (void)r0;
                if (k)
                    l.c(' ');
                fn_query(l, e, 1, c);
            }
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
        l.end();
    }
    {
        // FN4: the same, after the layout was made in another order (B, wall, then A last)
        long blk[4] = {-1, -1, -1, -1};
        int32_t r = 0;
        const long g = alloc_al(0, g_dmem, 16 + 2, PG, 3, &r);
        Line l = head("FN4", "A made last: q1 at A end | q0 at A end | type at A end");
        if (g < 0) {
            l.s("SKIP alloc");
        } else {
            HF(sceKernelReleaseDirectMemory(g, (16 + 2) * PG));
            const long c = g + (long)PG;
            blk[2] = alloc_in(c + 8 * PG, c + 12 * PG, 4, 3, &r);
            blk[3] = alloc_in(c + 12 * PG, c + 16 * PG, 4, 0, &r);
            blk[0] = alloc_in(c, c + 4 * PG, 4, 3, &r);
            if (blk[0] != c || blk[2] != c + (long)(8 * PG) || blk[3] != c + (long)(12 * PG)) {
                l.s("SKIP layout");
            } else {
                const long e = c + (long)(4 * PG);
                fn_query(l, e, 1, c);
                l.s(" | ");
                fn_query(l, e, 0, c);
                l.s(" | ");
                fn_type(l, e, c);
            }
            for (int i = 0; i < 4; i++)
                release_all(blk[i], 4);
        }
        l.end();
    }
}

// ---- round 136: flexible memory size steps (FL1, FL3, FL5, FL6) -----------------------------
// libkernel's sceKernelAvailableFlexibleMemorySize (12.02, 0x19070) reads a value v from the
// kernel and returns AlignDown(max(v, 1M) - 1M, 1M). How far v is from a MiB boundary is not
// known: 16K pages are mapped one at a time until the size drops. k is the number of the map
// that dropped it; v mod 1M is then in [(k-1)*16K, k*16K) before the first map. Then the same
// after 1M, and after 1M+48K, were mapped first.
static void fl7_count(Line& l, uint64_t first) {
    static void* maps[80];
    void* f = 0;
    if (first && sceKernelMapFlexibleMemory(&f, first, 0x3, 0) != 0) {
        l.s("x");
        return;
    }
    if (f)
        *(volatile uint32_t*)f = 1;
    size_t a0 = 0;
    HF(sceKernelAvailableFlexibleMemorySize(&a0));
    l.hex((uint64_t)a0).c(':');
    int n = 0, k = 0;
    size_t a1 = a0;
    for (; n < 80; n++) {
        maps[n] = 0;
        if (sceKernelMapFlexibleMemory(&maps[n], PG, 0x3, 0) != 0)
            break;
        *(volatile uint32_t*)maps[n] = 1;
        HF(sceKernelAvailableFlexibleMemorySize(&a1));
        if (a1 != a0) {
            k = n + 1;
            n++;
            break;
        }
    }
    l.dec(k).c(':').hex((uint64_t)(a0 - a1));
    for (int i = 0; i < n; i++)
        if (maps[i])
            HF(sceKernelMunmap(maps[i], PG));
    if (f)
        HF(sceKernelMunmap(f, first));
}
static void run_new_fl() {
    Line l = head("FL7", "16K maps until avail drops: avail:k:drop | after 1M | after 1M+48K");
    fl7_count(l, 0);
    l.s(" | ");
    fl7_count(l, 0x100000);
    l.s(" | ");
    fl7_count(l, 0x10C000);
    unk(l).end();
}

// ---- round 136: named flexible mapping with a null name: is the mapping left? ---------------
// libkernel (12.02, 0x182c0) maps first and names after: a name the naming call refuses returns
// its error with the mapping in place and the address written. NM2 measured the code only.
static void run_new_nm() {
    void* m = 0;
    Line l = head("NM9", "named flex, null name: code, addr written, mapped there");
#pragma push_macro("sceKernelMapNamedFlexibleMemory")
#undef sceKernelMapNamedFlexibleMemory
    const int32_t r = sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, nullptr);
#pragma pop_macro("sceKernelMapNamedFlexibleMemory")
    l.c(code(r)).c(' ').c(m ? 'y' : 'n').c(' ');
    l.c(m && mapped(m, nullptr) ? 'M' : '.');
    if (m && mapped(m, nullptr))
        HF(sceKernelMunmap(m, PG));
    unk(l).end();
}

// ---- round 136: pool reservations of 1G and more ----------------------------------------------
// Every reservation from 2M to 512M takes one block (P73, P81, P82, BP2, P42); a 15G reservation
// with 9 blocks available is ENOMEM (NU11). PS4 (round 136, every SDK): PA0 o:32/0/0/0, PA1 takes
// 1,1,2,2,4,8 blocks and munmap gives them back. PA1 did not log its addresses, so it does not
// tell a cost by size (one block per started 1G of length) from a cost by address (one block per
// 1G-aligned region the reservation touches).
// PA2 (round 137): reservations at fixed offsets from a 1G-aligned base B. By size every case takes
// 1; by address the two that cross B+1G take 2.
//   a  B, 1G           b  B+2M, 1G (crosses)      c  B+1G-2M, 4M (crosses)
//   d  B+1G-2M, 2M     e  B+2M, 1G-2M
// Result: the base's offset in 1G (0 when the aligned reserve worked), then per case
// code:delta|delta as in PA1.
// Runs after the LEGACY part in a full run (BP0 there expects a pool that was never expanded).
static void run_new_pa2() {
    static const uint64_t mb = 0x100000;
    static const uint64_t gb = 1024 * mb;
    Line l = head("PA2", "fixed: base%1G | B,1G B+2M,1G B+1G-2M,4M B+1G-2M,2M B+2M,1G-2M");
    void* base = 0;
    const int32_t rb = sceKernelMemoryPoolReserve(0, 3 * gb, gb, 0, &base);
    if (rb != 0) {
        l.s("SKIP base ").c(code(rb));
        return l.end();
    }
    HF(sceKernelMunmap(base, 3 * gb));
    const uint64_t b = (uint64_t)base;
    l.hex(b & (gb - 1)).s(" |");
    static const uint64_t cases[][2] = {
        {0, gb}, {2 * mb, gb}, {gb - 2 * mb, 4 * mb}, {gb - 2 * mb, 2 * mb}, {2 * mb, gb - 2 * mb}};
    for (const auto& c : cases) {
        void* v = (void*)(b + c[0]);
        const PS a = ps();
        const int32_t r = sceKernelMemoryPoolReserve(v, c[1], 0, 0x10, &v);
        l.c(' ').c(code(r)).c(':');
        d4(l, a, ps());
        if (r == 0) {
            const PS d = ps();
            HF(sceKernelMunmap(v, c[1]));
            l.c('|');
            d4(l, d, ps());
        }
    }
    unk(l).end();
}

static void run_new_pool() {
    say("== NEW (pool)  probes whose PS4 result is not known yet");
    uint64_t px = 0;
    {
        const PS a = ps();
        const int32_t r = sceKernelMemoryPoolExpand(0, g_dmem, 32 * 0x10000, 0x10000, &px);
        Line l = head("PA0", "expand 32 blocks: code, delta");
        l.c(code(r)).c(':');
        d4(l, a, ps()).end();
    }
    static const uint64_t mb = 0x100000;
    static const uint64_t sizes[] = {1024 * mb - 2 * mb, 1024 * mb, 1024 * mb + 2 * mb,
                                     2048 * mb, 4096 * mb, 8192 * mb};
    Line l = head("PA1", "reserve 1G-2M,1G,1G+2M,2G,4G,8G | munmap: code:delta|delta");
    for (uint64_t sz : sizes) {
        void* v = 0;
        const PS a = ps();
        const int32_t r = sceKernelMemoryPoolReserve(0, sz, 0, 0, &v);
        l.c(code(r)).c(':');
        d4(l, a, ps());
        if (r == 0) {
            const PS b = ps();
            HF(sceKernelMunmap(v, sz));
            l.c('|');
            d4(l, b, ps());
        }
        l.c(' ');
    }
    unk(l).end();
    run_new_pa2();
}

// PX6, PX7 (round 131). PX4 on the PS4 (round 130, SDK 5.50 and 12.00): the name of a POSIX mmap
// is "anon:" and the word at rbp+8 when mmap is called (the made-up frame's 0x111111111110), so
// libkernel reads it through the caller's frame pointer. Not known: what it does when rbp does not
// point at readable memory (code built without frame pointers uses rbp for anything).
//   PX6  rbp = 0
//   PX7  rbp = the address of a reserved page (ReserveVirtualRange: no access; it stays reserved
//        during the call, so the new mapping cannot be placed there)
// Result when mmap returns: its code, then the name: call (the return address of the mmap call
// itself), "not an address name" (the name in the notes), or ? (the address in the notes).
__attribute__((naked, noinline)) static void* px_call_rbp(uint64_t) {
    __asm__("push %rbp\n"
            "mov %rdi, %rbp\n"
            "xor %edi, %edi\n"
            "mov $0x4000, %esi\n"
            "mov $3, %edx\n"
            "mov $0x1002, %ecx\n"
            "mov $-1, %r8d\n"
            "xor %r9d, %r9d\n"
            "call mmap@PLT\n"
            "pop %rbp\n"
            "ret\n");
}
static void px_bad_rbp(const char* id, const char* name, uint64_t rbp) {
    Line l = head(id, name);
    void* m = px_call_rbp(rbp);
    if (m == (void*)-1 || m == nullptr)
        return l.s("mmap failed").end();
    l.s("ok, the name is ");
    unsigned char vi[0x60];
    out_prefill(vi, sizeof(vi));
    const int32_t r = sceKernelVirtualQuery(m, 0, vi, 0x48);
    const char* nm = (const char*)vi + 0x21;
    bool addr = r == 0 && nm[0] == 'a' && nm[1] == 'n' && nm[2] == 'o' && nm[3] == 'n' &&
                nm[4] == ':' && nm[17] == 0;
    uint64_t v = 0;
    for (int k = 5; addr && k < 17; k++) {
        const char ch = nm[k];
        addr = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
        v = (v << 4) | (uint64_t)(ch >= 'a' ? ch - 'a' + 10 : ch - '0');
    }
    const uint64_t fn = (uint64_t)&px_call_rbp;
    if (r != 0)
        l.s("vq ").c(code(r));
    else if (!addr)
        l.s("not an address name");
    else if (v > fn && v - fn < 0x40)
        l.s("call");
    else
        l.c('?');
    if (r == 0)
        l.lay().s("name=").s(nm).beh();
    l.end();
    HF(sceKernelMunmap(m, 0x4000));
}
static void nx_px6() {
    px_bad_rbp("PX6", "POSIX mmap, rbp 0:", 0);
}
static void nx_px7() {
    void* rv = 0;
    if (sceKernelReserveVirtualRange(&rv, PG, 0, 0) != 0) {
        Line l = head("PX7", "POSIX mmap, rbp at a reserved page:");
        return l.s("SKIP reserve").end();
    }
    px_bad_rbp("PX7", "POSIX mmap, rbp at a reserved page:", (uint64_t)rv);
    HF(sceKernelMunmap(rv, PG));
}
// Round 136: a name pointer that is not null but cannot be read. The PS4's libkernel (12.02) gives
// the name to the kernel without reading it (0x182c0, 0x18400, 0x18540, 0x18290), so the PS4
// should return an error and go on; an emulator that reads the string itself may end the app.
// Result: code, then for the mapping calls whether the address was written and is mapped there.
// The raw calls: the result wrappers read the name of a mapping that succeeded.
#pragma push_macro("sceKernelMapNamedFlexibleMemory")
#pragma push_macro("sceKernelMapNamedDirectMemory")
#pragma push_macro("sceKernelSetVirtualRangeName")
#undef sceKernelMapNamedFlexibleMemory
#undef sceKernelMapNamedDirectMemory
#undef sceKernelSetVirtualRangeName
static void nn_left(Line& l, void* m, uint64_t len) {
    l.c(' ').c(m ? 'y' : 'n').c(m && mapped(m, nullptr) ? 'M' : '.');
    if (m && mapped(m, nullptr))
        HF(sceKernelMunmap(m, len));
}
// a page that cannot be read: a reserved page (no access)
static void* nn_noacc() {
    void* rv = 0;
    return sceKernelReserveVirtualRange(&rv, PG, 0, 0) == 0 ? rv : nullptr;
}
static void nx_nn1() {
    Line l = head("NN1", "named flex, name at 1000 (unmapped):");
    void* m = 0;
    l.c(code(sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, (const char*)0x1000)));
    nn_left(l, m, PG);
    unk(l).end();
}
static void nx_nn2() {
    Line l = head("NN2", "named flex, name on a no-access page:");
    void* bad = nn_noacc();
    if (!bad)
        return l.s("SKIP reserve").end();
    void* m = 0;
    l.c(code(sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, (const char*)bad)));
    nn_left(l, m, PG);
    HF(sceKernelMunmap(bad, PG));
    unk(l).end();
}
static void nx_nn3() {
    // "ab" in the last two bytes of a readable page, the page after it reserved: no terminator
    // before the unreadable page
    Line l = head("NN3", "named flex, name 'ab' running into a no-access page:");
    void* rv = 0;
    if (sceKernelReserveVirtualRange(&rv, 2 * PG, 0, 0) != 0)
        return l.s("SKIP reserve").end();
    void* p0 = rv;
    if (sceKernelMapFlexibleMemory(&p0, PG, 0x3, 0x10) != 0 || p0 != rv) {
        HF(sceKernelMunmap(rv, 2 * PG));
        return l.s("SKIP map").end();
    }
    char* nm = (char*)rv + PG - 2;
    nm[0] = 'a';
    nm[1] = 'b';
    void* m = 0;
    l.c(code(sceKernelMapNamedFlexibleMemory(&m, PG, 0x3, 0, nm)));
    nn_left(l, m, PG);
    HF(sceKernelMunmap(rv, 2 * PG));
    unk(l).end();
}
static void nx_nn4() {
    Line l = head("NN4", "set name, name at 1000 | on a no-access page:");
    void* f = 0;
    if (sceKernelMapFlexibleMemory(&f, PG, 0x3, 0) != 0)
        return l.s("SKIP map").end();
    l.c(code(sceKernelSetVirtualRangeName(f, PG, (const char*)0x1000))).c(' ');
    void* bad = nn_noacc();
    if (bad) {
        l.c(code(sceKernelSetVirtualRangeName(f, PG, (const char*)bad)));
        HF(sceKernelMunmap(bad, PG));
    } else {
        l.c('-');
    }
    HF(sceKernelMunmap(f, PG));
    unk(l).end();
}
static void nx_nn5() {
    Line l = head("NN5", "named direct, name at 1000:");
    int32_t r = 0;
    const long pa = alloc(1, 3, &r);
    if (pa < 0)
        return l.s("SKIP alloc").end();
    void* m = 0;
    l.c(code(sceKernelMapNamedDirectMemory(&m, PG, 0x3, 0, pa, PG, (const char*)0x1000)));
    nn_left(l, m, PG);
    release_all(pa, 1);
    unk(l).end();
}
static void nx_nn6() {
    Line l = head("NN6", "named system flex, name at 1000:");
    void* m = 0;
    l.c(code(sceKernelMapNamedSystemFlexibleMemory(&m, PG, 0x3, 0, (const char*)0x1000)));
    nn_left(l, m, PG);
    unk(l).end();
}
#pragma pop_macro("sceKernelSetVirtualRangeName")
#pragma pop_macro("sceKernelMapNamedDirectMemory")
#pragma pop_macro("sceKernelMapNamedFlexibleMemory")
static const int g_null_cases = 17;
// State values: k (0..g_null_cases) = case k is next, written before case k-1 is called, so a state
// of k with k >= 1 after the app ended names case k-1; g_null_done = all ran to the end. Before
// round 127 the state after the last case was g_null_cases either way, so a last case that ended
// the app (CF2 on the PS4, round 126) was not recorded.
static const int g_null_done = g_null_cases + 1;
static const char* const g_null_ids[g_null_cases] = {
    "E18", "RV8", "PE2", "PB8", "PB7", "BM5", "QP2", "CF2", "PX4",
    "PX6", "PX7", "NN1", "NN2", "NN3", "NN4", "NN5", "NN6"};
// Which of them this build runs. Known (PS4, rounds 130 and 131, SDK 12.00; E18 to PX4 also at
// 5.50; PX4, PX6, PX7 at 5.50, 9.50 and 12.00): E18, RV8, CF2 end the app; PE2 o d=1; PB8 F;
// PB7 o; BM5 F; QP2 o; PX4 the name is the made-up frame's word; PX6, PX7 "(NoName)" and the
// executable's file name. This build (136): PE2, PB8, BM5 for shadPS4 (not run since the port to
// upstream main), PX4, PX6, PX7, and NN1-NN6 (new). None of the known ones ends the app on the PS4.
static const bool g_null_run[g_null_cases] = {false, false, true, true, false, true,
                                              false, false, true, true, true,  true,
                                              true,  true,  true, true, true};
static void run_null_last() {
    static void (*const cases[g_null_cases])() = {
        nx_e18, nx_rv8, nx_pe2, nx_pb4, nx_pb7, nx_bm1, nx_qp2, nx_cf2, nx_px4,
        nx_px6, nx_px7, nx_nn1, nx_nn2, nx_nn3, nx_nn4, nx_nn5, nx_nn6};
    const char* const* ids = g_null_ids;
    const int n = g_null_cases;
    int next = null_state_read();
    if (next >= g_null_done) {
        say("null-pointer cases: all run (delete " DMEM_NULL_STATE " to run them again)");
        return;
    }
    for (; next < n; next++) {
        if (!g_null_run[next])
            continue;
        null_state_write(next + 1);
        Line l;
        l.s(ids[next]).s(" starting (null-pointer case; the app may end here)").end();
        cases[next]();
    }
    null_state_write(g_null_done);
    say("null-pointer cases: all run");
}

// The results file of this executable's SDK, opened for appending (log_init empties it).
static bool log_init_append() {
    uint32_t sdk = 0;
    sceKernelGetCompiledSdkVersion(&sdk);
    static const char* const dirs[] = {"/data/", "/temp0/"};
    for (const char* dir : dirs) {
        int n = put_str(g_log_buf, 0, dir);
        n = put_str(g_log_buf, n, "dmem_results_");
        n = put_hex8(g_log_buf, n, sdk);
        put_str(g_log_buf, n, ".txt");
        const int fd = sceKernelOpen(g_log_path, 0x0000, 0);
        if (fd >= 0) {
            sceKernelClose(fd);
            return true;
        }
    }
    g_log_buf[0] = 0;
    return false;
}

// Started again after a null-pointer case ended the app: the run of this SDK is done, so only the
// remaining cases run, written after the ones before in the same results file.
static void null_resume() {
    log_init_append();
    g_dmem = (uint64_t)sceKernelGetDirectMemorySize();
    const int ended = null_state_read() - 1;
    if (ended >= 0 && ended < g_null_cases) {
        Line l;
        l.s(g_null_ids[ended]).s(": the app ended during this case (no result line)").end();
    }
    say("null-pointer cases: continuing after the app ended");
    run_null_last();
    idle_forever();
}

// ---- going on after a section ends the app ------------------------------------------------------
// On a build of the emulator under test a call can end the whole app (round 131: one build ended
// at SY1 at every SDK, so 840 of its 999 lines were never written). The index of the section in
// progress is saved before it starts. When the app is started again and the results file of this
// SDK has no DONE line, the run goes on after that section: what was written stays, the start of
// the run (header, S probes) is gone through again without writing, the sections up to the saved
// one are not run again, and a line "== RESUMED ..." marks the place.
// A resumed run is a new process: the pool is empty again and the direct memory is free, so
// lines after the mark can differ from a run in one piece for that reason alone. It has no COUNT
// line. A start that resumes does not use up one of the SDK's two attempts.
struct SectionState {
    uint32_t magic;
    uint32_t sdk;
    int32_t section; // in progress; -1 none yet; -2 the run finished
    char name[36];
};
static const uint32_t g_section_magic = 0x43455344;
static const char* const g_section_state_paths[] = {"/data/dmem_section.state",
                                                    "/temp0/dmem_section.state"};
static int g_section_idx = 0;
static int g_resume_after = -1;
static bool g_resumed = false;
static char g_resume_name[36];

static void section_state_read(SectionState* st) {
    my_memset(st, 0, sizeof(*st));
    for (const char* path : g_section_state_paths) {
        const int fd = sceKernelOpen(path, 0x0000, 0);
        if (fd < 0)
            continue;
        sceKernelRead(fd, st, sizeof(*st));
        sceKernelClose(fd);
        break;
    }
}

static void section_state_write(int section, const char* name) {
    SectionState st;
    my_memset(&st, 0, sizeof(st));
    st.magic = g_section_magic;
    st.sdk = g_own_sdk;
    st.section = section;
    for (int k = 0; name[k] && k < (int)sizeof(st.name) - 1; k++)
        st.name[k] = name[k];
    for (const char* path : g_section_state_paths) {
        const int fd = sceKernelOpen(path, 0x0601, 0777);
        if (fd < 0)
            continue;
        sceKernelWrite(fd, &st, sizeof(st));
        sceKernelFsync(fd);
        sceKernelClose(fd);
        return;
    }
}

static void section_resume_mark() {
    if (!g_mute)
        return;
    g_mute = false;
    Line l;
    l.s("== RESUMED: the app ended in section ").dec(g_resume_after).c(' ').s(g_resume_name);
    l.s("; a new process goes on after it").end();
}

// True when the section is to run: it is not one a resumed run leaves out.
static bool section_begin(const char* name) {
    const int idx = g_section_idx++;
    if (idx <= g_resume_after) {
        // B11 (in run_b) turned dmem aliasing on in the process that ended; this one starts
        // without it, so the second-mapping probes after it would see EBUSY (round 136)
        static const char b[] = "run_b";
        bool is_b = true;
        for (int k = 0; k < (int)sizeof(b); k++)
            if (name[k] != b[k]) {
                is_b = false;
                break;
            }
        if (is_b) {
            const int32_t r = sceKernelEnableDmemAliasing();
            (void)r;
        }
        return false;
    }
    section_resume_mark();
    section_state_write(idx, name);
    return true;
}

#define SECTION(fn)                                                                                \
    do {                                                                                           \
        if (section_begin(#fn))                                                                    \
            fn();                                                                                  \
    } while (0)
// with the pool checkpoint that goes before the section
#define SECTION_CP(cp, fn)                                                                         \
    do {                                                                                           \
        if (section_begin(#fn)) {                                                                  \
            pool_checkpoint(cp);                                                                   \
            fn();                                                                                  \
        }                                                                                          \
    } while (0)

int main(void) {
    g_screen.init();
    // Before log_init (which empties this run's results file): a launch of eboot.bin with a chain in
    // progress goes on with the next SDK version, and a finished chain is not run over again.
    uint32_t own_sdk = 0;
    sceKernelGetCompiledSdkVersion(&own_sdk);
    const int own = chain_index(own_sdk);
    g_own_sdk = own_sdk;
    ChainState chain;
    chain_state_read(&chain);
    if (own == 0) {
        const int pick = chain_pick(&chain);
        if (pick < 0 && null_state_read() < g_null_done) {
            // null-pointer cases left (one ended the app): they run in the last SDK's executable
            if (g_chain_n == 1)
                null_resume();
            chain_exec(g_chain_n - 1);
            idle_forever();
        }
        if (pick < 0) {
            say("SDK chain: all runs are done (dmem_results_<SDK>.txt). Delete " DMEM_CHAIN_STATE);
            say("next to them to run the chain again.");
            idle_forever();
        }
        if (pick > 0) {
            chain_exec(pick);
            idle_forever();
        }
    }
    if (own > 0 && own == g_chain_n - 1 && chain_run_done(own) && null_state_read() < g_null_done)
        null_resume();
    if (own == 0) {
        // eboot.bin (entry 0) is started from the menu, not by chain_exec: it counts its own attempt
        if (chain.attempts[0] < 255)
            chain.attempts[0]++;
        chain_state_write(&chain);
    }
    {
        // going on after a section that ended the app (see section_begin)
        SectionState ss;
        section_state_read(&ss);
        if (ss.magic == g_section_magic && ss.sdk == own_sdk && ss.section >= 0 && own >= 0 &&
            !chain_run_done(own) && log_init_append()) {
            g_resume_after = ss.section;
            for (int k = 0; k < (int)sizeof(g_resume_name) - 1; k++)
                g_resume_name[k] = ss.name[k];
            g_resumed = true;
            g_mute = true;
            // this start goes on from where the last one ended: it is not another attempt
            chain_state_read(&chain);
            if (chain.attempts[own] > 0)
                chain.attempts[own]--;
            chain_state_write(&chain);
        } else {
            log_init();
            section_state_write(-1, "");
        }
    }
    // The first executable of a run starts over: the cases that may end the app run again at the
    // end of this run (round 130). Until round 129 a state file left by an earlier run said "all
    // run", and they were skipped unless the file had been deleted by hand.
    if (own == 0)
        null_state_write(0);
    g_dmem = (uint64_t)sceKernelGetDirectMemorySize();
    {
        char xc_path[64];
        mf_named(xc_path, "dmem_xc.bin");
        g_xc_fd = sceKernelOpen(xc_path, 0x0602, 0777);
        if (g_xc_fd >= 0) {
            const unsigned char z = 0;
            sceKernelWrite(g_xc_fd, &z, 1);
        }
    }
    say("===== DMEM RELEASE TEST =====");
    // The round of the test: two results files compare only when this line is the same.
    say("ROUND 137");
    {
        // a full run: asked for by the build, or by a file named dmem_full next to the results
        char full_path[64];
        mf_named(full_path, "dmem_full");
        const int fd = sceKernelOpen(full_path, 0x0000, 0);
        if (fd >= 0) {
            sceKernelClose(fd);
            g_full = true;
        }
        say(g_full ? "MODE full" : "MODE short");
    }
    {
        uint32_t sdk = 0;
        Line l;
        l.s("SDK version ");
        if (sceKernelGetCompiledSdkVersion(&sdk) == 0)
            l.hex(sdk);
        else
            l.s("unknown");
        l.end();
    }
    {
        Line l;
        l.s("dmem size=").hex(g_dmem).s("  page=").hex(PG).s("  screen=").c(g_screen.ok ? '1' : '0');
        l.end();
    }
    say("phys: A alloc F free | va: M ok m changed n no-read r backing freed . unmapped");
    say("== S  probes");
    const bool sanity_ok = sanity();
    if (sanity_ok) {
        neighbours();
        g_section = "new";
        SECTION(run_new);
    }
    if (!g_full && sanity_ok) {
        g_section = "newpool";
        SECTION(run_new_pool);
    }
    if (g_full && sanity_ok) {
        // a run resumed in the NEW part writes again from here on
        if (g_section_idx > g_resume_after)
            section_resume_mark();
        say("== LEGACY " DMEM_LEGACY_ROUND "  every section up to that round, unchanged since");
        g_section = "bp";
        SECTION(run_bp);
        g_section = "start";
        SECTION(run_a);
        SECTION(run_b);
        SECTION(run_d);
        SECTION(run_q);
        SECTION(run_v);
        SECTION(run_e);
        SECTION(run_f);
        SECTION(run_h);
        SECTION(run_cov2);
        SECTION(run_cov3);
        SECTION(run_cov5);
        SECTION(run_h7);
        SECTION(run_p);
        SECTION_CP("p2", run_p2);
        SECTION_CP("p4", run_p4);
        SECTION_CP("p7", run_p7);
        SECTION_CP("p8", run_p8);
        SECTION_CP("p9", run_p9);
        SECTION_CP("t", run_t);
        SECTION_CP("u", run_u);
        SECTION_CP("w", run_w);
        SECTION_CP("x", run_x);
        SECTION_CP("y", run_y);
        SECTION_CP("z", run_z);
        SECTION_CP("j", run_j);
        SECTION_CP("m", run_m);
        SECTION_CP("n", run_n);
        SECTION_CP("l", run_l);
        SECTION_CP("hb", run_hb);
        SECTION_CP("xc", run_xc);
        SECTION_CP("cg", run_cg);
        SECTION_CP("k", run_k);
        SECTION_CP("p54", run_p54);
        SECTION_CP("c", run_c);
        SECTION_CP("g", run_g);
        SECTION_CP("r", run_r);
        SECTION_CP("mf2", run_mf2);
        SECTION_CP("mf3", run_mf3);
        SECTION_CP("mfg", run_mfg);
        SECTION_CP("mf25", run_mf25);
        SECTION(run_cov6);
        SECTION_CP("vq", run_vq);
        SECTION_CP("u12", run_u12);
        SECTION_CP("mf16", run_mf16);
        SECTION_CP("mf21", run_mf21);
        SECTION_CP("mf24", run_mf24);
        SECTION_CP("mfw", run_mfw);
        SECTION_CP("nu", run_nu);
        g_section = "rv";
        SECTION(run_rv);
        g_section = "nm";
        SECTION(run_nm);
        g_section = "fl";
        SECTION(run_fl);
        g_section = "bm";
        SECTION(run_bm);
        g_section = "pb";
        SECTION(run_pb);
        SECTION(run_cov4);
        g_section = "px";
        SECTION(run_px);
        g_section = "ms";
        SECTION(run_ms);
        g_section = "followups";
        SECTION(run_followups);
        g_section = "rg";
        SECTION(run_rg);
        g_section = "sf";
        SECTION(run_sf);
        g_section = "av";
        SECTION(run_av_al);
        g_section = "fm";
        SECTION(run_fm_fx);
        g_section = "dt";
        SECTION(run_dt);
        g_section = "co";
        SECTION(run_co);
        g_section = "pt";
        SECTION(run_pt_tp);
        g_section = "fw";
        SECTION(run_fw_tl_tf);
        g_section = "bt";
        SECTION(run_bt);
        SECTION(remove_scratch_files);
        g_section = "ex";
        SECTION(run_ex);
        g_section = "df";
        SECTION(run_df);
        g_section = "cv";
        SECTION(run_carve);
        g_section = "xv";
        SECTION(run_xv);
        g_section = "sf8";
        SECTION(run_sf8);
        g_section = "last";
        SECTION(run_last);
        g_section = "pt3";
        SECTION(run_pt3);
        g_section = "r128";
        SECTION(run_r128);
        g_section = "xr";
        SECTION(run_xr);
        g_section = "newpool";
        SECTION(run_new_pool);
    }
    section_resume_mark();
    // the cross-check scratch file, kept open until here (not part of UL1's list)
    if (g_xc_fd >= 0) {
        sceKernelClose(g_xc_fd);
        g_xc_fd = -1;
        char xc_path[64];
        mf_named(xc_path, "dmem_xc.bin");
        sceKernelUnlink(xc_path);
    }
    {
        // counted before this line is written; the comparison script checks both numbers against
        // the file
        Line l;
        const int nr = g_n_result, nl = g_n_layout;
        if (g_resumed)
            l.s("== no COUNT line: the run was resumed after a section ended the app").end();
        else
            l.s("COUNT result lines=").dec(nr).s(" layout lines=").dec(nl).end();
    }
    say("===== DONE =====");
    section_state_write(-2, "");
    if (own >= 0) {
        chain_state_read(&chain);
        const int pick = chain_pick(&chain);
        if (pick >= 0) {
            Line l;
            l.s("SDK chain: run ").dec(own + 1).s(" of ").dec(g_chain_n).s(" done, next SDK version ").hex(g_chain_sdks[pick]);
            l.end();
            chain_exec(pick);
        } else {
            say("SDK chain: all runs are done");
            run_null_last();
        }
    }
    idle_forever();
    return 0;
}
