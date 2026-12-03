#!/bin/bash
# Lab 11.4: TPM 2.0 mô phỏng bằng swtpm. (1) measured boot: PCR 7 ghi lại firmware đã chạy; (2) niêm phong
# (seal) khoá dữ liệu vào giá trị PCR; (3) bộ đếm đơn điệu trong NV cho chống rollback. Chạy: bash tpm.sh
cd "$(dirname "$0")"
export TPM2TOOLS_TCTI="swtpm:host=127.0.0.1,port=2321"
power_on() {   # bật "máy": khởi động swtpm (giữ trạng thái NV trong tpmstate/), PCR về 0
  pkill -f 'swtpm socket.*2321' 2>/dev/null; sleep 0.3
  swtpm socket --tpmstate dir=tpmstate --tpm2 --server type=tcp,port=2321 --ctrl type=tcp,port=2322 \
    --flags not-need-init,startup-clear --daemon; sleep 0.3
}
measure() {    # bootloader đo firmware trước khi chạy: PCR7 = SHA256(PCR7 || SHA256(image))
  tpm2_pcrextend 7:sha256=$(sha256sum "$1" | cut -d' ' -f1)
  echo "đo $1 -> PCR7 = $(tpm2_pcrread sha256:7 | awk '/7 :/{print substr($3,1,18)}')…"
}
rm -rf tpmstate tpm && mkdir -p tpmstate tpm && power_on
echo "=== 1. khởi động firmware 2.1 đã ký"
measure pkgs/fw-2.1/fw.bin
echo "=== 2. seal khoá dữ liệu 32 byte vào PCR7 hiện tại"
head -c 32 /dev/urandom > tpm/disk.key
tpm2_createprimary -Q -C o -c tpm/primary.ctx; tpm2_flushcontext -t
tpm2_pcrread -Q sha256:7 -o tpm/pcr.bin
tpm2_createpolicy -Q --policy-pcr -l sha256:7 -f tpm/pcr.bin -L tpm/policy.bin
tpm2_create -Q -C tpm/primary.ctx -L tpm/policy.bin -i tpm/disk.key -u tpm/seal.pub -r tpm/seal.priv
tpm2_flushcontext -t                     # không có resource manager: tự dọn object tạm trong TPM
echo "khoá gốc  : $(sha256sum tpm/disk.key | cut -c1-16)…  (lưu seal.pub + seal.priv, $(cat tpm/seal.pub tpm/seal.priv | wc -c) byte, ra ngoài TPM)"
unseal() {     # khoá gốc của TPM sinh lại được từ cùng template, nên không cần lưu primary.ctx
  tpm2_createprimary -Q -C o -c tpm/primary.ctx
  tpm2_load -Q -C tpm/primary.ctx -u tpm/seal.pub -r tpm/seal.priv -c tpm/seal.ctx
  tpm2_flushcontext -t                   # TPM chỉ có 3 chỗ cho object tạm; seal.ctx được nạp lại khi unseal
  if tpm2_unseal -c tpm/seal.ctx -p pcr:sha256:7 -o tpm/out.key 2>tpm/err.txt; then
    echo "unseal -> OK, khoá $(sha256sum tpm/out.key | cut -c1-16)…"
  else echo "unseal -> TỪ CHỐI: $(grep -o 'TPM_RC_[A-Z_]*\|tpm:[a-z]*([0-9.]*):[a-z ]*' tpm/err.txt | sort -u | head -2 | tr '\n' ' ')"; fi
  tpm2_flushcontext -t; tpm2_flushcontext -s
}
unseal
echo "=== 3. tắt máy, kẻ tấn công cài firmware 2.0-sửa (1 byte), khởi động lại"
cp pkgs/fw-2.0/fw.bin tpm/fw-evil.bin; printf 'X' | dd of=tpm/fw-evil.bin bs=1 seek=20 conv=notrunc status=none
power_on; measure tpm/fw-evil.bin; unseal
echo "=== 4. khởi động lại với đúng firmware 2.1"
power_on; measure pkgs/fw-2.1/fw.bin; unseal
echo "=== 5. bộ đếm đơn điệu trong NV (chống rollback)"
tpm2_nvdefine -Q -C o -s 8 -a "nt=counter|ownerread|ownerwrite|authread|authwrite" 0x1500016
nv() { printf '%d' 0x$(tpm2_nvread -C o 0x1500016 2>/dev/null | od -An -tx1 | tr -d ' \n'); }
tpm2_nvincrement -C o 0x1500016; tpm2_nvincrement -C o 0x1500016
echo "sau 2 lần tăng: $(nv)"
power_on; echo "sau khi tắt bật: $(nv)"
printf '\0\0\0\0\0\0\0\1' | tpm2_nvwrite -C o -i - 0x1500016 2>&1 | grep -m1 -o 'tpm:.*' | sed 's/^/ghi đè bộ đếm bằng giá trị 1 -> /'
pkill -f 'swtpm socket.*2321'
