// =================================================================================================
///  @file PluginOCIWLongVarCharType.cpp
///
///  Implementation of the class PluginOCIWLongVarCharType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCIWLongVarCharType.h"
#include "TypedDataWrapperDefns.h"
#include "OracleODBCCustomConverters.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"
#include "EncodingInfo.h"

#define OFFSET_OF(obj, member) static_cast<uint32_t>((size_t)&obj.member - (size_t)&obj)
///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCIWLongVarCharType::PluginOCIWLongVarCharType() :
    m_typeID({
    SQL_WLONGVARCHAR, /*int16_t SQLType;*/
    0, /*uint16_t UserDataType;*/
    0, /*int16_t DataSourceType;*/
    1, /*int16_t TypeVersion;*/
    true/*char IsUnsigned;*/
}),
m_metadataFields({ NULL,0 }),
m_typeDefaults({
    "length",/*const char* CreateParams;*/
    "'",/*const char* LiteralPrefix;*/
    "'",/*const char* LiteralSuffix;*/
    "WLONGVARCHAR",/*const char* LocalTypeName;*/
    "WLONGVARCHAR",/*const char* TypeName;*/
    999,/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    ZERO_PRECISION,/*uintptr_t LengthOrIntervalPrecision;*/
    OCI_CHAR_ENCODING,/*int32_t Encoding;*/ // Value from EncodingType enum.
    TDW_SQL_WLONGVARCHAR,/*int32_t TDWType;*/ // Value from TDWType enum.
    0/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    0/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
    SQL_WLONGVARCHAR,/*int16_t VerboseType;*/
    0,/*int16_t IntervalCode;*/
    0,/*int16_t Scale;*/
    ZERO_PRECISION,/*int16_t Precision;*/
    NUMPREC_NOTAPPLICABLE,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
    false,/*char IsApproxNum;*/
    false,/*char IsBinary;*/
    false,/*char IsChar;*/
    false,/*char IsDateTime;*/
    false,/*char IsExactNumeric;*/
    false,/*char IsInteger;*/
    false,/*char IsInterval;*/
    true,/*char IsLOB;*/
    false,/*char IsTime;*/
    true,/*char IsWideChar;*/
    false/*char IsFixedPrecScale; */
}),
m_descriptorFields(),
m_typeDescriptor({
    0,/*size_t Size;*/
    0,/*uint8_t Alignment;*/
    &m_descriptorFields,/*const ServerDSIIPluginField* Fields;*/
    1,/*size_t NumFields;*/
    PluginOCIWLongVarCharType::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
})
{
    VTable = &s_vtable;
    m_descriptorFields = ServerDSIIPluginField({ SERVER_DSII_PLUGIN_FIELD_VAR_BYTES,0,1 });
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCIWLongVarCharType::CreateVTable()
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
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCIWLongVarCharType::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIWLongVarCharType*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCIWLongVarCharType::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIWLongVarCharType*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIWLongVarCharType::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCIWLongVarCharType::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIWLongVarCharType*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCIWLongVarCharType::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIWLongVarCharType*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIWLongVarCharType::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIWLongVarCharType::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCIWLongVarCharType::s_vtable = PluginOCIWLongVarCharType::CreateVTable();