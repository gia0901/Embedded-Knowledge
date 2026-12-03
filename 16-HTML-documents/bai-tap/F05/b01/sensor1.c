// sensor1: cảm biến gửi frame số đo đã bọc AES-256-GCM (frame_aead.c) tới gw1.
// Build: gcc -O2 -o sensor1 sensor1.c frame_aead.c -lcrypto
// Chạy: ./sensor1 <ip gw> <dev> <số frame> <ms> <file khoá> [seq đầu]
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "frame_aead.h"

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "dùng: %s ip dev n ms keyfile [seq0]\n", argv[0]); return 1; }
    int dev = atoi(argv[2]), n = atoi(argv[3]), ms = atoi(argv[4]);
    uint32_t seq0 = argc > 6 ? strtoul(argv[6], NULL, 10) : 1;   // phải lưu qua reboot, xem Bài 1
    uint8_t key[32]; char hex[65] = "";
    FILE *kf = fopen(argv[5], "r");
    if (!kf || fscanf(kf, "%64s", hex) != 1 || strlen(hex) != 64) { fprintf(stderr, "khoá hỏng\n"); return 1; }
    fclose(kf);
    for (int i = 0; i < 32; i++) sscanf(hex + 2 * i, "%2hhx", &key[i]);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(5000) };
    inet_pton(AF_INET, argv[1], &a.sin_addr);
    for (uint32_t seq = seq0; seq < seq0 + (uint32_t)n; seq++) {
        uint8_t f[18 + TAG];
        uint16_t m = htons(0x7E1D), d = htons(dev), l = htons(6);
        uint32_t sq = htonl(seq), v = htonl(1000 + seq);
        int16_t t = htons((int16_t)(2500 + seq % 50));
        memcpy(f, &m, 2); memcpy(f + 2, &d, 2); memcpy(f + 4, &sq, 4);
        f[8] = 1; f[9] = 0x80; memcpy(f + 10, &l, 2); memcpy(f + 12, &t, 2); memcpy(f + 14, &v, 4);
        frame_seal(key, f, 6);
        sendto(s, f, sizeof f, 0, (struct sockaddr *)&a, sizeof a);
        if (seq + 1 < seq0 + (uint32_t)n) usleep(ms * 1000);
    }
    return 0;
}
