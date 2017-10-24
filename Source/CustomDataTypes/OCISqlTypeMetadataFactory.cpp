// =================================================================================================
///  @file OCISqlTypeMetadataFactory.cpp
///
///  Implementation of the class OCISqlTypeMetadataFactory.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISqlTypeMetadataFactory.h"

#include "AutoPtr.h"
#include "OCISqlTypeMetadata.h"
#include "TypeDefines.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlTypeMetadataFactory::OCISqlTypeMetadataFactory()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlTypeMetadataFactory::~OCISqlTypeMetadataFactory()
{
    ; // Do nothing.
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
SqlTypeMetadata* OCISqlTypeMetadataFactory::CreateNewCustomSqlTypeMetadata(
    simba_int16 in_sqlType,
    bool in_isUnsigned, /* = false */
    TDWBufferOwnership in_bufferOwnership /* = TDW_BUFFER_OWNED */)
{
    // All the custom types have predetermined signed-ness.
    UNUSED(in_isUnsigned);

    switch (in_sqlType)
    {
        case OCI_T_BFILEE:
        case OCI_T_BLOB:
        case OCI_T_CLOB:
        case OCI_T_DATE:
        case OCI_T_NUM:
        case OCI_T_RDD:
        case OCI_T_TIMESTAMP:
        case OCI_T_TIMESTAMP_TZ:
        case OCI_T_INTERVAL_DS:
        case OCI_T_INTERVAL_YM:
        case OCI_T_LNG:
        {
            AutoPtr<OCISqlTypeMetadata> typeMetadata(new OCISqlTypeMetadata());
            SetupCustomMetadata(*typeMetadata, in_sqlType, in_bufferOwnership);

            return typeMetadata.Detach();
        }

        default:
        {
            // Type is not handled by this method.
            return NULL;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISqlTypeMetadataFactory::SetCustomTypeDefaults(
    simba_int16 in_sqlType,
    SqlTypeMetadata& io_typeMetadata)
{
    simba_unsigned_native oldLength = io_typeMetadata.GetLengthOrIntervalPrecision();
    simba_int16 oldScale = io_typeMetadata.GetScale();
    simba_int16 oldPrecision = io_typeMetadata.GetPrecision();

    switch (in_sqlType)
    {
        case SQLT_TIMESTAMP:
        case SQLT_TIMESTAMP_TZ:
        case SQLT_DATE:
        {
            this->SetupCustomMetadata(
                io_typeMetadata,
                in_sqlType,
                io_typeMetadata.GetBufferOwnership());

            return true;
        }
        case SQLT_BFILEE:
        case SQLT_BLOB:
        case SQLT_CLOB:
        case SQLT_NUM:
        case SQLT_RDD:
        {
            this->SetupCustomMetadata(
                io_typeMetadata,
                in_sqlType,
                io_typeMetadata.GetBufferOwnership());

            io_typeMetadata.SetLengthOrIntervalPrecision(oldLength);

            return true;
        }

        case SQLT_INTERVAL_DS:
        case SQL_INTERVAL_DAY_TO_SECOND:
        {
            this->SetupCustomMetadata(
                io_typeMetadata,
                in_sqlType,
                io_typeMetadata.GetBufferOwnership());

            io_typeMetadata.SetLengthOrIntervalPrecision(OCI_MAX_INTERVAL_PRECISION);
            io_typeMetadata.SetPrecision(INTERVAL_WITH_SECONDS_PRECISION);

            return true;
        }

        case SQLT_INTERVAL_YM:
        case SQL_INTERVAL_YEAR_TO_MONTH:
        {
            this->SetupCustomMetadata(
                io_typeMetadata,
                in_sqlType,
                io_typeMetadata.GetBufferOwnership());

            io_typeMetadata.SetLengthOrIntervalPrecision(OCI_MAX_INTERVAL_PRECISION);

            return true;
        }

        // This method is called when changing the concise type on an IPD.
        // Override the default parameter (not column!) encoding to UTF-8 instead of UTF-16.
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        {
            SetupStandardMetadata(io_typeMetadata, in_sqlType, true, TDW_BUFFER_OWNED);
            io_typeMetadata.SetEncoding(OCI_CHAR_ENCODING);

            return true;
        }

        default:
        {
            // Type is not handled by this method.
            return false;
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISqlTypeMetadataFactory::SetupCustomMetadata(
    SqlTypeMetadata& io_typeMetadata,
    simba_int16 in_sqlType,
    TDWBufferOwnership in_bufferOwnership)
{
    switch (in_sqlType)
    {
        case OCI_T_NUM:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_DECIMAL, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_NUMBER);
            io_typeMetadata.SetLocalTypeName(OCI_TN_NUMBER);

            break;
        }

        case OCI_T_LNG:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_LONGVARCHAR, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_LONG);
            io_typeMetadata.SetLocalTypeName(OCI_TN_LONG);
            break;
        }


        case OCI_T_CLOB:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_LONGVARCHAR, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_CLOB);
            io_typeMetadata.SetLocalTypeName(OCI_TN_CLOB);
            
            break;
        }

        case OCI_T_BLOB:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_LONGVARBINARY, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_BLOB);
            io_typeMetadata.SetLocalTypeName(OCI_TN_BLOB);

            break;
        }

        case OCI_T_BFILEE:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_LONGVARBINARY, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_BFILE);
            io_typeMetadata.SetLocalTypeName(OCI_TN_BFILE);

            break;
        }

        case OCI_T_DATE:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_TYPE_DATE, false, in_bufferOwnership);
            io_typeMetadata.SetPrecision(DATE_PRECISION);
            io_typeMetadata.SetTypeName(OCI_TN_DATE);
            io_typeMetadata.SetLocalTypeName(OCI_TN_DATE);

            break;
        }

        case OCI_T_TIMESTAMP:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_TYPE_TIMESTAMP, false, in_bufferOwnership);

            io_typeMetadata.SetPrecision(TIMESTAMP_PRECISION);
            io_typeMetadata.SetTypeName(OCI_TN_TIMESTAMP);
            io_typeMetadata.SetLocalTypeName(OCI_TN_TIMESTAMP);

            break;
        }

        case OCI_T_TIMESTAMP_TZ:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_TYPE_TIMESTAMP, false, in_bufferOwnership);

            io_typeMetadata.SetPrecision(TIMESTAMP_PRECISION);
            io_typeMetadata.SetTypeName(OCI_TN_TIMESTAMP_WTZ);
            io_typeMetadata.SetLocalTypeName(OCI_TN_TIMESTAMP_WTZ);

            // Set the display size to include the timezone information.
            const simba_uint32 size = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TIMESTAMP_PRECISION + 7;
            io_typeMetadata.SetDisplaySize(size);
            io_typeMetadata.SetLengthOrIntervalPrecision(size);

            break;
        }

        case OCI_T_INTERVAL_DS:
        case SQL_INTERVAL_DAY_TO_SECOND:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_INTERVAL_DAY_TO_SECOND, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_INTERVALDAY);
            io_typeMetadata.SetLocalTypeName(OCI_TN_INTERVALDAY);

            break;
        }

        case OCI_T_INTERVAL_YM:
        case SQL_INTERVAL_YEAR_TO_MONTH:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_INTERVAL_YEAR_TO_MONTH, false, in_bufferOwnership);
            io_typeMetadata.SetTypeName(OCI_TN_INTERVALYEAR);
            io_typeMetadata.SetLocalTypeName(OCI_TN_INTERVALYEAR);

            break;
        }

        case OCI_T_RDD:
        {
            SetupStandardMetadata(io_typeMetadata, SQL_WCHAR, false, in_bufferOwnership);
            io_typeMetadata.SetLengthOrIntervalPrecision(18);
            io_typeMetadata.SetTypeName(OCI_TN_ROWID);
            io_typeMetadata.SetLocalTypeName(OCI_TN_ROWID);

            break;
        }

        default:
        {
            ; // Do nothing.
        }
    }

    // Set the common properties at the bottom, after the type defaults have been set.
    io_typeMetadata.SetUserDataType(in_sqlType - OCI_T_SHIFT_FACTOR);
}
