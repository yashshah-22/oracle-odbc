#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2012-2014 Simba Technologies Incorporated
#
# Defines FLAGS (CFLAGS, LDFLAGS, etc) for the project.
#===================================================================================================

##--------------------------------------------------------------------------------------------------
## Common CFLAGS.
##--------------------------------------------------------------------------------------------------
COMMON_CFLAGS = $(DMFLAGS) \
-I. \
-I./Core \
-I./CustomDataTypes \
-I./CustomDataTypes/Converters \
-I./CustomDataTypes/DataTypes \
-I./DataEngine \
-I./DataEngine/Buffers \
-I./DataEngine/Metadata \
-I./Resources \
-I../../../../ThirdParty/OracleOCI/$(PLATFORM)/include \
-I$(DRIVERSUPPORT_DIR)/Include \
-I$(SIMBAENGINE_DIR)/Include/DSI \
-I$(SIMBAENGINE_DIR)/Include/DSI/Client \
-I$(SIMBAENGINE_DIR)/Include/Support \
-I$(SIMBAENGINE_DIR)/Include/Support/Exceptions \
-I$(SIMBAENGINE_DIR)/Include/Support/Threading \
-I$(SIMBAENGINE_DIR)/Include/Support/TypedDataWrapper


ifeq ($(BUILDSERVER),exe)
CFLAGS = $(COMMON_CFLAGS) -I$(SIMBAENGINE_DIR)/Include/Server -DSERVERTARGET
else
CFLAGS = $(COMMON_CFLAGS)
endif

SIMBA_LIB_PATH = $(SIMBAENGINE_DIR)/Lib/$(PLATFORM)

# link ssl and driver-specific additions statically.
OPENSSL_LIBS_STATIC = $(OPENSSLLIB_PATH)/libssl.a,$(OPENSSLLIB_PATH)/libcrypto.a

## Set the base set of libs.
SIMBA_LIBS = $(SIMBA_LIB_PATH)/libSimbaDSI_<TARGET>.a,$(SIMBA_LIB_PATH)/libSimbaSupport_<TARGET>.a
SIMBA_LIBS_DEBUG = $(subst _<TARGET>,_debug,$(SIMBA_LIBS))
SIMBA_LIBS_RELEASE = $(subst _<TARGET>,,$(SIMBA_LIBS))

# Add the driver support lib
SIMBA_LIBS := $(SIMBA_LIBS),$(DRIVERSUPPORT_DIR)/Lib/$(PLATFORM)/libDriverSupport_<TARGET>.a

ifeq ($(BUILDSERVER),exe)

SIMBA_LIBS := $(SIMBA_LIBS),$(SIMBA_LIB_PATH)/libSimbaCommunications_<TARGET>.a,$(SIMBA_LIB_PATH)/libSimbaMessages_<TARGET>.a,$(SIMBA_LIB_PATH)/libSimbaServer_<TARGET>.a

else # BUILDSERVER != exe

# For SimbaODBC only, replace _<TARGET> with unixODBC_<TARGET>.
ifeq ($(UNIXODBC),1)
SIMBA_LIBS := $(SIMBA_LIBS),$(SIMBA_LIB_PATH)/libSimbaODBC_unixODBC_<TARGET>.a
else
SIMBA_LIBS := $(SIMBA_LIBS),$(SIMBA_LIB_PATH)/libSimbaODBC_<TARGET>.a
endif

endif

# Add the license module dependencies. We only link to the release version of the license module.
ifeq ($(RTU),1)
CFLAGS := $(CFLAGS) -I$(SIMBALICENSE_DIR)/Include -DDO_LICENSE_CHECK

ifeq ($(OS),Darwin)
SIMBA_LIBS := $(SIMBA_LIBS),$(SIMBALICENSE_DIR)/Lib/$(PLATFORM)/Release/libLicense_Release.a
else
SIMBA_LIBS := $(SIMBA_LIBS),$(SIMBALICENSE_DIR)/Lib/$(PLATFORM)/Release/libLicense$(BITNESS)_Release.a
endif

endif
comma := ,
empty :=
space := $(empty) $(empty)

##--------------------------------------------------------------------------------------------------
## Linux
##--------------------------------------------------------------------------------------------------
ifeq ($(OS),Linux)

