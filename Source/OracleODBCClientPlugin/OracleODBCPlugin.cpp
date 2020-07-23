#include "ServerDSIIPlugin/Plugin.h"
#include "ServerDSIIPlugin/Error.h"
#include "ServerDSIIPlugin/Factory.h"
#include "ServerDSIIPlugin/Metadata.h"

#include "SimbaSettingReader.h"

#include "OCICustomTypes.h"

#include "PluginOCISTCNumericToCharCvt.h"
#include "PluginOCISTCTimestampTZToCharCvt.h"
#include "PluginOCISTCCharToBinaryCvt.h"
#include "PluginOCISTCNumericToBinaryCvt.h"
#include "PluginOCINumericType.h"
#include "PluginOCIIntervalYearToMonthType.h"
#include "PluginOCIIntervalDayToSecondType.h"
#include "PluginOCIBinaryType.h"
#include "PluginOCITimestampType.h"
#include "PluginOCIClobType.h"
#include "PluginOCINClobType.h"
#include "PluginOCIBLOBType.h"
#include "PluginOCIRowID.h"
#include "PluginOCIWCharType.h"
#include "PluginOCIWVarCharType.h"
#include "PluginOCIWLongVarCharType.h"

#include "SqlTypeMetadata.h"

#include <string>
#include <string.h>
#include <stdlib.h>

namespace
{
const char GeneralError[6] = "HY000";
}

/// @brief VTable for the client plugin error object.
class OracleODBCPluginError : public ServerDSIIPluginErrorV1
{
public:
    OracleODBCPluginError(const std::string& in_error):
        m_error(in_error),
        m_nativeCode(-1),
        m_state()
    {
        memcpy(m_state.Value,GeneralError,6);
        VTable = &s_vtable;
    }

    OracleODBCPluginError(const std::string& in_error, int in_nativeCode, ServerDSIISqlState in_state):
        m_error(in_error),
        m_nativeCode(in_nativeCode),
        m_state(in_state)
    {
        VTable = &s_vtable;
    }

    static ServerDSIIPluginErrorV1_VT CreateVTable()
    {
        ServerDSIIPluginErrorV1_VT result =
        {
            SERVER_DSII_PLUGIN_ERROR_VERSION,
            &GetErrorMessage,
            &GetNativeErrorCode,
            &GetSQLState,
            &Free
        };

        return result;
    }

private:
    /// @brief Get the message for this error. (NOT OWN)
    static const char* SSDP_CALLBACK GetErrorMessage(const struct ServerDSIIPluginErrorV1* in_this)
    {
        return static_cast<const OracleODBCPluginError*>(in_this)->m_error.c_str();
    }

    /// @brief Get the native error code for this error.
    static int SSDP_CALLBACK GetNativeErrorCode(const struct ServerDSIIPluginErrorV1* in_this)
    {
        return static_cast<const OracleODBCPluginError*>(in_this)->m_nativeCode;
    }

    /// @brief Get the SQLState for this error. (NOT ONW)
    static ServerDSIISqlState SSDP_CALLBACK GetSQLState(const struct ServerDSIIPluginErrorV1* in_this)
    {
        return static_cast<const OracleODBCPluginError*>(in_this)->m_state;
    }

    /// @brief Free this error object.
    static void SSDP_CALLBACK Free(const struct ServerDSIIPluginErrorV1* in_this)
    {
        delete static_cast<const OracleODBCPluginError*>(in_this);
    }

    static const ServerDSIIPluginErrorV1_VT s_vtable;

    std::string m_error;
    int m_nativeCode;
    ServerDSIISqlState m_state;
};

const ServerDSIIPluginErrorV1_VT OracleODBCPluginError::s_vtable = OracleODBCPluginError::CreateVTable();


#ifndef _MSC_VER
#define _strdup strdup
#endif

class OracleODBCPlugin : public ServerDSIIPluginV1
{
public:
    OracleODBCPlugin(ServerDSIIPluginLoggerV1* in_logger,
            const char* in_pluginVersion, // Not own
            const char* in_dsiiVersion, // Not own
            const ServerDSIIPluginClientServicesV1* in_clientServices):
        m_logger(in_logger),
        m_pluginVersion(_strdup(in_pluginVersion)),
        m_dsiiVersion(_strdup(in_dsiiVersion)),
        m_clientServices(in_clientServices),
        m_numericType(new PluginOCINumericType()),
        m_timestampType(new PluginOCITimestampType()),
        m_intervalYearToMonthType(new PluginOCIIntervalYearToMonthType()),
        m_intervalDayToSecondType(new PluginOCIIntervalDayToSecondType()),
        m_binaryType(new PluginOCIBinaryType()),
        m_clobType(new PluginOCIClobType()),
        m_nclobType(new PluginOCINClobType()),
        m_blobType(new PluginOCIBLOBType()),
        m_rowIDType(new PluginOCIRowID()),
        m_wCharType(new PluginOCIWCharType()),
        m_wVarCharType(new PluginOCIWVarCharType()),
        m_wLongVarCharType(new PluginOCIWLongVarCharType())
    {
        VTable = &s_vtable;
        //OracleODBCCustomDescFields::InitializeDescFields();
    }

