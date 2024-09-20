#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2016 Simba Technologies Incorporated
#
# Master NV makefile for Simba drivers.
#===================================================================================================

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
include ../../dependencies/first-party/shared-makefiles/Platform.mak
include ../../dependencies/first-party/shared-makefiles/Rules/ReadProps.mak

##--------------------------------------------------------------------------------------------------
## Recursively make target rules
##--------------------------------------------------------------------------------------------------

default: all

all: release

include ../../dependencies/first-party/shared-makefiles/Master_Targets.mak
include ../../dependencies/first-party/shared-makefiles/Master_Eval_Targets.mak
