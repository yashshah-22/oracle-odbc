#===================================================================================================

# Simba Technologies Inc.
# Copyright (C) 2009-2021 Simba Technologies Incorporated
#
# Defines FLAGS (CFLAGS, LDFLAGS, etc) for the project.
#===================================================================================================

##--------------------------------------------------------------------------------------------------
## Common CFLAGS.
##--------------------------------------------------------------------------------------------------
COMMON_CFLAGS = $(DMFLAGS) \
-I. \
-I$(SIMBAENGINE_DIR)/Include/ \
-DHAVE_MEMMOVE \
${CMD_CFLAGS}

CFLAGS = $(COMMON_CFLAGS) 

comma := ,
empty :=
space := $(empty) $(empty)

##--------------------------------------------------------------------------------------------------
## AIX
##--------------------------------------------------------------------------------------------------
ifeq ($(OS),AIX)

## Export map file
EXPORT_DEF = -bE:exports_AIX.map

## Transform the SIMBA_LIBS to replace commas with spaces. This platform separates lib names with
## spaces.

COMMON_LDFLAGS :=$(COMMON_LDFLAGS) $(EXPORT_DEF) -lc

SO_LDFLAGS       = $(COMMON_LDFLAGS) 
SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) 

##--------------------------------------------------------------------------------------------------
## HP-UX
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),HP-UX)

## Export map file
EXPORT_DEF = 

COMMON_LDFLAGS = $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS) -Wl,+h=$(TARGET_SO_RELEASE)
SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) -Wl,+h=$(TARGET_SO_DEBUG)


##--------------------------------------------------------------------------------------------------
## Linux
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Linux)

## Export map file
EXPORT_DEF = -Wl,--version-script=exports_Linux.map

SONAME_RELEASE=$(notdir $(TARGET_SO_RELEASE))
SONAME_DEBUG=$(notdir $(TARGET_SO_DEBUG))

COMMON_LDFLAGS = $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS) -Wl,--no-undefined -Wl,--soname=$(SONAME_RELEASE)
SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) -Wl,--no-undefined -Wl,--soname=$(SONAME_DEBUG)

##--------------------------------------------------------------------------------------------------
## Solaris
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Solaris)

ifeq ($(findstring gcc,$(CL_COMPILER)),gcc)
## Export map file
EXPORT_DEF = -Wl,-M,exports_Solaris.map

COMMON_LDFLAGS = -lgcc -lstdc++ 

COMMON_LDFLAGS := $(COMMON_LDFLAGS) $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS)
SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) 


else

## Export map file
EXPORT_DEF = -M exports_Solaris.map

COMMON_LDFLAGS = 

COMMON_LDFLAGS := $(COMMON_LDFLAGS) $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS) 
SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) 


endif

##--------------------------------------------------------------------------------------------------
## Mac OSX (Darwin)
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Darwin)

## Export map file
EXPORT_DEF = -exported_symbols_list exports_Darwin.map

SONAME_RELEASE=$(notdir $(TARGET_SO_RELEASE))
SONAME_DEBUG=$(notdir $(TARGET_SO_DEBUG))

COMMON_LDFLAGS = 

COMMON_LDFLAGS := $(COMMON_LDFLAGS) $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS) -install_name $(SONAME_RELEASE)

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) -install_name $(SONAME_DEBUG)

## Darwin
endif
## Solaris
endif
## Linux
endif
## HP-UX
endif
## AIX
endif