    ~OracleODBCPlugin()
    {
        free((void*)m_dsiiVersion);
        free((void*)m_pluginVersion);
        delete m_numericType;
        delete m_timestampType;
        delete m_intervalYearToMonthType;
        delete m_intervalDayToSecondType;
        delete m_binaryType;
        delete m_clobType;
        delete m_nclobType;
        delete m_blobType;
        delete m_rowIDType;
        delete m_wCharType;
        delete m_wVarCharType;
        delete m_wLongVarCharType;
    }

    static ServerDSIIPluginV1_VT CreateVTable()
    {
        ServerDSIIPluginV1_VT result =
        {
            SERVER_DSII_PLUGIN_VERSION,
            &FindSqlType,
            &GetDefaultSignedness,
            &GetCustomSQLMetadataFieldType,
            &CreateSqlToCConverter,
            &CreateCToSQLConverter,
            &IsCompatibleWith,
            &Free
        };

        return result;
    }

private:

    /// @brief Get the SQL type which best matches the given criteria.
    ///
    /// in_typeVersion & in_userDataType are optional, because in some contexts, only the SQL type ID
    /// is specified, so there must be a 'default' if the plugin supports multiple types for the given SQL type ID.
    /// (Signedness is handled by GetDefaultSignedness' in that case)
    ///
    /// This method may be called in 2 ways:
    /// 1) in_typeVersion & in_userDataType are all NULL (When the type is specified by the client application, for example when binding parameters)
    /// 2) in_typeVersion & in_userDataType are all non-NULL (When the type comes from the server)
    ///
    /// @param in_sqlType       The SQL type ID.
    /// @param in_isUnsigned    The signedness (See ServerDSIIPluginSqlTypeIDV1::IsUnsigned).
    /// @param in_typeVersion   If non-null, specify the type version (See ServerDSIIPluginSqlTypeIDV1::TypeVersion). (NOT OWN)
    /// @param in_userDataType  If non-null, specify the user data type (See ServerDSIIPluginSqlTypeIDV1::UserDataType). (NOT OWN)
    /// @param in_userDataType  If non-null, specify the data source type (See ServerDSIIPluginSqlTypeIDV1::DataSourceType). (NOT OWN)
    ///
    /// @return A ServerDSIIPluginSQLTypeV1 object (NOT OWN) describing the requested type if this plugin has special logic for it,
    ///         NULL otherwise (In which case, if it's a standard type, use default SEN handling of it).
    static const ServerDSIIPluginSQLTypeV1* SSDP_CALLBACK FindSqlType(
        const struct ServerDSIIPluginV1* in_this,
        int16_t  in_sqlType,
        const char in_isUnsigned,
        const int16_t* in_typeVersion,
        const uint16_t* in_userDataType,
        const uint16_t* in_dataSourceType)
    {
        // Custom Type Defaults
        switch (in_sqlType)
        {
            case SQL_WCHAR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_wCharType;
            case SQL_WVARCHAR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_wVarCharType;
            case SQL_WLONGVARCHAR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_wLongVarCharType;
        }

        // Custom Metadata
        if (!in_userDataType)
        {
            return NULL;
        }
        switch (*in_userDataType)
        {
            case OCI_T_NUM - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_numericType;
            case OCI_T_INTERVAL_YM - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_intervalYearToMonthType;
            case OCI_T_INTERVAL_DS - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_intervalDayToSecondType;
            case OCI_T_BIN - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_binaryType;
            case OCI_T_CLOB - OCI_T_SHIFT_FACTOR:
            {
                if(in_sqlType == SQL_LONGVARCHAR)
                    return static_cast<const OracleODBCPlugin*>(in_this)->m_clobType;
                else if(in_sqlType == SQL_WLONGVARCHAR)
                    return static_cast<const OracleODBCPlugin*>(in_this)->m_nclobType;
            }
            case OCI_T_BLOB - OCI_T_SHIFT_FACTOR:
            case OCI_T_LBI - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_blobType;
            case OCI_T_DATE - OCI_T_SHIFT_FACTOR:
            case OCI_T_TIMESTAMP - OCI_T_SHIFT_FACTOR:
            case OCI_T_TIMESTAMP_TZ - OCI_T_SHIFT_FACTOR:
            case OCI_T_TIMESTAMP_LTZ - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_timestampType;
            case OCI_T_RDD - OCI_T_SHIFT_FACTOR:
                return static_cast<const OracleODBCPlugin*>(in_this)->m_rowIDType;
            default:
                return NULL;
        }
    }

