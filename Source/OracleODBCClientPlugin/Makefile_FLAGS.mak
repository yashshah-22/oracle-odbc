#===================================================================================================

# Simba Technologies Inc.
# Copyright (C) 2020 Simba Technologies Incorporated
#
# Defines FLAGS (CFLAGS, LDFLAGS, etc) for the project.
#===================================================================================================

##--------------------------------------------------------------------------------------------------
## Common CFLAGS.
##--------------------------------------------------------------------------------------------------
COMMON_CFLAGS = $(DMFLAGS) \
-I$(subst ;, -I,$(DRV_INCLUDE_LIST)) \
-I$(subst ;, -I,$(SEN_INCLUDE_LIST)) \
-I$(subst ;, -I,$(DRV_EXT_INCLUDE_LIST))

CFLAGS = $(COMMON_CFLAGS) 

comma := ,
empty :=
space := $(empty) $(empty)
##--------------------------------------------------------------------------------------------------
## Libraries for all platforms
## C_BLD_DIR means we don't need to separate release and debug variables.
##--------------------------------------------------------------------------------------------------

## Set the base set of SimbaEngine libs.
SEN_LIB_PATH = $(SIMBAENGINE_DIR)/Lib/$(C_BLD_DIR)/

SEN_LIBS = $(SEN_LIB_PATH)$(subst $(comma),$(comma)$(SEN_LIB_PATH),$(DRV_NIX_SEN_SUPPORT_LIST))

MY_DRIVER_LIBS = $(subst ;,$(comma),$(DRV_NIX_LIBRARY_LIST) $(DRV_NIX_OPENSSL_STATIC_LIBS))

COMBINED_LIBS = $(patsubst %$(comma),%$(empty),$(subst $(space),$(comma),$(MY_DRIVER_LIBS)))
##--------------------------------------------------------------------------------------------------
## Linux
##--------------------------------------------------------------------------------------------------
ifeq ($(OS),Linux)

## Export map file
EXPORT_DEF = -Wl,--version-script=exports_Linux.map

COMMON_LDFLAGS =  $(EXPORT_DEF) \
                 -L$(ICULIB_PATH) $(ICU_LIBS) -ldl -lrt

SO_LDFLAGS       = $(COMMON_LDFLAGS) \
                --no-undefined \
                -Wl,--no-whole-archive,$(SEN_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
                --no-undefined \
                -Wl,--no-whole-archive,$(SEN_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_SO_DEBUG))
               


##--------------------------------------------------------------------------------------------------
## Mac OSX (Darwin)
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Darwin)

## Export map file
EXPORT_DEF = -exported_symbols_list exports_Darwin.map
SIMBA_LIBS_NORMALIZED = $(subst $(comma),$(space),$(SEN_LIBS))

COMMON_LDFLAGS = -L$(ICULIB_PATH) $(ICU_LIBS) $(EXPORT_DEF)

SO_LDFLAGS       = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
               -install_name $(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
               -install_name $(notdir $(TARGET_SO_DEBUG))

## Darwin
endif

## Linux
endif

