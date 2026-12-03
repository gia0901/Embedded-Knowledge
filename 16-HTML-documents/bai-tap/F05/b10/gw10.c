// Bài 10: gw.c thêm ba lớp "ít quyền nhất". Build: xem build.sh. -DFIXED sửa lỗi chèn lệnh ở PING.
//   ./gw10 [-c gw.conf] [-U 5000] [-A 7000] [-u user] [-s]
//   -u user : sau khi bind cổng và đọc cấu hình, bỏ root, chạy bằng user đó
//   -s      : bật seccomp: chỉ cho phép danh sách syscall gw cần lúc chạy
#include <arpa/inet.h>
#include <errno.h>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <seccomp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static char token[64], capeff[32] = "?";
static long frames;

static void load_conf(const char *path) {
    char buf[512] = "";
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(1); }
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    char *p = strstr(buf, "token=");
    if (p) sscanf(p, "token=%63s", token);
}

static void read_capeff(void) {           // đọc một lần, trước seccomp, để STATUS in ra
    FILE *f = fopen("/proc/self/status", "r");
    char l[128];
    while (f && fgets(l, sizeof l, f))
        if (!strncmp(l, "CapEff:", 7)) sscanf(l + 7, "%31s", capeff);
    if (f) fclose(f);
}

static void drop_to(const char *user) {
    struct passwd *pw = getpwnam(user);
    if (!pw) { fprintf(stderr, "không có user %s\n", user); exit(1); }
    if (setgroups(0, NULL) || setgid(pw->pw_gid) || setuid(pw->pw_uid)) { perror("drop"); exit(1); }
    if (setuid(0) == 0) { fprintf(stderr, "lỗi: vẫn lấy lại được root\n"); exit(1); }
    prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);   // execve không bao giờ cho thêm quyền (setuid, file cap)
}

#ifdef FIXED
static int helper = -1;                  // socket tới tiến trình con chạy ping

// Tiến trình con chỉ làm một việc: nhận một địa chỉ IPv4, kiểm, chạy ping KHÔNG qua shell.
static void ping_helper(int s) {
    char ip[64];
    ssize_t n;
    while ((n = read(s, ip, sizeof ip - 1)) > 0) {
        ip[n] = 0; ip[strcspn(ip, "\r\n")] = 0;
        struct in_addr a;
        if (inet_pton(AF_INET, ip, &a) != 1) { dprintf(s, "ERR địa chỉ IPv4 không hợp lệ\n"); continue; }
        int pfd[2];
        if (pipe(pfd)) { dprintf(s, "ERR pipe\n"); continue; }
        pid_t pid = fork();
        if (pid == 0) {
            dup2(pfd[1], 1); dup2(pfd[1], 2); close(pfd[0]);
            execl("/usr/bin/ping", "ping", "-c1", "-W1", ip, (char *)NULL);   // argv riêng, không có /bin/sh
            _exit(127);
        }
        close(pfd[1]);
        char out[1024] = "", *last = out;
        size_t m = 0; ssize_t r;
        while (m < sizeof out - 1 && (r = read(pfd[0], out + m, sizeof out - 1 - m)) > 0) m += r;
        out[m] = 0; close(pfd[0]); waitpid(pid, NULL, 0);
        for (char *p = strtok(out, "\n"); p; p = strtok(NULL, "\n")) last = p;   // giống "| tail -1"
        dprintf(s, "%s\n", last);
    }
    _exit(0);
}

static void start_helper(void) {
    int sv[2];
    socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
    if (fork() == 0) { close(sv[0]); ping_helper(sv[1]); }
    close(sv[1]); helper = sv[0];
}
#endif

static void do_ping(int c, const char *arg) {
#ifdef FIXED
    char buf[256];
    dprintf(helper, "%s\n", arg);
    ssize_t n = read(helper, buf, sizeof buf - 1);
    if (n > 0) { buf[n] = 0; dprintf(c, "%s", buf); }
#else
    char cmd[600];
    snprintf(cmd, sizeof cmd, "ping -c1 -W1 %s 2>&1 | tail -1", arg);
    FILE *f = popen(cmd, "r");           // chạy qua /bin/sh: ; | $( ) trong arg là lệnh
    char buf[256];
    while (f && fgets(buf, sizeof buf, f)) dprintf(c, "%s", buf);
    if (f) pclose(f);
#endif
}

