#include "host.h"
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdarg.h>

y0_image y0_main;

_Noreturn void y0_fatal(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[y0 fatal] ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    fflush(stderr);
    if (getenv("Y0_CRASH_PAUSE")) { fprintf(stderr, "[y0 fatal] paused, pid %d\n", getpid()); for (;;) pause(); }
    _exit(70);
}

void y0_log(const char* fmt, ...) {
    static int on = -1;
    if (on < 0) on = getenv("Y0_TRACE") != NULL;
    if (!on) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[y0] ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}

static uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
static uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }

static void apply_relocs(y0_image* img, uint32_t rva, uint32_t size, int64_t delta) {
    uint8_t* p = img->base + rva;
    uint8_t* end = p + size;
    while (p < end) {
        uint32_t page = rd32(p), blk = rd32(p + 4);
        if (blk < 8) break;
        for (uint32_t i = 8; i < blk; i += 2) {
            uint16_t e = rd16(p + i);
            int type = e >> 12;
            uint8_t* at = img->base + page + (e & 0xfff);
            if (type == 10) { uint64_t v = rd64(at) + delta; memcpy(at, &v, 8); }
            else if (type == 3) { uint32_t v = rd32(at) + (uint32_t)delta; memcpy(at, &v, 4); }
            else if (type != 0) y0_fatal("unsupported reloc type %d", type);
        }
        p += blk;
    }
}

uint64_t y0_module_import(const char* dll, const char* name, uint32_t ord);
uint64_t y0_crt_data(const char* dll, const char* name);
static int resolve_imports(y0_image* img, uint32_t rva) {
    int missing = 0;
    for (uint8_t* d = img->base + rva; rd32(d + 12); d += 20) {
        const char* dll = (const char*)img->base + rd32(d + 12);
        uint32_t ilt = rd32(d) ? rd32(d) : rd32(d + 16);
        uint8_t* iat = img->base + rd32(d + 16);
        for (uint8_t* t = img->base + ilt; rd64(t); t += 8, iat += 8) {
            uint64_t e = rd64(t);
            char ord[32];
            const char* name;
            if (e >> 63) { snprintf(ord, sizeof ord, "#%u", (unsigned)(e & 0xffff)); name = ord; }
            else name = (const char*)img->base + (uint32_t)e + 2;
            uint64_t va = y0_module_import(dll, (e >> 63) ? NULL : name, (uint32_t)(e & 0xffff));
            if (!va && !(e >> 63)) va = y0_crt_data(dll, name);
            if (!va) va = y0_thunk_for(dll, name);
            if (!y0_thunk_implemented(va)) { missing++; if (getenv("Y0_LIST_MISSING")) fprintf(stderr, "missing import %s!%s\n", dll, name); }
            memcpy(iat, &va, 8);
        }
    }
    return missing;
}

static int map_image(const char* path, y0_image* img, uint64_t at) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    struct stat st;
    fstat(fd, &st);
    uint8_t* file = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (file == MAP_FAILED) return -2;
    if (rd16(file) != 0x5a4d) return -3;
    uint8_t* nt = file + rd32(file + 0x3c);
    if (rd32(nt) != 0x4550 || rd16(nt + 4) != 0x8664) return -4;
    uint16_t nsec = rd16(nt + 6), optsz = rd16(nt + 20);
    uint8_t* opt = nt + 24;
    if (rd16(opt) != 0x20b) return -5;
    memset(img, 0, sizeof *img);
    img->image_base = rd64(opt + 24);
    img->size = rd32(opt + 56);
    img->entry_rva = rd32(opt + 16);
    uint32_t hdrsz = rd32(opt + 60);
    uint8_t* dirs = opt + 112;

    void* want = (void*)(at ? at : img->image_base);
    uint8_t* base = mmap(want, img->size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (base == MAP_FAILED) return -6;
    if (base != want) {
        munmap(base, img->size);
        const char* tries = getenv("Y0_REEXEC");
        int n = tries ? atoi(tries) : 0;
        if (n < 8) {
            char buf[16];
            snprintf(buf, sizeof buf, "%d", n + 1);
            setenv("Y0_REEXEC", buf, 1);
            extern char*** _NSGetArgv(void);
            char** argv = *_NSGetArgv();
            char path[1024];
            uint32_t len = sizeof path;
            extern int _NSGetExecutablePath(char*, uint32_t*);
            if (!_NSGetExecutablePath(path, &len)) execv(path, argv);
        }
        y0_fatal("could not map %s at 0x%llx (got %p)", path, (unsigned long long)(uint64_t)want, base);
    }
    img->base = base;
    memcpy(base, file, hdrsz);
    uint8_t* sec = opt + optsz;
    for (int i = 0; i < nsec; i++, sec += 40) {
        uint32_t va = rd32(sec + 12), rawsz = rd32(sec + 16), raw = rd32(sec + 20), vsz = rd32(sec + 8);
        uint32_t n = rawsz < vsz ? rawsz : vsz;
        if (!vsz) n = rawsz;
        memcpy(base + va, file + raw, n);
    }
    dirs = base + (dirs - file);
    munmap(file, st.st_size);

    if (rd32(dirs + 5 * 8 + 4) && (uint64_t)base != img->image_base)
        apply_relocs(img, rd32(dirs + 5 * 8), rd32(dirs + 5 * 8 + 4), (int64_t)((uint64_t)base - img->image_base));
    img->image_base = (uint64_t)base;

    img->pdata_rva = rd32(dirs + 3 * 8);
    img->pdata_size = rd32(dirs + 3 * 8 + 4);

    uint32_t tls = rd32(dirs + 9 * 8);
    if (tls) {
        uint8_t* t = base + tls;
        img->tls_start = rd64(t);
        img->tls_end = rd64(t + 8);
        img->tls_index_va_rva = (uint32_t)(rd64(t + 16) - img->image_base);
        img->tls_callbacks = rd64(t + 24);
        img->tls_zero_fill = rd32(t + 32);
    }
    img->import_rva = rd32(dirs + 1 * 8);
    return 0;
}
int y0_map_image(const char* path, y0_image* img, uint64_t base) { return map_image(path, img, base); }
int y0_resolve_image(y0_image* img) { return img->import_rva ? resolve_imports(img, img->import_rva) : 0; }
__attribute__((weak)) const uint64_t y0_exe_base = 0;
int y0_load_image(const char* path, y0_image* img) {
    int r = map_image(path, img, y0_exe_base);
    if (r < 0) return r;
    int missing = y0_resolve_image(img);
    y0_log("image mapped at %p size 0x%x entry rva 0x%x, %d imports unresolved", img->base, img->size, img->entry_rva, missing);
    return missing;
}
