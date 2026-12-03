/* Lab 4.2: TLS client bằng OpenSSL, viết đúng: trust store riêng, kiểm chuỗi, kiểm TÊN, SNI, TLS >= 1.2.
 * Build: gcc -O2 -Wall -o tls_client tls_client.c -lssl -lcrypto
 * Chạy:  ./tls_client -a 10.0.1.1 -n gw.lab -C pki/root.crt [-c cert -k key -K chain] [-m ok|nohost|noverify]
 *        [-s "dòng gửi"] [-N số_lần_bắt_tay] [-V 1.2 (giới hạn TLS 1.2)]
 * Biến môi trường SSLKEYLOGFILE=file: ghi khoá phiên cho Wireshark (CHỈ dùng khi debug, Lab 4.1)
 * -m nohost  : LỖI CỐ Ý, kiểm chuỗi nhưng quên kiểm tên (để xem MITM ở Lab 4.3)
 * -m noverify: LỖI CỐ Ý, không kiểm gì (SSL_VERIFY_NONE)
 */
#include <arpa/inet.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static int add_chain_file(SSL_CTX *ctx, const char *path)  /* thêm intermediate gửi kèm */
{
    FILE *f = fopen(path, "r");
    X509 *x = f ? PEM_read_X509(f, NULL, NULL, NULL) : NULL;
    if (f) fclose(f);
    return x ? SSL_CTX_add0_chain_cert(ctx, x) : 0;
}

static FILE *keylog;
static void keylog_cb(const SSL *ssl, const char *line)
{
    (void)ssl;
    fprintf(keylog, "%s\n", line);
    fflush(keylog);
}

static int tcp_connect(const char *ip, int port)
{
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(port)};
    if (inet_pton(AF_INET, ip, &a.sin_addr) != 1) return -1;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct timeval tv = {5, 0};                      /* không treo mãi nếu server im lặng */
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    if (connect(fd, (void *)&a, sizeof a) < 0) { perror("connect"); close(fd); return -1; }
    return fd;
}

int main(int argc, char **argv)
{
    const char *ip = "10.0.1.1", *name = "gw.lab", *ca = "pki/root.crt", *mode = "ok";
    const char *cert = NULL, *key = NULL, *chain = NULL, *msg = "STATUS";
    int port = 8443, n = 1, max12 = 0, o;
    while ((o = getopt(argc, argv, "a:p:n:C:c:k:K:m:s:N:V:")) != -1) switch (o) {
        case 'a': ip = optarg; break;      case 'p': port = atoi(optarg); break;
        case 'n': name = optarg; break;    case 'C': ca = optarg; break;
        case 'c': cert = optarg; break;    case 'k': key = optarg; break;
        case 'K': chain = optarg; break;   case 'm': mode = optarg; break;
        case 's': msg = optarg; break;     case 'N': n = atoi(optarg); break;
        case 'V': max12 = !strcmp(optarg, "1.2"); break;
        default: return 2; }

    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);                 /* 1. không SSLv3, TLS 1.0/1.1 */
    if (max12) SSL_CTX_set_max_proto_version(ctx, TLS1_2_VERSION);
    if (getenv("SSLKEYLOGFILE") && (keylog = fopen(getenv("SSLKEYLOGFILE"), "a"))) {
        fprintf(stderr, "CẢNH BÁO: đang ghi khoá phiên ra %s\n", getenv("SSLKEYLOGFILE"));
        SSL_CTX_set_keylog_callback(ctx, keylog_cb);
    }
    if (SSL_CTX_load_verify_locations(ctx, ca, NULL) != 1) {            /* 2. chỉ tin root của mình */
        ERR_print_errors_fp(stderr); return 1; }
    SSL_CTX_set_verify(ctx, strcmp(mode, "noverify") ? SSL_VERIFY_PEER : SSL_VERIFY_NONE, NULL); /* 3. */
    if (cert && (SSL_CTX_use_certificate_file(ctx, cert, SSL_FILETYPE_PEM) != 1 ||
                 SSL_CTX_use_PrivateKey_file(ctx, key, SSL_FILETYPE_PEM) != 1 ||
                 (chain && add_chain_file(ctx, chain) != 1))) {
        ERR_print_errors_fp(stderr); return 1; }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int rc = 0;
    for (int i = 0; i < n; i++) {
        int fd = tcp_connect(ip, port);
        if (fd < 0) return 1;
        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, fd);
        SSL_set_tlsext_host_name(ssl, name);                            /* 4. SNI */
        if (strcmp(mode, "ok") == 0)
            SSL_set1_host(ssl, name);                                   /* 5. KIỂM TÊN: hay bị quên nhất */
        if (SSL_connect(ssl) != 1) {
            long v = SSL_get_verify_result(ssl);
            fprintf(stderr, "bắt tay thất bại: %s\n",
                    v != X509_V_OK ? X509_verify_cert_error_string(v) : "xem lỗi OpenSSL");
            ERR_print_errors_fp(stderr);
            rc = 1; SSL_free(ssl); close(fd); break;                  /* fail secure: không gửi gì */
        }
        if (n == 1) {
            X509 *pc = SSL_get1_peer_certificate(ssl);
            char sub[256] = "";
            if (pc) X509_NAME_oneline(X509_get_subject_name(pc), sub, sizeof sub);
            printf("%s %s, server: %s, verify: %s\n", SSL_get_version(ssl),
                   SSL_get_cipher_name(ssl), sub, X509_verify_cert_error_string(SSL_get_verify_result(ssl)));
            X509_free(pc);
            char line[512], buf[512];
            snprintf(line, sizeof line, "%s\n", msg);
            SSL_write(ssl, line, strlen(line));
            int r = SSL_read(ssl, buf, sizeof buf - 1);                 /* 6. kiểm giá trị trả về */
            if (r > 0) { buf[r] = 0; printf("server trả: %s", buf); }
            else {                                                      /* TLS 1.3: server từ chối cert SAU khi client xong bắt tay */
                unsigned long e = ERR_get_error();
                printf("không có trả lời: %s\n", e ? ERR_reason_error_string(e) : "kết nối đóng");
            }
        }
        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(fd);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    if (n > 1 && rc == 0)
        printf("openssl: %d lần bắt tay, trung bình %.2f ms\n", n,
               ((t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6) / n);
    SSL_CTX_free(ctx);
    return rc;
}
