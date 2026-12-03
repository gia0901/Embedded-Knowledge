#!/bin/bash
# Lab 9.1: fuzz parser TLV tới khi ra crash, tái hiện, thu nhỏ input, sửa, lặp lại. Chạy: bash fuzz.sh
set -u
build() { clang -g -O1 -fsanitize=fuzzer,address,undefined -DFIX=$1 -o fuzz_tlv_$1 fuzz_tlv.c tlv9.c; }
rm -rf corpus crash regress; mkdir -p corpus crash regress
for fix in 0 1; do
  build $fix
  echo "=== FIX=$fix: fuzz tối đa 60 s (seed cố định để kết quả lặp lại được)"
  ./fuzz_tlv_$fix -seed=1 -max_total_time=60 -artifact_prefix=crash/ -print_final_stats=1 corpus 2>&1 \
    | grep -E 'INITED|SUMMARY|number_of_executed|Test unit written' | sed 's/(BuildId.*)//; s/ in __asan_memcpy//; s/ *[0-9.]* *Mb//; s#/root/oslab/f05/b09/##; s#(fuzz_tlv_0+0x[0-9a-f]*) #(trong memcpy)#'
  c=$(ls -t crash/crash-* | head -1)
  echo "--- input gây lỗi:"; python3 hexd.py "$c"
  echo "--- tái hiện: chạy binary với đúng file đó, không fuzz"
  ./fuzz_tlv_$fix "$c" 2>&1 | grep -E 'ERROR|#[0-9] .* in cfg_parse' | sed 's/==[0-9]*==//; s/ on address.*//; s/ 0x[0-9a-f]* in / in /; s#/root/oslab/f05/b09/##'
  echo "--- thu nhỏ (minimize) rồi lưu vào bộ hồi quy"
  ./fuzz_tlv_$fix -minimize_crash=1 -max_total_time=10 -exact_artifact_path=regress/bug$((fix+1)).bin "$c" >/dev/null 2>&1
  python3 hexd.py regress/bug$((fix+1)).bin
done
echo "=== Đối chứng: FIX=0 nhưng không có ASan/UBSan, corpus trống, fuzz tối đa 60 s"
clang -g -O1 -fsanitize=fuzzer -DFIX=0 -o fuzz_tlv_noasan fuzz_tlv.c tlv9.c
rm -rf corpus0; mkdir corpus0
./fuzz_tlv_noasan -seed=1 -max_total_time=60 -print_final_stats=1 -artifact_prefix=crash/noasan- corpus0 2>&1 \
  | grep -E 'ERROR|Hint|Test unit written' | sed 's/==[0-9]*==//; s/ (pc.*//'
ls crash/noasan-* >/dev/null 2>&1 || echo "(không có file input nào được lưu)"
