// Lab 7.2: hai lỗi số nguyên trong code đọc gói: chỉ số có dấu, và phép nhân tràn khi tính kích thước.
// Build: xem integer.sh. Chạy: ./int7 reg <chỉ số>   |   ./int7 batch <count> <size>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NREG 8
static int32_t regs[NREG] = {10, 11, 12, 13, 14, 15, 16, 17};   // thanh ghi cấu hình đọc qua mạng
static int32_t secret_pin = 4242;                                 // nằm ngay cạnh trong bộ nhớ (ví dụ)

// Lệnh READ_REG: chỉ số đến từ gói, dạng int16 trong giao thức.
int read_reg(int16_t idx, int32_t *out)
{
#ifdef FIXED
    if (idx < 0 || idx >= NREG) return -1;       // kiểm cả hai phía; tốt hơn: dùng kiểu không dấu ngay từ giao thức
#else
    if (idx >= NREG) return -1;                  // LỖI: quên idx âm
#endif
    *out = regs[idx];
    return 0;
}

// Lệnh BATCH: gói khai count bản ghi, mỗi bản ghi size byte; cấp bộ đệm để chứa.
void *alloc_batch(uint16_t count, uint16_t size)
{
#ifdef FIXED
    size_t total;
    if (__builtin_mul_overflow((size_t)count, (size_t)size, &total) || total > 64 * 1024) return NULL;  // có trần
#else
    int total = count * size;                    // LỖI: uint16 * uint16 được nâng lên int, tràn có dấu là UB
    if (total > 64 * 1024) return NULL;          // tràn ra số âm thì lọt qua kiểm này
#endif
    printf("  cấp %lld byte\n", (long long)total);
    return malloc(total);
}

int main(int argc, char **argv)
{
    (void)secret_pin;
    if (argc == 3 && !strcmp(argv[1], "reg")) {
        int32_t v;
        int16_t idx = (int16_t)atoi(argv[2]);
        if (read_reg(idx, &v)) printf("  reg[%d]: từ chối\n", idx);
        else printf("  reg[%d] = %d\n", idx, v);
    } else if (argc == 4 && !strcmp(argv[1], "batch")) {
        void *p = alloc_batch((uint16_t)atoi(argv[2]), (uint16_t)atoi(argv[3]));
        printf("  %s\n", p ? "cấp được" : "từ chối hoặc malloc thất bại");
        free(p);
    } else return 2;
    return 0;
}
