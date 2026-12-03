#include "frame_aead.h"
#include <arpa/inet.h>
#include <openssl/evp.h>
#include <string.h>

static void make_nonce(const uint8_t *hdr, uint8_t nonce[12]) {
    memcpy(nonce, hdr + 2, 6);                 // dev(2) + seq(4), lấy nguyên từ header
    memset(nonce + 6, 0, 6);
}

int frame_seal(const uint8_t key[32], uint8_t *buf, size_t len) {
    uint8_t nonce[12]; int out, ok = 0;
    make_nonce(buf, nonce);
    EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
    if (c && EVP_EncryptInit_ex(c, EVP_aes_256_gcm(), NULL, key, nonce) == 1
          && EVP_EncryptUpdate(c, NULL, &out, buf, HDR) == 1                 // header: AAD, không mã hoá
          && EVP_EncryptUpdate(c, buf + HDR, &out, buf + HDR, len) == 1      // payload: mã hoá tại chỗ
          && EVP_EncryptFinal_ex(c, buf + HDR + len, &out) == 1
          && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_GET_TAG, TAG, buf + HDR + len) == 1)
        ok = 1;
    EVP_CIPHER_CTX_free(c);
    return ok ? 0 : -1;
}

int frame_open(const uint8_t key[32], uint8_t *buf, size_t n) {
    if (n < HDR + TAG) return -1;
    size_t len = n - HDR - TAG;
    uint16_t l; memcpy(&l, buf + 10, 2);
    if (ntohs(l) != len) return -1;            // len trong header phải khớp số byte thật nhận được
    uint8_t nonce[12]; int out, ok = 0;
    make_nonce(buf, nonce);
    EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
    if (c && EVP_DecryptInit_ex(c, EVP_aes_256_gcm(), NULL, key, nonce) == 1
          && EVP_DecryptUpdate(c, NULL, &out, buf, HDR) == 1
          && EVP_DecryptUpdate(c, buf + HDR, &out, buf + HDR, len) == 1
          && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_SET_TAG, TAG, buf + HDR + len) == 1
          && EVP_DecryptFinal_ex(c, buf + HDR + len, &out) == 1)              // so tag: sai thì trả 0
        ok = 1;
    EVP_CIPHER_CTX_free(c);
    if (!ok) { memset(buf + HDR, 0, len); return -1; }   // không để lộ bản rõ khi tag sai
    return (int)len;
}
