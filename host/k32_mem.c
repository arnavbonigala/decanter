#include "k32.h"
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/sysctl.h>
#include <malloc/malloc.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>

#define PG 4096ull
typedef struct vregion {
    struct vregion* next;
    uint64_t base, size, hsize;
    uint32_t alloc_prot, type;
    uint8_t* state;
    uint32_t* prot;
} vregion;

static vregion* regions;
static pthread_mutex_t vm_m = PTHREAD_MUTEX_INITIALIZER;
static uint64_t HP;

static void hp_init(void) { if (!HP) HP = (uint64_t)getpagesize(); }

static int prot_check(uint32_t p) {
    uint32_t base = p & 0xff;
    if (p & ~0x7ffu) return 50;
    if (!base || (base & (base - 1))) return 87;
    return 0;
}

static int host_prot(uint32_t p) {
    switch (p & 0xff) {
    case 0x01: return PROT_NONE;
    case 0x02: case 0x10: case 0x20: return PROT_READ;
    default: return PROT_READ | PROT_WRITE;
    }
}

static vregion* find_region(uint64_t a) {
    for (vregion* r = regions; r; r = r->next)
        if (a >= r->base && a < r->base + r->size) return r;
    return NULL;
}

static int overlaps(uint64_t a, uint64_t n) {
    for (vregion* r = regions; r; r = r->next)
        if (a < r->base + r->hsize && r->base < a + n) return 1;
    return 0;
}

static void apply_host(vregion* r, uint64_t lo, uint64_t hi) {
    uint64_t hlo = lo & ~(HP - 1), hhi = (hi + HP - 1) & ~(HP - 1);
    for (uint64_t h = hlo; h < hhi; h += HP) {
        int p = PROT_NONE;
        for (uint64_t a = h; a < h + HP; a += PG) {
            if (a < r->base || a >= r->base + r->size) continue;
            uint64_t i = (a - r->base) / PG;
            if (r->state[i] == 2) p |= host_prot(r->prot[i]);
        }
        mprotect((void*)h, HP, p);
    }
}

static void commit_range(vregion* r, uint64_t lo, uint64_t hi, uint32_t prot) {
    for (uint64_t a = lo; a < hi; a += PG) {
        uint64_t i = (a - r->base) / PG;
        r->state[i] = 2;
        r->prot[i] = prot;
    }
    apply_host(r, lo, hi);
}

static vregion* new_region(uint64_t base, uint64_t size, uint64_t hsize, uint32_t prot) {
    vregion* r = calloc(1, sizeof *r);
    r->base = base;
    r->size = size;
    r->hsize = hsize;
    r->alloc_prot = prot;
    r->type = 0x20000;
    r->state = malloc(size / PG);
    memset(r->state, 1, size / PG);
    r->prot = calloc(size / PG, 4);
    r->next = regions;
    regions = r;
    return r;
}