    /// @brief Get the default signedness for the given SQL type ID.
    ///
    /// @param in_sqlType       The SQL type ID.
    ///
    /// @return Either SERVER_DSII_SIGNED_BY_DEFAULT, SERVER_DSII_UNSIGNED_BY_DEFAULT, or SERVER_DSII_UNKNOWN_TYPE
    static int32_t SSDP_CALLBACK GetDefaultSignedness(
        const struct ServerDSIIPluginV1* in_this,
        int16_t in_sqlType)
    {
        /*if (in_sqlType == OracleODBC_SQL_TIME_WITH_FRACTIONAL_SECOND)
            return SERVER_DSII_UNSIGNED_BY_DEFAULT;
        else*/
            return SERVER_DSII_SIGNED_BY_DEFAULT;
    }

    /// @brief Get the type of the given custom SQL metadata field.
    ///
    /// @param in_fieldID       The field ID to query.
    ///
    /// @return SERVER_DSII_PLUGIN_ATTRIBUTE_INVALID if the given field ID is not supported, one of the other SERVER_DSII_PLUGIN_ATTRIBUTE_* constants otherwise.
    static int32_t SSDP_CALLBACK GetCustomSQLMetadataFieldType(const struct ServerDSIIPluginV1* in_this, int16_t /* in_fieldID */)
    {
        return SERVER_DSII_PLUGIN_ATTRIBUTE_INVALID; 
    }

    /// @brief Create a SQL -> C converter.
    ///
    /// Note: Any converter created from this method will only be used from a single thread at a time.
    ///
    /// @param in_sqlType           The source SQL type for the conversion. Must not be NULL. Only valid until function returns. (NOT OWN)
    /// @param in_cType             The target C type for the conversion. Must not be NULL. Only valid until function returns. (NOT OWN)
    /// @param out_created          *out_created is set to the converter instance, if created, NULL otherwise. Must not be NULL. (OWN)
    /// @param out_useDefault       *out_useDefault will be set to a non-zero value if the client's default converter should be used for this conversion,
    ///                             and 0 if the conversion is not supported. Only valid if *out_created was NULL. Must not be NULL. (NOT OWN)
    ///
    /// @return NULL if successful, a ServerDSIIPluginErrorV1 instance describing the error if there was one. (OWN)
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK CreateSqlToCConverter(
        struct ServerDSIIPluginV1* in_this,
        const ServerDSIIPluginSQLMetadataV1* in_sqlType,
        const ServerDSIIPluginCMetadataV1* in_cType,
        ServerDSIIPluginSQLToCConverterV1** out_created,
        int32_t* out_useDefault)
    {
         *out_useDefault = 1;

        OracleODBCPlugin* _this = static_cast<OracleODBCPlugin*>(in_this);
        const ServerDSIIPluginSqlTypeIDV1* sqlTypeId = in_sqlType->VTable->GetType(in_sqlType);
        const int16_t sqlType = sqlTypeId->SQLType;
        const int16_t userType = sqlTypeId->UserDataType;
        const int16_t cType = in_cType->VTable->GetType(in_cType);
        int32_t cTypeEnc = in_cType->VTable->GetEncoding(in_cType);

        const bool isCCharacter = (cType == SQL_C_CHAR || cType == SQL_C_WCHAR);

        //ServerDSIIPluginEncodingConverterV1* encConverter = NULL;
        //if (isCCharacter)
        //{
        //    if (!_this->m_clientServices->VTable->IsAsciiCompatible(_this->m_clientServices, cTypeEnc))
        //    {
        //        const ServerDSIIPluginErrorV1* err = _this->m_clientServices->VTable->CreateEncodingConverter(
        //            _this->m_clientServices,
        //            0, /*UTF-8*/
        //            cTypeEnc,
        //            true,
        //            &encConverter);
        //        if (err)
        //        {
        //            return err;
        //        }
        //    }
        //}

        // We have only custom SQL->C_Char converters
        if(!isCCharacter)
        {
            // return early as custom SQL->C converters is not needed.
            return NULL;
        }

        // SQL->C_Char converters
        switch (sqlType)
        {
            case SQL_DECIMAL:
            case SQL_NUMERIC:
            {
                *out_created = new PluginOCISTCNumericToCharCvt(cTypeEnc);
                out_useDefault = 0;
                return NULL;
            }
            case SQL_TIMESTAMP:
            {
                // ToDo: Implement Timestamp->C_Char converter
            }
            default:
            {
                return NULL;
            }
        }
        return NULL;
    }

