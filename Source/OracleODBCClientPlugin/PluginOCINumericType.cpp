// =================================================================================================
///  @file PluginOCINumericType.cpp
///
///  Implementation of the class PluginOCINumericType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCINumericType.h"
#include "TypedDataWrapperDefns.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"


///////////////////////////////////////////////////////////////////////////////////////////////////
namespace {
    // Helper function to return Custom Metadata Fields for OCI Numeric type
    const ServerDSIIPluginMetadataFields GetCustomMetadataFields()
    {
        const ServerDSIIPluginMetadataFields metadataFields = { NULL,0 };
        return metadataFields;
    }
    // Helper function to return Type ID for OCI Numeric type
    const ServerDSIIPluginSqlTypeIDV1 GetOCIBumericTypeID()
    {
        const ServerDSIIPluginSqlTypeIDV1 typeID = { SQL_DECIMAL, /*int16_t SQLType;*/
            (OCI_T_NUM - OCI_T_SHIFT_FACTOR), /*uint16_t UserDataType;*/
            0, /*int16_t DataSourceType;*/
            1, /*int16_t TypeVersion;*/
            false/*char IsUnsigned;*/
        };
        return typeID;
    }
    // Helper function to return Type Defaults for OCI Numeric type
    const ServerDSIIPluginSqlTypeParamsV1 GetOCINumericTypeDefaults()
    {
        const ServerDSIIPluginSqlTypeParamsV1 typeDefaults = { "precision,scale",/*const char* CreateParams;*/
            "",/*const char* LiteralPrefix;*/
            "",/*const char* LiteralSuffix;*/
            "NUMBER",/*const char* LocalTypeName;*/
            "NUMBER",/*const char* TypeName;*/
            (NUMERIC_PRECISION + 2),/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            NUMERIC_PRECISION,/*uintptr_t LengthOrIntervalPrecision;*/
            ENC_UTF8,/*int32_t Encoding;*/ // Value from EncodingType enum.
            TDW_SQL_DECIMAL,/*int32_t TDWType;*/ // Value from TDWType enum.
            0/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            0/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            SQL_DECIMAL,/*int16_t VerboseType;*/
            0,/*int16_t IntervalCode;*/
            0,/*int16_t Scale;*/
            NUMERIC_PRECISION,/*int16_t Precision;*/
            NUMPREC_EXACT,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
            false,/*char IsApproxNum;*/
            false,/*char IsBinary;*/
            false,/*char IsChar;*/
            false,/*char IsDateTime;*/
            true,/*char IsExactNumeric;*/
            false,/*char IsInteger;*/
            false,/*char IsInterval;*/
            false,/*char IsLOB;*/
            false,/*char IsTime;*/
            false,/*char IsWideChar;*/
            false/*char IsFixedPrecScale; */
        };
        return typeDefaults;
    }
    // Helper function to return Type Descriptor for OCI Numeric Type type
    const ServerDSIIPluginTypeDescriptor GetOCINumericTypeDescriptor(ServerDSIIPluginField* descriptorFields)
    {
        const ServerDSIIPluginTypeDescriptor typeDescriptor = { sizeof(TDWExactNumericType),/*size_t Size;*/
            0,/*uint8_t Alignment;*/
            descriptorFields,/*const ServerDSIIPluginField* Fields;*/
            18,/*size_t NumFields;*/
            PluginOCINumericType::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
        };
        return typeDescriptor;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCINumericType::PluginOCINumericType() :
    m_typeID(GetOCIBumericTypeID()),
    m_metadataFields(GetCustomMetadataFields()),
    m_typeDefaults(GetOCINumericTypeDefaults()),
    m_descriptorFields(),
    m_typeDescriptor(GetOCINumericTypeDescriptor(m_descriptorFields))
{
    VTable = &s_vtable;
    
    int offset = sizeof(simba_int32);

    for (int i = 0; i < 14; i++)
    {
        m_descriptorFields[i].Type = SERVER_DSII_PLUGIN_FIELD_U32;
        m_descriptorFields[i].Offset = offset;
        offset += sizeof(simba_uint32);
    }

    m_descriptorFields[14].Type = SERVER_DSII_PLUGIN_FIELD_U16;
    m_descriptorFields[14].Offset = offset;
    offset += sizeof(simba_uint32);

    m_descriptorFields[15].Type = SERVER_DSII_PLUGIN_FIELD_I8;
    m_descriptorFields[15].Offset = offset;
    offset += sizeof(simba_int8);

    m_descriptorFields[16].Type = SERVER_DSII_PLUGIN_FIELD_I8;
    m_descriptorFields[16].Offset = offset;
    offset += sizeof(simba_int8);

    m_descriptorFields[17].Type = SERVER_DSII_PLUGIN_FIELD_I32;
    m_descriptorFields[17].Offset = 0;

}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCINumericType::CreateVTable()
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
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCINumericType::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCINumericType*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCINumericType::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCINumericType*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCINumericType::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCINumericType::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCINumericType*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCINumericType::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCINumericType*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCINumericType::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCINumericType::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCINumericType::s_vtable = PluginOCINumericType::CreateVTable();