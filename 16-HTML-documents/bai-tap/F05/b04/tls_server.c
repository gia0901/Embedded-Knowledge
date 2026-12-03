/* Lab 4.4: TLS server bằng OpenSSL cho gw, tuỳ chọn mTLS và phân quyền theo danh tính trong chứng chỉ.
 * Build: gcc -O2 -Wall -o tls_server tls_server.c -lssl -lcrypto
 * Chạy:  ./tls_server -c pki/gw.crt -k pki/gw.key -K pki/fleet.crt [-C pki/root.crt (bật mTLS)] [-N số kết nối] [-p 8443]
 * Mỗi kết nối: bắt tay, (mTLS) lấy CN đã kiểm của client, đọc một dòng, trả một dòng.
 * Quyền: CN dạng dev-NNN chỉ được READING/STATUS; "ADMIN ..." chỉ cho CN = ops-console.
 */
#include <arpa/inet.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <regex.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int add_chain_file(SSL_CTX *ctx, const char *path)  /* thêm intermediate gửi kèm */
{
    FILE *f = fopen(path, "r");
    X509 *x = f ? PEM_read_X509(f, NULL, NULL, NULL) : NULL;
    if (f) fclose(f);
    return x ? SSL_CTX_add0_chain_cert(ctx, x) : 0;
}

static void peer_cn(SSL *ssl, char *cn, size_t n)
{
    cn[0] = 0;
    X509 *pc = SSL_get0_peer_certificate(ssl);          /* chỉ có khi client gửi VÀ đã kiểm qua */
    if (pc) X509_NAME_get_text_by_NID(X509_get_subject_name(pc), NID_commonName, cn, n);
}

static const char *authorize(const char *cn, const char *cmd, int mtls)
{
    if (!mtls) return strncmp(cmd, "ADMIN", 5) ? NULL : "cần mTLS";
    regex_t re; regcomp(&re, "^dev-[0-9]{3}$", REG_EXTENDED | REG_NOSUB);
    int is_dev = regexec(&re, cn, 0, NULL, 0) == 0; regfree(&re);
    if (!strncmp(cmd, "ADMIN", 5)) return strcmp(cn, "ops-console") ? "ADMIN chỉ cho ops-console" : NULL;
    if (!strncmp(cmd, "READING", 7) || !strncmp(cmd, "STATUS", 6)) return is_dev || !strcmp(cn, "ops-console") ? NULL : "CN lạ";
    return "lệnh không hỗ trợ";
}

int main(int argc, char **argv)
{
    const char *cert = "pki/gw.crt", *key = "pki/gw.key", *chain = "pki/fleet.crt", *ca = NULL;
    int port = 8443, nconn = 1000000, o;
    while ((o = getopt(argc, argv, "c:k:K:C:p:N:")) != -1) switch (o) {
        case 'c': cert = optarg; break;  case 'k': key = optarg; break;
        case 'K': chain = optarg; break; case 'C': ca = optarg; break;
        case 'p': port = atoi(optarg); break; case 'N': nconn = atoi(optarg); break;
        default: return 2; }
    signal(SIGPIPE, SIG_IGN);                            /* client đóng ngang không giết server */

    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    if (SSL_CTX_use_certificate_file(ctx, cert, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_use_PrivateKey_file(ctx, key, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(ctx) != 1 ||
        (chain && add_chain_file(ctx, chain) != 1)) {
        ERR_print_errors_fp(stderr); return 1; }
    if (ca) {                                             /* mTLS: bắt buộc client có chứng chỉ do CA này ký */
        SSL_CTX_load_verify_locations(ctx, ca, NULL);
        SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL);
        SSL_CTX_set_verify_depth(ctx, 2);
        X509_VERIFY_PARAM_set_purpose(SSL_CTX_get0_param(ctx), X509_PURPOSE_SSL_CLIENT); /* EKU clientAuth */
    }

    int ls = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(port)};
    if (bind(ls, (void *)&a, sizeof a) < 0 || listen(ls, 16) < 0) { perror("bind"); return 1; }
    printf("[gw] TLS :%d %s\n", port, ca ? "mTLS bắt buộc" : "chỉ xác thực server"); fflush(stdout);

    for (int i = 0; i < nconn; i++) {
        struct sockaddr_in pa; socklen_t pl = sizeof pa;
        int fd = accept(ls, (void *)&pa, &pl);
        if (fd < 0) continue;
        struct timeval tv = {5, 0};                       /* client chậm không giữ server mãi */
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, fd);
        if (SSL_accept(ssl) != 1) {
            unsigned long e = ERR_peek_last_error();
            printf("[gw] %s: bắt tay thất bại: %s\n", inet_ntoa(pa.sin_addr), ERR_reason_error_string(e));
            ERR_clear_error();
        } else {
            char cn[128], line[512] = "";
            peer_cn(ssl, cn, sizeof cn);
            int r = SSL_read(ssl, line, sizeof line - 1);
            line[r > 0 ? r : 0] = 0; line[strcspn(line, "\r\n")] = 0;
            const char *deny = authorize(cn, line, ca != NULL);
            printf("[gw] %s %s cn=%s \"%s\" -> %s\n", inet_ntoa(pa.sin_addr), SSL_get_version(ssl),
                   cn[0] ? cn : "-", line, deny ? deny : "cho phép");
            char out[600];
            snprintf(out, sizeof out, deny ? "DENIED %s\n" : "OK %s\n", deny ? deny : line);
            SSL_write(ssl, out, strlen(out));
            SSL_shutdown(ssl);
        }
        fflush(stdout);
        SSL_free(ssl); close(fd);
    }
    SSL_CTX_free(ctx);
    return 0;
}
