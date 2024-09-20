// ==========================================================================================================================
///  @file ICUHelperFunctions.h
///
///  Implementation of the Class ICUHelperFunctions.
///
///  Copyright (C) 2015-2019 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_ICUHELPERFUNCTIONS_H_
#define _SIMBA_SUPPORT_ICUHELPERFUNCTIONS_H_

#include "NumberConverter.h"
#include "SupportException.h"
#include "unicode/utypes.h"
#include "simba_wstring.h"

#define VerifyICUStatusCode(in_status, in_name) \
    SIMBA_MULTI_LINE_MACRO_BEGIN \
        if (U_MEMORY_ALLOCATION_ERROR == (in_status)) \
        { \
            SIMBATHROW(std::bad_alloc()); \
        } \
        else if (U_FAILURE(in_status)) \
        { \
            SITHROW_SUPPORT_ERR2( \
                SI_ERR_ICU, \
                (in_name), \
                u_errorName(in_status)); \
        } \
        else if (U_ZERO_ERROR != in_status) \
        { \
            SIMBA_TRACE3("%s() => %s", (in_name), u_errorName(in_status)); \
        } \
    SIMBA_MULTI_LINE_MACRO_END

#endif