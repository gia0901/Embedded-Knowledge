// Lab 9.x: cấu hình mà gw nhận từ máy quản trị, dạng "GWC" ver=2 rồi chuỗi TLV (type 1 byte, len 1 byte, value).
#pragma once
#include <stddef.h>
#include <stdint.h>
#define MAXPORTS 8
struct cfg {
    char host[64];
    int admin;                  // đã có TLV AUTH đúng token
    int nports;
    uint16_t ports[MAXPORTS];   // để cuối struct: ghi tràn đi thẳng ra ngoài đối tượng
};
int cfg_parse(const uint8_t *p, size_t n, struct cfg *c);
extern uint8_t keystore[16];    // khoá phiên, nhận qua TLV KEY khi đã AUTH
