// Lab 9.5: chạy harness trên từng file input, không cần libFuzzer. Build được bằng gcc (toolchain nhúng không có clang).
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);
int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);             // in từng dòng ngay, kể cả khi ASan abort giữa chừng
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb");
        if (!f) { perror(argv[i]); return 2; }
        uint8_t *buf = malloc(65536);
        size_t n = fread(buf, 1, 65536, f);
        fclose(f);
        uint8_t *exact = malloc(n ? n : 1);      // cấp đúng n byte để ASan thấy đọc tràn dù chỉ 1 byte
        for (size_t k = 0; k < n; k++) exact[k] = buf[k];
        LLVMFuzzerTestOneInput(exact, n);
        free(exact); free(buf);
        printf("ok  %s\n", argv[i]);
    }
    return 0;
}
