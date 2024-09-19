///////////////////////////////////////////////////////////////////////////////////////////////////
/// @file OCICustomTypes.h
///
/// Header for using the custom C and Sql types.
///
/// Copyright (C) 2020 Simba Technologies Incorporated
///////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef _OCI_CUSTOM_TYPES_
#define _OCI_CUSTOM_TYPES_

#ifdef _WIN32
// Need to include this before sqltypes.h on windows platforms, because the ODBC headers depends on windows.h
#include <windows.h>
#endif

#include <sqltypes.h>

#define _OCI_DRIVER_GUID_DATA1 0x02af2520
#define _OCI_DRIVER_GUID_DATA2 0x5c2c
#define _OCI_DRIVER_GUID_DATA3 0x4ae8
#define _OCI_DRIVER_GUID_DATA4 {0xbe,0x08,0xa1,0xed,0x21,0x73,0x9b,0x91}

#define OCI_PLUGIN_GUID_STR "02af2520-5c2c-4ae8-be08-a1ed21739b91"
#define OCI_PLUGIN_GUID { _OCI_DRIVER_GUID_DATA1, _OCI_DRIVER_GUID_DATA2, _OCI_DRIVER_GUID_DATA3, _OCI_DRIVER_GUID_DATA4 }



#endif