static void sandbox(void) {
    // Danh sách lấy từ strace -f -c khi chạy kịch bản bình thường (Lab 10.3). Ngoài danh sách: giết tiến trình.
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);
    int ok[] = { SCMP_SYS(poll), SCMP_SYS(ppoll), SCMP_SYS(recvfrom), SCMP_SYS(sendto), SCMP_SYS(accept),
                 SCMP_SYS(accept4), SCMP_SYS(read), SCMP_SYS(write), SCMP_SYS(close), SCMP_SYS(brk),
                 SCMP_SYS(mmap), SCMP_SYS(munmap), SCMP_SYS(getuid), SCMP_SYS(exit_group),
                 SCMP_SYS(rt_sigreturn), SCMP_SYS(newfstatat), SCMP_SYS(fstat) };
    for (size_t i = 0; i < sizeof ok / sizeof ok[0]; i++) seccomp_rule_add(ctx, SCMP_ACT_ALLOW, ok[i], 0);
    if (seccomp_load(ctx)) { perror("seccomp_load"); exit(1); }
    seccomp_release(ctx);
}

static void admin_line(int c, char *line, int *authed) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, "AUTH ", 5)) {
        *authed = token[0] && !strcmp(line + 5, token);
        dprintf(c, *authed ? "OK\n" : "DENIED\n");
    } else if (!*authed && strcmp(line, "QUIT")) {
        dprintf(c, "AUTH first\n");
    } else if (!strcmp(line, "STATUS")) {
        dprintf(c, "frames=%ld uid=%d CapEff=%s\n", frames, getuid(), capeff);
    } else if (!strncmp(line, "PING ", 5)) {
        do_ping(c, line + 5);
    } else if (!strcmp(line, "QUIT")) {
        dprintf(c, "BYE\n");
    } else dprintf(c, "?\n");
}

int main(int argc, char **argv) {
    const char *conf = "gw.conf", *user = NULL;
    int uport = 5000, aport = 7000, sec = 0, o;
    while ((o = getopt(argc, argv, "c:U:A:u:s")) != -1) switch (o) {
        case 'c': conf = optarg; break;
        case 'U': uport = atoi(optarg); break;
        case 'A': aport = atoi(optarg); break;
        case 'u': user = optarg; break;
        case 's': sec = 1; break;
        default: return 2;
    }
    signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, NULL, _IOLBF, 0);
    load_conf(conf);                                   // 1. đọc khoá khi còn quyền đọc file 0600
    int u = socket(AF_INET, SOCK_DGRAM, 0), l = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY };
    a.sin_port = htons(uport);
    if (bind(u, (struct sockaddr *)&a, sizeof a)) { perror("bind udp"); return 1; }
    a.sin_port = htons(aport);
    if (bind(l, (struct sockaddr *)&a, sizeof a) || listen(l, 4)) { perror("bind tcp"); return 1; }
    if (user) drop_to(user);                           // 2. bỏ root ngay khi không cần nữa
#ifdef FIXED
    start_helper();                                    // 3. tách phần cần exec ra tiến trình riêng
#endif
    read_capeff();
    printf("gw10: udp %d, admin tcp %d, uid=%d CapEff=%s%s\n", uport, aport, getuid(), capeff, sec ? ", seccomp" : "");
    if (sec) sandbox();                                // 4. khoá danh sách syscall
    struct pollfd pf[3] = { { u, POLLIN, 0 }, { l, POLLIN, 0 }, { -1, POLLIN, 0 } };
    int authed = 0;
    char abuf[512]; size_t alen = 0;
    uint8_t rx[2048];
    for (;;) {
        if (poll(pf, 3, -1) < 0 && errno != EINTR) break;
        if (pf[0].revents & POLLIN) {
            struct sockaddr_in src; socklen_t sl = sizeof src;
            ssize_t n = recvfrom(u, rx, sizeof rx, 0, (struct sockaddr *)&src, &sl);
            if (n >= 12) { frames++; sendto(u, "ACK\n", 4, 0, (struct sockaddr *)&src, sl); }
        }
        if (pf[1].revents & POLLIN) {
            int c = accept(l, NULL, NULL);
            if (pf[2].fd >= 0) close(pf[2].fd);
            pf[2].fd = c; authed = 0; alen = 0;
            dprintf(c, "gw-01 admin\n");
        }
        if (pf[2].fd >= 0 && (pf[2].revents & (POLLIN | POLLHUP))) {
            ssize_t n = read(pf[2].fd, abuf + alen, sizeof abuf - 1 - alen);
            if (n <= 0) { close(pf[2].fd); pf[2].fd = -1; continue; }
            alen += n; abuf[alen] = 0;
            char *nl;
            while ((nl = strchr(abuf, '\n'))) {
                *nl = 0;
                admin_line(pf[2].fd, abuf, &authed);
                if (!strcmp(abuf, "QUIT")) { close(pf[2].fd); pf[2].fd = -1; alen = 0; break; }
                alen -= nl + 1 - abuf; memmove(abuf, nl + 1, alen + 1);
            }
            if (alen >= sizeof abuf - 1) alen = 0;
        }
    }
    return 0;
}
