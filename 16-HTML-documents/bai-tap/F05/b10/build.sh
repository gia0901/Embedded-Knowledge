#!/bin/bash
# Bài 10: build hai bản gw10: gốc (PING qua shell) và FIXED (helper + execl, không shell). Chạy: bash build.sh
set -e
gcc -O2 -g -Wall -o gw10 gw10.c -lseccomp
gcc -O2 -g -Wall -DFIXED -o gw10_fixed gw10.c -lseccomp
id gw >/dev/null 2>&1 || useradd -r -s /usr/sbin/nologin -M gw     # user hệ thống, không shell, không home
printf 'token=s3cret-adm1n\n' > gw.conf
chown root:root gw.conf && chmod 600 gw.conf                       # chỉ root đọc được khoá
ls -l gw.conf gw10 gw10_fixed | awk '{print $1, $3, $4, $NF}'
