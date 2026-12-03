#!/bin/bash
# Lab 8.4: build gw bằng CMake có và không có hardening, kiểm kết quả, đo chi phí. Chạy: bash cmake.sh
set -e
rm -rf build-hard build-bare
cmake -S . -B build-hard -G Ninja -DCMAKE_BUILD_TYPE=Release -DGW_HARDEN=ON > /dev/null
cmake --build build-hard > /dev/null 2>&1
# "bare": tắt hết mặc định của Ubuntu để mô phỏng toolchain không có hardening
cmake -S . -B build-bare -G Ninja -DCMAKE_BUILD_TYPE=Release -DGW_HARDEN=OFF \
  -DCMAKE_C_FLAGS="-fno-stack-protector -U_FORTIFY_SOURCE -fcf-protection=none -fno-stack-clash-protection" \
  -DCMAKE_EXE_LINKER_FLAGS="-no-pie -Wl,-z,norelro -Wl,-z,lazy" > /dev/null
cmake --build build-bare > /dev/null 2>&1
echo "=== cờ thực tế CMake dùng cho gw (build-hard):"
ninja -C build-hard -t commands gw | head -1 | tr ' ' '\n' | grep -E '^-(f|D|W|U)' | tr '\n' ' '; echo
echo "=== kiểm"
bash hardcheck.sh build-bare/gw build-hard/gw | sed 's|^|  |'
echo "=== chi phí trên vòng parse (20 triệu frame, 3 lần)"
for b in bare hard; do echo "  $b: $(for i in 1 2 3; do build-$b/bench8 | cut -d' ' -f1; done | tr '\n' ' ') ns/frame"; done