    /// @brief Create a C -> SQL converter.
    ///
    /// Note: Any converter created from this method will only be used from a single thread at a time.
    ///
    /// @param in_cType             The source C type for the conversion. Must not be NULL. Only valid until function returns. (NOT OWN)
    /// @param in_sqlType           The target SQL type for the conversion. Must not be NULL. Only valid until function returns. (NOT OWN)
    /// @param out_created          *out_created is set to the converter instance, if successful, NULL otherwise. Must not be NULL. (OWN)
    /// @param out_useDefault       *out_useDefault will be set to a non-zero value if the client's default converter should be used for this conversion,
    ///                             and 0 if the conversion is not supported. Only valid if *out_created was NULL. Must not be NULL. (NOT OWN)
    ///
    /// @return NULL if successful, a ServerDSIIPluginErrorV1 instance describing the error if there was one. (OWN)
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK CreateCToSQLConverter(
        struct ServerDSIIPluginV1* in_this,
        const ServerDSIIPluginCMetadataV1* in_cType,
        const ServerDSIIPluginSQLMetadataV1* in_sqlType,
        ServerDSIIPluginCToSQLConverterV1** out_created,
        int32_t* out_useDefault)
    {
        OracleODBCPlugin* _this = static_cast<OracleODBCPlugin*>(in_this);
        const ServerDSIIPluginSqlTypeIDV1* sqlTypeId = in_sqlType->VTable->GetType(in_sqlType);
        const int16_t sqlType = sqlTypeId->SQLType;
        const int16_t cType = in_cType->VTable->GetType(in_cType);
        *out_useDefault = 1;
        *out_created = NULL;

        return NULL;
    }

    /// @brief Check if the given version & configuration is 'equivalent' to the ones this plugin instance were created in.
    ///        Called during Auto-reconnect, to decide if the new server can be used with an existing connection.
    ///
    /// @param in_dsiiVersion       The value of DSIIVERSION for the new server. (NOT OWN)
    /// @param in_dsiiConfig        The value of DSIICONFIG for the new server. (NOT OWN)
    ///
    /// @return non-zero if the given version & configuration are compatible, 0 otherwise.
    static int32_t SSDP_CALLBACK IsCompatibleWith(
        const struct ServerDSIIPluginV1* in_this,
        const char* in_dsiiVersion,
        const char* in_dsiiConfig)
    {
        // Currently assume always compatible
        // TODO: Validate compatibility.
        return 1;
    }

    /// @brief Free this plugin instance. All child objects of this object should be freed first.
    static void SSDP_CALLBACK Free(struct ServerDSIIPluginV1* in_this)
    {
        delete static_cast<OracleODBCPlugin*>(in_this);
    }

    static const ServerDSIIPluginV1_VT s_vtable;

    ServerDSIIPluginLoggerV1* m_logger;
    const char* m_pluginVersion;
    const char* m_dsiiVersion;
    const ServerDSIIPluginClientServicesV1* m_clientServices;
    PluginOCINumericType* m_numericType;
    PluginOCIIntervalYearToMonthType* m_intervalYearToMonthType;
    PluginOCIIntervalDayToSecondType* m_intervalDayToSecondType;
    PluginOCIBinaryType* m_binaryType;
    PluginOCITimestampType* m_timestampType;
    PluginOCIClobType* m_clobType;
    PluginOCINClobType* m_nclobType;
    PluginOCIBLOBType* m_blobType;
    PluginOCIRowID* m_rowIDType;
    PluginOCIWCharType* m_wCharType;
    PluginOCIWVarCharType* m_wVarCharType;
    PluginOCIWLongVarCharType* m_wLongVarCharType;

};

const ServerDSIIPluginV1_VT OracleODBCPlugin::s_vtable = OracleODBCPlugin::CreateVTable();

/// Factory for OracleODBCPlugin
class OracleODBCPluginFactory : public ServerDSIIPluginFactoryV1
{
    public:
        /// @param in_pluginVersion For testing purposes, this plugin behaves as if it has several versions.
        ///                         The version it will claim to be is based on the version parsed from the
        ///                         containing directory and passed here.
        OracleODBCPluginFactory(
            const char* in_pluginVersion,
            const ServerDSIIPluginClientServicesV1* in_clientServices):
                m_pluginVersion(in_pluginVersion),
                m_clientServices(in_clientServices)
        {
            VTable = &s_vtable;
        }