static uint64_t vmx_alloc(uint64_t addr, uint64_t size, uint32_t type, uint32_t prot) {
    hp_init();
    if (!size) { SETERR(87); return 0; }
    if (type & 0x80000) {
        pthread_mutex_lock(&vm_m);
        vregion* r = find_region(addr);
        pthread_mutex_unlock(&vm_m);
        if (!r) { SETERR(487); return 0; }
        return addr & ~(PG - 1);
    }
    if (!(type & 0x3000)) { SETERR(87); return 0; }
    int pe = prot_check(prot);
    if (pe) { SETERR(pe); return 0; }
    if (!addr && (type & 0x1000)) type |= 0x2000;
    pthread_mutex_lock(&vm_m);
    if (type & 0x2000) {
        uint64_t base = addr & ~0xffffull;
        uint64_t end = (addr + size + PG - 1) & ~(PG - 1);
        if (!addr) end = base + ((size + PG - 1) & ~(PG - 1));
        uint64_t lsize = end - base, hsize = (lsize + HP - 1) & ~(HP - 1);
        if (addr) {
            if (overlaps(base, hsize)) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
            void* p = mmap((void*)base, hsize, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
            if (p == MAP_FAILED || (uint64_t)p != base) {
                if (p != MAP_FAILED) munmap(p, hsize);
                pthread_mutex_unlock(&vm_m);
                SETERR(487);
                return 0;
            }
        } else {
            uint64_t want = hsize + 0x10000;
            uint8_t* p = mmap(NULL, want, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
            if (p == MAP_FAILED) { pthread_mutex_unlock(&vm_m); SETERR(8); return 0; }
            base = ((uint64_t)p + 0xffff) & ~0xffffull;
            if (base > (uint64_t)p) munmap(p, base - (uint64_t)p);
            uint64_t tail = (uint64_t)p + want - (base + hsize);
            if (tail) munmap((void*)(base + hsize), tail);
            end = base + lsize;
        }
        vregion* r = new_region(base, lsize, hsize, prot);
        if (type & 0x1000) commit_range(r, base, end, prot);
        pthread_mutex_unlock(&vm_m);
        return base;
    }
    uint64_t lo = addr & ~(PG - 1), hi = (addr + size + PG - 1) & ~(PG - 1);
    vregion* r = find_region(lo);
    if (!r || hi > r->base + r->size) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
    commit_range(r, lo, hi, prot);
    pthread_mutex_unlock(&vm_m);
    return lo;
}

static int vmx_free(uint64_t addr, uint64_t size, uint32_t type) {
    hp_init();
    int rel = (type & 0x8000) != 0, dec = (type & 0x4000) != 0;
    if (rel == dec) { SETERR(87); return 0; }
    pthread_mutex_lock(&vm_m);
    vregion* r = find_region(addr);
    if (!r) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
    if (rel) {
        if (size) { pthread_mutex_unlock(&vm_m); SETERR(87); return 0; }
        if (addr != r->base) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
        for (vregion** p = &regions; *p; p = &(*p)->next) if (*p == r) { *p = r->next; break; }
        munmap((void*)r->base, r->hsize);
        free(r->state);
        free(r->prot);
        free(r);
        pthread_mutex_unlock(&vm_m);
        return 1;
    }
    uint64_t lo = addr & ~(PG - 1), hi = size ? (addr + size + PG - 1) & ~(PG - 1) : r->base + r->size;
    if (!size && addr != r->base) { pthread_mutex_unlock(&vm_m); SETERR(87); return 0; }
    if (hi > r->base + r->size) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
    for (uint64_t a = lo; a < hi; a += PG) {
        uint64_t i = (a - r->base) / PG;
        if (r->state[i] == 2) {
            uint64_t h = a & ~(HP - 1);
            mprotect((void*)h, HP, PROT_READ | PROT_WRITE);
            memset((void*)a, 0, PG);
        }
        r->state[i] = 1;
        r->prot[i] = 0;
    }
    apply_host(r, lo, hi);
    pthread_mutex_unlock(&vm_m);
    return 1;
}

static uint32_t image_prot(uint64_t a, uint64_t* run_lo, uint64_t* run_hi) {
    uint8_t* b = y0_main.base;
    uint32_t pe = *(uint32_t*)(b + 0x3c);
    uint16_t nsec = *(uint16_t*)(b + pe + 6), optsz = *(uint16_t*)(b + pe + 20);
    uint8_t* sec = b + pe + 24 + optsz;
    uint64_t base = y0_main.image_base;
    *run_lo = base;
    *run_hi = base + PG;
    uint32_t prot = 0x02;
    for (int i = 0; i < nsec; i++, sec += 40) {
        uint64_t va = base + *(uint32_t*)(sec + 12), vs = (*(uint32_t*)(sec + 8) + PG - 1) & ~(PG - 1);
        uint32_t ch = *(uint32_t*)(sec + 36);
        if (a >= va && a < va + vs) {
            *run_lo = va;
            *run_hi = va + vs;
            int x = (ch & 0x20000000) != 0, w = (ch & 0x80000000) != 0;
            prot = x ? (w ? 0x80 : 0x20) : (w ? 0x08 : 0x02);
            break;
        }
    }
    if (a >= base + y0_main.size) { *run_lo = base + y0_main.size; *run_hi = *run_lo; }
    return prot;
}

static uint64_t vmx_query(uint64_t addr, uint8_t* out, uint64_t len) {
    hp_init();
    if (len < 48) { SETERR(24); return 0; }
    if (addr > 0x7ffffffeffffull) { SETERR(87); return 0; }
    memset(out, 0, 48);
    uint64_t pa = addr & ~(PG - 1);
    pthread_mutex_lock(&vm_m);
    vregion* r = find_region(addr);
    if (r) {
        uint64_t i = (pa - r->base) / PG, n = r->size / PG, j = i;
        while (j < n && r->state[j] == r->state[i] && r->prot[j] == r->prot[i]) j++;
        *(uint64_t*)(out + 0) = pa;
        *(uint64_t*)(out + 8) = r->base;
        *(uint32_t*)(out + 16) = r->alloc_prot;
        *(uint64_t*)(out + 24) = (j - i) * PG;
        *(uint32_t*)(out + 32) = r->state[i] == 2 ? 0x1000 : 0x2000;
        *(uint32_t*)(out + 36) = r->state[i] == 2 ? r->prot[i] : 0;
        *(uint32_t*)(out + 40) = r->type;
        pthread_mutex_unlock(&vm_m);
        return 48;
    }
    pthread_mutex_unlock(&vm_m);
    if (y0_main.base && addr >= y0_main.image_base && addr < y0_main.image_base + y0_main.size) {
        uint64_t lo, hi;
        uint32_t p = image_prot(addr, &lo, &hi);
        *(uint64_t*)(out + 0) = pa;
        *(uint64_t*)(out + 8) = y0_main.image_base;
        *(uint32_t*)(out + 16) = 0x80;
        *(uint64_t*)(out + 24) = hi > pa ? hi - pa : PG;
        *(uint32_t*)(out + 32) = 0x1000;
        *(uint32_t*)(out + 36) = p;
        *(uint32_t*)(out + 40) = 0x1000000;
        return 48;
    }
    mach_vm_address_t a = pa;
    mach_vm_size_t sz = 0;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t cnt = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t obj;
    kern_return_t kr = mach_vm_region(mach_task_self(), &a, &sz, VM_REGION_BASIC_INFO_64, (vm_region_info_t)&info, &cnt, &obj);
    if (kr != KERN_SUCCESS || a > pa) {
        *(uint64_t*)(out + 0) = pa;
        *(uint64_t*)(out + 24) = kr == KERN_SUCCESS ? a - pa : 0x7ffffffeffffull - pa;
        *(uint32_t*)(out + 32) = 0x10000;
        *(uint32_t*)(out + 36) = 1;
        return 48;
    }
    int p = info.protection;
    uint32_t wp = !(p & VM_PROT_READ) ? 1 : (p & VM_PROT_WRITE) ? 4 : 2;
    *(uint64_t*)(out + 0) = pa;
    *(uint64_t*)(out + 8) = a;
    *(uint32_t*)(out + 16) = 4;
    *(uint64_t*)(out + 24) = a + sz - pa;
    *(uint32_t*)(out + 32) = 0x1000;
    *(uint32_t*)(out + 36) = wp;
    *(uint32_t*)(out + 40) = info.shared ? 0x40000 : 0x20000;
    return 48;
}

static int vmx_protect(uint64_t addr, uint64_t size, uint32_t prot, uint32_t* old) {
    hp_init();
    if (!old) { SETERR(998); return 0; }
    int pe = prot_check(prot);
    if (pe) { SETERR(pe); return 0; }
    uint64_t lo = addr & ~(PG - 1), hi = (addr + size + PG - 1) & ~(PG - 1);
    if (hi == lo) hi = lo + PG;
    pthread_mutex_lock(&vm_m);
    vregion* r = find_region(lo);
    if (r) {
        if (hi > r->base + r->size) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
        for (uint64_t a = lo; a < hi; a += PG)
            if (r->state[(a - r->base) / PG] != 2) { pthread_mutex_unlock(&vm_m); SETERR(487); return 0; }
        *old = r->prot[(lo - r->base) / PG];
        for (uint64_t a = lo; a < hi; a += PG) r->prot[(a - r->base) / PG] = prot;
        apply_host(r, lo, hi);
        pthread_mutex_unlock(&vm_m);
        return 1;
    }
    pthread_mutex_unlock(&vm_m);
    uint8_t mbi[48];
    vmx_query(lo, mbi, 48);
    if (*(uint32_t*)(mbi + 32) != 0x1000) { SETERR(487); return 0; }
    *old = *(uint32_t*)(mbi + 36);
    return 1;
}

static void h_VirtualAlloc(y0_ctx* c) { RET(c, vmx_alloc(c->rcx, c->rdx, (uint32_t)c->r8, (uint32_t)c->r9)); }
static void h_VirtualAllocEx(y0_ctx* c) { RET(c, vmx_alloc(c->rdx, c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4))); }
static void h_VirtualAlloc2(y0_ctx* c) { RET(c, vmx_alloc(c->rdx, c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4))); }
static void h_VirtualFree(y0_ctx* c) { RET(c, vmx_free(c->rcx, c->rdx, (uint32_t)c->r8)); }
static void h_VirtualFreeEx(y0_ctx* c) { RET(c, vmx_free(c->rdx, c->r8, (uint32_t)c->r9)); }
static void h_VirtualProtect(y0_ctx* c) { RET(c, vmx_protect(c->rcx, c->rdx, (uint32_t)c->r8, (uint32_t*)c->r9)); }
static void h_VirtualProtectEx(y0_ctx* c) { RET(c, vmx_protect(c->rdx, c->r8, (uint32_t)c->r9, (uint32_t*)ARG(c, 4))); }
static void h_VirtualQuery(y0_ctx* c) { RET(c, vmx_query(c->rcx, (uint8_t*)c->rdx, c->r8)); }
static void h_VirtualQueryEx(y0_ctx* c) { RET(c, vmx_query(c->rdx, (uint8_t*)c->r8, c->r9)); }
static void h_VirtualLock(y0_ctx* c) { RET(c, 1); }
static void h_VirtualUnlock(y0_ctx* c) { RET(c, 1); }
static void h_FlushInstructionCache(y0_ctx* c) { RET(c, 1); }
static void h_GetLargePageMinimum(y0_ctx* c) { RET(c, 0x200000); }
static void h_WriteProcessMemory(y0_ctx* c) {
    memcpy((void*)c->rdx, (void*)c->r8, c->r9);
    uint64_t* n = (uint64_t*)ARG(c, 4);
    if (n) *n = c->r9;
    RET(c, 1);
}
static void h_ReadProcessMemory(y0_ctx* c) {
    memcpy((void*)c->r8, (void*)c->rdx, c->r9);
    uint64_t* n = (uint64_t*)ARG(c, 4);
    if (n) *n = c->r9;
    RET(c, 1);
}
static int readable(uint64_t a, uint64_t n, int write) {
    if (!a) return 0;
    for (uint64_t p = a & ~(PG - 1); p < a + (n ? n : 1); p += PG) {
        uint8_t mbi[48];
        if (!vmx_query(p, mbi, 48) || *(uint32_t*)(mbi + 32) != 0x1000) return 0;
        uint32_t pr = *(uint32_t*)(mbi + 36) & 0xff;
        if (pr == 1 || (write && (pr == 2 || pr == 0x20 || pr == 0x10))) return 0;
    }
    return 1;
}
static void h_IsBadReadPtr(y0_ctx* c) { RET(c, !readable(c->rcx, c->rdx, 0)); }
static void h_IsBadWritePtr(y0_ctx* c) { RET(c, !readable(c->rcx, c->rdx, 1)); }
static void h_IsBadCodePtr(y0_ctx* c) { RET(c, !readable(c->rcx, 1, 0)); }
static void h_IsBadStringPtrA(y0_ctx* c) { RET(c, !readable(c->rcx, 1, 0)); }

