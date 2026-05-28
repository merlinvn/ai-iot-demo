.PHONY: build flash monitor clean set-target

export IDF_PATH := /home/neo/.espressif/v6.0/esp-idf
export CC := /home/neo/.espressif/tools/riscv32-esp-elf/esp-15.2.0_20251204/riscv32-esp-elf/bin/riscv32-esp-elf-gcc
export CXX := /home/neo/.espressif/tools/riscv32-esp-elf/esp-15.2.0_20251204/riscv32-esp-elf/bin/riscv32-esp-elf-g++

IDF := /home/neo/.espressif/v6.0/esp-idf/tools/idf.py

set-target:
	. "/home/neo/.espressif/tools/activate_idf_v6.0.sh" && \
	$(IDF) set-target esp32c6

build:
	. "/home/neo/.espressif/tools/activate_idf_v6.0.sh" && \
	rm -rf build && \
	$(IDF) build

flash:
	. "/home/neo/.espressif/tools/activate_idf_v6.0.sh" && \
	$(IDF) -p $(PORT) flash monitor

monitor:
	. "/home/neo/.espressif/tools/activate_idf_v6.0.sh" && \
	$(IDF) -p $(PORT) monitor

clean:
	. "/home/neo/.espressif/tools/activate_idf_v6.0.sh" && \
	rm -rf build
