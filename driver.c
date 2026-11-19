#include "y0ctx.h"
#include "y0rt.h"
#include "y0eh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/resource.h>
#include <CommonCrypto/CommonDigest.h>

#define IMAGE_BASE 0x140000000ULL
#define SCRATCH_VA 0x23c5a0000ULL
#define SCRATCH_SZ 0x10000
#define STACK_VA 0x240000000ULL
#define STACK_SZ 0x40000
#define GS_VA 0x280000000ULL
#define GS_SZ 0x10000

extern void (*y0_table_fn[])(y0_ctx *);
extern uint64_t y0_table_rva[];
extern int y0_table_n;

static void (*lookup(uint64_t rva))(y0_ctx *) {
    for (int i = 0; i < y0_table_n; i++)
        if (y0_table_rva[i] == rva) return y0_table_fn[i];
    return 0;
}

void y0_trap(y0_ctx *c, uint64_t va, const char *why) {
    (void)c; (void)va; (void)why;
    _exit(42);
}
void y0_fault(y0_ctx *c, uint64_t va, uint32_t code) {
    (void)c; (void)va; (void)code;
    _exit(42);
}
void y0_dispatch(y0_ctx *c, uint64_t target_va) {
    void (*f)(y0_ctx *) = lookup(target_va - IMAGE_BASE);
    if (!f) _exit(43);
    f(c);
}
void y0_dispatch_ic(y0_ctx *c, uint64_t va, const y0_ic_ent **slot) { (void)slot; y0_dispatch(c, va); }
static y0_eh_frame *eh_top;
void y0_eh_enter(y0_eh_frame *f, y0_ctx *c, uint32_t s, uint32_t e) { f->c = c; f->start = IMAGE_BASE + s; f->end = IMAGE_BASE + e; f->entry_rsp = c->rsp; f->resume = 0; f->prev = eh_top; eh_top = f; }
void y0_eh_leave(y0_eh_frame *f) { eh_top = f->prev; }
_Noreturn void y0_resume_at(y0_ctx *c, uint64_t va) { (void)c; (void)va; _exit(44); }
void y0_cpuid(y0_ctx *c) { (void)c; }
void y0_set_mxcsr(y0_ctx *c) { (void)c; }
uint64_t y0_rdtsc(y0_ctx *c) { (void)c; return 0; }

static void *map_fixed(uint64_t va, size_t sz, int prot) {
    void *p = mmap((void *)va, sz, prot, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); _exit(2); }
    return p;
}

#define STATE_WORDS 18
#define STATE_BYTES (STATE_WORDS * 8 + 16 * 16 + 8 * 8 + 16 * 16)

static void load_state(y0_ctx *c, const uint8_t *s) {
    uint64_t *g = (uint64_t *)s;
    c->rax = g[0]; c->rcx = g[1]; c->rdx = g[2]; c->rbx = g[3];
    c->rsp = g[4]; c->rbp = g[5]; c->rsi = g[6]; c->rdi = g[7];
    c->r8 = g[8]; c->r9 = g[9]; c->r10 = g[10]; c->r11 = g[11];
    c->r12 = g[12]; c->r13 = g[13]; c->r14 = g[14]; c->r15 = g[15];
    c->rflags = g[16];
    memcpy(c->xmm, s + STATE_WORDS * 8, 16 * 16);
    memcpy(c->mm, s + STATE_WORDS * 8 + 16 * 16, 8 * 8);
    memcpy(c->ymmh, s + STATE_WORDS * 8 + 16 * 16 + 8 * 8, 16 * 16);
}
static void save_state(const y0_ctx *c, uint8_t *s) {
    uint64_t *g = (uint64_t *)s;
    g[0] = c->rax; g[1] = c->rcx; g[2] = c->rdx; g[3] = c->rbx;
    g[4] = c->rsp; g[5] = c->rbp; g[6] = c->rsi; g[7] = c->rdi;
    g[8] = c->r8; g[9] = c->r9; g[10] = c->r10; g[11] = c->r11;
    g[12] = c->r12; g[13] = c->r13; g[14] = c->r14; g[15] = c->r15;
    g[16] = c->rflags; g[17] = c->fundef;
    memcpy(s + STATE_WORDS * 8, c->xmm, 16 * 16);
    memcpy(s + STATE_WORDS * 8 + 16 * 16, c->mm, 8 * 8);
    memcpy(s + STATE_WORDS * 8 + 16 * 16 + 8 * 8, c->ymmh, 16 * 16);
}

