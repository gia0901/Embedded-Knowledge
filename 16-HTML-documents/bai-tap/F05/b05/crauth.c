/* Lab 5.2: xác thực thiết bị bằng challenge–response HMAC, so với token tĩnh.
 * Build: gcc -O2 -Wall -o crauth crauth.c -lcrypto
 * Chạy:  ./crauth server [-s] [-N số_kết_nối]   (-s: chế độ token tĩnh, không có challenge)
 *        ./crauth client <dev-id> <file khoá 32 byte>   (in ra dòng đã gửi: thứ kẻ nghe lén thấy)
 *        ./crauth replay "<dòng RESP đã nghe lén>"
 * Server nghe 0.0.0.0:7100; client nối tới $GW_IP (mặc định 127.0.0.1).
 * Giao thức:  S->C "CHAL <32 hex>"   C->S "RESP <dev> <64 hex>"   S->C "OK <dev>" | "DENIED"
 * RESP = HMAC-SHA256(K_dev, "gw-auth-v1" || nonce || dev)
 */
#include <arpa/inet.h>
#include <openssl/crypto.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 7100

static void tohex(const unsigned char *b, int n, char *o) { for (int i = 0; i < n; i++) sprintf(o + 2 * i, "%02x", b[i]); }
static int fromhex(const char *h, unsigned char *b, int n)
{
    if ((int)strlen(h) != 2 * n) return -1;
    for (int i = 0; i < n; i++) if (sscanf(h + 2 * i, "%2hhx", &b[i]) != 1) return -1;
    return 0;
}

static int load_key(const char *path, unsigned char k[32])
{
    FILE *f = fopen(path, "rb");
    int ok = f && fread(k, 1, 32, f) == 32;
    if (f) fclose(f);
    return ok ? 0 : -1;
}

static void mac(const unsigned char k[32], const unsigned char *nonce, int nlen, const char *dev, unsigned char out[32])
{
    unsigned char msg[128]; int m = 0;
    memcpy(msg, "gw-auth-v1", 10); m = 10;                     /* nhãn: MAC này chỉ dùng cho việc này */
    memcpy(msg + m, nonce, nlen); m += nlen;
    memcpy(msg + m, dev, strlen(dev)); m += strlen(dev);
    unsigned int ol = 32;
    HMAC(EVP_sha256(), k, 32, msg, m, out, &ol);
}

static int dial(void)
{
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(PORT)};
    inet_pton(AF_INET, getenv("GW_IP") ? getenv("GW_IP") : "127.0.0.1", &a.sin_addr);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    return connect(fd, (void *)&a, sizeof a) == 0 ? fd : -1;
}

static int readline(int fd, char *b, int n)
{
    int i = 0; char c;
    while (i < n - 1 && read(fd, &c, 1) == 1 && c != '\n') b[i++] = c;
    b[i] = 0; return i;
}

static int server(int stat, int nconn)
{
    int ls = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(PORT)};
    if (bind(ls, (void *)&a, sizeof a) || listen(ls, 8)) { perror("bind"); return 1; }
    printf("[gw] :%d %s\n", PORT, stat ? "TOKEN TĨNH (không challenge)" : "challenge–response"); fflush(stdout);
    for (int i = 0; i < nconn; i++) {
        int fd = accept(ls, NULL, NULL);
        unsigned char nonce[16] = {0}; char line[256], hx[65];
        int nlen = 0;
        if (!stat) {
            RAND_bytes(nonce, sizeof nonce); nlen = 16;               /* mới cho MỖI lần, không đoán được */
            tohex(nonce, 16, hx);
            dprintf(fd, "CHAL %s\n", hx);
        } else dprintf(fd, "CHAL -\n");
        readline(fd, line, sizeof line);
        char dev[32] = "", resp[80] = "";
        unsigned char got[32], want[32], k[32];
        char kp[64];
        int ok = sscanf(line, "RESP %31s %79s", dev, resp) == 2
              && strspn(dev, "abcdefghijklmnopqrstuvwxyz0123456789-") == strlen(dev)   /* dev đi vào đường dẫn file */
              && snprintf(kp, sizeof kp, "keys/%s.key", dev) > 0 && load_key(kp, k) == 0
              && fromhex(resp, got, 32) == 0;
        if (ok) { mac(k, nonce, nlen, dev, want); ok = CRYPTO_memcmp(got, want, 32) == 0; }  /* so thời gian hằng */
        dprintf(fd, ok ? "OK %s\n" : "DENIED\n", dev);
        printf("[gw] RESP dev=%s -> %s\n", dev[0] ? dev : "?", ok ? "OK" : "DENIED"); fflush(stdout);
        close(fd);                                                    /* nonce bị bỏ: không dùng lại được */
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "server")) {
        int stat = 0, n = 1000000;
        for (int i = 2; i < argc; i++) { if (!strcmp(argv[i], "-s")) stat = 1; if (!strcmp(argv[i], "-N")) n = atoi(argv[++i]); }
        return server(stat, n);
    }
    int fd = dial(); if (fd < 0) { perror("connect"); return 1; }
    char line[256]; readline(fd, line, sizeof line);
    if (argc == 4 && !strcmp(argv[1], "client")) {
        unsigned char k[32], nonce[16], out[32]; char hx[65];
        if (load_key(argv[3], k)) { fprintf(stderr, "không đọc được khoá\n"); return 1; }
        int nlen = strcmp(line, "CHAL -") ? 16 : 0;
        if (nlen && fromhex(line + 5, nonce, 16)) { fprintf(stderr, "challenge hỏng\n"); return 1; }
        mac(k, nonce, nlen, argv[2], out); tohex(out, 32, hx);
        snprintf(line, sizeof line, "RESP %s %s", argv[2], hx);
    } else if (argc == 3 && !strcmp(argv[1], "replay")) {
        snprintf(line, sizeof line, "%s", argv[2]);                  /* gửi lại y nguyên, bất kể challenge */
    } else { fprintf(stderr, "dùng: server|client|replay\n"); return 2; }
    printf("gửi: %.40s...\n", line);
    dprintf(fd, "%s\n", line);
    readline(fd, line, sizeof line);
    printf("nhận: %s\n", line);
    return 0;
}
