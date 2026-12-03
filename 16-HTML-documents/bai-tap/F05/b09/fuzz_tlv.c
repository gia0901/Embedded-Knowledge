// Lab 9.1: harness libFuzzer (cũng dùng được với AFL++). Mỗi lần gọi nhận một input, chỉ việc gọi parser.
#include "tlv9.h"
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct cfg c;
    cfg_parse(data, size, &c);
    return 0;   // không giữ trạng thái giữa các lần gọi, không exit, không in
}
