BUILD_DIR   ?= build
BUILD_TYPE  ?= Release
SHARED      ?= ON
CMAKE       ?= cmake
GENERATOR   ?= $(shell command -v ninja >/dev/null 2>&1 && echo Ninja || echo "Unix Makefiles")
JOBS        ?= $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
PREFIX      ?= /usr/local
CMAKE_FLAGS ?=
TARGET      ?=

ifeq ($(origin CC),default)
CC := $(shell command -v clang >/dev/null 2>&1 && echo clang || echo cc)
endif

QT6_LIBS   := $(shell pkg-config --libs Qt6Widgets Qt6Gui Qt6Core 2>/dev/null || echo "-lQt6Widgets -lQt6Gui -lQt6Core")
BUILD_ABS  := $(abspath $(BUILD_DIR))
RPATH_FLAG := -Wl,-rpath,$(BUILD_ABS)

.PHONY: all configure build debug release static test check-headers install uninstall clean clean-all help

all: build

$(BUILD_DIR)/CMakeCache.txt:
	$(CMAKE) -S . -B $(BUILD_DIR) \
		-G "$(GENERATOR)" \
		-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
		-DQT6C_BUILD_SHARED=$(SHARED) \
		-DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
		$(CMAKE_FLAGS)

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) \
		-G "$(GENERATOR)" \
		-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
		-DQT6C_BUILD_SHARED=$(SHARED) \
		-DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
		$(CMAKE_FLAGS)

build: $(BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build $(BUILD_DIR) $(if $(TARGET),--target $(TARGET),) --parallel $(JOBS)

module-%: $(BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build $(BUILD_DIR) --target qt6c_$* --parallel $(JOBS)

debug:
	$(MAKE) configure build BUILD_DIR=build-debug BUILD_TYPE=Debug

release:
	$(MAKE) configure build BUILD_DIR=build BUILD_TYPE=Release

static:
	$(MAKE) configure build BUILD_DIR=build-static SHARED=OFF

test: $(BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build $(BUILD_DIR) --target qt6c_qtwidgets --parallel $(JOBS)
	$(CC) -std=c11 -Wall -Wextra -Werror -Iinclude tests/test_c_widgets.c \
		-L$(BUILD_DIR) $(RPATH_FLAG) \
		-lqt6c_qtwidgets -lqt6c_qtgui -lqt6c_qtcore -lqt6c_rt \
		$(QT6_LIBS) -lstdc++ -o $(BUILD_DIR)/test_c_widgets
	QT_QPA_PLATFORM=offscreen "$(BUILD_ABS)/test_c_widgets"

check-headers:
	@for h in include/qt6c/*.h; do \
		hdr=$${h#include/}; \
		printf '#include "%s"\n' "$$hdr" | $(CC) -std=c11 -Wall -Wextra -Werror -x c -fsyntax-only -Iinclude - || exit 1; \
	done
	@echo "All C11 headers passed syntax check."

install: build
	install -d "$(DESTDIR)$(PREFIX)/include/qt6c" "$(DESTDIR)$(PREFIX)/lib"
	install -m 644 include/qt6c/*.h "$(DESTDIR)$(PREFIX)/include/qt6c/"
	@for lib in $(BUILD_DIR)/libqt6c_*.so $(BUILD_DIR)/libqt6c_*.dylib; do \
		[ -e "$$lib" ] || continue; \
		install -m 755 "$$lib" "$(DESTDIR)$(PREFIX)/lib/"; \
	done
	@for lib in $(BUILD_DIR)/libqt6c_*.a; do \
		[ -e "$$lib" ] || continue; \
		install -m 644 "$$lib" "$(DESTDIR)$(PREFIX)/lib/"; \
	done

uninstall:
	rm -rf "$(DESTDIR)$(PREFIX)/include/qt6c"
	rm -f "$(DESTDIR)$(PREFIX)/lib"/libqt6c_*

clean:
	rm -rf $(BUILD_DIR)

clean-all:
	rm -rf build build-*

help:
	@echo "Usage: make [target] [VAR=value ...]"
	@echo ""
	@echo "Targets:"
	@echo "  all            Configure and build all modules (default)"
	@echo "  configure      Run CMake configure in BUILD_DIR"
	@echo "  build          Build all targets (or single TARGET=<name>)"
	@echo "  module-<name>  Build a single module (e.g. module-rt, module-qtwidgets)"
	@echo "  debug          Configure and build Debug in build-debug/"
	@echo "  release        Configure and build Release in build/"
	@echo "  static         Configure and build static libraries in build-static/"
	@echo "  test           Build and run C11 widget tests headless"
	@echo "  check-headers  Verify all C11 headers compile with -Wall -Wextra -Werror"
	@echo "  install        Install headers and libraries to PREFIX ($(PREFIX))"
	@echo "  uninstall      Remove installed headers and libraries from PREFIX"
	@echo "  clean          Remove BUILD_DIR ($(BUILD_DIR))"
	@echo "  clean-all      Remove build/ and build-*/ directories"
	@echo ""
	@echo "Variables:"
	@echo "  BUILD_DIR=$(BUILD_DIR)"
	@echo "  BUILD_TYPE=$(BUILD_TYPE)"
	@echo "  SHARED=$(SHARED)"
	@echo "  GENERATOR=$(GENERATOR)"
	@echo "  CC=$(CC)"
	@echo "  JOBS=$(JOBS)"
	@echo "  PREFIX=$(PREFIX)"
	@echo "  CMAKE_FLAGS=$(CMAKE_FLAGS)"
