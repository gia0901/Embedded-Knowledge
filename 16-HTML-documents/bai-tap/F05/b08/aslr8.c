// Lab 8.3: in địa chỉ của mã, stack, heap, thư viện. Chạy vài lần để thấy ASLR và PIE.
// Build: gcc -O2 -o aslr_pie aslr8.c && gcc -O2 -no-pie -o aslr_nopie aslr8.c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    int local;
    void *heap = malloc(64);
    printf("main=%p  stack=%p  heap=%p  libc printf=%p\n", (void *)main, (void *)&local, heap, (void *)printf);
    free(heap);
    return 0;
}
