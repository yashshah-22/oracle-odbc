// =================================================================================================
///  @file PluginOCIIntervalDayToSecondType.cpp
///
///  Implementation of the class PluginOCIIntervalDayToSecondType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCIIntervalDayToSecondType.h"
#include "TypedDataWrapperDefns.h"
#include "OracleODBCCustomConverters.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"

#define OFFSET_OF(obj, member) static_cast<simba_uint32>((size_t)&obj.member - (size_t)&obj)
///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCIIntervalDayToSecondType::PluginOCIIntervalDayToSecondType() :
    m_typeID({
    SQL_INTERVAL_DAY_TO_SECOND, /*int16_t SQLType;*/
    (OCI_T_INTERVAL_DS- OCI_T_SHIFT_FACTOR), /*uint16_t UserDataType;*/
    0, /*int16_t DataSourceType;*/
    1, /*int16_t TypeVersion;*/
    true/*char IsUnsigned;*/
}),
m_metadataFields({ NULL,0 }),
m_typeDefaults({
    "precision",/*const char* CreateParams;*/
    "",/*const char* LiteralPrefix;*/
    "",/*const char* LiteralSuffix;*/
    "INTERVAL_DAY_TO_SECOND",/*const char* LocalTypeName;*/
    "INTERVAL_DAY_TO_SECOND",/*const char* TypeName;*/
    INTERVAL_OCTET_LENGTH,/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    2,/*uintptr_t LengthOrIntervalPrecision;*/
    ENC_UTF8,/*int32_t Encoding;*/ // Value from EncodingType enum.
    TDW_SQL_INTERVAL_DAY_TO_SECOND,/*int32_t TDWType;*/ // Value from TDWType enum.
    INTERVAL_DAY_TO_SECOND_COLUMN_SIZE/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    INTERVAL_DAY_TO_SECOND_DISPLAY_SIZE/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    SQL_INTERVAL_DAY_TO_SECOND,/*int16_t VerboseType;*/
    SQL_CODE_DAY_TO_SECOND,/*int16_t IntervalCode;*/
    0,/*int16_t Scale;*/
    INTERVAL_WITH_SECONDS_PRECISION,/*int16_t Precision;*/
    NUMPREC_NOTAPPLICABLE,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
    false,/*char IsApproxNum;*/
    false,/*char IsBinary;*/
    false,/*char IsChar;*/
    false,/*char IsDateTime;*/
    false,/*char IsExactNumeric;*/
    false,/*char IsInteger;*/
    true,/*char IsInterval;*/
    false,/*char IsLOB;*/
    false,/*char IsTime;*/
    false,/*char IsWideChar;*/
    false/*char IsFixedPrecScale; */
}), 
m_descriptorFields(),
m_typeDescriptor({
    24,/*size_t Size;*/
    0,/*uint8_t Alignment;*/
    m_descriptorFields,/*const ServerDSIIPluginField* Fields;*/
    6,/*size_t NumFields;*/
    PluginOCIIntervalDayToSecondType::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
})
{
    VTable = &s_vtable;

    TDWDaySecondInterval temp;
    m_descriptorFields[0] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U32,OFFSET_OF(temp, Day) });
    m_descriptorFields[1] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U32,OFFSET_OF(temp, Hour) });
    m_descriptorFields[2] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U32,OFFSET_OF(temp, Minute) });
    m_descriptorFields[3] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U32,OFFSET_OF(temp, Second) });
    m_descriptorFields[4] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U32,OFFSET_OF(temp, Fraction) });
    m_descriptorFields[5] = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_U8,OFFSET_OF(temp, IsNegative) });
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCIIntervalDayToSecondType::CreateVTable()
{
    ServerDSIIPluginSQLTypeV1_VT result =
    {
        SERVER_DSII_PLUGIN_SQL_TYPE_VERSION,
        &GetID,
        &GetCustomFields,
        &SetCustomField,
        &GetDefaults,
        &GetTypeDescriptor,
        &CheckValidity
    };

    return result;
}

/// @brief Get this type's identifier. (NOT OWN)
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIIntervalDayToSecondType*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIIntervalDayToSecondType*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIIntervalDayToSecondType*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIIntervalDayToSecondType*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIIntervalDayToSecondType::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCIIntervalDayToSecondType::s_vtable = PluginOCIIntervalDayToSecondType::CreateVTable();