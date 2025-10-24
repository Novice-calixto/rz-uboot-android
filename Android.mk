#
# Copyright (C) 2011 The Android Open-Source Project
# Copyright (C) 2018 GlobalLogic
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

# Include only for Renesas ones.
ifneq (,$(filter $(TARGET_DEVICE), hihope_rzg2n hihope_rzg2m smarc_rzg2l))

NPROC := /usr/bin/nproc

ifeq ($(PRODUCT_OUT),)
$(error "PRODUCT_OUT is not set")
endif

PRODUCT_OUT_ABS         := $(abspath $(PRODUCT_OUT))

UBOOT_SRC               := $(abspath ./device/renesas/bootloaders/u-boot)
UBOOT_OUT               := $(PRODUCT_OUT)/obj/UBOOT_OBJ
UBOOT_OUT_ABS           := $(abspath $(UBOOT_OUT))
UBOOT_OUT_ABS_DEV       := $(UBOOT_OUT_ABS)/UBOOT_DEV_OBJ
UBOOT_OUT_ABS_SMARC     := $(UBOOT_OUT_ABS)/UBOOT_SMARC_OBJ

UBOOT_BINARY            := $(UBOOT_OUT)/u-boot.bin
UBOOT_SREC              := $(UBOOT_OUT)/u-boot-elf.srec

ifeq ($(TARGET_DEVICE), hihope_rzg2n)
ifeq ($(USE_GKI), true)
RZ_GKI_DEFCONFIG	:= $(TARGET_DEVICE)_gki_defconfig
endif #USE_GKI
endif #TARGET_DEVICE hihope_rzg2n

ifeq ($(TARGET_DEVICE), smarc_rzg2l)
UBOOT_KCFLAGS           := -fgnu89-inline --sysroot=$(abspath prebuilts/gcc/linux-x86/aarch64/gcc-arm-9.2-2019.12-x86_64-aarch64-none-linux-gnu/)

# Reducing reserved memory
ifeq ($(REDUCE_RESERVED_MEM), true)
UBOOT_KCFLAGS           += -DREDUCE_RESERVED_MEM
endif

else
UBOOT_KCFLAGS           := -fgnu89-inline --sysroot=$(abspath prebuilts/gcc/linux-x86/aarch64/aarch64-linux-gnu/)
endif
UBOOT_ARCH_PARAMS       := HOSTCC=$(ANDROID_CLANG_TOOLCHAIN) CROSS_COMPILE=$(BSP_GCC_CROSS_COMPILE) ARCH=$(TARGET_ARCH)
UBOOT_ARCH_PARAMS       += HOSTCFLAGS="-fuse-ld=lld" HOSTLDFLAGS=-fuse-ld=lld

CLANGFLAGS              := -target aarch64-linux-gnu- --sysroot=$(abspath prebuilts/gcc/linux-x86/aarch64/aarch64-linux-gnu/)

UBOOT_SCAN_BUILD_CMD := $(abspath $(LLVM_PREBUILTS_PATH)/scan-build) \
	-o $(OUT_DIR)/sb-reports/u-boot \
	--use-analyzer=$(abspath $(LLVM_PREBUILTS_PATH)/clang)

UBOOT_SCAN_BUILD_FLAGS := SCAN_BUILD=1 HOST_TOOLCHAIN=$(BSP_GCC_HOST_TOOLCHAIN) CROSS_COMPILE=$(BSP_GCC_CROSS_COMPILE) ARCH=$(TARGET_ARCH) \
	CC='$(abspath $(LLVM_PREBUILTS_PATH)/clang) '

UBOOT_CONFIG_CMD := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) \
	$(TARGET_BOOTLOADER_BOARD_NAME)_defconfig

UBOOT_BUILD_CMD := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS)  KCFLAGS+="$(UBOOT_KCFLAGS)" all
# --------------------------RZ/G2L--------------------------------
# For RZ/G2L Smarc
UBOOT_CONFIG_CMD_SMARC := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) \
        smarc-rzg2l_defconfig

UBOOT_BUILD_CMD_SMARC := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC)  KCFLAGS+="$(UBOOT_KCFLAGS)" all

# For RZ/G2L dev
UBOOT_CONFIG_CMD_DEV := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) \
        rzg2l-dev_defconfig

UBOOT_BUILD_CMD_DEV := $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV)  KCFLAGS+="$(UBOOT_KCFLAGS)" all
# --------------------------end of RZ/G2L-------------------------
u-boot:
	$(MKDIR) -p $(UBOOT_OUT_ABS)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) mrproper
ifneq ($(RZ_GKI_DEFCONFIG),)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) $(RZ_GKI_DEFCONFIG)
else
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) $(TARGET_BOOTLOADER_BOARD_NAME)_defconfig
endif
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) KCFLAGS+="$(UBOOT_KCFLAGS)" -j `$(NPROC)`
	cp -vF $(UBOOT_OUT_ABS)/u-boot.bin $(UBOOT_OUT_ABS)/u-boot-elf.srec $(PRODUCT_OUT_ABS)/

