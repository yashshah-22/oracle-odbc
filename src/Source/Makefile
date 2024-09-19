#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2015 Simba Technologies Incorporated
#
# File: Source/Makefile
#===================================================================================================

## -------------------------------------------------------------------------------------------------
## PROJECT defines the project name. This is required for dependency inclusion.
## -------------------------------------------------------------------------------------------------
PROJECT = $(S_NIX_MAKEFILE_PROJECTNAME)
SHARED_MAKEFILE_PATH = ../dependencies/first-party/shared-makefiles
MAKEFILE_PATH = ../Makefiles

TARGET_SO_PATH = ../Bin/$(PLATFORM)$(BUILD_VARIANT)
ifeq ($(ARCH),universal)

TARGET_SONAME = $(S_NIX_SONAME_PREFIX)u.$(SO_SUFFIX)
TARGET_BINNAME= $(S_NIX_BINNAME_PREFIX)u

else

TARGET_SONAME = $(S_NIX_SONAME_PREFIX)$(BITNESS).$(SO_SUFFIX)
TARGET_BINNAME= $(S_NIX_BINNAME_PREFIX)$(BITNESS)

endif

ifeq ($(BUILDSERVER),exe)
TARGET_BIN_PATH = $(TARGET_SO_PATH)
TARGET_BIN = $(TARGET_SO_PATH)/$(TARGET_BINNAME)
else
TARGET_SO = $(TARGET_SO_PATH)/$(TARGET_SONAME)
endif

## -------------------------------------------------------------------------------------------------
## Sources used to build this library.
## -------------------------------------------------------------------------------------------------
include ./Makefile_SRCS_NV.mak


## -------------------------------------------------------------------------------------------------
## CFLAGS, LDFLAGS, SO_LDFLAGS, etc used.
## -------------------------------------------------------------------------------------------------
include ./Makefile_FLAGS_NV.mak


##--------------------------------------------------------------------------------------------------
## Platform-dependent and global Makefile rules includes
##--------------------------------------------------------------------------------------------------
include ../../dependencies/first-party/shared-makefiles/Rules/Rules.mak
ifeq ($(ARCH),universal)
BASIC_CFLAGS           = -Wall -arch x86_64 -DSIMBA -D_REENTRANT
BASIC_CFLAGS           += -DPLATFORM_DARWIN -DCLUNIX $(FLAG_NO_DM) $(FLAG_SHORT_WCHAR)
BASIC_CFLAGS           += $(FLAG_PLIST) $(FLAG_ERROR_STRS) $(FLAG_RESOURCE_BUNDLE) -fPIC
BASIC_CFLAGS           += -pthread -fdata-sections -ffunction-sections $(STDLIB)

BASIC_LDFLAGS          = -Wall $(UNDEF_TREAT) -arch x86_64 -DSIMBA -D_REENTRANT
BASIC_LDFLAGS          += -fPIC $(THREAD_FLAG) -Wl,-dead_strip $(STDLIB)

GLOBAL_CFLAGS           = $(BASIC_CFLAGS) $(CC_OPT_FLAGS) $(CC_OPT_DEBUG_FLAGS) $(S_$(C_COMPILER)_OPT)
GLOBAL_LDFLAGS          = $(BASIC_LDFLAGS) $(CC_OPT_FLAGS) $(S_$(C_COMPILER)_OPT)
endif
##--------------------------------------------------------------------------------------------------
## Makedepend include
##--------------------------------------------------------------------------------------------------
include $(MAKEFILE_PATH)/Makedepend/$(PROJECT).depend