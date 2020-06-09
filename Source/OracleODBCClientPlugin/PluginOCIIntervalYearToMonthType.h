// =================================================================================================
///  @file PluginOCIIntervalYearToMonthType.h
///
///  Definition of the class PluginOCIIntervalYearToMonthType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _PLUGINOCIINTERVALYEARTOMONTHTYPE_H_
#define _PLUGINOCIINTERVALYEARTOMONTHTYPE_H_

#include "ServerDSIIPlugin\Metadata.h"

class PluginOCIIntervalYearToMonthType : public ServerDSIIPluginSQLTypeV1
{
public:
    PluginOCIIntervalYearToMonthType();

    static const ServerDSIIPluginSQLTypeV1_VT CreateVTable();

    /// @brief Get this type's identifier. (NOT OWN)
    static const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK GetID(const struct ServerDSIIPluginSQLTypeV1* in_this);

    /// @brief Get the custom metadata fields supported for this type. (NOT OWN)
    static const ServerDSIIPluginMetadataFields* SSDP_CALLBACK GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this);

    /// @brief Set a custom metadata field.
    ///
    /// @param in_metadata          The metadata object whose field to set. Must not be NULL. (NOT OWN)
    /// @param in_fieldID           The ID for the custom metadata field.
    /// @param in_value             The value to set.
    /// @param out_wasValueChanged  if *out_wasValueChanged is non-zero on exit, the given value was not supported,
    ///                             and the plugin set a different value instead. Must not be NULL. (NOT OWN)
    ///
    /// @return NULL if successful, a ServerDSIIPluginErrorV1 instance describing the error if there was one. (OWN)
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK SetCustomField(
        const struct ServerDSIIPluginSQLTypeV1* in_this,
        ServerDSIIPluginSQLMetadataV1* in_metadata,
        int16_t in_fieldID,
        ServerDSIIAttributeV1 in_value,
        int32_t* out_wasValueChanged);

    /// @brief Get defaults for this type. (NOT OWN)
    static const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this);

    /// @brief Get the type descriptor for this type. (NOT OWN)
    static const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this);

    /// @brief Check the validity of the given metadata (based on it's type).
    ///
    /// @param in_metadata      The metadata object to check the validity of.
    ///
    /// @return NULL if it's valid, a ServerDSIIPluginErrorV1 instance describing why it's invalid otherwise.
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK CheckValidity(
        const struct ServerDSIIPluginSQLTypeV1* in_this,
        const ServerDSIIPluginSQLMetadataV1* in_metadata);

    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length);

private:

    static const ServerDSIIPluginSQLTypeV1_VT s_vtable;

    const ServerDSIIPluginSqlTypeIDV1 m_typeID;
    const ServerDSIIPluginMetadataFields m_metadataFields;
    const ServerDSIIPluginSqlTypeParamsV1 m_typeDefaults;
    ServerDSIIPluginField m_descriptorFields[3];
    const ServerDSIIPluginTypeDescriptor m_typeDescriptor;
};

#endif