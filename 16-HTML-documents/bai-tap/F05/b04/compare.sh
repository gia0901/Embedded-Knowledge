#!/bin/bash
# Lab 4.5: so OpenSSL và mbedTLS: thời gian bắt tay, heap đỉnh, kích thước thư viện. Cần topology + setup.sh.
# Chạy: sudo bash compare.sh      (cần valgrind)
N=200
ip netns exec gw ./tls_server -N $((4*N + 2)) > /dev/null &
sleep 0.4
echo "=== thời gian bắt tay đầy đủ (client + server cùng một máy, $N lần, không resume)"
ip netns exec dev ./tls_client -N $N
ip netns exec dev ./tls_client -N $N -V 1.2 | sed 's/openssl:/openssl (TLS 1.2):/'
ip netns exec dev ./mbed_client -N $N
ip netns exec dev ./mbed_client -N $N -D | sed 's/mbedtls:/mbedtls (TCP_NODELAY):/'
echo "=== heap đỉnh của client trong một phiên (valgrind massif)"
peak() { ip netns exec dev valgrind --tool=massif --massif-out-file=/tmp/m.out "$@" > /dev/null 2>&1
         grep mem_heap_B /tmp/m.out | cut -d= -f2 | sort -n | tail -1; }
echo "openssl : $(peak ./tls_client) byte"
echo "mbedtls : $(peak ./mbed_client) byte"
wait
echo "=== kích thước mã (text) của thư viện chia sẻ"
lib() { size -A $(ldconfig -p | awk -v l=$1 '$1==l {print $NF; exit}') | awk -v l=$1 '$1==".text"{printf "%-22s %7d KiB\n", l, $2/1024}'; }
for l in libssl.so.3 libcrypto.so.3 libmbedtls.so.14 libmbedx509.so.1 libmbedcrypto.so.7; do lib $l; done
