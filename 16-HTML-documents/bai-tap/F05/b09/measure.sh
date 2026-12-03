#!/bin/bash
# Lab 9.2: lỗi 3 nằm sau AUTH. Đo số lần chạy tới crash với 3 cách khởi động fuzzer, 5 seed mỗi cách. Chạy: bash measure.sh
clang -g -O1 -fsanitize=fuzzer,address,undefined -DFIX=2 -o fuzz_tlv_2 fuzz_tlv.c tlv9.c
mkdir -p seeds; python3 mkseed.py seeds/valid.bin
run() {   # $1 = tên cách, các tham số còn lại thêm vào libFuzzer
  local name=$1; shift; local list=""
  for s in 1 2 3 4 5; do
    rm -rf w; mkdir w; [ "$name" = seed ] && cp seeds/* w/
    out=$(./fuzz_tlv_2 -seed=$s -max_total_time=60 -print_final_stats=1 -artifact_prefix=w/ "$@" w 2>&1)
    n=$(grep -o 'number_of_executed_units: [0-9]*' <<< "$out" | grep -o '[0-9]*$')
    grep -q global-buffer-overflow <<< "$out" && list="$list $n" || list="$list (không ra sau $n)"
  done
  echo "$name ->$list"
}
echo "=== số lần chạy tới khi ASan báo global-buffer-overflow (5 seed, tối đa 60 s mỗi lần)"
run trống
run dict -dict=tlv.dict
run seed
rm -rf w
