#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <CommonCrypto/CommonDigest.h>

#define IMAGE_BASE 0x140000000ULL
#define SCRATCH_VA 0x23c5a0000ULL
#define SCRATCH_SZ 0x10000
#define STACK_VA 0x240000000ULL
#define STACK_SZ 0x40000
#define GS_VA 0x280000000ULL
#define GS_SZ 0x10000
#define STATE_BYTES (18 * 8 + 16 * 16 + 8 * 8 + 16 * 16)

uint8_t g_st[STATE_BYTES] __attribute__((aligned(16)));
uint8_t g_out[STATE_BYTES] __attribute__((aligned(16)));
uint64_t g_target, g_hostsp;
void y0_ref_enter(void);

__asm__(
    ".intel_syntax noprefix\n"
    ".globl _y0_ref_enter\n"
    "_y0_ref_enter:\n"
    "push rbx\npush rbp\npush r12\npush r13\npush r14\npush r15\nsub rsp, 8\n"
    "mov [rip+_g_hostsp], rsp\n"
    "mov rsp, [rip+_g_st+32]\n"
    "lea rax, [rip+y0_ref_back]\nmov [rsp], rax\n"
    "push qword ptr [rip+_g_st+128]\npopfq\n"
#define XL(i) "movdqu xmm" #i ", [rip+_g_st+144+16*" #i "]\n"
    XL(0) XL(1) XL(2) XL(3) XL(4) XL(5) XL(6) XL(7) XL(8) XL(9) XL(10) XL(11) XL(12) XL(13) XL(14) XL(15)
#define YL(i) "vinsertf128 ymm" #i ", ymm" #i ", [rip+_g_st+464+16*" #i "], 1\n"
    YL(0) YL(1) YL(2) YL(3) YL(4) YL(5) YL(6) YL(7) YL(8) YL(9) YL(10) YL(11) YL(12) YL(13) YL(14) YL(15)
#define ML(i) "movq mm" #i ", [rip+_g_st+400+8*" #i "]\n"
    ML(0) ML(1) ML(2) ML(3) ML(4) ML(5) ML(6) ML(7)
    "mov rax, [rip+_g_st+0]\nmov rcx, [rip+_g_st+8]\nmov rdx, [rip+_g_st+16]\nmov rbx, [rip+_g_st+24]\n"
    "mov rbp, [rip+_g_st+40]\nmov rsi, [rip+_g_st+48]\nmov rdi, [rip+_g_st+56]\n"
    "mov r8, [rip+_g_st+64]\nmov r9, [rip+_g_st+72]\nmov r10, [rip+_g_st+80]\nmov r11, [rip+_g_st+88]\n"
    "mov r12, [rip+_g_st+96]\nmov r13, [rip+_g_st+104]\nmov r14, [rip+_g_st+112]\nmov r15, [rip+_g_st+120]\n"
    "jmp qword ptr [rip+_g_target]\n"
    "y0_ref_back:\n"
    "mov [rip+_g_out+0], rax\nmov [rip+_g_out+8], rcx\nmov [rip+_g_out+16], rdx\nmov [rip+_g_out+24], rbx\n"
    "mov [rip+_g_out+32], rsp\nmov [rip+_g_out+40], rbp\nmov [rip+_g_out+48], rsi\nmov [rip+_g_out+56], rdi\n"
    "mov [rip+_g_out+64], r8\nmov [rip+_g_out+72], r9\nmov [rip+_g_out+80], r10\nmov [rip+_g_out+88], r11\n"
    "mov [rip+_g_out+96], r12\nmov [rip+_g_out+104], r13\nmov [rip+_g_out+112], r14\nmov [rip+_g_out+120], r15\n"
    "pushfq\npop qword ptr [rip+_g_out+128]\n"
#define XS(i) "movdqu [rip+_g_out+144+16*" #i "], xmm" #i "\n"
    XS(0) XS(1) XS(2) XS(3) XS(4) XS(5) XS(6) XS(7) XS(8) XS(9) XS(10) XS(11) XS(12) XS(13) XS(14) XS(15)
#define YS(i) "vextractf128 [rip+_g_out+464+16*" #i "], ymm" #i ", 1\n"
    YS(0) YS(1) YS(2) YS(3) YS(4) YS(5) YS(6) YS(7) YS(8) YS(9) YS(10) YS(11) YS(12) YS(13) YS(14) YS(15)
#define MS(i) "movq [rip+_g_out+400+8*" #i "], mm" #i "\n"
    MS(0) MS(1) MS(2) MS(3) MS(4) MS(5) MS(6) MS(7)
    "emms\ncld\n"
    "mov rsp, [rip+_g_hostsp]\n"
    "add rsp, 8\npop r15\npop r14\npop r13\npop r12\npop rbp\npop rbx\nret\n"
    ".att_syntax\n");

static void *map_fixed(uint64_t va, size_t sz, int prot) {
    void *p = mmap((void *)va, sz, prot, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); _exit(2); }
    return p;
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: refrun image.bin in.bin out.bin\n"); return 2; }
    FILE *img = fopen(argv[1], "rb");
    fseek(img, 0, SEEK_END);
    long isz = ftell(img);
    fseek(img, 0, SEEK_SET);
    uint64_t align = (isz + 0xfff) & ~0xfffULL;
    uint8_t *base = map_fixed(IMAGE_BASE, align, PROT_READ | PROT_WRITE | PROT_EXEC);
    if (fread(base, 1, isz, img) != (size_t)isz) return 2;
    fclose(img);
    FILE *in = fopen(argv[2], "rb");
    uint32_t count, scratch_len;
    uint64_t va, hlo, hhi;
    if (fread(&count, 4, 1, in) != 1 || fread(&scratch_len, 4, 1, in) != 1 || fread(&va, 8, 1, in) != 1) return 2;
    if (fread(&hlo, 8, 1, in) != 1 || fread(&hhi, 8, 1, in) != 1) return 2;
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
            memcpy(g_st, inbuf, STATE_BYTES);
            *(uint64_t *)(g_st + 32) = STACK_VA + STACK_SZ / 2;
            g_target = va;
            uint32_t mx = 0x1f80;
            uint16_t cw = 0x27f;
            __asm__ volatile("ldmxcsr %0\n\tfldcw %1" : : "m"(mx), "m"(cw));
            y0_ref_enter();
            mx = 0x1f80;
            __asm__ volatile("ldmxcsr %0" : : "m"(mx));
            *(uint64_t *)(g_out + 136) = 0;
            outbuf[0] = 0;
            memcpy(outbuf + 1, g_out, STATE_BYTES);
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
            uint8_t code = 1;
            pwrite(ofd, &code, 1, recoff);
        }
    }
    close(ofd);
    fclose(in);
    return 0;
}
