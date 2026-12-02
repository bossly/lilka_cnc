ENV ?= lilka_cnc

# Use the PlatformIO Core that the VS Code extension uses, if it is installed.
# Two different cores sharing ~/.platformio keep swapping tool-scons versions, and the first build
# after a swap fails with "opening dependency file ... No such file or directory".
PIO_PENV := $(HOME)/.platformio/penv/bin/pio
PIO ?= $(if $(wildcard $(PIO_PENV)),$(PIO_PENV),pio)

CPPCHECK ?= cppcheck
CLANG_FORMAT ?= $(shell command -v clang-format-20 2>/dev/null || echo clang-format)

help: ## Show this help
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | awk 'BEGIN {FS = ":.*?## "}; {printf "\033[36m%-16s\033[0m %s\n", $$1, $$2}'

all: ## Build firmware
	$(PIO) -f -c vim run -e $(ENV)

BUILD_DIR = .pio/build/$(ENV)
PIO_CORE_DIR ?= $(or $(PLATFORMIO_CORE_DIR),$(HOME)/.platformio)
BOOT_APP0 ?= $(PIO_CORE_DIR)/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin
MERGED_BIN = $(BUILD_DIR)/lilcnc_merged.bin
# Run esptool the same way the PlatformIO build does: PlatformIO's own Python + the platform's
# tool-esptoolpy (v4.x, where the command is esptool.py and the subcommand is merge_bin).
# `pio pkg exec` may pick a different esptool version, whose entry point isn't executable.
PIO_PYTHON ?= $(dir $(shell command -v $(PIO)))python
ESPTOOL_PY ?= $(PIO_CORE_DIR)/packages/tool-esptoolpy/esptool.py

merged: all ## Build a full flash image (for the emulator or flashing at 0x0)
	$(PIO_PYTHON) $(ESPTOOL_PY) --chip esp32s3 merge_bin \
		-o $(MERGED_BIN) \
		0x0 $(BUILD_DIR)/bootloader.bin \
		0x8000 $(BUILD_DIR)/partitions.bin \
		0xe000 $(BOOT_APP0) \
		0x10000 $(BUILD_DIR)/firmware.bin
	@echo "Merged image: $(MERGED_BIN)"

.PHONY: test
test: ## Run host-side unit tests
	$(PIO) test -e native

upload-usb:
	$(PIO) -f -c vim run --target upload -e $(ENV)

clean:
	$(PIO) -f -c vim run --target clean -e $(ENV)

program:
	$(PIO) -f -c vim run --target program -e $(ENV)

update:
	$(PIO) -f -c vim update

compile_commands:
	$(PIO) run -t compiledb -e $(ENV)

uploadfs:
	$(PIO) run -t uploadfs -e $(ENV)

.PHONY: clang-format
clang-format: ## Run clang-format check
	find \
		. \
		-not \( -name .ccls-cache -prune \) \
		-not \( -name .pio -prune \) \
		-not \( -name doomgeneric -prune \) \
		-not \( -name bak -prune \) \
		-not \( -name SimpleFTPServer -prune \) \
		-not \( -name LodePNG -prune \) \
		-iname *.h \
		-o -iname *.cpp \
		-o -iname *.c \
		-o -iname *.hpp \
		-o -iname *.h \
		| xargs $(CLANG_FORMAT) --dry-run --Werror

.PHONY: cppcheck
cppcheck: ## Run cppcheck check
	$(CPPCHECK) . -i.ccls-cache -i.pio -idoomgeneric -ibak -iSimpleFTPServer -iLodePNG \
		--enable=performance,style \
		--suppress=knownPointerToBool \
		--suppress=noCopyConstructor \
		--suppress=noOperatorEq \
		--suppress=useStlAlgorithm \
		--inline-suppr \
		--error-exitcode=1
