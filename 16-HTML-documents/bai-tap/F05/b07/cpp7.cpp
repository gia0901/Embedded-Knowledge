// Lab 7.5: hai lỗi bộ nhớ "kiểu C++": string_view trỏ vào chuỗi tạm đã huỷ, và operator[] ngoài biên.
// Build: xem cpp.sh. Chạy: ./cpp7 <view|index> [chỉ số]
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

static std::string read_line() { return std::string("dev-007:READING:t=25.00 extra padding to force heap"); }

#ifdef FIXED
static std::string device_name(const std::string &line) { return line.substr(0, line.find(':')); }  // trả bản sao
#else
static std::string_view device_name(std::string_view line) { return line.substr(0, line.find(':')); }
#endif

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "view")) {
#ifdef FIXED
        std::string name = device_name(read_line());
#else
        std::string_view name = device_name(read_line());   // LỖI: chuỗi tạm bị huỷ cuối câu lệnh này
#endif
        std::string copy(name);                              // ví dụ: đưa tên vào log, vào map...
        std::printf("thiết bị: %s\n", copy.c_str());
    } else if (argc >= 3 && !strcmp(argv[1], "index")) {
        std::vector<int32_t> regs(8, 0);
        size_t i = std::strtoul(argv[2], nullptr, 10);     // chỉ số đến từ gói
#ifdef FIXED
        if (i >= regs.size()) { std::puts("từ chối chỉ số"); return 0; }
#endif
        std::printf("regs[%zu] = %d\n", i, regs[i]);        // LỖI (bản gốc): operator[] không kiểm biên
    } else return 2;
    return 0;
}
