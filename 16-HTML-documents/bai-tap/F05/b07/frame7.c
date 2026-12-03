// Lab 7.1: bộ xử lý frame PING của gw. Lệnh PING trả lại (echo) đúng payload nhận được.
// Bản lỗi tin trường len trong header; bản sửa kiểm len với số byte thật sự nhận.
// Build: xem overread.sh. Chạy: ./frame7 <file frame>
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HDR 12        // magic(2) dev(2) seq(4) type(1) flags(1) len(2)
#define MAXP 1024

// Trả số byte reply, hoặc -1 nếu frame bị từ chối.
int handle_ping(const uint8_t *pkt, size_t n, uint8_t *reply, size_t cap)
{
    if (n < HDR) return -1;
    uint16_t len; memcpy(&len, pkt + 10, 2); len = ntohs(len);
#ifdef FIXED
    if (len > n - HDR || len > MAXP || HDR + (size_t)len > cap) return -1;   // len phải nằm trong cái đã nhận
#endif
    memcpy(reply, pkt, HDR);
    memcpy(reply + HDR, pkt + HDR, len);       // LỖI (bản gốc): đọc len byte dù chỉ nhận n - HDR byte
    return HDR + len;
}

#ifndef NO_MAIN
int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 1;
    uint8_t *pkt = malloc(2048);                              // như buffer recv() của gw
    size_t n = fread(pkt, 1, 2048, f); fclose(f);
    pkt = realloc(pkt, n);                                     // chỉ giữ đúng n byte, để ASan thấy biên
    uint8_t reply[HDR + MAXP];
    int r = handle_ping(pkt, n, reply, sizeof reply);
    if (r < 0) printf("từ chối frame %zu byte\n", n);
    else printf("nhận %zu byte, trả %d byte\n", n, r);
    free(pkt);
    return 0;
}
#endif
