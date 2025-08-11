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
SEN_ESSENTIALS_LIBRARIES = $(SEN-SDK_DRIVER-DEV-ESSENTIALS_LIBRARY_DIR)/$(subst $(comma),$(comma)$(SEN-SDK_DRIVER-DEV-ESSENTIALS_LIBRARY_DIR)/,$(SEN-SDK_DRIVER-DEV-ESSENTIALS_NIX_LIBRARY_LIST))
SEN_ODBC_LIBRARIES = $(SEN-SDK_ODBC_LIBRARY_DIR)/$(subst $(comma),$(comma)$(SEN-SDK_ODBC_LIBRARY_DIR)/,$(SEN-SDK_ODBC_NIX_LIBRARY_LIST))
SEN_SQLENGINE_LIBRARIES = $(SEN-SDK_SQL-ENGINE_LIBRARY_DIR)/$(subst $(comma),$(comma)$(SEN-SDK_SQL-ENGINE_LIBRARY_DIR)/,$(SEN-SDK_SQL-ENGINE_NIX_LIBRARY_LIST))

# Combine the SEN libraries
SEN_LIBRARIES = $(SEN_ESSENTIALS_LIBRARIES) $(SEN_ODBC_LIBRARIES) $(SEN_SQLENGINE_LIBRARIES)

# Strip any trailing whitespace
STRIPPED_SEN_LIBRARIES = $(strip $(SEN_LIBRARIES))

# Replace the in-between spaces with commas, remove trailing comma.
COMBINED_SEN_LIBRARIES = $(patsubst %$(comma),%$(empty),$(subst $(space),$(comma),$(STRIPPED_SEN_LIBRARIES)))
# $(warning New combined libs is $(COMBINED_SEN_LIBRARIES))

# Add the driver support lib
DRIVERSUPPORT_LIBS = $(SHARED-DRIVERSUPPORT_DIR)/lib/libDriverSupport.a

# Use the libraries requested by props file too.  Note that windows and non-windows have diverged at this time.
MY_DRIVER_LIBS = $(subst ;,$(comma),$(DRV_NIX_LIBRARY_LIST))

# Add the license module dependencies. We only link to the release version of the license module.
ifeq ($(RTU),1)
RTU_CFLAGS = -I$(SHARED-LICENSING_INCLUDE_DIR) -DDO_LICENSE_CHECK
ifeq ($(OS),Darwin)
  ifeq ($(ARCH),multiarch)
    RTU_LIBS = $(SHARED-LICENSING_LIBRARY_DIR)/libLicense64-universal_Release.a
  else
    RTU_LIBS = $(SHARED-LICENSING_LIBRARY_DIR)/libLicense_Release.a
  endif #ARCH
else
RTU_LIBS = $(SHARED-LICENSING_LIBRARY_DIR)/libLicense$(BITNESS)_Release.a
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

# Required flag for centos7 gcc5_5 builds as centos7 doesn't come with gcc5_5 installed.
STATIC_CPP_FLAG = -static-libstdc++

ifeq ($(USE_DYNAMIC_LINKING), 0)
  ## Statically linked
COMMON_LDFLAGS = $(EXPORT_DEF) \
                -L$(ICULIB_PATH) $(ICU_LIBS) \
                -L$(OCI_LIBRARY_DIR) $(OCI_LIBS) -ldl -lrt \
                -Wl,-rpath='$$ORIGIN'
else
  ## Dynamically linked
COMMON_LDFLAGS = $(EXPORT_DEF) -L$(OCI_LIBRARY_DIR) $(OCI_LIBS)\
                -Wl,-rpath='$$ORIGIN' \
               -Wl,-rpath='$$ORIGIN/ThirdParty/.' -L$(ICULIB_PATH) $(ICU_LIBS) \
               -Wl,-rpath='$$ORIGIN/ThirdParty/.' -L$(OPENSSL_BASE_CENTOS7_LIB_DIR) $(OPENSSL_LIBS) -ldl -lrt
endif

ifeq ($(BUILDSERVER),exe)

BIN_LDFLAGS   = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(COMBINED_SEN_LIBRARIES) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_BIN_RELEASE))

BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -Wl,-lstdc++ \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(COMBINED_SEN_LIBRARIES) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_BIN_DEBUG))

else

SO_LDFLAGS   = $(COMMON_LDFLAGS) \
               $(STATIC_CPP_FLAG) \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(COMBINED_SEN_LIBRARIES) -Wl,--no-whole-archive \
                -Wl,$(COMBINED_LIBS) \
               -Wl,--soname=$(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -Wl,--no-undefined \
               -Wl,--whole-archive,$(COMBINED_SEN_LIBRARIES) -Wl,--no-whole-archive \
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
SIMBA_LIBS_NORMALIZED = $(subst $(comma),$(space),$(COMBINED_SEN_LIBRARIES))


OCI_LIBS = -locci -lclntsh

COMMON_LDFLAGS = -L$(ICULIB_PATH) $(ICU_LIBS) $(EXPORT_DEF) -L$(OCI_LIBRARY_DIR) $(OCI_LIBS)

ifeq ($(BUILDSERVER),exe)

BIN_LDFLAGS       = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS)

BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS)

else

SO_LDFLAGS       = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name $(notdir $(TARGET_SO_RELEASE))

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_NORMALIZED) \
             -Wl,$(COMBINED_LIBS) \
               -install_name $(notdir $(TARGET_SO_DEBUG))
endif 
## Darwin
endif

## Linux
endif
