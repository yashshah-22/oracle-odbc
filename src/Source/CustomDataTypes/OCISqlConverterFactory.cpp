// =================================================================================================
///  @file OCISqlConverterFactory.cpp
///
///  Implementation of the class OCISqlConverterFactory
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISqlConverterFactory.h"

#include "ISqlToCConverter.h"
#include "IWarningListener.h"
#include "OCISTCCharToBinaryCvt.h"
#include "OCISTCDaySecondIntervalToBinaryCvt.h"
#include "OCISTCNumericToBinaryCvt.h"
#include "OCISTCNumericToCharCvt.h"
#include "OCISTCRealToBinaryCvt.h"
#include "OCISTCTimestampToBinaryCvt.h"
#include "OCISTCTimestampTZToCharCvt.h"
#include "OCISTCYearMonthIntervalToBinaryCvt.h"
#include "SqlCData.h"
#include "SqlCTypeMetadata.h"
#include "SqlData.h"
#include "SqlTypeMetadata.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================   
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlConverterFactory::OCISqlConverterFactory(bool in_useTDBinaryConverters) :
    m_useTDBinaryConverters(in_useTDBinaryConverters)
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlConverterFactory::~OCISqlConverterFactory()
{
    ; // Do nothing.
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<ISqlToCConverter> OCISqlConverterFactory::CreateNewCustomSqlToCConverter(
    const SqlData& in_source,
    const SqlCData& in_target,
    IWarningListener* in_warningListener)
{
    UNUSED(in_warningListener);

    const SqlTypeMetadata* sourceMeta = in_source.GetMetadata();
    if (in_target.GetMetadata()->IsCharacterType())
    {
        if (sourceMeta->IsExactNumericType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCNumericToCharCvt());
        }

        if ((SQLT_TIMESTAMP_TZ == sourceMeta->GetUserDataType()) ||
            (SQLT_TIMESTAMP_LTZ == sourceMeta->GetUserDataType()))
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCTimestampTZToCharCvt<simba_char*>());
        }
    }
    else if (in_target.GetMetadata()->IsWideCharacterType())
    {
        if (sourceMeta->IsExactNumericType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCNumericToCharCvt());
        }

        if ((SQLT_TIMESTAMP_TZ == sourceMeta->GetUserDataType()) ||
            (SQLT_TIMESTAMP_LTZ == sourceMeta->GetUserDataType()))
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCTimestampTZToCharCvt<wchar_t*>());
        }
    }
    else if (m_useTDBinaryConverters && 
             in_target.GetMetadata()->IsBinaryType())
    {
        // Only return the TD binary converters if the flag has been set.
        if (sourceMeta->IsCharacterType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCCharToBinaryCvt());
        }
        else if (sourceMeta->IsExactNumericType())
        {
            simba_int16 precision = sourceMeta->GetPrecision();
            if (precision <= 2)
            {
                return AutoPtr<ISqlToCConverter>(new OCISTCNumericToBinaryCvt<simba_byte>());
            }
            else if (precision <= 4)
            {
                return AutoPtr<ISqlToCConverter>(new OCISTCNumericToBinaryCvt<simba_int16>());
            }
            else if (precision <= 9)
            {
                return AutoPtr<ISqlToCConverter>(new OCISTCNumericToBinaryCvt<simba_int32>());
            }
            else if (precision <= 18)
            {
                return AutoPtr<ISqlToCConverter>(new OCISTCNumericToBinaryCvt<simba_int64>());
            }

            assert(precision <= 38);
            return AutoPtr<ISqlToCConverter>(new OCISTCNumericToBinaryCvt<simba_byte*>());
        }
        else if (TDW_SQL_TYPE_TIMESTAMP == sourceMeta->GetTDWType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCTimestampToBinaryCvt());
        }
        else if (TDW_SQL_INTERVAL_DAY_TO_SECOND == sourceMeta->GetTDWType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCDaySecondIntervalToBinaryCvt());
        }
        else if (TDW_SQL_INTERVAL_YEAR_TO_MONTH == sourceMeta->GetTDWType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCYearMonthIntervalToBinaryCvt());
        }
        else if (TDW_SQL_REAL == sourceMeta->GetTDWType())
        {
            return AutoPtr<ISqlToCConverter>(new OCISTCRealToBinaryCvt());
        }
    }

    return AutoPtr<ISqlToCConverter>();
}
