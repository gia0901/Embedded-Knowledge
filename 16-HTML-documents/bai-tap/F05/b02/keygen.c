// keygen: gw sinh khoá frame lúc khởi động rồi bọc một frame bằng khoá đó (frame_aead.c của Bài 1).
// Build: gcc -O2 -Wall -I../b01 -o keygen keygen.c ../b01/frame_aead.c -lcrypto
// Chạy: ./keygen weak|strong frame.bin
#include "frame_aead.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <time.h>

static void key_weak(uint8_t key[32]) {        // SAI: rand() không phải CSPRNG, hạt giống là thời gian
    srand((unsigned)time(NULL));
    for (int i = 0; i < 32; i++) key[i] = rand() & 0xff;
}
static int key_strong(uint8_t key[32]) {       // ĐÚNG: getrandom() lấy từ CSPRNG của kernel
    return getrandom(key, 32, 0) == 32 ? 0 : -1;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "dùng: %s weak|strong frame.bin\n", argv[0]); return 1; }
    uint8_t key[32], f[64];
    if (!strcmp(argv[1], "weak")) key_weak(key); else if (key_strong(key)) return 1;
    const char *pl = "temp=25.01";
    uint16_t m = htons(0x7E1D), d = htons(7), l = htons(strlen(pl)); uint32_t s = htonl(1);
    memcpy(f, &m, 2); memcpy(f + 2, &d, 2); memcpy(f + 4, &s, 4); f[8] = 1; f[9] = 0x80; memcpy(f + 10, &l, 2);
    memcpy(f + HDR, pl, strlen(pl));
    frame_seal(key, f, strlen(pl));
    FILE *o = fopen(argv[2], "wb"); fwrite(f, 1, HDR + strlen(pl) + TAG, o); fclose(o);
    printf("khoá %s sinh lúc %ld: %02x%02x%02x%02x...  đã ghi %s\n", argv[1], (long)time(NULL), key[0], key[1], key[2], key[3], argv[2]);
    return 0;
}