#define HMAGIC 0x59304845415030ull
typedef struct { uint64_t size, magic; } hhdr;
typedef struct { uint64_t magic; malloc_zone_t* zone; uint64_t max, used; uint32_t flags; } heap_t;
#define PROCESS_HEAP 0x100000ull

static heap_t* heap_of(uint64_t h) {
    if (h == PROCESS_HEAP || !h) return NULL;
    heap_t* hp = (heap_t*)h;
    return hp->magic == HMAGIC + 1 ? hp : NULL;
}

static malloc_zone_t* guest_zone_v;
static void guest_zone_make(void) { guest_zone_v = malloc_create_zone(0, 0); malloc_set_zone_name(guest_zone_v, "y0 guest heap"); }
malloc_zone_t* y0_guest_zone(void) { static pthread_once_t once = PTHREAD_ONCE_INIT; pthread_once(&once, guest_zone_make); return guest_zone_v; }
void* k32_alloc(uint64_t heap, uint64_t n, int zero) {
    heap_t* hp = heap_of(heap);
    if (hp && hp->max && n > hp->max) return NULL;
    malloc_zone_t* z = hp ? hp->zone : y0_guest_zone();
    hhdr* p = zero ? malloc_zone_calloc(z, 1, n + sizeof *p) : malloc_zone_malloc(z, n + sizeof *p);
    if (!p) return NULL;
    p->size = n;
    p->magic = HMAGIC;
    return p + 1;
}
static hhdr* hdr_of(void* p) {
    if (!p) return NULL;
    hhdr* h = (hhdr*)p - 1;
    return h->magic == HMAGIC ? h : NULL;
}
uint64_t k32_size(void* p) { hhdr* h = hdr_of(p); return h ? h->size : (p ? malloc_size(p) : 0); }
int k32_free(void* p) {
    if (!p) return 1;
    hhdr* h = hdr_of(p);
    if (!h) {
        if (!malloc_zone_from_ptr(p)) { y0_log("HeapFree: %p is not a heap block", p); return 0; }
        free(p);
        return 1;
    }
    h->magic = 0;
    malloc_zone_t* z = malloc_zone_from_ptr(h);
    if (z) malloc_zone_free(z, h); else free(h);
    return 1;
}
void* k32_realloc(void* p, uint64_t n, int zero, int in_place) {
    hhdr* h = hdr_of(p);
    if (!h) return realloc(p, n);
    uint64_t was = h->size;
    if (in_place) {
        uint64_t cap = malloc_size(h) - sizeof *h;
        if (n > cap) return NULL;
        h->size = n;
        if (zero && n > was) memset((char*)p + was, 0, n - was);
        return p;
    }
    malloc_zone_t* z = malloc_zone_from_ptr(h);
    hhdr* q = z ? malloc_zone_realloc(z, h, n + sizeof *h) : realloc(h, n + sizeof *h);
    if (!q) return NULL;
    q->size = n;
    if (zero && n > was) memset((char*)(q + 1) + was, 0, n - was);
    return q + 1;
}

