// Lab 7.3: danh sách phiên quản trị của gw. Lệnh QUIT giải phóng phiên; bản lỗi còn dùng nó sau khi free.
// Build: xem uaf.sh. Chạy: ./uaf7    (tự chạy một kịch bản: 3 phiên, phiên 2 gửi QUIT)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct session { int fd; char user[16]; int is_admin; struct session *next; };
static struct session *head;

static struct session *open_session(int fd, const char *user)
{
    struct session *s = calloc(1, sizeof *s);
    s->fd = fd; snprintf(s->user, sizeof s->user, "%s", user);
    s->next = head; head = s;
    return s;
}

static void close_session(struct session *s)
{
    for (struct session **pp = &head; *pp; pp = &(*pp)->next)
        if (*pp == s) { *pp = s->next; break; }
    free(s);
}

static void handle(struct session *s, const char *cmd)
{
    if (!strcmp(cmd, "QUIT")) {
#ifdef FIXED
        printf("[gw] %s (fd %d) thoát\n", s->user, s->fd);    // dùng xong mới free
        close_session(s);
#else
        close_session(s);
        printf("[gw] %s (fd %d) thoát\n", s->user, s->fd);    // LỖI: s đã bị free
#endif
        return;
    }
    printf("[gw] %s: %s\n", s->user, cmd);
}

int main(void)
{
    open_session(5, "op1");
    struct session *b = open_session(6, "op2");
    open_session(7, "op3");
    handle(b, "STATUS");
    handle(b, "QUIT");
    int n = 0;
    for (struct session *s = head; s; s = s->next) n++;
    printf("[gw] còn %d phiên\n", n);
    while (head) close_session(head);
    return 0;
}
