#!/bin/bash
# Lab 9.5: pipeline CI cho parser: 4 bước, dừng ở bước đầu tiên hỏng. Chạy: bash ci.sh <FIX>   (ví dụ 2 hoặc 3)
FIX=${1:-3}; set -o pipefail
step() { local name=$1; shift; local t0=$(date +%s.%N)
  if out=$("$@" 2>&1); then printf '[PASS] %s -> %.1f s\n' "$name" "$(echo "$(date +%s.%N) - $t0" | bc)"
  else printf '[FAIL] %s -> %.1f s\n' "$name" "$(echo "$(date +%s.%N) - $t0" | bc)"
       echo "$out" | grep -E 'error|ERROR|#[01] .* in cfg_parse|SUMMARY|ok ' | sed 's/==[0-9]*==//; s/ on address.*//; s/ 0x[0-9a-f]* in / in /; s#/[^ ]*/##' | head -6
       echo "=> pipeline dừng, không merge"; exit 1; fi; }
echo "=== CI với FIX=$FIX"
step "1 build -Wall -Wextra -Werror"    gcc -std=c11 -O2 -Wall -Wextra -Wconversion -Werror -DFIX=$FIX -c tlv9.c -o /dev/null
step "2 phân tích tĩnh"                 bash -c "cppcheck -q --error-exitcode=1 --enable=warning tlv9.c && clang-tidy -quiet --config-file=clang-tidy.yaml tlv9.c -- -DFIX=$FIX"
step "3 hồi quy: gcc + ASan/UBSan"      bash -c "gcc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -U_FORTIFY_SOURCE -DFIX=$FIX -o replay replay.c fuzz_tlv.c tlv9.c && ./replay seeds/*.bin regress/*.bin"
step "4 fuzz ngắn 30 s (libFuzzer)"     bash -c "clang -g -O1 -fsanitize=fuzzer,address,undefined -DFIX=$FIX -o fuzz_ci fuzz_tlv.c tlv9.c && mkdir -p corpus_ci && ./fuzz_ci -max_total_time=30 -dict=tlv.dict -artifact_prefix=crash/ corpus_ci seeds"
echo "=> mọi bước PASS"
