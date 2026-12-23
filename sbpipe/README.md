# SBPIPE trên Ubuntu x86-64, Linux 7.0

## Chạy toàn bộ

Dùng máy ảo có ít nhất 2 vCPU, kernel headers khớp uname -r, GCC,
make, kmod, util-linux, Python 3 và sudo. Đóng các chương trình dùng
sbpipe và gỡ module cũ nếu đang nạp. Chỉ thực hiện trên máy ảo thử nghiệm.

    cd ~/Lab_cuoiki/sbpipe
    sudo ./run.sh
    echo $?

Thời gian khoảng 75 giây. Mã 0 và dòng FINAL RESULT: ALL TESTS PASSED
cuối script xác nhận tất cả các bước đã đạt. Dòng FINAL RESULT (C)
chỉ tổng kết ba nhóm C. Nếu có lỗi, script trả mã khác 0.

## Các tệp chính

- sbpipe.c và Makefile ở thư mục gốc dùng để biên dịch driver.
- tests/main.c điều phối ba nhóm, mỗi nhóm chạy trong tiến trình con riêng.
- tests/tests.h khai báo hàm chung và macro CHECK.
- tests/functional.c kiểm tra T1–T8 (FIFO, EOF, I/O chặn, poll, tín hiệu, EFAULT, quay vòng).
- tests/hold.c kiểm tra T9 bằng cách giữ thiết bị mở và gọi delete_module.
- tests/stress.c kiểm tra T10 với 4 luồng ghi, 4 luồng đọc trong 61 giây.
- tests/Makefile biên dịch tests/check.
- run.sh chạy T11 trước, yêu cầu T3 bắt đúng lỗi BROKEN_WAIT trên bản đối chứng.
  Sau đó chạy ba nhóm C với bản chuẩn, kiểm tra phần còn lại của T9
  (gỡ, dọn tài nguyên, nạp lại capacity=128) và T12 (dmesg).
  Không dùng bản BROKEN_WAIT bên ngoài máy ảo thử nghiệm.

## Chạy riêng khi đã nạp module chuẩn, bộ đệm rỗng, capacity=4096

    make
    make -C tests
    sudo insmod ./sbpipe.ko
    sudo ./tests/check functional
    sudo ./tests/check hold
    sudo ./tests/check stress
    sudo rmmod sbpipe

Có thể thay ba lệnh tests/check bằng sudo ./tests/check để chạy cả ba.
Không chạy song song với run.sh hay ứng dụng khác đang dùng thiết bị.

## Nhật ký

logs/original/ lưu log gốc trên 7.0.0-42-generic dùng trong báo cáo cũ.
Mỗi lần chạy run.sh tạo thư mục logs/ mới có ngày giờ và hậu tố riêng.
Xem đường dẫn ở dòng Logs đầu tiên. Mỗi thư mục gồm:

- final.log — kết quả tổng hợp các nhóm.
- negative.log — lỗi T3 dự kiến trên bản cố ý giữ mutex.
- kernel.log — dmesg trong quá trình thử.
- build.log — đầu ra biên dịch và cảnh báo Kbuild.

Để đọc lần chạy mới nhất:

    latest=$(ls -dt logs/20*/ | head -1)
    cat "$latest/final.log"
    cat "$latest/negative.log"

Dùng make clean để dọn file biên dịch driver và make -C tests clean
để dọn chương trình kiểm thử. Các lệnh này giữ nguyên log.
