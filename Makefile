# =============================================================================
# yas - ncurses file browser
# Makefile
# =============================================================================

# -----------------------------------------------------------------------------
# Configuration
# -----------------------------------------------------------------------------
CC          := gcc
CFLAGS      := -Wall -Wextra -O2 -Iinclude
LDLIBS      := $(shell pkg-config --exists ncursesw 2>/dev/null && echo -lncursesw || echo -lncurses)

# Sanitizer flags (ASan + UBSan)
SAN_CFLAGS  := -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g -Iinclude
SAN_LDLIBS  := -fsanitize=address,undefined $(shell pkg-config --exists ncursesw 2>/dev/null && echo -lncursesw || echo -lncurses)

# Coverage flags
COV_CFLAGS  := -Wall -Wextra -O0 --coverage -Iinclude

# Tools
CLANG_FORMAT := clang-format
CLANG_TIDY   := clang-tidy
CPPCHECK     := cppcheck
GCOVR        ?= gcovr

# Directories
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
TEST_BIN_DIR := $(BUILD_DIR)/test
COV_OBJ_DIR  := $(BUILD_DIR)/cov/obj
COV_DIR      := $(BUILD_DIR)/coverage

# Sources
SRCS        := $(wildcard src/*.c)
OBJS        := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SRCS))
TARGET      := yas

# Library sources (ncurses-free, used by unit tests)
LIB_SRCS     := src/util.c src/layout.c src/entry.c src/keymap.c src/cwd.c src/keyconf.c
LIB_OBJS     := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(LIB_SRCS))

# Tests
TEST_SUPPORT := tests/support
TEST_SRCS    := $(wildcard tests/test_*.c)
TEST_BINS    := $(patsubst tests/%.c,$(TEST_BIN_DIR)/%,$(TEST_SRCS))

# Formatting sources
FMT_SRCS     := $(wildcard src/*.c) $(wildcard include/*.h) $(wildcard tests/*.c)

# -----------------------------------------------------------------------------
# Build targets
# -----------------------------------------------------------------------------
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

$(OBJ_DIR)/%.o: src/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $@

# -----------------------------------------------------------------------------
# Test targets
# -----------------------------------------------------------------------------
$(TEST_BIN_DIR)/%: tests/%.c $(LIB_SRCS) $(TEST_SUPPORT)/test.h | $(TEST_BIN_DIR)
	$(CC) $(CFLAGS) -I$(TEST_SUPPORT) -o $@ $< $(LIB_SRCS)

$(TEST_BIN_DIR):
	mkdir -p $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "== $$t =="; ./$$t || exit 1; \
	done; echo "ALL TESTS PASSED"

# -----------------------------------------------------------------------------
# Sanitizer build (ASan + UBSan)
# -----------------------------------------------------------------------------
sanitize: CFLAGS := $(SAN_CFLAGS)
sanitize: LDLIBS := $(SAN_LDLIBS)
sanitize: clean $(TARGET)
	@echo "Built with sanitizers (ASan + UBSan). Run ./$(TARGET) to test."

# -----------------------------------------------------------------------------
# Coverage targets
# -----------------------------------------------------------------------------
$(COV_OBJ_DIR) $(COV_DIR):
	mkdir -p $@

coverage: | $(COV_OBJ_DIR) $(COV_DIR)
	@rm -f $(COV_OBJ_DIR)/*.gcno $(COV_OBJ_DIR)/*.gcda $(COV_DIR)/*
	@for s in $(LIB_SRCS); do \
		b=$$(basename $$s .c); \
		gcc $(COV_CFLAGS) -c $$s -o $(COV_OBJ_DIR)/$$b.o || exit 1; \
	done
	@for t in $(TEST_SRCS); do \
		b=$$(basename $$t .c); \
		gcc $(COV_CFLAGS) -Itests/support -c $$t -o $(COV_OBJ_DIR)/$$b.o || exit 1; \
	done
	@for t in $(TEST_SRCS); do \
		b=$$(basename $$t .c); \
		gcc $(COV_CFLAGS) -o /tmp/yas_cov_$$b $(COV_OBJ_DIR)/$$b.o $(patsubst src/%.c,$(COV_OBJ_DIR)/%.o,$(LIB_SRCS)) || exit 1; \
		/tmp/yas_cov_$$b || exit 1; \
	done
	@echo ""
	@echo "========================================="
	@echo "  Coverage Summary (per module)"
	@echo "========================================="
	@$(GCOVR) --root . --filter src/ \
		--exclude 'src/.*\.(cpp|hpp|ipp)$$' \
		--exclude-directories 'src/tests|src/cmake-build-debug|src/cmake-build-release' \
		--gcov-executable gcov --print-summary
	@echo ""
	@echo "========================================="
	@echo "  Detailed per-file coverage (gcov)"
	@echo "========================================="
	@for f in $(LIB_SRCS); do \
		b=$$(basename $$f); \
		echo "--- $$b ---"; \
		gcov -o $(COV_OBJ_DIR) $$f 2>/dev/null | tail -3; \
	done
	@$(GCOVR) --root . --filter src/ \
		--exclude 'src/.*\.(cpp|hpp|ipp)$$' \
		--exclude-directories 'src/tests|src/cmake-build-debug|src/cmake-build-release' \
		--gcov-executable gcov --print-summary \
		--merge-mode-functions merge-use-line-0 \
		--html-details $(COV_DIR)/coverage_report.txt --decisions --calls \
		--sort uncovered-percent
	@echo "Rapport HTML: $(COV_DIR)/coverage_report.txt"

# -----------------------------------------------------------------------------
# Quality targets
# -----------------------------------------------------------------------------
format:
	$(CLANG_FORMAT) -i $(FMT_SRCS)

lint:
	@for f in $(SRCS); do \
		$(CLANG_TIDY) $$f \
			-checks='-*,bugprone-*,clang-analyzer-*,modernize-*,performance-*,portability-*' \
			-header-filter='.*' \
			-- -Iinclude -std=c99 -D_POSIX_C_SOURCE=200809L || exit 1; \
	done

cppcheck:
	$(CPPCHECK) --enable=warning,style,performance,portability --std=c99 \
		--suppress=missingIncludeSystem \
		--suppress=unusedFunction \
		--suppress=missingInclude \
		--suppress=variableScope \
		--suppress=constVariablePointer \
		--suppress=constVariable \
		--suppress=nullPointer \
		-I include src/ tests/

# -----------------------------------------------------------------------------
# Utility targets
# -----------------------------------------------------------------------------
clean:
	rm -rf $(BUILD_DIR) $(TARGET) ./*.gcov

help:
	@echo "yas - ncurses file browser"
	@echo ""
	@echo "Build targets:"
	@echo "  make            Build release binary (default)"
	@echo "  make sanitize   Build with AddressSanitizer + UndefinedBehaviorSanitizer"
	@echo ""
	@echo "Test targets:"
	@echo "  make test       Run unit tests"
	@echo "  make coverage   Generate code coverage report (HTML)"
	@echo ""
	@echo "Quality targets:"
	@echo "  make format     Format code with clang-format"
	@echo "  make lint       Static analysis with clang-tidy"
	@echo "  make cppcheck   Static analysis with cppcheck"
	@echo ""
	@echo "Utility targets:"
	@echo "  make clean      Remove build artifacts"
	@echo "  make help       Show this help"

.PHONY: all test coverage sanitize format lint cppcheck clean help
all: $(TARGET)