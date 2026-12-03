// Lab 6.2: cảm biến gửi N frame AEAD, giả lập mạng xấu: đảo thứ tự trong từng nhóm 8 frame và lặp 5% frame.
// (Lab không có netem nên đảo và lặp ngay ở bên gửi; trên mạng thật, Wi-Fi, LTE, ECMP làm việc này.)
// Build: gcc -O2 -Wall -o tx6 tx6.c ../b01/frame_aead.c -I../b01 -lcrypto
// Chạy:  ./tx6 <ip> <dev> <N> <file khoá hex> [seed]
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "frame_aead.h"

int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "dùng: %s ip dev N keyfile [seed]\n", argv[0]); return 2; }
    int dev = atoi(argv[2]), n = atoi(argv[3]);
    srand(argc > 5 ? atoi(argv[5]) : 1);                 // rand() chỉ để giả lập mạng, không dùng cho khoá
    uint8_t key[32]; char hex[65] = "";
    FILE *kf = fopen(argv[4], "r");
    if (!kf || fscanf(kf, "%64s", hex) != 1) return 1;
    fclose(kf);
    for (int i = 0; i < 32; i++) sscanf(hex + 2 * i, "%2hhx", &key[i]);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(5000)};
    inet_pton(AF_INET, argv[1], &a.sin_addr);
    uint32_t order[8]; int sent = 0, dups = 0, late = 0;
    for (int base = 1; base <= n; base += 8) {
        int k = base + 8 > n + 1 ? n + 1 - base : 8;
        for (int i = 0; i < k; i++) order[i] = base + i;
        for (int i = k - 1; i > 0; i--) { int j = rand() % (i + 1); uint32_t t = order[i]; order[i] = order[j]; order[j] = t; }
        for (int i = 0; i < k; i++) {
            if (i && order[i] < order[i - 1]) late++;
            uint8_t f[18 + TAG];
            uint16_t m = htons(0x7E1D), d = htons(dev), l = htons(6);
            uint32_t sq = htonl(order[i]), v = htonl(1000 + order[i]);
            int16_t t = htons(2500);
            memcpy(f, &m, 2); memcpy(f + 2, &d, 2); memcpy(f + 4, &sq, 4);
            f[8] = 1; f[9] = 0x80; memcpy(f + 10, &l, 2); memcpy(f + 12, &t, 2); memcpy(f + 14, &v, 4);
            frame_seal(key, f, 6);
            sendto(s, f, sizeof f, 0, (void *)&a, sizeof a); sent++;
            if (rand() % 100 < 5) { sendto(s, f, sizeof f, 0, (void *)&a, sizeof a); sent++; dups++; }
            usleep(2000);
        }
    }
    printf("[tx6] %d frame khác nhau, gửi %d gói (lặp %d, tới sau một frame mới hơn %d)\n", n, sent, dups, late);
    return 0;
}
