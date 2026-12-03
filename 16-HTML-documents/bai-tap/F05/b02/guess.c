// guess: kẻ tấn công có một frame bắt được và biết gw khởi động trong vòng `giây` giây gần đây.
// Thử mọi hạt giống thời gian, dựng lại khoá như key_weak(), thử mở frame.
// Build: gcc -O2 -Wall -I../b01 -o guess guess.c ../b01/frame_aead.c -lcrypto
// Chạy: ./guess frame.bin [giây=3600]
#include "frame_aead.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv) {
    uint8_t f[64], g[64], key[32];
    FILE *in = fopen(argv[1], "rb"); size_t n = fread(f, 1, sizeof f, in); fclose(in);
    long win = argc > 2 ? atol(argv[2]) : 3600, now = time(NULL);
    struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a);
    for (long t = now; t > now - win; t--) {
        srand((unsigned)t);
        for (int i = 0; i < 32; i++) key[i] = rand() & 0xff;
        memcpy(g, f, n);
        int r = frame_open(key, g, n);
        if (r >= 0) {
            clock_gettime(CLOCK_MONOTONIC, &b);
            printf("TÌM THẤY sau %ld lần thử, %.1f ms: hạt giống %ld, khoá %02x%02x%02x%02x..., bản rõ \"%.*s\"\n",
                   now - t + 1, (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6, t,
                   key[0], key[1], key[2], key[3], r, (char *)g + HDR);
            return 0;
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("không tìm thấy trong %ld hạt giống (%.1f ms)\n", win, (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6);
    return 1;
}
