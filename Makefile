-include ../version.mk

CC=gcc
MAKE=make
BUILD_TYPE ?= debug
BUILD_DIR ?= $(CURDIR)/build
LIBRARY=libcapwap.a
ARFLAGS ?= rcs

#DEPS=$(wildcard )
SRCS=$(wildcard src/*.c)
OBJS=$(patsubst %.c, %.o, $(SRCS))
LFLAGS=-lconfig
CFLAGS=-I include/capwap -I src -Wall -fbounds-check -Wpedantic -Wextra
override CFLAGS += -Iinclude -Iinclude/capwap

%.o: %.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

$(LIBRARY): $(OBJS)
	$(AR) $(ARFLAGS) $(BUILD_DIR)/$@ $^

clean:
	rm -rf $(OBJS) $(BUILD_DIR)
