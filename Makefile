.PHONY: all test

all:
	cmake -S . -B build
	cmake --build build
	cmake -E copy_if_different build/valkey-cli ./valkey-cli

test: all
	sh tests/smoke.sh
