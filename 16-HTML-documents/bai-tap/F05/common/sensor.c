// sensor: giả một cảm biến gửi frame số đo tới gw mỗi chu kỳ.
// Build: gcc -O2 -o sensor sensor.c   Chạy: ./sensor <ip gw> <dev> <số frame> [chu kỳ ms]
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "dùng: %s ip dev n [ms]\n", argv[0]); return 1; }
    int dev = atoi(argv[2]), n = atoi(argv[3]), ms = argc > 4 ? atoi(argv[4]) : 1000;
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(5000) };
    inet_pton(AF_INET, argv[1], &a.sin_addr);
    for (uint32_t seq = 1; seq <= (uint32_t)n; seq++) {
        uint8_t f[18];
        uint16_t m = htons(0x7E1D), d = htons(dev), l = htons(6);
        uint32_t sq = htonl(seq), v = htonl(1000 + seq);
        int16_t t = htons((int16_t)(2500 + seq % 50));
        memcpy(f, &m, 2); memcpy(f + 2, &d, 2); memcpy(f + 4, &sq, 4);
        f[8] = 1; f[9] = 0; memcpy(f + 10, &l, 2); memcpy(f + 12, &t, 2); memcpy(f + 14, &v, 4);
        sendto(s, f, sizeof f, 0, (struct sockaddr *)&a, sizeof a);
        if (seq < (uint32_t)n) usleep(ms * 1000);
    }
    return 0;
}
