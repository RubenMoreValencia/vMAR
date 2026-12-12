CC ?= cc
AR ?= ar
CFLAGS ?= -std=c2x -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude
LDLIBS += -lm
OBJECTS = build/expression.o build/problem.o build/solver.o build/state_space.o build/ffi.o
LIBRARY = build/libvmar_equdif.a

.PHONY: all check shared emit clean
all: $(LIBRARY) build/test_equdif build/test_ffi build/test_applied build/test_state_space build/example_eq_f2 build/example_eq_f3_ffi build/example_eq_f4_applied build/example_eq_f5_state_space build/emit_eq_f2 build/emit_eq_f5

build:
	mkdir -p build

build/%.o: src/%.c include/vmar_equdif/equdif.h src/internal.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LIBRARY): $(OBJECTS)
	$(AR) rcs $@ $^

build/test_equdif: tests/test_equdif.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/test_ffi: tests/test_ffi.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/test_applied: tests/test_applied.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/test_state_space: tests/test_state_space.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/emit_eq_f2: tests/emit_eq_f2.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/emit_eq_f5: tests/emit_eq_f5.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/example_eq_f2: examples/c/01_order_n.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/example_eq_f3_ffi: examples/c/02_ffi_smoke.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/example_eq_f4_applied: examples/c/03_applied_oscillator.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

build/example_eq_f5_state_space: examples/c/04_state_space.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(LDLIBS) -o $@

check: build/test_equdif build/test_ffi build/test_applied build/test_state_space
	./build/test_equdif
	./build/test_ffi
	./build/test_applied
	./build/test_state_space

shared: | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC $(if $(filter Darwin,$(shell uname -s)),-dynamiclib,-shared) \
		src/expression.c src/problem.c src/solver.c src/state_space.c src/ffi.c $(LDLIBS) \
		-o build/libvmar_equdif.$(if $(filter Darwin,$(shell uname -s)),dylib,so)

emit: build/emit_eq_f2
	./build/emit_eq_f2 cases/EQ_F1_BANCO.csv build/eq_f2_states_c.csv build/eq_f2_cases_c.csv

clean:
	$(RM) $(OBJECTS) $(LIBRARY) build/test_equdif build/test_ffi build/test_applied build/test_state_space build/emit_eq_f2 build/emit_eq_f5 build/example_eq_f2 build/example_eq_f3_ffi build/example_eq_f4_applied build/example_eq_f5_state_space
	$(RM) build/libvmar_equdif.so build/libvmar_equdif.dylib