## Export map file
EXPORT_DEF = -Wl,--version-script=exports_Linux.map


OCILIB_PATH = ../../../../ThirdParty/OracleOCI/$(PLATFORM)/lib
OCI_LIBS = -locci -lclntsh

COMMON_LDFLAGS = -L$(ICULIB_PATH) $(ICU_LIBS) $(EXPORT_DEF) -L$(OCILIB_PATH) $(OCI_LIBS)

ifeq ($(BUILDSERVER),exe)
COMMON_LDFLAGS := -L$(OPENSSLLIB_PATH) $(OPENSSL_LIBS) $(COMMON_LDFLAGS)
endif

ifeq ($(BUILDSERVER),exe)
BIN_LDFLAGS = $(COMMON_LDFLAGS) \
               -Wl,--whole-archive,$(SIMBA_LIBS_RELEASE) -Wl,--no-whole-archive

BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
               -Wl,--whole-archive,$(SIMBA_LIBS_DEBUG) -Wl,--no-whole-archive
else
SO_LDFLAGS       = $(COMMON_LDFLAGS) \
                --no-undefined --no-allow-shlib-undefined \
               -Wl,--whole-archive,$(SIMBA_LIBS_RELEASE) -Wl,--no-whole-archive \
	       -Wl,$(OPENSSL_LIBS_STATIC) \
               -Wl,--soname=$(TARGET_SO_RELEASE)

SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
                --no-undefined --no-allow-shlib-undefined \
               -Wl,--whole-archive,$(SIMBA_LIBS_DEBUG) -Wl,--no-whole-archive \
	       -Wl,$(OPENSSL_LIBS_STATIC) \
               -Wl,--soname=$(TARGET_SO_DEBUG)
endif

##--------------------------------------------------------------------------------------------------
## Mac OSX (Darwin)
##--------------------------------------------------------------------------------------------------
else
ifeq ($(OS),Darwin)

## Export map file
EXPORT_DEF = -exported_symbols_list exports_Darwin.map

# Transform the SIMBA_LIBS to replace commas with spaces. This platform separates lib names with
## spaces.
SIMBA_LIBS_NORMALIZED = $(subst $(comma),$(space),$(SIMBA_LIBS))

## Keep normalized definition; unlike simba_libs definition it is platform specific
SIMBA_LIBS_DEBUG = $(subst _<TARGET>,_debug,$(SIMBA_LIBS_NORMALIZED))
SIMBA_LIBS_RELEASE = $(subst _<TARGET>,,$(SIMBA_LIBS_NORMALIZED))

OCILIB_PATH = ../../../../ThirdParty/OracleOCI/$(PLATFORM)/lib
OCI_LIBS = -locci -lclntsh


COMMON_LDFLAGS = -L$(ICULIB_PATH) $(ICU_LIBS) $(EXPORT_DEF) -L$(OCILIB_PATH) $(OCI_LIBS)
#		 -Wl,--no-whole-archive \
#        	-Wl,--soname=$(TARGET_SO_DEBUG)

ifeq ($(BUILDSERVER),exe)
COMMON_LDFLAGS := -L$(OPENSSLLIB_PATH) $(OPENSSL_LIBS) $(COMMON_LDFLAGS)
endif


ifeq ($(BUILDSERVER),exe)
BIN_LDFLAGS = $(COMMON_LDFLAGS) \
               -all_load $(SIMBA_LIBS_RELEASE) 
BIN_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
                    -all_load $(SIMBA_LIBS_DEBUG) 
else

SO_LDFLAGS       = $(COMMON_LDFLAGS) \
                 --no-undefined --no-allow-shlib-undefined \
               -all_load $(SIMBA_LIBS_RELEASE) \
			   -Wl,$(OPENSSL_LIBS_STATIC) \
               -install_name=$(TARGET_SO_RELEASE)


SO_LDFLAGS_DEBUG = $(COMMON_LDFLAGS) \
                --no-undefined --no-allow-shlib-undefined \
               -all_load $(SIMBA_LIBS_DEBUG) \
	           -Wl,$(OPENSSL_LIBS_STATIC) \
               -install_name=$(TARGET_SO_DEBUG)

endif

## Darwin
endif
## Linux
endif

