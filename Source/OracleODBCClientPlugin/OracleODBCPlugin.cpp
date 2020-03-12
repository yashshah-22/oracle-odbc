#include "ServerDSIIPlugin/Plugin.h"
#include "ServerDSIIPlugin/Error.h"
#include "ServerDSIIPlugin/Factory.h"
#include "ServerDSIIPlugin/Metadata.h"

#include "SimbaSettingReader.h"

#include "OracleOCI.h"

#include "PluginOCISTCNumericToCharCvt.h"
#include "PluginOCISTCTimestampTZToCharCvt.h"
#include "PluginOCISTCCharToBinaryCvt.h"
#include "PluginOCISTCNumericToBinaryCvt.h"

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
        m_clientServices(in_clientServices)//,
        /*m_xmTimeType(new OracleODBCPluginTimeSQLType(m_pluginVersion, m_dsiiVersion)),
        m_sqlTimeType(new OracleODBCSqlTimeSQLType(m_pluginVersion, m_dsiiVersion)),
        m_sqlCharType(new OracleODBCSqlCharSQLType(m_pluginVersion, m_dsiiVersion))*/
    {
        VTable = &s_vtable;
        //OracleODBCCustomDescFields::InitializeDescFields();
    }

    ~OracleODBCPlugin()
    {
        free((void*)m_dsiiVersion);
        free((void*)m_pluginVersion);
        //delete m_xmTimeType;
        //delete m_sqlTimeType;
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
        //if (in_sqlType == OracleODBC_SQL_TIME_WITH_FRACTIONAL_SECOND)
        //{
        //    // TODO: Verify type version? XM only has one version.
        //    return static_cast<const OracleODBCPlugin*>(in_this)->m_xmTimeType;
        //}
        //else if (in_dataSourceType && *in_dataSourceType == OracleODBC_SQL_TIME_WITH_FRACTIONAL_SECOND)
        //{
        //    if (in_sqlType == SQL_TYPE_TIME || in_sqlType == SQL_TIME)
        //    {
        //        return static_cast<const OracleODBCPlugin*>(in_this)->m_sqlTimeType;
        //    }
        //    else if (in_sqlType == SQL_CHAR)
        //    {
        //        return static_cast<const OracleODBCPlugin*>(in_this)->m_sqlCharType;
        //    }
        //}
        return NULL;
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
        //*out_useDefault = 0;

        OracleODBCPlugin* _this = static_cast<OracleODBCPlugin*>(in_this);
        const ServerDSIIPluginSqlTypeIDV1* sqlTypeId = in_sqlType->VTable->GetType(in_sqlType);
        const int16_t sqlType = sqlTypeId->SQLType;
        const int16_t userType = sqlTypeId->UserDataType;
        const int16_t cType = in_cType->VTable->GetType(in_cType);
        int32_t cTypeEnc = in_cType->VTable->GetEncoding(in_cType);

        const simba_string useTDBinaryConverters = SimbaSettingReader::ReadSetting("UseAlternateBinaryConversions");

        bool isCCharacter = (cType == SQL_C_CHAR || cType == SQL_C_WCHAR); // TODO: check for this possibility

        isCCharacter = isCCharacter || (cType == SQL_CHAR || cType == SQL_LONGVARCHAR || cType == SQL_VARCHAR);

        isCCharacter = isCCharacter || (cType == SQL_WCHAR || cType == SQL_WLONGVARCHAR || cType == SQL_WVARCHAR);

        ServerDSIIPluginEncodingConverterV1* encConverter = NULL;
        if (isCCharacter)
        {
            if (!_this->m_clientServices->VTable->IsAsciiCompatible(_this->m_clientServices, cTypeEnc))
            {
                const ServerDSIIPluginErrorV1* err = _this->m_clientServices->VTable->CreateEncodingConverter(
                    _this->m_clientServices,
                    0, /*UTF-8*/
                    cTypeEnc,
                    true,
                    &encConverter);
                if (err)
                {
                    return err;
                }
            }
        }
        else
        {
            // return early as custom SQL->C converters is not needed.
            *out_useDefault = 1;
            return NULL;
        }

        // if (in_target.GetMetadata()->IsCharacterType())
        if (cType == SQL_CHAR || cType == SQL_LONGVARCHAR || cType == SQL_VARCHAR)
        {
            // if (sourceMeta->IsExactNumericType())
            if (sqlType == SQL_DECIMAL || sqlType == SQL_NUMERIC)
            {
                *out_created = new PluginOCISTCNumericToCharCvt(encConverter, in_cType);
            }

            if ((SQLT_TIMESTAMP_TZ == sqlType) || (SQLT_TIMESTAMP_LTZ == sqlType))
            {
                //*out_created = new PluginOCISTCTimestampTZToCharCvt(
                     //                       in_sqlType->VTable->GetPrecision(in_sqlType),
                       //                     encConverter);
            }
        }
        // else if (in_target.GetMetadata()->IsWideCharacterType())
        else if (cType == SQL_WCHAR || cType == SQL_WLONGVARCHAR || cType == SQL_WVARCHAR)
        {
            // if (sourceMeta->IsExactNumericType())
            if (sqlType == SQL_DECIMAL || sqlType == SQL_NUMERIC)
            {
                //*out_created = new PluginOCISTCNumericToCharCvt(in_sqlType->VTable->GetPrecision(in_sqlType),
                   //                         encConverter);
            }

            if ((SQLT_TIMESTAMP_TZ == sqlType) || (SQLT_TIMESTAMP_LTZ == sqlType))
            {
                //return AutoPtr<ISqlToCConverter>(new OCISTCTimestampTZToCharCvt<wchar_t*>());
                //*out_created = new PluginOCISTCTimestampTZToCharCvt(in_sqlType->VTable->GetPrecision(in_sqlType),
                    //                        encConverter);
            }
        }
        //else if (m_useTDBinaryConverters && in_target.GetMetadata()->IsBinaryType())
        else if (useTDBinaryConverters == "1" && (cType == SQL_BINARY || cType == SQL_LONGVARBINARY || cType == SQL_VARBINARY) )
        {
            // Only return the TD binary converters if the flag has been set.
            //if (sourceMeta->IsCharacterType())
            if (sqlType == SQL_CHAR || sqlType == SQL_LONGVARCHAR || sqlType == SQL_VARCHAR)
            {
                //*out_created = new PluginOCISTCCharToBinaryCvt(in_sqlType->VTable->GetPrecision(in_sqlType),
                  //                                              encConverter);
            }
            //else if (sourceMeta->IsExactNumericType())
            else if (sqlType == SQL_DECIMAL || sqlType == SQL_NUMERIC)
            {
                //simba_int16 precision = sourceMeta->GetPrecision();
                simba_int16 precision = in_sqlType->VTable->GetPrecision(in_sqlType);
                if (precision <= 2)
                {
                    //*out_created = new PluginOCISTCNumericToBinaryCvt<simba_byte>();
                }
                else if (precision <= 4)
                {
                    //*out_created = new OCISTCNumericToBinaryCvt<simba_int16>();
                }
                else if (precision <= 9)
                {
                    //*out_created = new OCISTCNumericToBinaryCvt<simba_int32>();
                }
                else if (precision <= 18)
                {
                    //*out_created = new OCISTCNumericToBinaryCvt<simba_int64>();
                }

                assert(precision <= 38);
                //*out_created = new OCISTCNumericToBinaryCvt<simba_byte*>();
            }
            else if (TDW_SQL_TYPE_TIMESTAMP == sqlType)
            {
                //*out_created = new OCISTCTimestampToBinaryCvt();
            }
            else if (TDW_SQL_INTERVAL_DAY_TO_SECOND == sqlType)
            {
                //*out_created = new OCISTCDaySecondIntervalToBinaryCvt();
            }
            else if (TDW_SQL_INTERVAL_YEAR_TO_MONTH == sqlType)
            {
                //*out_created = new OCISTCYearMonthIntervalToBinaryCvt();
            }
            else if (TDW_SQL_REAL == sqlType)
            {
                //*out_created = new OCISTCRealToBinaryCvt();
            }
        }
        else
        {
            *out_useDefault = 1;
            //*out_created = NULL;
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
        *out_useDefault = 0;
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
    /*OracleODBCPluginTimeSQLType* m_xmTimeType;
    OracleODBCSqlTimeSQLType* m_sqlTimeType;
    OracleODBCSqlCharSQLType* m_sqlCharType;*/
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
            ServerDSIITypeGuid* guid = new ServerDSIITypeGuid();
            //guid->Data1 = _OracleODBC_DRIVER_GUID_DATA1;
            //guid->Data2 = _OracleODBC_DRIVER_GUID_DATA2;
            //guid->Data3 = _OracleODBC_DRIVER_GUID_DATA3;
            //const unsigned char data4[] = _OracleODBC_DRIVER_GUID_DATA4;
            //memcpy(guid->Data4,data4,sizeof(data4));
            return guid;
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
