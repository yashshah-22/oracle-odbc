// =================================================================================================
///  @file PluginOCITimestampType.cpp
///
///  Implementation of the class PluginOCITimestampType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCITimestampType.h"
#include "TypedDataWrapperDefns.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"


///////////////////////////////////////////////////////////////////////////////////////////////////
namespace {
    // Helper function to return Custom Metadata Fields for OCI Timestamp type
    const ServerDSIIPluginMetadataFields GetCustomMetadataFields()
    {
        const ServerDSIIPluginMetadataFields metadataFields = { NULL,0 };
        return metadataFields;
    }
    // Helper function to return Type ID for OCI Timestamp type
    const ServerDSIIPluginSqlTypeIDV1 GetOCITimestampTypeID()
    {
        const ServerDSIIPluginSqlTypeIDV1 typeID = { SQL_TYPE_TIMESTAMP, /*int16_t SQLType;*/
            (OCI_T_TIMESTAMP - OCI_T_SHIFT_FACTOR), /*uint16_t UserDataType;*/
            0, /*int16_t DataSourceType;*/
            1, /*int16_t TypeVersion;*/
            true/*char IsUnsigned;*/
        };
        return typeID;
    }
    // Helper function to return Type Defaults for OCI Timestamp type
    const ServerDSIIPluginSqlTypeParamsV1 GetOCITimestampTypeDefaults()
    {
        const ServerDSIIPluginSqlTypeParamsV1 typeDefaults = { "",/*const char* CreateParams;*/
            "'",/*const char* LiteralPrefix;*/
            "'",/*const char* LiteralSuffix;*/
            "DATE",/*const char* LocalTypeName;*/
            "DATE",/*const char* TypeName;*/
            TIMESTAMP_OCTET_LENGTH,/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TIMESTAMP_PRECISION,/*uintptr_t LengthOrIntervalPrecision;*/
            ENC_UTF8,/*int32_t Encoding;*/ // Value from EncodingType enum.
            TDW_SQL_TYPE_TIMESTAMP,/*int32_t TDWType;*/ // Value from TDWType enum.
            TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TIMESTAMP_PRECISION/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TIMESTAMP_PRECISION/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            SQL_DATETIME,/*int16_t VerboseType;*/
            SQL_CODE_TIMESTAMP,/*int16_t IntervalCode;*/
            0,/*int16_t Scale;*/
            0,/*int16_t Precision;*/
            NUMPREC_NOTAPPLICABLE,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
            false,/*char IsApproxNum;*/
            false,/*char IsBinary;*/
            false,/*char IsChar;*/
            true,/*char IsDateTime;*/
            false,/*char IsExactNumeric;*/
            false,/*char IsInteger;*/
            false,/*char IsInterval;*/
            false,/*char IsLOB;*/
            true,/*char IsTime;*/
            false,/*char IsWideChar;*/
            false/*char IsFixedPrecScale; */
        };
        return typeDefaults;
    }
    // Helper function to return Type Descriptor for OCI Timestamp Type type
    const ServerDSIIPluginTypeDescriptor GetOCITimestampTypeDescriptor(ServerDSIIPluginField* descriptorFields)
    {
        const ServerDSIIPluginTypeDescriptor typeDescriptor = { sizeof(TDWTimestamp),/*size_t Size;*/
            0,/*uint8_t Alignment;*/
            descriptorFields,/*const ServerDSIIPluginField* Fields;*/
            7,/*size_t NumFields;*/
            PluginOCITimestampType::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
        };
        return typeDescriptor;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCITimestampType::PluginOCITimestampType() :
    m_typeID(GetOCITimestampTypeID()),
    m_metadataFields(GetCustomMetadataFields()),
    m_typeDefaults(GetOCITimestampTypeDefaults()),
    m_descriptorFields(),
    m_typeDescriptor(GetOCITimestampTypeDescriptor(m_descriptorFields))
{
    VTable = &s_vtable;

    TDWTimestamp temp;

    m_descriptorFields[0].Type = SERVER_DSII_PLUGIN_FIELD_I16;
    m_descriptorFields[0].Offset = OFFSET_OF(temp, Year);

    m_descriptorFields[1].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[1].Offset = OFFSET_OF(temp, Month);

    m_descriptorFields[2].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[2].Offset = OFFSET_OF(temp, Day);

    m_descriptorFields[3].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[3].Offset = OFFSET_OF(temp, Hour);

    m_descriptorFields[4].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[4].Offset = OFFSET_OF(temp, Minute);

    m_descriptorFields[5].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[5].Offset = OFFSET_OF(temp, Second);

    m_descriptorFields[6].Type = SERVER_DSII_PLUGIN_FIELD_U32;
    m_descriptorFields[6].Offset = OFFSET_OF(temp, Fraction);

}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCITimestampType::CreateVTable()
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
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCITimestampType::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCITimestampType*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCITimestampType::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCITimestampType*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCITimestampType::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCITimestampType::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCITimestampType*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCITimestampType::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCITimestampType*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCITimestampType::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCITimestampType::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCITimestampType::s_vtable = PluginOCITimestampType::CreateVTable();