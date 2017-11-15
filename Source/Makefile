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

MAKEFILE_PATH = ../Makefiles

TARGET_SO_PATH = ../Bin/$(PLATFORM)$(BUILD_VARIANT)
ifeq ($(ARCH),universal)

TARGET_SONAME = $(S_NIX_SONAME_PREFIX)u.$(SO_SUFFIX)

else

TARGET_SONAME = $(S_NIX_SONAME_PREFIX)$(BITNESS).$(SO_SUFFIX)

endif

TARGET_SO = $(TARGET_SO_PATH)/$(TARGET_SONAME)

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
include $(SIMBAENGINE_DIR)/Makefiles/Rules/Rules.mak


##--------------------------------------------------------------------------------------------------
## Makedepend include
##--------------------------------------------------------------------------------------------------
include $(MAKEFILE_PATH)/Makedepend/$(PROJECT).depend
