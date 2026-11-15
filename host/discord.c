#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static int frame(int fd, uint32_t op, const char* json) {
    uint32_t len = (uint32_t)strlen(json);
    uint8_t hdr[8];
    memcpy(hdr, &op, 4);
    memcpy(hdr + 4, &len, 4);
    return write(fd, hdr, 8) == 8 && write(fd, json, len) == (ssize_t)len ? 0 : -1;
}

static int reply(int fd) {
    uint8_t hdr[8];
    if (read(fd, hdr, 8) != 8) return -1;
    uint32_t len;
    memcpy(&len, hdr + 4, 4);
    char buf[4096];
    while (len) {
        ssize_t n = read(fd, buf, len < sizeof buf ? len : sizeof buf);
        if (n <= 0) return -1;
        len -= (uint32_t)n;
    }
    return 0;
}

static int dial(void) {
    const char* dirs[] = { getenv("XDG_RUNTIME_DIR"), getenv("TMPDIR"), "/tmp" };
    for (int d = 0; d < 3; d++) {
        if (!dirs[d]) continue;
        for (int i = 0; i < 10; i++) {
            struct sockaddr_un a = { .sun_family = AF_UNIX };
            snprintf(a.sun_path, sizeof a.sun_path, "%s%sdiscord-ipc-%d", dirs[d], dirs[d][strlen(dirs[d]) - 1] == '/' ? "" : "/", i);
            int fd = socket(AF_UNIX, SOCK_STREAM, 0);
            if (fd < 0) continue;
            int one = 1;
            setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
            if (!connect(fd, (struct sockaddr*)&a, sizeof a)) return fd;
            close(fd);
        }
    }
    return -1;
}

static void* run(void* arg) {
    const char* id = arg;
    long start = (long)time(NULL);
    char msg[512];
    for (;;) {
        int fd = dial();
        if (fd >= 0) {
            snprintf(msg, sizeof msg, "{\"v\":1,\"client_id\":\"%s\"}", id);
            if (!frame(fd, 0, msg) && !reply(fd)) {
                snprintf(msg, sizeof msg, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%d,\"activity\":{\"timestamps\":{\"start\":%ld}}},\"nonce\":\"1\"}",
                         (int)getpid(), start);
                if (!frame(fd, 1, msg) && !reply(fd)) {
                    fprintf(stderr, "[y0 discord] activity set\n");
                    while (!reply(fd)) {}
                }
            }
            close(fd);
        }
        sleep(15);
    }
    return NULL;
}

void y0_discord_start(void) {
    const char* id = getenv("Y0_DISCORD_APP");
    if (!id || !*id || getenv("Y0_NO_DISCORD")) return;
    pthread_t t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_create(&t, &at, run, strdup(id));
}
