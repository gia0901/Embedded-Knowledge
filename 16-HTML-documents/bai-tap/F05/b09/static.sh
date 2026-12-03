#!/bin/bash
# Lab 9.4: chạy 3 công cụ phân tích tĩnh trên parser TLV (lỗi 1-3 chưa sửa) và 4 file lỗi của Bài 7. Chạy: bash static.sh
B7=../b07; FILES="tlv9.c $B7/frame7.c $B7/int7.c $B7/uaf7.c $B7/leak7.c"
cnt() { grep -cE 'warning:|error:|style:|portability:' ; }
echo "=== số cảnh báo: file | cppcheck | gcc -fanalyzer | clang-tidy mặc định 'mọi check' | clang-tidy đã chỉnh"
for f in $FILES; do
  a=$(cppcheck -q --enable=warning,portability "$f" 2>&1 | cnt)
  b=$(gcc -O1 -fanalyzer -c "$f" -o /dev/null 2>&1 | grep Wanalyzer | cnt)
  c=$(clang-tidy -quiet -checks='-*,clang-analyzer-*,bugprone-*,cert-*' "$f" -- 2>/dev/null | cnt)
  d=$(clang-tidy -quiet --config-file=clang-tidy.yaml "$f" -- 2>/dev/null | cnt)
  echo "  $(basename $f): $a | $b | $c | $d"
done
echo "=== nội dung, sau khi chỉnh (bỏ đường dẫn, cắt ở 110 ký tự)"
for f in $FILES; do
  { cppcheck -q --enable=warning,portability "$f" 2>&1 | grep -E '^[^ ].*: (error|warning|style|portability):' | sed 's/^/cppcheck  /'
    gcc -O1 -fanalyzer -c "$f" -o /dev/null 2>&1 | grep Wanalyzer | sed 's/^/fanalyzer /'
    clang-tidy -quiet --config-file=clang-tidy.yaml "$f" -- 2>/dev/null | grep -E 'warning:|error:' | sed 's/^/tidy      /'
  } | sed 's#[^ ]*/##; s/ \[-W[^]]*\]$//' | cut -c1-110
done
echo "=== taint của gcc: đánh dấu cfg_parse nhận dữ liệu từ kẻ tấn công"
sed 's/^int cfg_parse(/__attribute__((tainted_args)) int cfg_parse(/' tlv9.c > /tmp/tlv9_taint.c
gcc -I. -O0 -fanalyzer -fanalyzer-checker=taint -c /tmp/tlv9_taint.c -o /dev/null 2>&1 | grep Wanalyzer | sed 's#/tmp/##' | cut -c1-110
