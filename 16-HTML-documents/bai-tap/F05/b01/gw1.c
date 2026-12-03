// gw1 · F05 Bài 1: gw v0 + mọi frame UDP phải qua AES-256-GCM (frame_aead.c), mỗi thiết bị một khoá.
// Khoá đọc từ keys/dev<N>.key (64 ký tự hex). Frame không mở được (sai tag, sai khoá, không có khoá) bị bỏ.
//   UDP  :5000  frame cảm biến: magic 0x7E1D | dev(2) | seq(4) | type(1) | flags(1) | len(2) | payload[len]
//               type 1 = số đo (temp x100 i16, value u32), 2 = log văn bản, 3 = ping (gw trả lại payload)
//   TCP  :7000  cổng quản trị theo dòng: AUTH <token> | STATUS | RATE <n> | PING <host> | QUIT
//   TCP  ->9000 đẩy số đo lên backend (10.0.2.2) bằng TCP thường, dòng đầu là API key
// Build: gcc -O2 -g -o gw1 gw1.c frame_aead.c -lcrypto      Chạy: sudo ./gw1 gw.conf
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "frame_aead.h"

#define MAGIC 0x7E1D
enum { T_READING = 1, T_LOG = 2, T_PING = 3 };

struct hdr { uint16_t dev; uint32_t seq; uint8_t type, flags; uint16_t len; };

static struct {             // bộ đệm nhận và cấu hình nằm sát nhau (giống heap của một daemon thật)
    uint8_t rx[2048];
    char cfg[512];          // nội dung gw.conf: token=..., apikey=...
} g;
static char token[64], apikey[64], backend[32] = "10.0.2.2";
static int rate = 10, bk = -1;
static long frames, bad;

static struct { uint16_t dev; uint8_t key[32]; } keys[16];
static int nkeys;

static void load_keys(void) {                 // keys/dev1.key ... keys/dev64.key
    for (int d = 1; d <= 64 && nkeys < 16; d++) {
        char path[32], hex[65];
        snprintf(path, sizeof path, "keys/dev%d.key", d);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        if (fscanf(f, "%64s", hex) == 1 && strlen(hex) == 64) {
            keys[nkeys].dev = d;
            for (int i = 0; i < 32; i++) sscanf(hex + 2 * i, "%2hhx", &keys[nkeys].key[i]);
            nkeys++;
        }
        fclose(f);
    }
}

static const uint8_t *key_of(uint16_t dev) {
    for (int i = 0; i < nkeys; i++) if (keys[i].dev == dev) return keys[i].key;
    return NULL;
}

static void load_conf(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(1); }
    size_t n = fread(g.cfg, 1, sizeof g.cfg - 1, f);
    fclose(f);
    g.cfg[n] = 0;
    char *p;
    if ((p = strstr(g.cfg, "token="))) sscanf(p, "token=%63s", token);
    if ((p = strstr(g.cfg, "apikey="))) sscanf(p, "apikey=%63s", apikey);
    if ((p = strstr(g.cfg, "backend="))) sscanf(p, "backend=%31s", backend);
}

// Đọc header 12 byte. Trả 0 nếu hợp lệ.
int parse_hdr(const uint8_t *p, size_t n, struct hdr *h) {
    if (n < 12) return -1;
    uint16_t m; uint32_t s; uint16_t d, l;
    memcpy(&m, p, 2); memcpy(&d, p + 2, 2); memcpy(&s, p + 4, 4); memcpy(&l, p + 10, 2);
    if (ntohs(m) != MAGIC) return -1;
    h->dev = ntohs(d); h->seq = ntohl(s); h->type = p[8]; h->flags = p[9]; h->len = ntohs(l);
    return 0;
}

static void backend_send(const char *line) {
    if (bk < 0) {
        struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(9000) };
        inet_pton(AF_INET, backend, &a.sin_addr);
        bk = socket(AF_INET, SOCK_STREAM, 0);
        if (connect(bk, (struct sockaddr *)&a, sizeof a) < 0) { close(bk); bk = -1; return; }
        dprintf(bk, "HELLO gw-01 apikey=%s\n", apikey);
    }
    if (dprintf(bk, "%s\n", line) < 0) { close(bk); bk = -1; }
}

