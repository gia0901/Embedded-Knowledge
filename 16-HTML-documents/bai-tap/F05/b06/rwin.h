// rwin: cửa sổ chống phát lại 64 frame, kiểu IPsec ESP (RFC 4303) và DTLS (RFC 6347).
// top = seq lớn nhất đã nhận; bit i của bits = đã nhận frame (top - i).
// Dùng: rwin_check() TRƯỚC, frame_open() (kiểm tag), rồi mới rwin_update(). Không cập nhật cửa sổ
// bằng frame chưa xác thực: kẻ tấn công gửi seq = 4 tỉ sẽ đẩy cửa sổ đi và làm rơi mọi frame thật.
#pragma once
#include <stdint.h>
#define RWIN_SIZE 64
struct rwin { uint32_t top; uint64_t bits; };
enum { RWIN_OK = 0, RWIN_DUP = -1, RWIN_OLD = -2 };
static inline int rwin_check(const struct rwin *w, uint32_t seq)
{
    if (seq == 0) return RWIN_OLD;                       // seq bắt đầu từ 1
    if (seq > w->top) return RWIN_OK;                    // mới hơn mọi frame đã thấy
    uint32_t off = w->top - seq;
    if (off >= RWIN_SIZE) return RWIN_OLD;               // rơi ra ngoài cửa sổ
    return (w->bits >> off) & 1 ? RWIN_DUP : RWIN_OK;    // trong cửa sổ: đã thấy chưa?
}
static inline void rwin_update(struct rwin *w, uint32_t seq)
{
    if (seq > w->top) {
        uint32_t sh = seq - w->top;
        w->bits = sh >= RWIN_SIZE ? 1 : (w->bits << sh) | 1;
        w->top = seq;
    } else w->bits |= 1ULL << (w->top - seq);
}
