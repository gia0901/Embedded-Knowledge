// Lab 6.1: kiểm cửa sổ chống phát lại bằng một chuỗi seq có đảo thứ tự, lặp và quá cũ.
// Build: gcc -O2 -Wall -o test_rwin test_rwin.c && ./test_rwin
#include <stdio.h>
#include "rwin.h"
int main(void)
{
    struct rwin w = {0};
    struct { uint32_t seq; int want; const char *why; } t[] = {
        {1, RWIN_OK, "đầu tiên"}, {2, RWIN_OK, "theo thứ tự"}, {5, RWIN_OK, "nhảy cóc (3, 4 tới muộn)"},
        {3, RWIN_OK, "tới muộn, trong cửa sổ"}, {3, RWIN_DUP, "lặp lại"}, {4, RWIN_OK, "tới muộn"},
        {5, RWIN_DUP, "lặp lại"}, {100, RWIN_OK, "nhảy xa"}, {40, RWIN_OK, "100-40=60 < 64: còn trong cửa sổ"},
        {36, RWIN_OLD, "100-36=64: rơi khỏi cửa sổ"}, {40, RWIN_DUP, "lặp"}, {0, RWIN_OLD, "seq 0 không hợp lệ"}};
    int fail = 0;
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
        int r = rwin_check(&w, t[i].seq);
        if (r == RWIN_OK) rwin_update(&w, t[i].seq);      // trong gw thật: chỉ sau khi tag đúng
        const char *s = r == RWIN_OK ? "OK" : r == RWIN_DUP ? "DUP" : "OLD";
        printf("seq %3u -> %-4s %s%s\n", t[i].seq, s, t[i].why, r == t[i].want ? "" : "   <-- SAI");
        fail += r != t[i].want;
    }
    printf("%s\n", fail ? "CÓ CA SAI" : "tất cả đúng");
    return fail;
}