static void h_GetProcessHeap(y0_ctx* c) { RET(c, PROCESS_HEAP); }
static void h_GetProcessHeaps(y0_ctx* c) {
    if (c->rcx && c->rdx) *(uint64_t*)c->rdx = PROCESS_HEAP;
    RET(c, 1);
}
static void h_HeapCreate(y0_ctx* c) {
    heap_t* h = calloc(1, sizeof *h);
    h->magic = HMAGIC + 1;
    h->zone = malloc_create_zone(0, 0);
    h->max = c->r8 ? (c->r8 < 0x7fff8 ? c->r8 : 0x7fff8) : 0;
    h->flags = (uint32_t)c->rcx;
    RET(c, h);
}
static void h_HeapDestroy(y0_ctx* c) {
    heap_t* h = heap_of(c->rcx);
    if (!h) { SETERR(6); RET(c, 0); return; }
    malloc_destroy_zone(h->zone);
    h->magic = 0;
    free(h);
    RET(c, 1);
}
static void h_HeapAlloc(y0_ctx* c) {
    void* p = k32_alloc(c->rcx, c->r8, ((uint32_t)c->rdx & 8) != 0);
    if (!p) SETERR(8);
    RET(c, p);
}
static void h_HeapFree(y0_ctx* c) { int ok = k32_free((void*)c->r8); if (!ok) SETERR(87); RET(c, ok); }
static void h_HeapReAlloc(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rdx;
    if (!c->r8) { SETERR(87); RET(c, 0); return; }
    void* p = k32_realloc((void*)c->r8, c->r9, (f & 8) != 0, (f & 0x10) != 0);
    if (!p) SETERR(8);
    RET(c, p);
}
static void h_HeapSize(y0_ctx* c) { RET(c, c->r8 ? k32_size((void*)c->r8) : (uint64_t)-1); }
static void h_HeapValidate(y0_ctx* c) { RET(c, 1); }
static void h_HeapCompact(y0_ctx* c) { RET(c, 0x10000); }
static void h_HeapLock(y0_ctx* c) { RET(c, 1); }
static void h_HeapUnlock(y0_ctx* c) { RET(c, 1); }
static void h_HeapWalk(y0_ctx* c) { SETERR(259); RET(c, 0); }
static void h_HeapSetInformation(y0_ctx* c) { RET(c, 1); }
static void h_HeapQueryInformation(y0_ctx* c) {
    if (c->rdx == 0 && c->r8 && c->r9 >= 4) *(uint32_t*)c->r8 = 2;
    if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = 4;
    RET(c, 1);
}

