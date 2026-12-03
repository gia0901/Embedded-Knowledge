#!/bin/bash
# Lab 5.4: đoán mật khẩu trực tuyến và dò tên user, trước và sau khi vá. Chạy: bash brute.sh
set -e
gcc -O2 -Wall -Wextra -o login login.c -largon2 -lcrypto
rm -f users.db; ./login adduser an 'gw@2024'; ./login adduser binh 'S3n-s0r!x'
run() {  # $1 = cờ server, $2 = chế độ attack.py
  ./login server $1 > srv.log & sleep 0.5
  python3 attack.py $2; wait; tail -1 srv.log
}
echo "=== KHÔNG giới hạn, KHÔNG hash giả"; run "" guess; run "" timing
echo "=== có giới hạn (-l) và hash giả (-d)"; run "-l -d" guess; run "-l -d" timing
