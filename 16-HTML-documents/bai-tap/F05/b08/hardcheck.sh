#!/bin/bash
# Lab 8.1: kiểm các lớp hardening của một file ELF chỉ bằng readelf (giống checksec). Chạy: bash hardcheck.sh <file>...
for f in "$@"; do
  h=$(readelf -h "$f" 2>/dev/null); d=$(readelf -d "$f" 2>/dev/null); l=$(readelf -lW "$f" 2>/dev/null)
  s=$(readelf -sW --dyn-syms "$f" 2>/dev/null); n=$(readelf -n "$f" 2>/dev/null)
  pie=$(grep -q 'DYN' <<< "$h" && grep -q 'PIE' <<< "$d" && echo PIE || echo "không")
  if grep -q GNU_RELRO <<< "$l"; then grep -qE 'BIND_NOW|FLAGS.*NOW' <<< "$d" && relro=full || relro=partial; else relro="không"; fi
  canary=$(grep -q __stack_chk_fail <<< "$s" && echo có || echo "không")
  nx=$(grep GNU_STACK <<< "$l" | grep -q RWE && echo "KHÔNG (stack chạy được)" || echo có)
  fort=$(grep -oE '__[a-z_]+_chk' <<< "$s" | grep -v '^__stack_chk$' | sort -u | wc -l)
  cet=$(grep -o 'IBT, SHSTK' <<< "$n" || echo "không")
  printf '%s: PIE=%s  RELRO=%s  canary=%s  NX=%s  FORTIFY=%s hàm _chk  CET=%s  %s KiB\n' \
    "$f" "$pie" "$relro" "$canary" "$nx" "$fort" "$cet" $(( $(stat -c %s "$f") / 1024 ))
done
