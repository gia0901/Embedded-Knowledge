// Lab 9.1-9.5: parser cấu hình TLV của gw. Ba lỗi cố ý; -DFIX=1, 2, 3 sửa dần từng lỗi.
#include <string.h>
#include "tlv9.h"
#ifndef FIX
#define FIX 0
#endif
enum { T_HOST = 0x01, T_PORTS = 0x02, T_AUTH = 0x10, T_KEY = 0x7e };
uint8_t keystore[16];

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

int cfg_parse(const uint8_t *p, size_t n, struct cfg *c)
{
    memset(c, 0, sizeof *c);
    if (n < 4 || memcmp(p, "GWC", 3) != 0 || p[3] != 2) return -1;
    size_t off = 4;
    while (off + 2 <= n) {
        uint8_t t = p[off], len = p[off + 1];
        const uint8_t *v = p + off + 2;
#if FIX >= 1
        if (len > n - off - 2) return -1;                 // lỗi 1: value không được vượt phần đã nhận
#endif
        switch (t) {
        case T_HOST:
            if (len == 0 || len >= sizeof c->host) return -1;
            memcpy(c->host, v, len);
            c->host[len] = 0;
            break;
        case T_PORTS:
            if (len % 2 || len / 2 > MAXPORTS) return -1;
#if FIX >= 2
            if (c->nports + len / 2 > MAXPORTS) return -1; // lỗi 2: nhiều TLV PORTS cộng dồn
#endif
            for (int i = 0; i < len / 2; i++) c->ports[c->nports++] = rd16(v + 2 * i);
            break;
        case T_AUTH:
            if (len == 8 && memcmp(v, "op-admin", 8) == 0) c->admin = 1;
            break;
        case T_KEY:
            if (!c->admin) return -1;
#if FIX >= 3
            if (len != sizeof keystore) return -1;        // lỗi 3: phải đúng 16 byte
#else
            if (len < 16) return -1;                      //        bản gốc kiểm ngược chiều
#endif
            memcpy(keystore, v, len);
            break;
        default:                                          // type lạ: bỏ qua để tương thích bản sau
            break;
        }
        off += 2 + (size_t)len;
    }
    return off == n ? 0 : -1;
}
