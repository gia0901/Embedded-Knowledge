// Lab 8.2: cùng một lỗi tràn bộ đệm trên stack, xem FORTIFY và stack canary biến nó thành abort sạch.
// Build: xem mitigations.sh. Chạy: ./smash8 <memcpy|loop> <số byte gửi>
// (Lỗi cố ý: tên thiết bị trong gói được chép vào mảng 16 byte mà không kiểm độ dài.)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

__attribute__((noinline)) static void set_name_memcpy(const char *pkt, size_t n)
{
    char name[16];
    memcpy(name, pkt, n);                              // LỖI: n từ gói, không kiểm với sizeof name
    printf("  tên = %.16s\n", name);
}

__attribute__((noinline)) static void set_name_loop(const char *pkt, size_t n)
{
    volatile char name[16];
    for (size_t i = 0; i < n; i++) name[i] = pkt[i];   // cùng lỗi, viết bằng vòng lặp: FORTIFY không thấy
    printf("  tên = %.16s\n", (const char *)name);
}

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    setvbuf(stdout, NULL, _IONBF, 0);                  // in ngay, để thấy dòng nào chạy tới trước khi chết
    size_t n = strtoul(argv[2], NULL, 10);
    char *pkt = malloc(n + 1);
    memset(pkt, 'A', n); pkt[n] = 0;
    if (!strcmp(argv[1], "memcpy")) set_name_memcpy(pkt, n); else set_name_loop(pkt, n);
    printf("  hàm trả về bình thường, chương trình chạy tiếp\n");
    free(pkt);
    return 0;
}
