#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2016 Simba Technologies Incorporated
#
# Master NV makefile for Simba drivers.
#===================================================================================================

## Start of get variables from MS props file
# Note that P4_ROOT must be set.
ifeq ($(P4_ROOT),)
$(error Must set P4_ROOT variable to the perforce root.)
endif

#Determine props file based on Env
DRV_PRODUCT ?= SIMBA_ORCL

ifeq ($(DRV_PRODUCT),SIMBA_AORC)
  DRV_PROPS:=aorc_driver.props
else
  DRV_PROPS:=driver.props
endif

PROPSFILE:=$(wildcard ../Source/$(DRV_PROPS))
ifeq ($(words $(PROPSFILE)),0)
$(error Unable to find an $(DRV_PROPS) file)
endif
ifneq ($(words $(PROPSFILE)),1)
$(error More than one *.props file found. (Found: $(PROPSFILE)))
else
$(info Using props file: $(PROPSFILE))
endif

# This line reads all the 'UserMacros' from VisualStudio and sets them as build variables, 
#  overriding environment variables.
# Set properties (aka use macros) as variables.
# Make doesn't deal well with spaces, so use $(spacer) to allow variables to contain spaces.
# Note that consecutive spaces will be converted to one $spacer to keep gmake happy.
# This export will fail on non-word variable names, especially '.' and whitespace.
spacer = $(blanker) $(blanker)
$(foreach x,$(shell sed -n '/<PropertyGroup Label="UserMacros">/,/<\/PropertyGroup>/{ s/\\/\//g; \
	s/\([^ ]\)[ ][ ]*/\1\$$(spacer)/g; \
	/PropertyGroup/!s/ *<\([^>]*\)>\([^<]*\).*/export \1=\2/p;}' \
	$(PROPSFILE)),$(eval $(value x))) 
## End of get variables from MS props file

##--------------------------------------------------------------------------------------------------
## Build options
##--------------------------------------------------------------------------------------------------

OS_ICU_COUSTOM = $(shell uname)

ifeq ($(USE_DYNAMIC_LINKING),1)
USE_STATIC_ICU_LIBS = 0
else
USE_STATIC_ICU_LIBS = 1
endif


##--------------------------------------------------------------------------------------------------
## Static libraries to build
##--------------------------------------------------------------------------------------------------

LIBS = 

##--------------------------------------------------------------------------------------------------
## Shared libraries to build
##--------------------------------------------------------------------------------------------------

ifeq ($(BUILDSERVER),exe)
BINS = ../Source
SHAREDLIBS = ../Source/OracleODBCClientPlugin
else
SHAREDLIBS = ../Source
endif

##--------------------------------------------------------------------------------------------------
## ALL_TARGETS is a specific order: build libraries, shared libraries, and binaries
## This defines the order in which they are built
##--------------------------------------------------------------------------------------------------

ALL_TARGETS = $(LIBS) $(SHAREDLIBS) $(BINS)


##--------------------------------------------------------------------------------------------------
## Setting up global platform information.
##--------------------------------------------------------------------------------------------------
include $(SIMBAENGINE_DIR)/Makefiles/Platform.mak


##--------------------------------------------------------------------------------------------------
## Recursively make target rules
##--------------------------------------------------------------------------------------------------

default: all

all: release

include $(SIMBAENGINE_DIR)/Makefiles/Master_Targets.mak
include $(SIMBAENGINE_DIR)/Makefiles/Master_Eval_Targets.mak
