#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if (( EUID != 0 )); then exec sudo ./run.sh "$@"; fi
if [[ -d /sys/module/sbpipe ]]; then
    echo "sbpipe already loaded. Close users and run sudo rmmod sbpipe first."
    exit 1
fi
mkdir -p logs
log=$(mktemp -d "logs/$(date +%Y%m%d-%H%M%S)-XXXX")
echo "Logs: $log"
exec > >(tee "$log/final.log") 2>&1
loaded=0
pid=
cleanup() {
    local rc=$?
    trap - EXIT
    if ((loaded)); then rmmod sbpipe || rc=1; fi
    if [[ -n "$pid" ]]; then kill "$pid" 2>/dev/null || true; wait "$pid" || true; fi
    if ((rc)); then echo "FINAL RESULT: SOME TESTS FAILED"; fi
    if [[ -n "${SUDO_UID:-}" ]]; then chown "$SUDO_UID:$SUDO_GID" "$log" "$log"/*.log; fi
    exit "$rc"
}
trap cleanup EXIT
load_module() {
    insmod ./sbpipe.ko "$@"
    loaded=1
    sleep .3
    test -c /dev/sbpipe0 && test -c /dev/sbpipe1
}
unload_module() {
    rmmod sbpipe
    loaded=0
    sleep .3
    [[ ! -e /dev/sbpipe0 && ! -e /dev/sbpipe1 && ! -e /sys/class/sbpipe && ! -e /sys/module/sbpipe ]]
}
build() {
    make KCFLAGS="$1" >> "$log/build.log" 2>&1 || { cat "$log/build.log"; exit 1; }
}
echo "Kernel: $(uname -r)   CPUs: $(nproc)"
test "$(nproc)" -gt 1
make -B -C tests > "$log/build.log" 2>&1 || { cat "$log/build.log"; exit 1; }
dmesg -W > "$log/kernel.log" &
pid=$!
echo "========== NEGATIVE CONTROL =========="
build "-DBROKEN_WAIT -Werror"
load_module
rc=0
timeout 10 ./tests/check functional > "$log/negative.log" 2>&1 || rc=$?
if [[ $rc != 1 ]] || ! grep -q '^T3 FAIL wake timeout' "$log/negative.log"; then
    cat "$log/negative.log"
    exit 1
fi
echo "T11 PASS  T3 detected BROKEN_WAIT"
unload_module
build "-Werror"
load_module
timeout 100 ./tests/check
unload_module
echo
echo "========== MODULE AND KERNEL =========="
load_module capacity=128
timeout 3 python3 -c 'import os
fd = os.open("/dev/sbpipe1", os.O_RDWR | os.O_NONBLOCK)
if os.write(fd, b"a"*256) != 128 or os.read(fd, 256) != b"a"*128:
    raise SystemExit(1)
os.close(fd)'
unload_module
echo "T9 PASS  Clean unload and capacity=128"
kill "$pid"
wait "$pid" || true
pid=
grep -q 'sbpipe: unloaded' "$log/kernel.log"
if grep -Ei 'oops|BUG:|WARNING:' "$log/kernel.log"; then exit 1; fi
echo "T12 PASS  Kernel log"
echo "FINAL RESULT: ALL TESTS PASSED"
