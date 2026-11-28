ARCH := arm64
CONFIG_HELLO ?= m
obj-$(CONFIG_HELLO) += hello.o
ROOTDIR := /home/student/rpi-buildroot-2026.08/output/build/linux-custom
CROSS_COMPILE_DIR ?= /home/student/rpi-buildroot-2026.08/output/host/bin/
CROSS_COMPILE ?= $(CROSS_COMPILE_DIR)aarch64-linux-
PWD := $(shell pwd)

default:
	$(MAKE) CROSS_COMPILE=$(CROSS_COMPILE) -C $(ROOTDIR) ARCH=$(ARCH) M=$(PWD) modules

clean:
	$(MAKE) CROSS_COMPILE=$(CROSS_COMPILE) -C $(ROOTDIR) ARCH=$(ARCH) M=$(PWD) clean