        static ServerDSIIPluginFactoryV1_VT CreateVTable()
        {
            ServerDSIIPluginFactoryV1_VT result =
            {
                SERVER_DSII_PLUGIN_FACTORY_VERSION,
                &GetVersion,
                &GetType,
                &Create,
                &Free
            };

            return result;
        }

    private:

        /// @brief Get the plugin version. (For logging purposes, unrelated to DSIIVERSION)
        static const char* SSDP_CALLBACK GetVersion(const struct ServerDSIIPluginFactoryV1* in_this)
        {
            const OracleODBCPluginFactory* _this = static_cast<const OracleODBCPluginFactory*>(in_this);
            return _this->m_pluginVersion;
        }

        /// @brief Get the DSII type associated with this plugin.
        static const ServerDSIITypeGuid* SSDP_CALLBACK GetType(const struct ServerDSIIPluginFactoryV1* in_this)
        {
            return new ServerDSIITypeGuid(OCI_PLUGIN_GUID);
        }

        /// @brief Create an instance of the plugin to associate with a connection.
        ///
        /// @param in_logger            If not NULL, events relevant to the created plugin instance will be logged to here.
        ///                             The lifetime is until the associated call to Free (NOT OWN).
        /// @param in_locale            The SEN connection locale, for logging/error message purposes.
        /// @param in_dsiiVersion       The value of DSIIVERSION for this connection, as returned by the server. (NOT OWN)
        /// @param in_dsiiConfig        The value of DSIICONFIG for this connection, as returned by the server. (NOT OWN)
        /// @param out_created          *out_created is set to the plugin instance, if successful, NULL otherwise. Must not be NULL. (OWN)
        ///
        /// @return NULL if successful, a ServerDSIIPluginErrorV1 instance describing the error if there was one. (OWN)
        static const ServerDSIIPluginErrorV1* SSDP_CALLBACK Create(
            const struct ServerDSIIPluginFactoryV1* in_this,
            ServerDSIIPluginLoggerV1* in_logger,
            const char* in_locale,
            const char* in_dsiiVersion,
            const char* in_dsiiConfig,
            ServerDSIIPluginV1** out_created)
        {
            try
            {
                {
                    const OracleODBCPluginFactory* _this = static_cast<const OracleODBCPluginFactory*>(in_this);
                    // TODO: Validate in_dsiiVersion and/or in_dsiiConfig 
                    *out_created = new OracleODBCPlugin(in_logger,_this->m_pluginVersion, in_dsiiVersion,_this->m_clientServices);
                }
            }
            catch (...)
            {
                return new OracleODBCPluginError("Failed to create plugin.");
            }
            return NULL;
        }

        /// @brief Each successful call to LoadServerDSIIPlugin() should be balanced to a call to this method, when the
        ///        plugin factory is no longer needed. The passed in plugin factory should no longer be used after this returns.
        static void SSDP_CALLBACK Free(const struct ServerDSIIPluginFactoryV1* in_this)
        {
            delete static_cast<const OracleODBCPluginFactory*>(in_this);
        }

    static const ServerDSIIPluginFactoryV1_VT s_vtable;
    const char* m_pluginVersion;
    const ServerDSIIPluginClientServicesV1* m_clientServices;
};

const ServerDSIIPluginFactoryV1_VT OracleODBCPluginFactory::s_vtable = OracleODBCPluginFactory::CreateVTable();

/// Entry point function.
extern "C" const ServerDSIIPluginErrorV1* SSDP_CALLBACK LoadServerDSIIPlugin(
    const ServerDSIIPluginFactoryConfigV1*  in_config ,
    const ServerDSIIPluginFactoryV1** out_createdPlugin)
{
    try
    {
        assert(in_config->Version == SERVER_DSII_PLUGIN_FACTORY_CONFIG_VERSION);

        assert(out_createdPlugin);

        const char* pluginVersionStr = in_config->PluginDirectory + strlen(in_config->PluginDirectory) - 1;
        while (pluginVersionStr > in_config->PluginDirectory &&
            *pluginVersionStr >= '0' && *pluginVersionStr <= '9')
        {
            --pluginVersionStr;
        }
        pluginVersionStr++;

        ServerDSIIPluginFactoryV1* pluginFactory = new OracleODBCPluginFactory(pluginVersionStr, in_config->ClientServices);
        *out_createdPlugin = pluginFactory;
    }
    catch (...)
    {
        return new OracleODBCPluginError("Failed to load plugin");
    }
    return NULL;
}