scan-build-uboot:
	@echo "Starting scan-build for UBOOT"
	rm -rf $(UBOOT_OUT_ABS)/*
	$(MKDIR) -p $(UBOOT_OUT_ABS)
	$(ANDROID_MAKE) $(UBOOT_ARCH_PARAMS) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) mrproper
ifneq ($(RZ_GKI_DEFCONFIG),)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) $(RZ_GKI_DEFCONFIG)
else
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS) $(TARGET_BOOTLOADER_BOARD_NAME)_defconfig
endif
	$(UBOOT_ARCH_PARAMS) $(UBOOT_SCAN_BUILD_CMD) /bin/bash -c "CLANGFLAGS=\"$(CLANGFLAGS)\" CLANG=$(abspath $(LLVM_PREBUILTS_PATH)/clang) CCC_CC=$(abspath $(LLVM_PREBUILTS_PATH)/clang) SCAN_BUILD=1  $(ANDROID_MAKE) -i -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS)"

u-boot_smarc:
	$(MKDIR) -p $(UBOOT_OUT_ABS_SMARC)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) mrproper
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) smarc-rzg2l_defconfig
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) KCFLAGS+="$(UBOOT_KCFLAGS)" -j `$(NPROC)`
	cp -vF $(UBOOT_OUT_ABS_SMARC)/u-boot.bin $(PRODUCT_OUT_ABS)/u-boot_smarc.bin

scan-build-uboot_smarc:
	@echo "Starting scan-build for UBOOT SMARC"
	rm -rf $(UBOOT_OUT_ABS_SMARC)/*
	$(MKDIR) -p $(UBOOT_OUT_ABS_SMARC)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) mrproper
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC) smarc-rzg2l_defconfig
	$(UBOOT_ARCH_PARAMS) $(UBOOT_SCAN_BUILD_CMD) /bin/bash -c "CLANGFLAGS=\"$(CLANGFLAGS)\" CLANG=$(abspath $(LLVM_PREBUILTS_PATH)/clang) CCC_CC=$(abspath $(LLVM_PREBUILTS_PATH)/clang) SCAN_BUILD=1  $(ANDROID_MAKE) -i -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_SMARC)"

u-boot_dev:
	$(MKDIR) -p $(UBOOT_OUT_ABS_DEV)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) mrproper
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) rzg2l-dev_defconfig
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) KCFLAGS+="$(UBOOT_KCFLAGS)" -j `$(NPROC)`
	cp -vF $(UBOOT_OUT_ABS_DEV)/u-boot.bin $(PRODUCT_OUT_ABS)/u-boot_dev.bin

scan-build-uboot_dev:
	@echo "Starting scan-build for UBOOT DEV"
	rm -rf $(UBOOT_OUT_ABS_DEV)/*
	$(MKDIR) -p $(UBOOT_OUT_ABS_DEV)
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) mrproper
	$(UBOOT_ARCH_PARAMS) $(ANDROID_MAKE) -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV) rzg2l-dev_defconfig
	$(UBOOT_ARCH_PARAMS) $(UBOOT_SCAN_BUILD_CMD) /bin/bash -c "CLANGFLAGS=\"$(CLANGFLAGS)\" CLANG=$(abspath $(LLVM_PREBUILTS_PATH)/clang) CCC_CC=$(abspath $(LLVM_PREBUILTS_PATH)/clang) SCAN_BUILD=1  $(ANDROID_MAKE) -i -C $(UBOOT_SRC) O=$(UBOOT_OUT_ABS_DEV)"

# ----------------------------------------------------------------------

include $(CLEAR_VARS)
LOCAL_MODULE                := u-boot
LOCAL_MODULE_TAGS           := optional
include $(BUILD_PHONY_PACKAGE)

include $(CLEAR_VARS)
LOCAL_MODULE                := scan-build-uboot
LOCAL_MODULE_TAGS           := optional
LOCAL_CC="$(abspath $(LLVM_PREBUILTS_PATH)/../libexec/ccc-analyzer)"
include $(BUILD_PHONY_PACKAGE)

# For RZ/G2L smarc
include $(CLEAR_VARS)
LOCAL_MODULE                := u-boot_smarc
LOCAL_MODULE_TAGS           := optional
include $(BUILD_PHONY_PACKAGE)

include $(CLEAR_VARS)
LOCAL_MODULE                := scan-build-uboot_smarc
LOCAL_MODULE_TAGS           := optional
LOCAL_CC="$(abspath $(LLVM_PREBUILTS_PATH)/../libexec/ccc-analyzer)"
include $(BUILD_PHONY_PACKAGE)

# For RZ/G2L dev
include $(CLEAR_VARS)
LOCAL_MODULE                := u-boot_dev
LOCAL_MODULE_TAGS           := optional
include $(BUILD_PHONY_PACKAGE)

include $(CLEAR_VARS)
LOCAL_MODULE                := scan-build-uboot_dev
LOCAL_MODULE_TAGS           := optional
LOCAL_CC="$(abspath $(LLVM_PREBUILTS_PATH)/../libexec/ccc-analyzer)"
include $(BUILD_PHONY_PACKAGE)


endif # TARGET_DEVICE hihope_rzg2n hihope_rzg2m smarc_rzg2l
