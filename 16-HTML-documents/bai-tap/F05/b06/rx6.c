// Lab 6.2: bên nhận frame UDP có AEAD (Bài 1) + chống phát lại, ba chế độ để so.
// Build: gcc -O2 -Wall -o rx6 rx6.c ../b01/frame_aead.c -I../b01 -lcrypto
// Chạy:  ./rx6 <none|strict|window> <file khoá hex> [giây chờ]
// Mỗi lần im lặng đủ "giây chờ" thì in thống kê cộng dồn; lần im lặng thứ hai thì thoát.
//   none  : chỉ AEAD (như gw1 của Bài 1): nhận cả frame phát lại
//   strict: chỉ nhận seq > seq lớn nhất đã thấy: chặn phát lại, nhưng rơi frame thật tới muộn
//   window: cửa sổ 64 frame (rwin.h): chặn phát lại, nhận frame tới muộn
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "frame_aead.h"
#include "rwin.h"

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "dùng: %s none|strict|window keyfile [giây]\n", argv[0]); return 2; }
    const char *mode = argv[1];
    int idle = argc > 3 ? atoi(argv[3]) : 3;
    uint8_t key[32]; char hex[65] = "";
    FILE *kf = fopen(argv[2], "r");
    if (!kf || fscanf(kf, "%64s", hex) != 1 || strlen(hex) != 64) { fprintf(stderr, "khoá hỏng\n"); return 1; }
    fclose(kf);
    for (int i = 0; i < 32; i++) sscanf(hex + 2 * i, "%2hhx", &key[i]);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(5000)};
    if (bind(s, (void *)&a, sizeof a)) { perror("bind"); return 1; }
    struct timeval tv = {idle, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);       // im lặng idle giây thì in thống kê và thoát
    struct rwin w = {0};                                           // gw thật: một cửa sổ cho mỗi dev
    int ok = 0, bad = 0, dup = 0, old = 0, quiet = 0;
    uint8_t buf[2048];
    for (;;) {
        ssize_t n = recv(s, buf, sizeof buf, 0);
        if (n < 0) {
            printf("[rx6 %-6s] %-9s nhận %3d | từ chối: tag sai %d, lặp %3d, cũ %3d\n", mode,
                   quiet ? "+ atk:" : "dev gửi:", ok, bad, dup, old);
            fflush(stdout);
            if (++quiet == 2) break;
            continue;
        }
        if (n < HDR + TAG) { bad++; continue; }
        uint32_t seq; memcpy(&seq, buf + 4, 4); seq = ntohl(seq);
        int r = RWIN_OK;
        if (!strcmp(mode, "strict")) r = seq > w.top ? RWIN_OK : RWIN_OLD;
        else if (!strcmp(mode, "window")) r = rwin_check(&w, seq);
        if (r != RWIN_OK) { r == RWIN_DUP ? dup++ : old++; continue; }   // rẻ: từ chối trước khi giải mã
        if (frame_open(key, buf, n) < 0) { bad++; continue; }           // tag sai: KHÔNG chạm cửa sổ
        if (strcmp(mode, "none")) rwin_update(&w, seq);
        ok++;
    }
    return 0;
}
