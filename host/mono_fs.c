#include "host.h"
#include <dirent.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach/mach.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/time.h>
#include <unistd.h>

int k32_to_host(const char* in, char* hp);

static const char* drive_at(const char* p) {
    if (!p) return NULL;
    for (const char* s = p; *s; s++)
        if ((s == p || s[-1] == '/') && ((s[0] | 32) >= 'a' && (s[0] | 32) <= 'z') && s[1] == ':' && (s[2] == '/' || s[2] == '\\' || !s[2])) return s;
    return NULL;
}
static const char* map(const char* p, char* buf) {
    const char* d = drive_at(p);
    if (!d) return p;
    return k32_to_host(d, buf) ? buf : p;
}
#define P(v) char b_##v[1024]; v = map(v, b_##v)

static int w_open(const char* p, int fl, ...) { va_list a; va_start(a, fl); int m = (fl & O_CREAT) ? va_arg(a, int) : 0; va_end(a); P(p); return open(p, fl, m); }
static int w_openat(int fd, const char* p, int fl, ...) { va_list a; va_start(a, fl); int m = (fl & O_CREAT) ? va_arg(a, int) : 0; va_end(a); P(p); return openat(fd, p, fl, m); }
static int w_stat(const char* p, struct stat* s) { P(p); return stat(p, s); }
static int w_lstat(const char* p, struct stat* s) { P(p); return lstat(p, s); }
static int w_fstatat(int fd, const char* p, struct stat* s, int f) { P(p); return fstatat(fd, p, s, f); }
static int w_access(const char* p, int m) { P(p); return access(p, m); }
static int w_faccessat(int fd, const char* p, int m, int f) { P(p); return faccessat(fd, p, m, f); }
static int w_mkdir(const char* p, mode_t m) { P(p); return mkdir(p, m); }
static int w_rmdir(const char* p) { P(p); return rmdir(p); }
static int w_unlink(const char* p) { P(p); return unlink(p); }
static int w_rename(const char* a, const char* b) { P(a); P(b); return rename(a, b); }
static DIR* w_opendir(const char* p) { P(p); return opendir(p); }
static char* w_realpath(const char* p, char* r) { P(p); return realpath(p, r); }
static int w_chdir(const char* p) { P(p); return chdir(p); }
static int w_chmod(const char* p, mode_t m) { P(p); return chmod(p, m); }
static ssize_t w_readlink(const char* p, char* b, size_t n) { P(p); return readlink(p, b, n); }
static int w_symlink(const char* a, const char* b) { P(b); return symlink(a, b); }
static int w_link(const char* a, const char* b) { P(a); P(b); return link(a, b); }
static int w_truncate(const char* p, off_t l) { P(p); return truncate(p, l); }
static int w_utimes(const char* p, const struct timeval* t) { P(p); return utimes(p, t); }
static int w_utimensat(int fd, const char* p, const struct timespec* t, int f) { P(p); return utimensat(fd, p, t, f); }
static int w_statfs(const char* p, struct statfs* s) { P(p); return statfs(p, s); }
static int w_lchmod(const char* p, mode_t m) { P(p); return lchmod(p, m); }
static int w_chflags(const char* p, unsigned int f) { P(p); return chflags(p, f); }
static FILE* w_fopen(const char* p, const char* m) { P(p); return fopen(p, m); }
static int w_mkstemps(char* t, int s) { return mkstemps(t, s); }
#include <dlfcn.h>
extern const char* y0_mono_dir;
void* y0_steam_handle;
void* y0_steam_shim(const char* name);
static void* w_dlopen(const char* p, int mode) {
    static const char* const own[] = { "libmono-native.dylib", "libMonoPosixHelper.dylib", "libmonobdwgc-2.0.dylib" };
    if (p && y0_mono_dir) {
        const char* leaf = strrchr(p, '/');
        leaf = leaf ? leaf + 1 : p;
        for (size_t i = 0; i < sizeof own / sizeof *own; i++)
            if (!strcmp(leaf, own[i])) {
                char b[1024];
                snprintf(b, sizeof b, "%s/%s", y0_mono_dir, own[i]);
                return dlopen(b, mode);
            }
    }
    if (p) {
        const char* leaf = strrchr(p, '/');
        leaf = leaf ? leaf + 1 : p;
        if (!strncasecmp(leaf, "steam_api64", 11) || !strncasecmp(leaf, "libsteam_api64", 14) || !strncasecmp(leaf, "steam_api.", 10)) {
            const char* sp = getenv("Y0_STEAM_API");
            char b[1024];
            if (!sp) {
                snprintf(b, sizeof b, "%s/Library/Application Support/Steam/Steam.AppBundle/Steam/Contents/MacOS/Frameworks/Steam Helper.app/Contents/MacOS/libsteam_api.dylib", getenv("HOME"));
                sp = b;
            }
            void* h = dlopen(sp, mode);
            if (h) { y0_steam_handle = h; return h; }
        }
    }
    P(p);
    return dlopen(p, mode);
}

