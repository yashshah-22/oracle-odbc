#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2012 Simba Technologies Incorporated
#
# File: Source/Makefile
#===================================================================================================

## -------------------------------------------------------------------------------------------------
## PROJECT defines the project name. This is required for dependency inclusion.
## -------------------------------------------------------------------------------------------------
PROJECT = OracleODBC

MAKEFILE_PATH = ../Makefiles

ifeq ($(RTU),1)
BUILD_VARIANT = _RTU
endif

ifeq ($(BUILDSERVER),exe)

TARGET_BIN_PATH = ../Bin/$(PLATFORM)$(BUILD_VARIANT)
TARGET_BIN = $(TARGET_BIN_PATH)/simbaoracleodbc_server_<TARGET>

else

TARGET_SO_PATH = ../Bin/$(PLATFORM)$(BUILD_VARIANT)
ifeq ($(ARCH),universal)

TARGET_SO = $(TARGET_SO_PATH)/libsimbaoracleodbc_<TARGET>.$(SO_SUFFIX)

else
TARGET_SONAME = libsimbaoracleodbc$(BITNESS)_<TARGET>.$(SO_SUFFIX)

TARGET_SONAME_RELEASE  = $(subst _<TARGET>,,$(TARGET_SONAME))
TARGET_SONAME_DEBUG    = $(subst _<TARGET>,_debug,$(TARGET_SONAME))

TARGET_SO = $(TARGET_SO_PATH)/$(TARGET_SONAME)

endif 
endif

## -------------------------------------------------------------------------------------------------
## Sources used to build this library.
## -------------------------------------------------------------------------------------------------
include ./Makefile_SRCS.mak


## -------------------------------------------------------------------------------------------------
## CFLAGS, LDFLAGS, SO_LDFLAGS, etc used.
## -------------------------------------------------------------------------------------------------
include ./Makefile_FLAGS.mak

##--------------------------------------------------------------------------------------------------
## Platform-dependent and global Makefile rules includes
##--------------------------------------------------------------------------------------------------
include $(SIMBAENGINE_DIR)/Makefiles/Rules/Rules_$(OS).mak
include $(SIMBAENGINE_DIR)/Makefiles/Rules/Rules.mak


##--------------------------------------------------------------------------------------------------
## Makedepend include
##--------------------------------------------------------------------------------------------------
include $(MAKEFILE_PATH)/Makedepend/$(PROJECT).depend
