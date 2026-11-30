CXX ?= c++
.PHONY: test native-object
test:
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/navigation.cpp -o host-test
	./host-test
native-object:
	test -n "$(OO_PS4_TOOLCHAIN)"
	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isystem "$(OO_PS4_TOOLCHAIN)/include" -c src/native.cpp -o native.o