typedef struct { uint64_t magic; void* p; uint32_t locks, flags; } gmh;
#define GMAGIC 0x59304d4f564521ull
static gmh* gm_of(uint64_t h) {
    if ((h & 15) != 8) return NULL;
    gmh* g = (gmh*)(h - 8);
    return g->magic == GMAGIC ? g : NULL;
}
static uint64_t g_alloc(uint32_t flags, uint64_t n) {
    void* p = k32_alloc(PROCESS_HEAP, n, (flags & 0x40) != 0);
    if (!p) { SETERR(8); return 0; }
    if (!(flags & 2)) return (uint64_t)p;
    gmh* g = (gmh*)k32_alloc(PROCESS_HEAP, sizeof *g, 1);
    g->magic = GMAGIC;
    g->p = p;
    g->flags = flags;
    return (uint64_t)g + 8;
}
static uint64_t g_free(uint64_t h) {
    gmh* g = gm_of(h);
    if (g) { k32_free(g->p); g->magic = 0; k32_free(g); return 0; }
    k32_free((void*)h);
    return 0;
}
static uint64_t g_lock(uint64_t h) {
    gmh* g = gm_of(h);
    if (!g) return h;
    g->locks++;
    return (uint64_t)g->p;
}
static int g_unlock(uint64_t h) {
    gmh* g = gm_of(h);
    if (!g) return 1;
    if (g->locks) g->locks--;
    if (!g->locks) SETERR(0);
    return g->locks > 0;
}
static uint64_t g_size(uint64_t h) {
    gmh* g = gm_of(h);
    return k32_size(g ? g->p : (void*)h);
}
static uint64_t g_realloc(uint64_t h, uint64_t n, uint32_t flags) {
    gmh* g = gm_of(h);
    if (g) {
        void* p = k32_realloc(g->p, n, (flags & 0x40) != 0, 0);
        if (!p) { SETERR(8); return 0; }
        g->p = p;
        return h;
    }
    void* p = k32_realloc((void*)h, n, (flags & 0x40) != 0, !(flags & 2));
    if (!p) { SETERR(8); return 0; }
    return (uint64_t)p;
}
static void h_GlobalAlloc(y0_ctx* c) { RET(c, g_alloc((uint32_t)c->rcx, c->rdx)); }
static void h_GlobalFree(y0_ctx* c) { RET(c, g_free(c->rcx)); }
static void h_GlobalLock(y0_ctx* c) { RET(c, g_lock(c->rcx)); }
static void h_GlobalUnlock(y0_ctx* c) { RET(c, g_unlock(c->rcx)); }
static void h_GlobalSize(y0_ctx* c) { RET(c, g_size(c->rcx)); }
static void h_GlobalReAlloc(y0_ctx* c) { RET(c, g_realloc(c->rcx, c->rdx, (uint32_t)c->r8)); }
static void h_GlobalFlags(y0_ctx* c) { gmh* g = gm_of(c->rcx); RET(c, g ? g->locks & 0xff : 0); }
static void h_GlobalHandle(y0_ctx* c) { RET(c, c->rcx); }
static void h_LocalAlloc(y0_ctx* c) { RET(c, g_alloc((uint32_t)c->rcx, c->rdx)); }
static void h_LocalFree(y0_ctx* c) { RET(c, g_free(c->rcx)); }
static void h_LocalLock(y0_ctx* c) { RET(c, g_lock(c->rcx)); }
static void h_LocalUnlock(y0_ctx* c) { RET(c, g_unlock(c->rcx)); }
static void h_LocalSize(y0_ctx* c) { RET(c, g_size(c->rcx)); }
static void h_LocalReAlloc(y0_ctx* c) { RET(c, g_realloc(c->rcx, c->rdx, (uint32_t)c->r8)); }
static void h_LocalFlags(y0_ctx* c) { gmh* g = gm_of(c->rcx); RET(c, g ? g->locks & 0xff : 0); }
static void h_LocalHandle(y0_ctx* c) { RET(c, c->rcx); }

