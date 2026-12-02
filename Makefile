CC     ?= cc
CFLAGS ?= -O2 -g -Wall -Wextra
ASAN   := -fsanitize=address -fno-omit-frame-pointer
VERSION := $(shell git describe --always --dirty 2>/dev/null || echo unknown)

# the sources: the compiler and the runtime
CMP := src/compiler
RT  := src/runtime

RT_SRC := $(addprefix $(RT)/,val.c str.c tab.c ops.c task.c std.c \
          lstring.c lvector.c los.c lio.c lload.c clock.c envs.c)
RT_HDR := $(RT)/atmos.h $(RT)/lib.h

CC_SRC := $(addprefix $(CMP)/,aux.c lexer.c parser.c ast.c resolver.c \
          coder.c main.c)
CC_HDR := $(CMP)/atmc.h

# The runtime, once per configuration of the numeric types, and once
# more with the address sanitizer: `libatmos[-f32][-i32][-ms][-asan].a`
# (`atm=[float=32, integer=32, clock=:ms]` of a .cfg, and --debug=asan).
# `_` stands for an option that is off.
CFGS := $(foreach r,_ -f32,$(foreach i,_ -i32,$(foreach t,_ -ms,\
            $(foreach p,_ -nopin -unchecked,$(foreach a,_ -asan,$(subst _,,$(r)$(i)$(t)$(p)$(a))+)))))
CFGS := $(patsubst %+,%,$(CFGS))
# Only the default configuration is built in advance: the compiler
# builds another one when a program first asks for it, and those that
# exist are kept up to date.
LIBS := $(sort build/libatmos.a build/libatmos-asan.a \
               $(wildcard build/libatmos-*.a))

all: atmos $(LIBS)

atmos: $(CC_SRC) $(CC_HDR)
	$(CC) $(CFLAGS) -DATMOS_HOME='"$(CURDIR)"' -DATMOS_VERSION='"$(VERSION)"' -I$(CMP) $(CC_SRC) -o $@

# A compiler dedicated to an environment, such as `atmos-pico`: this
# compiler, with the file of the environment included before every
# program, and with the flags that the environment needs. Paths must be
# absolute, and the flags must have no quotes.
#
#   make -C <lang> env OUT=<dir>/atmos-pico ENV=<dir>/pico.atm \
#        ENV_CFLAGS="-I<dir>/c/src" ENV_LDFLAGS="<dir>/c/libpico.a -lSDL2"
env: $(CC_SRC) $(CC_HDR) $(LIBS)
	@test -n "$(OUT)" -a -n "$(ENV)" || \
	    { echo "usage: make env OUT=<executable> ENV=<file.atm> [ENV_CFLAGS=...] [ENV_LDFLAGS=...]"; exit 1; }
	$(CC) $(CFLAGS) -DATMOS_HOME='"$(CURDIR)"' -DATMOS_VERSION='"$(VERSION)"' \
	    -DATMOS_NAME='"$(notdir $(OUT))"' \
	    -DATMOS_ENV='"$(abspath $(ENV))"' \
	    -DATMOS_ENV_CFLAGS='"$(ENV_CFLAGS)"' \
	    -DATMOS_ENV_LDFLAGS='"$(ENV_LDFLAGS)"' \
	    -I$(CMP) $(CC_SRC) -o $(OUT)

# $(1): the suffix of a configuration. The libraries go to $(BLD).
BLD ?= build

define RT_RULES
$$(BLD)/rt$(1)/%.o: $(RT)/%.c $$(RT_HDR)
	@mkdir -p $$(BLD)/rt$(1)
	$$(CC) $$(CFLAGS) \
	    $$(if $$(findstring -asan,$(1)),$$(ASAN)) \
	    $$(if $$(findstring -f32,$(1)),-DATM_FLOAT_32) \
	    $$(if $$(findstring -i32,$(1)),-DATM_INTEGER_32) \
	    $$(if $$(findstring -ms,$(1)),-DATM_CLOCK_MS) \
	    $$(if $$(findstring -nopin,$(1)),-DATM_PIN_OFF) \
	    $$(if $$(findstring -unchecked,$(1)),-DATM_PIN_UNCHECKED) \
	    -I$(RT) -c $$< -o $$@

$$(BLD)/libatmos$(1).a: $$(RT_SRC:$(RT)/%.c=$$(BLD)/rt$(1)/%.o) $$(BLD)/rt$(1)/main.o
	ar rcs $$@ $$^
endef

# the default configuration has an empty suffix
$(eval $(call RT_RULES,))
$(foreach c,$(CFGS),$(eval $(call RT_RULES,$(c))))

# runtime unit tests, built with the address sanitizer
RT_TST := $(wildcard tst/rt/*.c)

test-rt: $(RT_TST:tst/rt/%.c=build/tst/rt/%)
	@for t in $^; do echo "$$t"; $$t || exit 1; done

build/tst/rt/%: tst/rt/%.c $(RT_SRC) $(RT_HDR)
	@mkdir -p build/tst/rt
	$(CC) $(CFLAGS) $(ASAN) -I$(RT) $< $(RT_SRC) -lm -o $@

test-lex: atmos
	tst/run.sh lex

test-ast: atmos
	tst/run.sh ast

test-cases: all
	tst/run.sh cases

test-golden: all
	tst/run.sh golden

test-env: all
	tst/env/run.sh

test-cli: all
	tst/cli/run.sh

# The examples of doc/guide.md: each runs alone and prints its output,
# and the guide shows the same text as the files.
test-guide: all
	tst/run.sh guide
	tst/guide/check.py

test: test-rt test-lex test-ast test-cases test-golden test-env test-cli test-guide

# Every configuration of the runtime, from clean and with -Werror, in
# build/cfgs (the libraries of build/ are not touched). Not part of
# `make test`: run before a merge that touches src/runtime/ or the Makefile.
test-cfgs:
	rm -rf build/cfgs
	$(MAKE) -j8 BLD=build/cfgs CFLAGS="$(CFLAGS) -Werror" cfgs-all
	@echo "pass=$(words x $(CFGS)) configurations"

cfgs-all: $(BLD)/libatmos.a $(foreach c,$(CFGS),$(BLD)/libatmos$(c).a)

clean:
	rm -rf build

.PHONY: all env test test-cfgs cfgs-all test-rt test-lex test-ast test-cases test-golden test-env test-cli test-guide clean
