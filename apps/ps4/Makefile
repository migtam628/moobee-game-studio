CXX ?= c++
PAIRING ?= 0
CONCURRENT ?= 0
.PHONY: test native-object native-link
test:
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/navigation.cpp -o host-test
	./host-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/protocol.cpp -o protocol-test
	./protocol-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/credentials.cpp src/credentials.cpp -o credentials-test
	./credentials-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/catalog.cpp src/catalog.cpp -o catalog-test
	./catalog-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/editor.cpp -o editor-test
	./editor-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/artwork.cpp -o artwork-test
	./artwork-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/staging.cpp src/staging.cpp -o staging-test
	./staging-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/manifest.cpp src/manifest.cpp -o manifest-test
	./manifest-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/jobs.cpp src/jobs.cpp -o jobs-test
	./jobs-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/space.cpp -o space-test
	./space-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/install_policy.cpp src/staging.cpp -o install-policy-test
	./install-policy-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/art_cache.cpp -o art-cache-test
	./art-cache-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/pacing.cpp -o pacing-test
	./pacing-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/handoff.cpp src/staging.cpp -o handoff-test
	./handoff-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/prefs.cpp src/prefs.cpp src/jobs.cpp -o prefs-test
	./prefs-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/ack_outbox.cpp src/ack_outbox.cpp src/jobs.cpp -o ack-outbox-test
	./ack-outbox-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/reservations.cpp -o reservations-test
	./reservations-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/utf8.cpp -o utf8-test
	./utf8-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/large_stage.cpp src/staging.cpp -o large-stage-test
	./large-stage-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/transfer_workers.cpp src/jobs.cpp -o transfer-workers-test
	./transfer-workers-test
	$(CXX) -std=c++17 -pthread -Wall -Wextra -Werror tests/worker_stress.cpp src/jobs.cpp -o worker-stress-test
	./worker-stress-test
	$(CXX) -std=c++17 -Wall -Wextra -Werror tests/unicode_font.cpp src/unicode_font.cpp -o unicode-font-test
	./unicode-font-test
native-object:
	test -n "$(OO_PS4_TOOLCHAIN)"
	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -DMOOBEE_EXPERIMENTAL_PAIRING=$(PAIRING) -DMOOBEE_EXPERIMENTAL_CONCURRENT=$(CONCURRENT) -c src/native.cpp -o native.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/https.cpp -o https.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/credentials.cpp -o credentials.o
	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/pairing.cpp -o pairing.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/catalog.cpp -o catalog.o
	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/catalog_network.cpp -o catalog_network.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/session.cpp -o session.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/staging.cpp -o staging.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/manifest.cpp -o manifest.o
	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/native_transfer.cpp -o native_transfer.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/jobs.cpp -o jobs.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/prefs.cpp -o prefs.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/ack_outbox.cpp -o ack_outbox.o

	clang++-18 --target=x86_64-pc-freebsd12-elf -std=c++17 -fPIC -funwind-tables -isysroot "$(OO_PS4_TOOLCHAIN)" -isystem "$(OO_PS4_TOOLCHAIN)/include" -isystem "$(OO_PS4_TOOLCHAIN)/include/c++/v1" -c src/unicode_font.cpp -o unicode_font.o

native-link: native-object
	ld.lld-18 -m elf_x86_64 -pie --script "$(OO_PS4_TOOLCHAIN)/link.x" --eh-frame-hdr -L"$(OO_PS4_TOOLCHAIN)/lib" native.o https.o credentials.o pairing.o catalog.o catalog_network.o session.o staging.o manifest.o native_transfer.o jobs.o prefs.o ack_outbox.o unicode_font.o -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2 -lSceNet -lSceHttp -lSceSsl "$(OO_PS4_TOOLCHAIN)/lib/crt1.o" -o native.elf