static void *orphan_watch(void *arg) {
    pid_t parent = (pid_t)(intptr_t)arg;
    for (;;) { if (getppid() != parent) _exit(3); sleep(1); }
    return NULL;
}

int main(int argc, char **argv) {
    struct rlimit cpu = { 300, 300 };
    setrlimit(RLIMIT_CPU, &cpu);
    pthread_t wt;
    pthread_create(&wt, NULL, orphan_watch, (void *)(intptr_t)getppid());
    if (argc < 4) { fprintf(stderr, "usage: driver image.bin in.bin out.bin\n"); return 2; }
    FILE *img = fopen(argv[1], "rb");
    fseek(img, 0, SEEK_END);
    long isz = ftell(img);
    fseek(img, 0, SEEK_SET);
    uint64_t align = (isz + 0xfff) & ~0xfffULL;
    uint8_t *base = map_fixed(IMAGE_BASE, align, PROT_READ | PROT_WRITE);
    if (fread(base, 1, isz, img) != (size_t)isz) return 2;
    fclose(img);

    FILE *in = fopen(argv[2], "rb");
    uint32_t count, scratch_len;
    uint64_t rva;
    if (fread(&count, 4, 1, in) != 1) return 2;
    if (fread(&scratch_len, 4, 1, in) != 1) return 2;
    if (fread(&rva, 8, 1, in) != 1) return 2;
    uint64_t hlo, hhi;
    if (fread(&hlo, 8, 1, in) != 1 || fread(&hhi, 8, 1, in) != 1) return 2;
    void (*fn)(y0_ctx *) = lookup(rva - IMAGE_BASE);
    if (!fn) { fprintf(stderr, "no fn 0x%llx\n", rva); return 3; }

    uint32_t rec = 1 + STATE_BYTES + scratch_len + 8;
    int ofd = open(argv[3], O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (ofd < 0) { perror("open out"); return 2; }
    if (ftruncate(ofd, 4 + (long)rec * count) != 0) return 2;
    pwrite(ofd, &rec, 4, 0);

    uint8_t *inbuf = malloc(STATE_BYTES + scratch_len);
    uint8_t *outbuf = malloc(rec);

    for (uint32_t it = 0; it < count; it++) {
        if (fread(inbuf, STATE_BYTES + scratch_len, 1, in) != 1) break;
        long recoff = 4 + (long)it * rec;
        pid_t pid = fork();
        if (pid == 0) {
            alarm(2);
            map_fixed(SCRATCH_VA, SCRATCH_SZ, PROT_READ | PROT_WRITE);
            map_fixed(STACK_VA, STACK_SZ, PROT_READ | PROT_WRITE);
            map_fixed(GS_VA, GS_SZ, PROT_READ | PROT_WRITE);
            memcpy((void *)SCRATCH_VA, inbuf + STATE_BYTES, scratch_len);
            y0_ctx c;
            memset(&c, 0, sizeof(c));
            load_state(&c, inbuf);
            c.gs_base = GS_VA;
            c.fs_base = GS_VA;
            c.rsp = STACK_VA + STACK_SZ / 2;
            ST64(c.rsp, 0xdeadbeef00000000ULL);
            fn(&c);
            if (LD64(STACK_VA + STACK_SZ / 2) != 0xdeadbeef00000000ULL) _exit(45);
            outbuf[0] = 0;
            save_state(&c, outbuf + 1);
            memcpy(outbuf + 1 + STATE_BYTES, (void *)SCRATCH_VA, scratch_len);
            unsigned char dg[CC_SHA256_DIGEST_LENGTH];
            CC_SHA256((void *)(IMAGE_BASE + hlo), (CC_LONG)(hhi - hlo), dg);
            memcpy(outbuf + 1 + STATE_BYTES + scratch_len, dg, 8);
            pwrite(ofd, outbuf, rec, recoff);
            _exit(0);
        }
        int st;
        waitpid(pid, &st, 0);
        if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
            uint8_t code = WIFEXITED(st) ? (WEXITSTATUS(st) == 42 ? 2 : WEXITSTATUS(st) == 43 ? 3 : 1) : 1;
            pwrite(ofd, &code, 1, recoff);
        }
    }
    close(ofd);
    fclose(in);
    return 0;
}
