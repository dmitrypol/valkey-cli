#!/bin/sh
# Smoke test: needs a Valkey server running on localhost:6379.
CLI=./valkey-cli
fail=0

check() { # usage: check <expected output> <command args...>
    expected="$1"
    shift
    actual=$($CLI "$@" 2>&1)
    result=$?
    if [ "$result" -eq 0 ] && [ "$actual" = "$expected" ]; then
        echo "ok:   $*"
    else
        echo "FAIL: $*  expected [$expected] got [$actual] (exit $result)"
        fail=1
    fi
}

check "PONG" PING
check '>> *1\r\n$4\r\nPING\r\n
<< +PONG\r\n
PONG' --trace PING

check "PONG" ping
check '>> *2\r\n$6\r\nSELECT\r\n$1\r\n0\r\n
<< +OK\r\n
OK' --trace SELECT 0
# Expire smoke keys so the demo leaves no lasting test data.
check "OK" SET "valkey-cli:smoke:$$" "hello world" EX 1
check "OK" SET "valkey-cli:smoke:$$" "" EX 1

exit "$fail"
