// frame_aead: bọc frame của gw bằng AES-256-GCM (OpenSSL EVP).
// Frame có bảo vệ: header 12 byte (rõ, làm AAD) | payload mã hoá (len byte) | tag 16 byte
// Nonce 12 byte = dev(2) | seq(4) | 6 byte 0. Mỗi thiết bị một khoá, nên nonce không lặp miễn là seq
// không bao giờ lặp: thiết bị phải lưu seq qua reboot (xem bài). AEAD không chống phát lại: đó là bài 6.
#pragma once
#include <stddef.h>
#include <stdint.h>
#define HDR 12
#define TAG 16
// Mã hoá payload tại buf+HDR tại chỗ, ghi tag vào buf+HDR+len. Trả 0 nếu thành công.
int frame_seal(const uint8_t key[32], uint8_t *buf, size_t len);
// Kiểm tag và giải mã tại chỗ. n = tổng số byte nhận được. Trả độ dài payload, hoặc -1 nếu từ chối.
int frame_open(const uint8_t key[32], uint8_t *buf, size_t n);
