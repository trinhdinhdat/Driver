# SBPIPE Character Device Driver

## 1. Giới thiệu

Dự án phát triển driver `simplebuf` thành `sbpipe`, cung cấp hai thiết bị ký tự độc lập trên Linux là `/dev/sbpipe0` và `/dev/sbpipe1`.

Mỗi thiết bị sử dụng bộ đệm vòng FIFO dung lượng mặc định 4096 byte và hỗ trợ:

- Mở, đóng, đọc và ghi dữ liệu.
- I/O chặn và không chặn (`O_NONBLOCK`).
- Kiểm tra trạng thái đọc, ghi bằng `poll()`.
- Đồng bộ bằng Mutex và Wait Queue.
- Ghi nguyên tử với yêu cầu tối đa 64 byte.

## 2. Cấu trúc thư mục

```text
sbpipe/
├── sbpipe.c          # Mã nguồn driver
├── Makefile          # Biên dịch module
├── tests/
│   ├── main.c        # Điều phối các nhóm kiểm thử
│   ├── functional.c  # Kiểm thử chức năng
│   ├── hold.c        # Kiểm tra gỡ module khi thiết bị đang mở
│   ├── stress.c      # Kiểm thử đọc, ghi đồng thời
│   ├── tests.h       # Khai báo dùng chung
│   └── Makefile      # Biên dịch chương trình kiểm thử
├── run.sh            # Chạy đủ 12 ca kiểm thử
├── logs/             # Tự tạo khi chạy run.sh
├── README.md
└── .gitignore
```

## 3. Biên dịch driver

Mở Terminal Ubuntu tại thư mục chứa `sbpipe.c` và `run.sh`. Trên máy ảo đã dùng để thực hành, chạy:

```bash
cd ~/Lab_cuoiki/sbpipe
uname -r
nproc
```

Nếu chưa có công cụ biên dịch và kernel headers, cài bằng lệnh:

```bash
sudo apt update
sudo apt install -y build-essential linux-headers-$(uname -r) kmod util-linux python3
```

Biên dịch driver và xem thông tin module:

```bash
make KCFLAGS=-Werror
modinfo ./sbpipe.ko
```

Sau khi biên dịch thành công, thư mục hiện tại có file `sbpipe.ko`.

## 4. Nạp driver

```bash
sudo insmod ./sbpipe.ko capacity=4096 trace=0
```

Kiểm tra module, hai thiết bị và thông báo kernel:

```bash
lsmod | grep sbpipe
ls -l /dev/sbpipe*
sudo dmesg | tail -n 10
```

Thử ghi và đọc dữ liệu:

```bash
echo "Hello SBPIPE" | sudo tee /dev/sbpipe0
sudo cat /dev/sbpipe0
```

## 5. Biên dịch chương trình kiểm thử

Từ thư mục gốc của dự án, chạy:

```bash
make -C tests
```

Makefile trong `tests/` tạo chương trình thực thi `tests/check`.

## 6. Chạy kiểm thử thủ công

Khi module đã được nạp và hai bộ đệm đang rỗng, chạy cả ba nhóm:

```bash
sudo ./tests/check
```

Hoặc chạy riêng từng nhóm:

```bash
sudo ./tests/check functional
sudo ./tests/check hold
sudo ./tests/check stress
```

Nhóm Stress sử dụng 4 luồng ghi và 4 luồng đọc trong 61 giây. Các lệnh trên in kết quả ra Terminal. Để lưu đủ bốn file log, thực hiện mục 7 rồi chạy mục 8.

## 7. Gỡ driver

Đóng các chương trình đang sử dụng thiết bị, sau đó chạy:

```bash
sudo rmmod sbpipe
lsmod | grep sbpipe
```

Khi gỡ thành công, `lsmod` không còn hiển thị `sbpipe`.

## 8. Chạy tự động và lưu log

Để chạy đủ **12 ca kiểm thử** từ mã nguồn, có thể chạy thẳng mục này sau khi cài công cụ ở mục 3. Module phải ở trạng thái **chưa nạp**.

```bash
chmod +x run.sh
sudo ./run.sh
echo $?
```

Script tự biên dịch, nạp và gỡ module, kiểm tra bản cố ý gây lỗi và bản chuẩn. Khi tất cả các ca đều đạt, script trả mã 0 và in:

```text
FINAL RESULT: ALL TESTS PASSED
```

## 9. Xem log

Mỗi lần chạy `run.sh` tạo một thư mục riêng trong `logs/`. Đường dẫn xuất hiện ở dòng `Logs:` đầu tiên trên Terminal.

- `build.log` — Nhật ký biên dịch driver và chương trình kiểm thử.
- `final.log` — Kết quả tổng hợp của 12 ca kiểm thử.
- `negative.log` — Kết quả T3 trên bản cố ý giữ Mutex khi ngủ. T3 phải báo lỗi vượt ngưỡng 1 giây để T11 đạt.
- `kernel.log` — Thông báo kernel thu bằng `dmesg -W` trong lúc kiểm thử.

Xem log của lần chạy tự động gần nhất:

```bash
latest=$(ls -dt logs/20*/ | head -n 1)
if [ -n "$latest" ]; then
    cat "$latest/final.log"
    cat "$latest/negative.log"
    cat "$latest/kernel.log"
    cat "$latest/build.log"
fi
```

## 10. Lưu ý

- Dùng máy ảo Ubuntu có ít nhất 2 vCPU. Dự án đã được kiểm thử trên Linux `7.0.0-44-generic`, x86-64, 8 vCPU.
- Biên dịch lại module khi thay đổi kernel.
- Giữ `trace=0` khi chạy Stress Test. Chỉ dùng `trace=1` để quan sát vài thao tác đọc, ghi vì log có thể làm đầy ổ đĩa.
- Sau khi gỡ module, dùng hai lệnh sau để dọn file biên dịch. Mã nguồn và log được giữ nguyên.

```bash
sudo make clean
sudo make -C tests clean
```