void* y0_steam_override(const char* name);
static void* w_dlsym(void* h, const char* name) {
    void* r = h && h == y0_steam_handle ? y0_steam_override(name) : NULL;
    if (!r) r = dlsym(h, name);
    if (!r && h && h == y0_steam_handle) r = y0_steam_shim(name);
    return r;
}

static const struct { const char* name; void* fn; } hooks[] = {
    { "open", w_open }, { "openat", w_openat }, { "stat", w_stat }, { "lstat", w_lstat }, { "fstatat", w_fstatat }, { "access", w_access },
    { "faccessat", w_faccessat }, { "mkdir", w_mkdir }, { "rmdir", w_rmdir }, { "unlink", w_unlink }, { "rename", w_rename }, { "opendir", w_opendir },
    { "realpath", w_realpath }, { "realpath$DARWIN_EXTSN", w_realpath }, { "chdir", w_chdir }, { "chmod", w_chmod }, { "readlink", w_readlink },
    { "symlink", w_symlink }, { "link", w_link }, { "truncate", w_truncate }, { "utimes", w_utimes }, { "utimensat", w_utimensat },
    { "statfs", w_statfs }, { "lchmod", w_lchmod }, { "chflags", w_chflags }, { "fopen", w_fopen }, { "opendir$INODE64", w_opendir },
    { "stat$INODE64", w_stat }, { "dlopen", w_dlopen }, { "dlsym", w_dlsym }, { "lstat$INODE64", w_lstat }, { "statfs$INODE64", w_statfs }, { "mkstemps", w_mkstemps },
};

static void rebind_section(const struct section_64* sec, intptr_t slide, const struct nlist_64* syms, const char* strs, const uint32_t* ind) {
    uint32_t* idx = (uint32_t*)ind + sec->reserved1;
    void** got = (void**)(sec->addr + slide);
    size_t n = sec->size / sizeof(void*);
    for (size_t i = 0; i < n; i++) {
        uint32_t si = idx[i];
        if (si & (INDIRECT_SYMBOL_ABS | INDIRECT_SYMBOL_LOCAL)) continue;
        const char* nm = strs + syms[si].n_un.n_strx;
        if (nm[0] != '_') continue;
        for (size_t k = 0; k < sizeof hooks / sizeof *hooks; k++) {
            if (strcmp(nm + 1, hooks[k].name)) continue;
            vm_address_t pg = (vm_address_t)&got[i] & ~(vm_address_t)(vm_page_size - 1);
            vm_protect(mach_task_self(), pg, vm_page_size, 0, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
            got[i] = hooks[k].fn;
            break;
        }
    }
}

void y0_mono_hook_fs(const char* leaf) {
    for (uint32_t im = 0; im < _dyld_image_count(); im++) {
        const char* nm = _dyld_get_image_name(im);
        const char* b = strrchr(nm, '/');
        if (strcmp(b ? b + 1 : nm, leaf)) continue;
        const struct mach_header_64* h = (const struct mach_header_64*)_dyld_get_image_header(im);
        intptr_t slide = _dyld_get_image_vmaddr_slide(im);
        const struct load_command* lc = (const void*)(h + 1);
        const struct symtab_command* st = NULL;
        const struct dysymtab_command* dy = NULL;
        const struct segment_command_64* linkedit = NULL;
        for (uint32_t i = 0; i < h->ncmds; i++, lc = (const void*)((const char*)lc + lc->cmdsize)) {
            if (lc->cmd == LC_SYMTAB) st = (const void*)lc;
            else if (lc->cmd == LC_DYSYMTAB) dy = (const void*)lc;
            else if (lc->cmd == LC_SEGMENT_64 && !strcmp(((const struct segment_command_64*)lc)->segname, SEG_LINKEDIT)) linkedit = (const void*)lc;
        }
        if (!st || !dy || !linkedit) return;
        uintptr_t base = (uintptr_t)slide + linkedit->vmaddr - linkedit->fileoff;
        const struct nlist_64* syms = (const void*)(base + st->symoff);
        const char* strs = (const char*)(base + st->stroff);
        const uint32_t* ind = (const void*)(base + dy->indirectsymoff);
        lc = (const void*)(h + 1);
        for (uint32_t i = 0; i < h->ncmds; i++, lc = (const void*)((const char*)lc + lc->cmdsize)) {
            if (lc->cmd != LC_SEGMENT_64) continue;
            const struct segment_command_64* sg = (const void*)lc;
            const struct section_64* sec = (const void*)(sg + 1);
            for (uint32_t s = 0; s < sg->nsects; s++) {
                uint32_t t = sec[s].flags & SECTION_TYPE;
                if (t == S_LAZY_SYMBOL_POINTERS || t == S_NON_LAZY_SYMBOL_POINTERS) rebind_section(&sec[s], slide, syms, strs, ind);
            }
        }
        return;
    }
}
