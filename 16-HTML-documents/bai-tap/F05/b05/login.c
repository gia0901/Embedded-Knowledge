/* Lab 5.4: server đăng nhập bằng mật khẩu: argon2id, chống đoán (khoá tạm theo user), chống dò tên user qua thời gian.
 * Build: gcc -O2 -Wall -o login login.c -largon2 -lcrypto
 * Chạy:  ./login adduser <tên> <mật khẩu>          (ghi vào users.db)
 *        ./login server [-l] [-d] [-N số_dòng]     (TCP 127.0.0.1:7200, mỗi dòng "LOGIN tên mật_khẩu")
 *   -l: khoá tạm user sau 5 lần sai, thời gian khoá gấp đôi mỗi lần sai thêm (1 s, 2 s, 4 s... tối đa 300 s)
 *   -d: user không tồn tại vẫn chạy argon2 trên một hash giả, để thời gian trả lời như nhau
 * Trả lời luôn là "OK" hoặc "FAIL" (không nói "sai tên" hay "sai mật khẩu"), hoặc "LOCKED" khi đang bị khoá.
 */
#include <arpa/inet.h>
#include <argon2.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define T_COST 2
#define M_COST 19456            /* KiB = 19 MiB, t=2, p=1: mức tối thiểu OWASP khuyên cho argon2id */
#define MAXU 64

struct user { char name[32]; char hash[128]; int fails; time_t until; } U[MAXU];
static int nu;
static char dummy[128];

static void load(void)
{
    FILE *f = fopen("users.db", "r"); char line[256];
    while (f && nu < MAXU && fgets(line, sizeof line, f)) {
        char *c = strchr(line, ':'); if (!c) continue;
        *c = 0; line[strcspn(c + 1, "\n") + (c + 1 - line)] = 0;
        snprintf(U[nu].name, sizeof U[nu].name, "%.31s", line);
        snprintf(U[nu].hash, sizeof U[nu].hash, "%.127s", c + 1);
        nu++;
    }
    if (f) fclose(f);
}

static int hash_pw(const char *pw, char *out, size_t n)
{
    unsigned char salt[16]; RAND_bytes(salt, sizeof salt);
    return argon2id_hash_encoded(T_COST, M_COST, 1, pw, strlen(pw), salt, 16, 32, out, n);
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "adduser")) {
        char h[128];
        if (hash_pw(argv[3], h, sizeof h) != ARGON2_OK) return 1;
        FILE *f = fopen("users.db", "a"); fprintf(f, "%s:%s\n", argv[2], h); fclose(f);
        printf("thêm %s\n", argv[2]); return 0;
    }
    if (argc < 2 || strcmp(argv[1], "server")) { fprintf(stderr, "dùng: adduser|server\n"); return 2; }
    int lim = 0, dum = 0, maxl = 1000000;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-l")) lim = 1;
        if (!strcmp(argv[i], "-d")) dum = 1;
        if (!strcmp(argv[i], "-N")) maxl = atoi(argv[++i]);
    }
    load(); hash_pw("không-ai-có-mật-khẩu-này", dummy, sizeof dummy);
    int ls = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(7200), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    if (bind(ls, (void *)&a, sizeof a) || listen(ls, 8)) { perror("bind"); return 1; }
    printf("[login] %d user, giới hạn=%s, hash giả=%s\n", nu, lim ? "bật" : "tắt", dum ? "bật" : "tắt"); fflush(stdout);
    int fd = accept(ls, NULL, NULL); FILE *in = fdopen(fd, "r");
    char line[256]; int nl = 0, ok_n = 0, fail_n = 0, lock_n = 0;
    while (nl++ < maxl && fgets(line, sizeof line, in)) {
        char name[32], pw[128]; const char *r = "FAIL";
        if (sscanf(line, "LOGIN %31s %127s", name, pw) == 2) {
            struct user *u = NULL;
            for (int i = 0; i < nu; i++) if (!strcmp(U[i].name, name)) u = &U[i];
            time_t now = time(NULL);
            if (u && lim && now < u->until) r = "LOCKED";                 /* không tốn argon2 khi đang khoá */
            else if (u) {
                if (argon2id_verify(u->hash, pw, strlen(pw)) == ARGON2_OK) { r = "OK"; u->fails = 0; }
                else if (lim && ++u->fails >= 5) {
                    int sh = u->fails - 5; long d = sh > 8 ? 300 : 1L << sh; if (d > 300) d = 300;
                    u->until = now + d;
                }
            } else if (dum) argon2id_verify(dummy, pw, strlen(pw));     /* tốn công như user thật */
        }
        if (!strcmp(r, "OK")) ok_n++; else if (!strcmp(r, "FAIL")) fail_n++; else lock_n++;
        dprintf(fd, "%s\n", r);
    }
    printf("[login] OK=%d FAIL=%d LOCKED=%d\n", ok_n, fail_n, lock_n);
    return 0;
}
