#!/bin/bash
# Lab 11.2: cập nhật A/B mô phỏng: cài vào slot không chạy, bootloader thử tối đa 3 lần, bản mới tự xác nhận
# khi khởi động tốt; hỏng thì quay về slot cũ. Cần mkfw.sh (Lab 11.1) đã chạy. Chạy: bash ab.sh
gcc -O2 -Wall -o ota11 ota11.c -lcrypto
rm -rf ab; mkdir -p ab/slots/A ab/slots/B ab/state
cp pkgs/fw-1.1/* ab/slots/A/; echo 1 > ab/state/sec_counter      # thiết bị đang chạy 1.1
printf 'active=A\npending=\nbootcount=0\n' > ab/env                 # như biến môi trường của U-Boot
env_get() { grep "^$1=" ab/env | cut -d= -f2; }
env_set() { sed -i "s/^$1=.*/$1=$2/" ab/env; }
ver() { grep ^version= ab/slots/$1/manifest.txt | cut -d= -f2; }

install() {   # tải về và kiểm trên thiết bị, ghi vào slot đang KHÔNG chạy
  local slot=$([ "$(env_get active)" = A ] && echo B || echo A)
  echo "=== cài $1 vào slot $slot"
  OTA_DEFER=1 ./ota11 keys/vendor.pub pkgs/$1 ab/state | sed 's/^/  /' || return 1
  rm -f ab/slots/$slot/*; cp pkgs/$1/* ab/slots/$slot/
  env_set pending $slot; env_set bootcount 0
}
boot() {      # bootloader + userspace sau mỗi lần reset
  local a=$(env_get active) p=$(env_get pending) n=$(env_get bootcount) s
  if [ -n "$p" ]; then
    n=$((n + 1)); env_set bootcount $n
    if [ $n -gt 3 ]; then
      echo "  [bootloader] slot $p hỏng 3 lần -> bỏ, quay về slot $a ($(ver $a))"; env_set pending ""; env_set bootcount 0; p=""
    fi
  fi
  s=${p:-$a}
  echo "  [bootloader] lần $([ -n "$p" ] && echo "thử $n/3" || echo thường): chạy slot $s ($(ver $s))"
  if sh ab/slots/$s/fw.bin | sed 's/^/    /'; [ ${PIPESTATUS[0]} -eq 0 ]; then
    if [ "$s" = "$p" ]; then        # health check đạt: xác nhận, rồi mới nâng bộ đếm rollback
      env_set active $s; env_set pending ""; env_set bootcount 0
      grep ^security_version= ab/slots/$s/manifest.txt | cut -d= -f2 > ab/state/sec_counter
      echo "  [userspace] health check đạt -> xác nhận slot $s, bộ đếm = $(cat ab/state/sec_counter)"
    fi
    return 0
  fi
  echo "  [watchdog] dịch vụ không lên -> reset"; return 1
}
install fw-2.1 && boot
install fw-2.2 && for i in 1 2 3 4; do boot && break; done
echo "=== trạng thái cuối"; sed 's/^/  /' ab/env; echo "  sec_counter=$(cat ab/state/sec_counter)"
