#===================================================================================================

# Simba Technologies Inc.
# Copyright (C) 2019 Simba Technologies Incorporated
#
# Defines FLAGS (CFLAGS, LDFLAGS, etc) for the project.
#===================================================================================================

## Default DataSource (Oracle) to Build if DRV_PRODUCT environment variable is not provided
DRV_PRODUCT ?= SIMBA_ORCL

##--------------------------------------------------------------------------------------------------
## Common CFLAGS.
## Read most flags from the .props file.
## RTU CFLAGS is empty unless RTU is on.
##--------------------------------------------------------------------------------------------------
COMMON_CFLAGS = $(DMFLAGS) \
-I$(subst ;, -I,$(DRV_EXT_INCLUDE_LIST)) \
-I$(subst ;, -I,$(DRV_INCLUDE_LIST)) \
-I$(subst ;, -I,$(SEN_INCLUDE_LIST)) \
-I$(subst ;, -I,$(DRV_EXT_NIX_INCLUDE_LIST)) \
$(RTU_CFLAGS) \
-D$(DRV_PRODUCT)

CFLAGS = $(COMMON_CFLAGS)
##--------------------------------------------------------------------------------------------------
## Libraries for all platforms
## C_BLD_DIR means we don't need to separate release and debug variables.
##--------------------------------------------------------------------------------------------------

## Set the base set of SimbaEngine libs.
SEN_LIB_PATH = $(SIMBAENGINE_DIR)/Lib/$(C_BLD_DIR)/

ifeq ($(BUILDSERVER),exe)
SEN_LIBS = $(SEN_LIB_PATH)$(subst $(comma),$(space)$(SEN_LIB_PATH),$(DRV_NIX_SEN_LIBRARY_LIST),$(DRV_NIX_SEN_SERVER_LIBRARY_LIST))
$(CFLAGS) += -DSERVER_TARGET
else
SEN_LIBS = $(SEN_LIB_PATH)$(subst $(comma),$(space)$(SEN_LIB_PATH),$(DRV_NIX_SEN_LIBRARY_LIST),$(DRV_NIX_SEN_ODBC_LIBRARY_LIST))
endif

# Add the driver support lib
DRIVERSUPPORT_LIBS = $(DRIVERSUPPORT_DIR)/Lib/$(C_BLD_DIR)/libDriverSupport.a

# Use the libraries requested by props file too.  Note that windows and non-windows have diverged at this time.
ifeq ($(OS),Darwin)
MY_DRIVER_LIBS = $(subst ;,$(comma),$(DRV_NIX_LIBRARY_LIST) $(DRV_NIX_OPENSSL_STATIC_LIBS))
else
ifeq ($(USE_DYNAMIC_LINKING),1)
MY_DRIVER_LIBS = $(subst ;,$(comma),$(DRV_NIX_LIBRARY_LIST))
else
MY_DRIVER_LIBS = $(subst ;,$(comma),$(DRV_NIX_LIBRARY_LIST) $(DRV_NIX_OPENSSL_STATIC_LIBS))
endif
endif

# Add the license module dependencies. We only link to the release version of the license module.
ifeq ($(RTU),1)
RTU_CFLAGS = -I$(SIMBALICENSE_DIR)/Include -DDO_LICENSE_CHECK
ifeq ($(OS),Darwin)
RTU_LIBS = $(SIMBALICENSE_DIR)/Lib/$(OLDPLATFORM)/Release/libLicense_Release.a
else
RTU_LIBS = $(SIMBALICENSE_DIR)/Lib/$(OLDPLATFORM)/Release/libLicense$(BITNESS)_Release.a
endif

endif # RTU

# This block assembles the libraries into one variable, without excess separators.
# Step 1: Combine libraries with space separators.
OTHER_LIBS = $(DRIVERSUPPORT_LIBS) $(RTU_LIBS) $(MY_DRIVER_LIBS)
# Step 2: Remove excess spaces and then replace the spaces with commas.
STRIPPED_LIBS = $(strip $(OTHER_LIBS))
# Step 3: Replace the spaces with commas, then remove the trailing comma on centos5 (gmake bug).
COMBINED_LIBS = $(patsubst %$(comma),%$(empty),$(subst $(space),$(comma),$(STRIPPED_LIBS)))
# $(warning New combined libs is $(COMBINED_LIBS))

comma := ,
empty :=
space := $(empty) $(empty)

##--------------------------------------------------------------------------------------------------
## Linux
##--------------------------------------------------------------------------------------------------
ifeq ($(OS),Linux)

## Export map file
EXPORT_DEF = -Wl,--version-script=exports_Linux.map

OCI_LIBS = -locci -lclntsh

ifeq ($(USE_DYNAMIC_LINKING), 0)
  ## Statically linked
COMMON_LDFLAGS = $(EXPORT_DEF) \
                -L$(ICULIB_PATH) $(ICU_LIBS) \
                -L$(OCI_LIB_PATH) $(OCI_LIBS) -ldl -lrt \
                -Wl,-rpath='$$ORIGIN'
else
  ## Dynamically linked
COMMON_LDFLAGS = $(EXPORT_DEF) -L$(OCI_LIB_PATH) $(OCI_LIBS) \
                -Wl,-rpath='$$ORIGIN' \
               -Wl,-rpath='$$ORIGIN/ThirdParty/.' -L$(ICULIB_PATH) $(ICU_LIBS) \
               -Wl,-rpath='$$ORIGIN/ThirdParty/.' -L$(OPENSSLLIB_PATH) $(OPENSSL_LIBS) -ldl -lrt
endif

ifeq ($(BUILDSERVER),exe)

BIN_LDFLAGS   = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(SEN_LIBS) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_BIN_RELEASE))

BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(SEN_LIBS) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_BIN_DEBUG))

else

SO_LDFLAGS   = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(SEN_LIBS) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(SEN_LIBS) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_SO_DEBUG))
endif
##--------------------------------------------------------------------------------------------------
## Mac OSX (Darwin)
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Darwin)

## Export map file
EXPORT_DEF = -exported_symbols_list exports_Darwin.map

#TODO: Revisit the need to replace commas with spaces.
## Transform the SEN_LIBS to replace commas with spaces. This platform separates lib names with
## spaces.
SIMBA_LIBS_NORMALIZED = $(subst $(comma),$(space),$(SEN_LIBS))


OCI_LIBS = -locci -lclntsh

COMMON_LDFLAGS = -L$(ICULIB_PATH) $(ICU_LIBS) $(EXPORT_DEF) -L$(OCI_LIB_PATH) $(OCI_LIBS)

ifeq ($(BUILDSERVER),exe)

BIN_LDFLAGS       = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name=$(notdir $(TARGET_BIN_RELEASE))

BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name=$(notdir $(TARGET_BIN_DEBUG))

else

SO_LDFLAGS       = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name=$(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name=$(notdir $(TARGET_SO_DEBUG))
endif 
## Darwin
endif

## Linux
endif
