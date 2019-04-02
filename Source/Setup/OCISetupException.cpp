//==================================================================================================
///  @file OCISetupException.cpp
///
///  Implementation of the class OCISetupException.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCISetupException.h"

#include "DSBaseResource.h"
#include "OCIResourceHelper.h"
#include "resource.h"

#include <odbcinst.h>

using namespace Simba::OracleOCI;

// Static ==========================================================================================
static const UINT RESOURCE_CODES[OCISetupException::CFG_DLG_ERROR_LAST] = 
{ 
    IDS_ERROR_INVALID_HWND_1, 
    IDS_ERROR_INVALID_KEYWORD_VALUE_1, 
    IDS_ERROR_INVALID_NAME_1, 
    IDS_ERROR_INVALID_REQUEST_TYPE_1, 
    IDS_ERROR_REQUEST_FAILED_1, 
    IDS_ERROR_DRIVER_SPECIFIC_1,
    IDS_ERROR_REGISTRY_WRITE_1,
    IDS_ERROR_INVALID_PORT,
    IDS_ERROR_INVALID_MAX_LOG_NUM_1,
    IDS_ERROR_INVALID_MAX_LOG_SIZE_1
};

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OCISetupException::GetErrorMsg() const
{
    return OCIResourceHelper::LoadStringResource(RESOURCE_CODES[m_errorCode]);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
DWORD OCISetupException::GetErrorCode() const
{
    switch(m_errorCode)
    {
        case CFG_DLG_ERROR_INVALID_HWND:
        {
            return ODBC_ERROR_INVALID_HWND;
        }

        case CFG_DLG_ERROR_INVALID_KEYWORD_VALUE:
        {
            return ODBC_ERROR_INVALID_KEYWORD_VALUE;
        }

        case CFG_DLG_ERROR_INVALID_NAME:
        {
            return ODBC_ERROR_INVALID_NAME;
        }

        case CFG_DLG_ERROR_INVALID_REQUEST_TYPE:
        {
            return ODBC_ERROR_INVALID_REQUEST_TYPE;
        }

        case CFG_DLG_ERROR_REQUEST_FAILED:
        {
            return ODBC_ERROR_REQUEST_FAILED;
        }

        case CFG_DLG_ERROR_DRIVER_SPECIFIC:
        {
            return ODBC_ERROR_REQUEST_FAILED;
        }

        default:
        {
            assert(false);
            return ODBC_ERROR_REQUEST_FAILED;
        }
    }
}
