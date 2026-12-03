// Lab 8.4: đo chi phí của hardening trên một vòng parse frame điển hình (memcpy vào bộ đệm cục bộ, cộng dồn).
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

__attribute__((noinline)) static uint32_t parse(const uint8_t *pkt, size_t n)
{
    uint8_t local[64];
    uint16_t len = (uint16_t)(pkt[10] << 8 | pkt[11]);
    if (len > n - 12 || len > sizeof local) return 0;
    memcpy(local, pkt + 12, len);
    uint32_t s = 0;
    for (size_t i = 0; i < len; i++) s = s * 31 + local[i];
    return s;
}

int main(void)
{
    uint8_t pkt[12 + 32] = {0x7e, 0x1d, 0, 7, 0, 0, 0, 1, 1, 0x80, 0, 32};
    for (int i = 0; i < 32; i++) pkt[12 + i] = (uint8_t)i;
    struct timespec a, b;
    uint32_t acc = 0;
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < 20000000; i++) { pkt[12] = (uint8_t)i; acc += parse(pkt, sizeof pkt); }
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("%.2f ns/frame (acc=%u)\n", ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec)) / 2e7, acc);
    return 0;
}
