#!/bin/bash
# Lab 9.3: cùng harness, chạy bằng AFL++ (lỗi 1, 2 đã sửa; tìm lỗi 3). So sánh thường, CmpLog, CmpLog + từ điển. Chạy: bash afl.sh
export AFL_NO_UI=1 AFL_SKIP_CPUFREQ=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 AFL_QUIET=1
AFL_USE_ASAN=1 afl-clang-fast -g -O1 -fsanitize=fuzzer -DFIX=2 -o afl_tlv fuzz_tlv.c tlv9.c 2>/dev/null
AFL_LLVM_CMPLOG=1 afl-clang-fast -g -O1 -fsanitize=fuzzer -DFIX=2 -o afl_tlv_cmplog fuzz_tlv.c tlv9.c 2>/dev/null
rm -rf in; mkdir in; printf 'GWC\x02' > in/min.bin            # hạt giống tối thiểu: chỉ có magic
for mode in thường cmplog cmplog+dict; do
  rm -rf out; extra=""
  [ $mode = cmplog ] && extra="-c ./afl_tlv_cmplog"
  [ $mode = cmplog+dict ] && extra="-c ./afl_tlv_cmplog -x tlv.dict"
  timeout 100 afl-fuzz -i in -o out -V 90 -m none $extra -- ./afl_tlv >/dev/null 2>&1
  s=out/default/fuzzer_stats; first=$(ls out/default/crashes/ 2>/dev/null | grep -o 'time:[0-9]*' | sort -t: -k2 -n | head -1)
  echo "=== AFL++ $mode, 90 s: $(grep -E '^execs_done' $s | tr -s ' ') | $(grep -E '^saved_crashes' $s | tr -s ' ') | crash đầu tiên: ${first:-không có} ms"
done
c=$(ls out/default/crashes/id:* 2>/dev/null | head -1)
if [ -n "$c" ]; then
  echo "=== tái hiện crash của AFL++ bằng binary libFuzzer (cùng harness)"
  clang -g -O1 -fsanitize=fuzzer,address,undefined -DFIX=2 -o fuzz_tlv_2 fuzz_tlv.c tlv9.c
  ./fuzz_tlv_2 "$c" 2>&1 | grep -E 'ERROR|#1 .* in cfg_parse' | sed 's/==[0-9]*==//; s/ on address.*//; s/ 0x[0-9a-f]* in / in /; s#/[^ ]*/##'
  cp "$c" regress/bug3.bin 2>/dev/null || { mkdir -p regress; cp "$c" regress/bug3.bin; }
fi
