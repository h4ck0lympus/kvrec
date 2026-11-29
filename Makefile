# Builds the fuzz harness with libFuzzer, AddressSanitizer and UndefinedBehaviorSanitizer.
CC = clang
CFLAGS = -std=c11 -g -Wall -Wextra -Iinclude
SANITIZERS = -fsanitize=fuzzer,address,undefined

build/kvrec_fuzzer: src/kvrec.c fuzz/kvrec_fuzzer.c include/kvrec.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SANITIZERS) src/kvrec.c fuzz/kvrec_fuzzer.c -o $@

# Fuzzes for 60 seconds. New inputs go to build/corpus, so fuzz/corpus stays as committed.
fuzz: build/kvrec_fuzzer
	mkdir -p build/corpus
	build/kvrec_fuzzer -max_total_time=60 build/corpus fuzz/corpus

clean:
	rm -rf build

.PHONY: fuzz clean
