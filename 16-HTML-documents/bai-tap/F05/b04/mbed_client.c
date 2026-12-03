/* Lab 4.5: cùng client TLS, viết bằng mbedTLS 2.28 (thư viện hay dùng trên MCU, RTOS, Embedded Linux nhỏ).
 * Build: gcc -O2 -Wall -o mbed_client mbed_client.c -lmbedtls -lmbedx509 -lmbedcrypto
 * Chạy:  ./mbed_client -a 10.0.1.1 -n gw.lab -C pki/root.crt [-s "dòng gửi"] [-N số_lần_bắt_tay] [-D]
 * -D: bật TCP_NODELAY (tắt Nagle) trên socket, xem Lab 4.5
 * mbedTLS 2.28 LTS chỉ có TLS 1.2; TLS 1.3 có từ mbedTLS 3.x.
 */
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

static void die(const char *what, int rc)
{
    char e[128];
    mbedtls_strerror(rc, e, sizeof e);
    fprintf(stderr, "%s: -0x%04x %s\n", what, -rc, e);
    exit(1);
}

int main(int argc, char **argv)
{
    const char *ip = "10.0.1.1", *port = "8443", *name = "gw.lab", *ca = "pki/root.crt", *msg = "STATUS";
    int n = 1, nodelay = 0, o, rc;
    while ((o = getopt(argc, argv, "a:p:n:C:s:N:D")) != -1) switch (o) {
        case 'a': ip = optarg; break;   case 'p': port = optarg; break;
        case 'n': name = optarg; break; case 'C': ca = optarg; break;
        case 's': msg = optarg; break;  case 'N': n = atoi(optarg); break;
        case 'D': nodelay = 1; break;
        default: return 2; }

    mbedtls_entropy_context entropy;     /* trên MCU: phải nối TRNG phần cứng vào đây */
    mbedtls_ctr_drbg_context drbg;
    mbedtls_x509_crt cacert;
    mbedtls_ssl_config conf;
    mbedtls_entropy_init(&entropy); mbedtls_ctr_drbg_init(&drbg);
    mbedtls_x509_crt_init(&cacert); mbedtls_ssl_config_init(&conf);
    if ((rc = mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy, (const unsigned char *)"gw-client", 9)))
        die("drbg_seed", rc);
    if ((rc = mbedtls_x509_crt_parse_file(&cacert, ca))) die("parse CA", rc);       /* chỉ tin root của mình */
    if ((rc = mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
                                          MBEDTLS_SSL_PRESET_DEFAULT))) die("config", rc);
    mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_REQUIRED);                  /* bắt buộc kiểm */
    mbedtls_ssl_conf_ca_chain(&conf, &cacert, NULL);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &drbg);
    mbedtls_ssl_conf_min_version(&conf, MBEDTLS_SSL_MAJOR_VERSION_3, MBEDTLS_SSL_MINOR_VERSION_3); /* >= TLS 1.2 */

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < n; i++) {
        mbedtls_net_context fd; mbedtls_ssl_context ssl;
        mbedtls_net_init(&fd); mbedtls_ssl_init(&ssl);
        if ((rc = mbedtls_ssl_setup(&ssl, &conf))) die("ssl_setup", rc);
        if ((rc = mbedtls_ssl_set_hostname(&ssl, name))) die("set_hostname", rc);   /* SNI VÀ kiểm tên */
        if ((rc = mbedtls_net_connect(&fd, ip, port, MBEDTLS_NET_PROTO_TCP))) die("connect", rc);
        if (nodelay) {                    /* handshake gồm nhiều record nhỏ: Nagle + delayed ACK làm chậm */
            int one = 1;
            setsockopt(fd.fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
        }
        mbedtls_ssl_set_bio(&ssl, &fd, mbedtls_net_send, mbedtls_net_recv, NULL);
        while ((rc = mbedtls_ssl_handshake(&ssl)) != 0) {
            if (rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
            uint32_t flags = mbedtls_ssl_get_verify_result(&ssl);
            if (flags) {
                char vb[256];
                mbedtls_x509_crt_verify_info(vb, sizeof vb, "  ", flags);
                fprintf(stderr, "kiểm chứng chỉ thất bại:\n%s", vb);
            }
            die("handshake", rc);                                                   /* fail secure */
        }
        if (n == 1) {
            printf("%s %s, verify: %s\n", mbedtls_ssl_get_version(&ssl), mbedtls_ssl_get_ciphersuite(&ssl),
                   mbedtls_ssl_get_verify_result(&ssl) == 0 ? "ok" : "LỖI");
            char line[512]; unsigned char buf[512];
            int len = snprintf(line, sizeof line, "%s\n", msg);
            mbedtls_ssl_write(&ssl, (unsigned char *)line, len);
            int r = mbedtls_ssl_read(&ssl, buf, sizeof buf - 1);
            if (r > 0) { buf[r] = 0; printf("server trả: %s", buf); }
        }
        mbedtls_ssl_close_notify(&ssl);
        mbedtls_net_free(&fd); mbedtls_ssl_free(&ssl);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    if (n > 1)
        printf("mbedtls: %d lần bắt tay, trung bình %.2f ms\n", n,
               ((t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6) / n);
    mbedtls_ssl_config_free(&conf); mbedtls_x509_crt_free(&cacert);
    mbedtls_ctr_drbg_free(&drbg); mbedtls_entropy_free(&entropy);
    return 0;
}