// Xử lý một frame. Trả số byte cần gửi lại cho bên gửi (ping), 0 nếu không.
size_t handle_frame(uint8_t *p, size_t n, uint8_t *out) {
    struct hdr h;
    if (parse_hdr(p, n, &h)) { bad++; return 0; }
    const uint8_t *k = key_of(h.dev);
    int plen = k ? frame_open(k, p, n) : -1;   // Bài 1: kiểm tag trước khi tin bất cứ byte nào
    if (plen < 0) { bad++; return 0; }
    h.len = plen;
    frames++;
    const uint8_t *pl = p + 12;
    switch (h.type) {
    case T_READING: {
        if (h.len < 6) return 0;
        int16_t t; uint32_t v;
        memcpy(&t, pl, 2); memcpy(&v, pl + 2, 4);
        char line[96];
        snprintf(line, sizeof line, "dev=%u seq=%u temp=%.2f value=%u", h.dev, h.seq, (int16_t)ntohs(t) / 100.0, ntohl(v));
        backend_send(line);
        return 0;
    }
    case T_LOG: {
        char msg[64];
        memcpy(msg, pl, h.len);          // tin vào len trong header
        msg[h.len] = 0;
        printf("log dev=%u: %s\n", h.dev, msg);
        return 0;
    }
    case T_PING:
        memcpy(out, p, 12);
        memcpy(out + 12, pl, h.len);     // trả lại đúng len byte "đã nhận"
        return 12 + h.len;
    }
    return 0;
}

static int check_token(const char *t) {
    for (size_t i = 0; ; i++) {          // so từng ký tự, dừng ở chỗ sai đầu tiên
        if (t[i] != token[i]) return 0;
        if (!t[i]) return 1;
    }
}

static void admin_line(int c, char *line, int *authed) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, "AUTH ", 5)) {
        *authed = check_token(line + 5);
        dprintf(c, *authed ? "OK\n" : "DENIED\n");
    } else if (!*authed && strcmp(line, "QUIT")) {
        dprintf(c, "AUTH first\n");
    } else if (!strcmp(line, "STATUS")) {
        dprintf(c, "frames=%ld bad=%ld rate=%d uid=%d\n", frames, bad, rate, getuid());
    } else if (!strncmp(line, "RATE ", 5)) {
        rate = atoi(line + 5); dprintf(c, "OK rate=%d\n", rate);
    } else if (!strncmp(line, "PING ", 5)) {
        char cmd[128];
        snprintf(cmd, sizeof cmd, "ping -c1 -W1 %s 2>&1 | tail -1", line + 5);
        FILE *f = popen(cmd, "r");       // chạy qua /bin/sh
        char buf[256];
        while (f && fgets(buf, sizeof buf, f)) dprintf(c, "%s", buf);
        if (f) pclose(f);
    } else if (!strcmp(line, "QUIT")) {
        dprintf(c, "BYE\n");
    } else dprintf(c, "?\n");
}

int main(int argc, char **argv) {
    load_conf(argc > 1 ? argv[1] : "gw.conf");
    load_keys();
    setvbuf(stdout, NULL, _IOLBF, 0);
    int u = socket(AF_INET, SOCK_DGRAM, 0), l = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY };
    a.sin_port = htons(5000);
    if (bind(u, (struct sockaddr *)&a, sizeof a)) { perror("bind udp"); return 1; }
    a.sin_port = htons(7000);
    if (bind(l, (struct sockaddr *)&a, sizeof a) || listen(l, 4)) { perror("bind tcp"); return 1; }
    printf("gw1: udp 5000 (AES-256-GCM, %d khoa thiet bi), admin tcp 7000, backend %s:9000\n", nkeys, backend);
    struct pollfd pf[3] = { { u, POLLIN, 0 }, { l, POLLIN, 0 }, { -1, POLLIN, 0 } };
    int authed = 0;
    char abuf[512]; size_t alen = 0;
    static uint8_t out[70000];
    for (;;) {
        if (poll(pf, 3, -1) < 0 && errno != EINTR) break;
        if (pf[0].revents & POLLIN) {
            struct sockaddr_in src; socklen_t sl = sizeof src;
            ssize_t n = recvfrom(u, g.rx, sizeof g.rx, 0, (struct sockaddr *)&src, &sl);
            if (n > 0) {
                size_t r = handle_frame(g.rx, n, out);
                if (r) sendto(u, out, r, 0, (struct sockaddr *)&src, sl);
            }
        }
        if (pf[1].revents & POLLIN) {
            int c = accept(l, NULL, NULL);
            if (pf[2].fd >= 0) close(pf[2].fd);
            pf[2].fd = c; authed = 0; alen = 0;
            dprintf(c, "gw-01 admin\n");
        }
        if (pf[2].fd >= 0 && (pf[2].revents & (POLLIN | POLLHUP))) {
            ssize_t n = read(pf[2].fd, abuf + alen, sizeof abuf - 1 - alen);
            if (n <= 0) { close(pf[2].fd); pf[2].fd = -1; continue; }
            alen += n; abuf[alen] = 0;
            char *nl;
            while ((nl = strchr(abuf, '\n'))) {
                *nl = 0;
                admin_line(pf[2].fd, abuf, &authed);
                if (!strcmp(abuf, "QUIT")) { close(pf[2].fd); pf[2].fd = -1; alen = 0; break; }
                alen -= nl + 1 - abuf; memmove(abuf, nl + 1, alen + 1);
            }
            if (alen >= sizeof abuf - 1) alen = 0;
        }
    }
    return 0;
}
