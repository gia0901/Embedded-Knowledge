// Lab 7.4: gửi nguyên struct ra mạng làm lộ byte đệm (padding) chưa khởi tạo.
// Build: xem leak.sh. Chạy: ./leak7   (gửi qua socketpair, bên nhận in hex)
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

struct status { uint8_t type; uint32_t uptime; uint8_t flags; uint16_t temp; };   // 8 byte dữ liệu, sizeof = 12

static void check_token(void)               // việc trước đó trên cùng vùng stack: đọc token quản trị
{
    volatile char tok[32];
    memcpy((char *)tok, "AUTH 7c1e4a90d2b35f68 user=admin", 32);
}

static void send_status(int fd)
{
#ifdef FIXED
    uint8_t b[8];                            // tự tuần tự hoá: đúng số byte, đúng thứ tự byte mạng
    uint32_t up = 86400; uint16_t t = 2500;
    b[0] = 2; b[1] = up >> 24; b[2] = up >> 16; b[3] = up >> 8; b[4] = up;
    b[5] = 0x80; b[6] = t >> 8; b[7] = t;
    write(fd, b, sizeof b);
#else
    struct status st;                        // LỖI: không khởi tạo; gán từng trường để lại byte đệm cũ
    st.type = 2; st.uptime = 86400; st.flags = 0x80; st.temp = 2500;
    write(fd, &st, sizeof st);
#endif
}

int main(void)
{
    int sv[2];
    socketpair(AF_UNIX, SOCK_DGRAM, 0, sv);
    check_token();
    send_status(sv[0]);
    unsigned char buf[64];
    ssize_t n = read(sv[1], buf, sizeof buf);
    printf("nhận %zd byte:", n);
    for (ssize_t i = 0; i < n; i++) printf(" %02x", buf[i]);
    printf("\n  dạng chữ: ");
    for (ssize_t i = 0; i < n; i++) putchar(buf[i] >= 32 && buf[i] < 127 ? buf[i] : '.');
    putchar('\n');
    return 0;
}
