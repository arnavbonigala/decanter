#pragma once
#include "host.h"
#include <pthread.h>
#include <stdint.h>

enum { H_FREE, H_FILE, H_EVENT, H_SEM, H_MUTEX, H_THREAD, H_MAPPING, H_FIND, H_TIMER, H_PROCESS, H_PIPE, H_MODULE, H_IOCP, H_TOKEN, H_DEVICE };

struct k32_thread;
struct hobj;
typedef struct k32_devops {
    int (*read)(struct hobj* o, void* buf, uint32_t n, uint32_t* got, uint64_t ov);
    int (*write)(struct hobj* o, const void* buf, uint32_t n, uint32_t* put, uint64_t ov);
    void (*cancel)(struct hobj* o);
    void (*close)(struct hobj* o);
} k32_devops;

typedef struct hobj {
    int type;
    int refs;
    int fd;
    pthread_mutex_t m;
    pthread_cond_t cv;
    int manual, signaled, suspended, abandoned;
    long count, max;
    struct k32_thread* owner;
    int recursion;
    struct k32_thread* thr;
    uint64_t exit_code;
    char name[128];
    struct k32_wnode* waiters;
    void* dir_entries;
    int dir_count, dir_pos;
    char pattern[256];
    char dirpath[1024];
    int wide;
    uint64_t map_size;
    void* map_shared;
    uint32_t access, share, flags;
    char path[1024];
    int64_t due, period;
    uint64_t apc_fn, apc_arg;
    struct hobj* next_obj;
    uint64_t dev, ino;
    int is_dir, delete_on_close, append, async, skip_port;
    void* data;
    uint64_t key;
    struct hobj* port;
    struct hobj* next_open;
    const k32_devops* ops;
} hobj;

typedef struct k32_wnode { struct k32_wnode* next; struct k32_thread* t; } k32_wnode;

typedef struct k32_apc { struct k32_apc* next; uint64_t fn, arg, arg2, arg3; } k32_apc;

typedef struct k32_thread {
    uint32_t tid;
    uint64_t teb;
    hobj* obj;
    pthread_cond_t cv;
    k32_apc* apcs;
    hobj* owned[64];
    int nowned;
    uint64_t fls[256];
    int priority;
    struct k32_thread* next;
    void* exit_jb;
    pthread_t pt;
    y0_ctx* ctx;
    volatile int started, parked;
} k32_thread;

extern pthread_mutex_t k32_dlk;
extern __thread uint32_t k32_last_error;
#define SETERR(e) (k32_last_error = (uint32_t)(e))

uint64_t k32_handle_new(int type);
uint64_t k32_handle_add(hobj* o);
hobj* k32_hget(uint64_t h);
hobj* k32_hget_type(uint64_t h, int type);
k32_thread* k32_self(void);
void k32_signal(hobj* o);
extern uint64_t (*k32_device_open)(const char* path, uint32_t access, uint32_t share, uint32_t flags);
void k32_ov_complete(hobj* o, uint64_t ov, uint64_t done, uint32_t status);
uint32_t k32_wait(int n, const uint64_t* hs, int all, uint32_t ms, int alertable);
void k32_run_apcs(void);
int k32_close(uint64_t h);
uint64_t k32_create_named(int type, const char* name, int wide, hobj* init);
uint64_t k32_open_named(int type, const char* name, int wide);
hobj* k32_obj_new(int type);
void k32_queue_apc(k32_thread* t, uint64_t fn, uint64_t a, uint64_t b, uint64_t c);
void* k32_alloc(uint64_t heap, uint64_t n, int zero);
int k32_free(void* p);
uint64_t k32_size(void* p);
void k32_file_init(const char* game_root, const char* user_root);
uint64_t k32_start_host_thread(void (*fn)(void*), void* arg);
void k32_pool_submit(void (*fn)(void*), void* arg);

void k32_w2u(const uint16_t* w, char* out, size_t cap);
size_t k32_u2w(const char* s, uint16_t* out, size_t cap);
size_t k32_wlen(const uint16_t* s);
int k32_a2w(const char* s, int n, uint16_t* out, int cap);
int k32_w2a(const uint16_t* s, int n, char* out, int cap);
const char* k32_user_root(void);
void k32_setenv(const char* name, const char* val);
char* k32_env_strings(void);
const char* k32_cmdline(void);
const char* k32_cwd(void);
int k32_to_host(const char* win, char* host);
uint32_t y0_file_attrs_w(const uint16_t* w);
const void* k32_resource(uint64_t module, uint64_t name, uint64_t type, uint32_t* size);
void k32_winpath(const char* in, char* out, size_t cap);
uint32_t k32_errno(int e);
uint64_t k32_filetime_now(void);
uint32_t k32_drain_pool(void);
uint32_t k32_status_error(uint32_t st);

#define INVALID_HANDLE 0xffffffffffffffffull
#define W2U(src, dst) char dst[1024]; k32_w2u((const uint16_t*)(src), dst, sizeof dst)
