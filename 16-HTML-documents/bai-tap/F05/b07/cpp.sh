#!/bin/bash
# Lab 7.5: lỗi bộ nhớ trong C++ hiện đại. Chạy: bash cpp.sh
g++ -std=c++17 -O2 -g -Wall -Wextra -o cpp7 cpp7.cpp 2>&1 | grep -m1 warning
g++ -std=c++17 -O1 -g -fsanitize=address -fno-omit-frame-pointer -o cpp7_asan cpp7.cpp
g++ -std=c++17 -O2 -g -D_GLIBCXX_ASSERTIONS -o cpp7_assert cpp7.cpp
g++ -std=c++17 -O2 -g -DFIXED -D_GLIBCXX_ASSERTIONS -o cpp7_fixed cpp7.cpp
echo "=== string_view treo: build thường";  ./cpp7 view | python3 -c "import sys; t=sys.stdin.buffer.read().decode('utf-8','replace'); print(''.join(c if c.isprintable() or c=='\n' else '?' for c in t.replace('\ufffd','?')),end='')"   # thay byte rác bằng ?
echo "=== string_view treo: ASan";          ./cpp7_asan view 2>&1 | grep -E 'ERROR|READ of|#[0-2] |freed by' | sed 's/0x[0-9a-f]*/0x…/g' | head -4
echo "=== chỉ số 20 trên vector 8 phần tử: build thường"; ./cpp7 index 20
echo "=== -D_GLIBCXX_ASSERTIONS";  ./cpp7_assert index 20 2> err.txt; rc=$?; grep -o "Assertion.*" err.txt; echo "  (abort, mã thoát $rc)"
echo "=== bản sửa";  ./cpp7_fixed view; ./cpp7_fixed index 20
