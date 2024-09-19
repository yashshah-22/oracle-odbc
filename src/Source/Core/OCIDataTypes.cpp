// =================================================================================================
///  @file OCIDataTypes.cpp
///
///  Implementation of the class OCIDataTypes.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIDataTypes.h"

#include "TypeDefines.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public Static ===================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OracleDataTypes* OCIDataTypes::GetDataTypes()
{
    return &m_dataTypes;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OracleDataTypesItr OCIDataTypes::GetTypeInfo(const simba_string& in_dataTypeName)
{
    // Check the default type map first.
    OracleDataTypesItr itr = m_dataTypes.find(in_dataTypeName);
    if (itr != m_dataTypes.end())
    {
        return itr;
    }

    // Otherwise, the given data type name has precision specified, which makes the above comparison
    // fail. For example, a TIMESTAMP column might have its data type name defined as
    // TIMESTAMP (3).
    // Similarly, an INTERVAL DAY TO SECOND could have its data type name defined as
    // INTERVAL DAY (2) TO SECOND(6).
    if (0 == in_dataTypeName.compare(0, 9, OCI_TN_TIMESTAMP))
    {
        return m_dataTypes.find(OCI_TN_DATE);
    }
    
    if (0 == in_dataTypeName.compare(0, 12, OCI_TN_INTERVALDAY))
    {
        return m_dataTypes.find(OCI_TN_INTERVALDAY);
    }

    if (0 == in_dataTypeName.compare(0, 13, OCI_TN_INTERVALYEAR))
    {
        return m_dataTypes.find(OCI_TN_INTERVALYEAR);
    }

    return m_dataTypes.find(OCI_TN_UNKNOWN);
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDataTypes::OCIDataTypes()
{
    // Initialize m_dataTypes;
    // MAINTENANCE NOTE: Hard-coded. Revisit if there is a table(s) in the Oracle database that can
    // divulge type information.

    // BLOB
    OracleDataType* dataType = &m_dataTypes[OCI_TN_BLOB];
    dataType->m_typeName = OCI_TN_BLOB;
    dataType->m_localizedTypeName = OCI_TN_BLOB;
    dataType->m_sqlType = SQL_LONGVARBINARY;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_BLOB;

    // LONG RAW
    dataType = &m_dataTypes[OCI_TN_LONGRAW];
    dataType->m_typeName = OCI_TN_LONGRAW;
    dataType->m_localizedTypeName = OCI_TN_LONGRAW;
    dataType->m_sqlType = SQL_LONGVARBINARY;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_LBI;

    // BFILE
    dataType = &m_dataTypes[OCI_TN_BFILE];
    dataType->m_typeName = OCI_TN_BFILE;
    dataType->m_localizedTypeName = OCI_TN_BFILE;
    dataType->m_sqlType = SQL_LONGVARBINARY;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_BFILEE;

    // RAW
    dataType = &m_dataTypes[OCI_TN_RAW];
    dataType->m_typeName = OCI_TN_RAW;
    dataType->m_localizedTypeName = OCI_TN_RAW;
    dataType->m_sqlType = SQL_VARBINARY;
    dataType->m_columnSize = 2000;
    dataType->m_createParams = "max length";
    dataType->m_userDataType = SQLT_VBI;

    // CLOB
    dataType = &m_dataTypes[OCI_TN_CLOB];
    dataType->m_typeName = OCI_TN_CLOB;
    dataType->m_localizedTypeName = OCI_TN_CLOB;
    dataType->m_sqlType = SQL_LONGVARCHAR;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_literalPrefix = "'";
    dataType->m_literalSuffix = "'";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_CLOB;

    // LONG
    dataType = &m_dataTypes[OCI_TN_LONG];
    dataType->m_typeName = OCI_TN_LONG;
    dataType->m_localizedTypeName = OCI_TN_LONG;
    dataType->m_sqlType = SQL_LONGVARCHAR;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_literalPrefix = "'";
    dataType->m_literalSuffix = "'";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_LVC;

    // CHAR
    dataType = &m_dataTypes[OCI_TN_CHAR];
    dataType->m_typeName = OCI_TN_CHAR;
    dataType->m_localizedTypeName = OCI_TN_CHAR;
    dataType->m_sqlType = SQL_CHAR;
    dataType->m_columnSize = 2000;
    dataType->m_literalPrefix = "'";
    dataType->m_literalSuffix = "'";
    dataType->m_createParams = "length";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_userDataType = SQLT_AFC;

    // NUMBER
    dataType = &m_dataTypes[OCI_TN_NUMBER];
    dataType->m_typeName = OCI_TN_NUMBER;
    dataType->m_localizedTypeName = OCI_TN_NUMBER;
    dataType->m_sqlType = SQL_DECIMAL;
    dataType->m_columnSize = 38;
    dataType->m_createParams = "precision,scale";
    dataType->m_maxScale = 38;
    dataType->m_isAutoUnique = SQL_FALSE;
    dataType->m_userDataType = SQLT_NUM;

    // BINARY_FLOAT
    dataType = &m_dataTypes[OCI_TN_BINARYFLOAT];
    dataType->m_typeName = OCI_TN_BINARYFLOAT;
    dataType->m_localizedTypeName = OCI_TN_BINARYFLOAT;
    dataType->m_sqlType = SQL_REAL;
    dataType->m_columnSize = REAL_COLUMN_SIZE;
    dataType->m_isAutoUnique = SQL_FALSE;
    dataType->m_userDataType = SQLT_BFLOAT;

    // BINARY_DOUBLE
    dataType = &m_dataTypes[OCI_TN_BINARYDOUBLE];
    dataType->m_typeName = OCI_TN_BINARYDOUBLE;
    dataType->m_localizedTypeName = OCI_TN_BINARYDOUBLE;
    dataType->m_sqlType = SQL_DOUBLE;
    dataType->m_columnSize = DOUBLE_FLOAT_COLUMN_SIZE;
    dataType->m_isAutoUnique = SQL_FALSE;
    dataType->m_userDataType = SQLT_BDOUBLE;

    // FLOAT
    dataType = &m_dataTypes[OCI_TN_FLOAT];
    dataType->m_typeName = OCI_TN_FLOAT;
    dataType->m_localizedTypeName = OCI_TN_FLOAT;
    dataType->m_sqlType = SQL_DOUBLE;
    dataType->m_columnSize = DOUBLE_FLOAT_COLUMN_SIZE;
    dataType->m_isAutoUnique = SQL_FALSE;
    dataType->m_userDataType = SQLT_FLT;

    // DATE
    dataType = &m_dataTypes[OCI_TN_DATE];
    dataType->m_typeName = OCI_TN_DATE;
    dataType->m_localizedTypeName = OCI_TN_DATE;
    dataType->m_sqlType = SQL_TYPE_TIMESTAMP;
    dataType->m_columnSize = TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE;
    dataType->m_literalPrefix = "{ts '";
    dataType->m_literalSuffix = "'}";
    dataType->m_userDataType = SQLT_DATE;

    // TIMESTAMP
    dataType = &m_dataTypes[OCI_TN_TIMESTAMP];
    dataType->m_typeName = OCI_TN_TIMESTAMP;
    dataType->m_localizedTypeName = OCI_TN_TIMESTAMP;
    dataType->m_sqlType = SQL_TYPE_TIMESTAMP;
    dataType->m_columnSize = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + 9;
    dataType->m_literalPrefix = "{ts '";
    dataType->m_literalSuffix = "'}";
    dataType->m_userDataType = SQLT_DATE;

    // TIMESTAMP WITH TIMEZONE
    dataType = &m_dataTypes[OCI_TN_TIMESTAMP_WTZ];
    dataType->m_typeName = OCI_TN_TIMESTAMP_WTZ;
    dataType->m_localizedTypeName = OCI_TN_TIMESTAMP_WTZ;
    dataType->m_sqlType = SQL_TYPE_TIMESTAMP;
    dataType->m_columnSize = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + 9;
    dataType->m_literalPrefix = "{ts '";
    dataType->m_literalSuffix = "'}";
    dataType->m_userDataType = SQLT_DATE;

    // TIMESTAMP WITH LOCAL TIMEZONE
    dataType = &m_dataTypes[OCI_TN_TIMESTAMP_WLTZ];
    dataType->m_typeName = OCI_TN_TIMESTAMP_WLTZ;
    dataType->m_localizedTypeName = OCI_TN_TIMESTAMP_WLTZ;
    dataType->m_sqlType = SQL_TYPE_TIMESTAMP;
    dataType->m_columnSize = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + 9;
    dataType->m_literalPrefix = "{ts '";
    dataType->m_literalSuffix = "'}";
    dataType->m_userDataType = SQLT_DATE;

    // VARCHAR2
    dataType = &m_dataTypes[OCI_TN_VARCHAR2];
    dataType->m_typeName = OCI_TN_VARCHAR2;
    dataType->m_localizedTypeName = OCI_TN_VARCHAR2;
    dataType->m_sqlType = SQL_VARCHAR;
    dataType->m_columnSize = 4000;
    dataType->m_literalPrefix = "'";
    dataType->m_literalSuffix = "'";
    dataType->m_createParams = "max length";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_userDataType = SQLT_VCS;

    // NCHAR
    dataType = &m_dataTypes[OCI_TN_NCHAR];
    dataType->m_typeName = OCI_TN_NCHAR;
    dataType->m_localizedTypeName = OCI_TN_NCHAR;
    dataType->m_sqlType = SQL_WCHAR;
    dataType->m_columnSize = 1000;
    dataType->m_literalPrefix = "N'";
    dataType->m_literalSuffix = "'";
    dataType->m_createParams = "length";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_userDataType = SQLT_CHR;

    // NVARCHAR2
    dataType = &m_dataTypes[OCI_TN_NVARCHAR2];
    dataType->m_typeName = OCI_TN_NVARCHAR2;
    dataType->m_localizedTypeName = OCI_TN_NVARCHAR2;
    dataType->m_sqlType = SQL_WVARCHAR;
    dataType->m_columnSize = 2000;
    dataType->m_literalPrefix = "N'";
    dataType->m_literalSuffix = "'";
    dataType->m_createParams = "max length";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_userDataType = SQLT_VCS;

    // NCLOB
    dataType = &m_dataTypes[OCI_TN_NCLOB];
    dataType->m_typeName = OCI_TN_NCLOB;
    dataType->m_localizedTypeName = OCI_TN_NCLOB;
    dataType->m_sqlType = SQL_WLONGVARCHAR;
    dataType->m_columnSize = SIMBA_INT32_MAX;
    dataType->m_literalPrefix = "N'";
    dataType->m_literalSuffix = "'";
    dataType->m_isCaseSensitive = SQL_TRUE;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_CLOB;

    // XMLType
    dataType = &m_dataTypes[OCI_TN_XMLTYPE];
    dataType->m_typeName = OCI_TN_XMLTYPE;
    dataType->m_localizedTypeName = OCI_TN_XMLTYPE;
    dataType->m_sqlType = SQL_LONGVARCHAR;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_LVC;

    // Interval Day to Second.
    dataType = &m_dataTypes[OCI_TN_INTERVALDAY];
    dataType->m_typeName = OCI_TN_INTERVALDAY;
    dataType->m_localizedTypeName = OCI_TN_INTERVALDAY;
    dataType->m_sqlType = SQL_INTERVAL_DAY_TO_SECOND;
    dataType->m_searchable = DSI_PRED_BASIC;
    dataType->m_intervalPrecision = 2;
    dataType->m_columnSize = INTERVAL_DAY_TO_SECOND_COLUMN_SIZE;
    dataType->m_userDataType = SQLT_INTERVAL_DS;

    // Interval Year to Month.
    dataType = &m_dataTypes[OCI_TN_INTERVALYEAR];
    dataType->m_typeName = OCI_TN_INTERVALYEAR;
    dataType->m_localizedTypeName = OCI_TN_INTERVALYEAR;
    dataType->m_sqlType = SQL_INTERVAL_YEAR_TO_MONTH;
    dataType->m_searchable = DSI_PRED_BASIC;
    dataType->m_intervalPrecision = 2;
    dataType->m_columnSize = INTERVAL_YEAR_TO_MONTH_COLUMN_SIZE;
    dataType->m_userDataType = SQLT_INTERVAL_YM;

    // RowID.
    dataType = &m_dataTypes[OCI_TN_ROWID];
    dataType->m_typeName = OCI_TN_ROWID;
    dataType->m_localizedTypeName = OCI_TN_ROWID;
    dataType->m_sqlType = SQL_CHAR; 
    dataType->m_columnSize = 18;
    dataType->m_userDataType = SQLT_RDD;

    // URowId.
    // TODO: Check if sql type and values are correct.
    dataType = &m_dataTypes[OCI_TN_UROWID];
    dataType->m_typeName = OCI_TN_UROWID;
    dataType->m_localizedTypeName = OCI_TN_UROWID;
    dataType->m_sqlType = SQL_LONGVARCHAR;
    dataType->m_columnSize = 2000;
    dataType->m_searchable = DSI_PRED_NONE;
    dataType->m_userDataType = SQLT_RID;

    // Unknown.
    dataType = &m_dataTypes[OCI_TN_UNKNOWN];
    dataType->m_typeName = OCI_TN_UNKNOWN;
    dataType->m_localizedTypeName = OCI_TN_UNKNOWN;
    dataType->m_sqlType = SQL_UNKNOWN_TYPE;
    dataType->m_columnSize = 0;
    dataType->m_userDataType = 0;
}