static uint64_t phys_mem(void) { uint64_t m = 0; size_t l = sizeof m; sysctlbyname("hw.memsize", &m, &l, NULL, 0); return m; }
static uint64_t avail_mem(void) {
    vm_statistics64_data_t vs;
    mach_msg_type_number_t n = HOST_VM_INFO64_COUNT;
    if (host_statistics64(mach_host_self(), HOST_VM_INFO64, (host_info64_t)&vs, &n) != KERN_SUCCESS) return phys_mem() / 2;
    return ((uint64_t)vs.free_count + vs.inactive_count + vs.purgeable_count) * (uint64_t)vm_kernel_page_size;
}
static void h_GlobalMemoryStatusEx(y0_ctx* c) {
    uint8_t* m = (uint8_t*)c->rcx;
    if (*(uint32_t*)m != 64) { SETERR(87); RET(c, 0); return; }
    uint64_t tot = phys_mem(), av = avail_mem();
    if (av > tot) av = tot;
    *(uint32_t*)(m + 4) = (uint32_t)(100 - av * 100 / tot);
    *(uint64_t*)(m + 8) = tot;
    *(uint64_t*)(m + 16) = av;
    *(uint64_t*)(m + 24) = tot * 2;
    *(uint64_t*)(m + 32) = av + tot;
    *(uint64_t*)(m + 40) = 0x7ffffffe0000ull;
    *(uint64_t*)(m + 48) = 0x7ff000000000ull;
    *(uint64_t*)(m + 56) = 0;
    RET(c, 1);
}
static void h_GlobalMemoryStatus(y0_ctx* c) {
    uint8_t* m = (uint8_t*)c->rcx;
    uint64_t tot = phys_mem(), av = avail_mem();
    *(uint32_t*)m = 56;
    *(uint32_t*)(m + 4) = (uint32_t)(100 - av * 100 / tot);
    uint64_t v[6] = { tot, av, tot * 2, av + tot, 0x7ffffffe0000ull, 0x7ff000000000ull };
    memcpy(m + 8, v, sizeof v);
}
static void h_GetPhysicallyInstalledSystemMemory(y0_ctx* c) { *(uint64_t*)c->rcx = phys_mem() / 1024; RET(c, 1); }

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32mem_exports[] = {
    X(VirtualAlloc) X(VirtualAllocEx) X(VirtualFree) X(VirtualFreeEx) X(VirtualProtect) X(VirtualProtectEx) X(VirtualQuery)
    X(VirtualQueryEx) X(VirtualLock) X(VirtualUnlock) X(FlushInstructionCache) X(GetLargePageMinimum) X(WriteProcessMemory)
    X(ReadProcessMemory) X(IsBadReadPtr) X(IsBadWritePtr) X(IsBadCodePtr) X(IsBadStringPtrA) X(GetProcessHeap) X(GetProcessHeaps)
    X(HeapCreate) X(HeapDestroy) X(HeapAlloc) X(HeapFree) X(HeapReAlloc) X(HeapSize) X(HeapValidate) X(HeapCompact) X(HeapLock)
    X(HeapUnlock) X(HeapWalk) X(HeapSetInformation) X(HeapQueryInformation) X(GlobalAlloc) X(GlobalFree) X(GlobalLock) X(GlobalUnlock)
    X(GlobalSize) X(GlobalReAlloc) X(GlobalFlags) X(GlobalHandle) X(LocalAlloc) X(LocalFree) X(LocalLock) X(LocalUnlock) X(LocalSize)
    X(LocalReAlloc) X(LocalFlags) X(LocalHandle) X(GlobalMemoryStatusEx) X(GlobalMemoryStatus) X(GetPhysicallyInstalledSystemMemory)
    { "kernelbase", "VirtualAlloc2", h_VirtualAlloc2 },
};
const size_t y0_k32mem_nexports = sizeof y0_k32mem_exports / sizeof y0_k32mem_exports[0];
