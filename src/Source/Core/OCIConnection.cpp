// =================================================================================================
///  @file OCIConnection.cpp
///
///  OCIConnection implementation.
///
///  Copyright (C) 2008-2018 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIConnection.h"

#include "ConnectionSetting.h"
#include "DSIDriver.h"
#include "DSIPropertyUtilities.h"
#include "DSProductHelper.h"
#include "DSIPropertyValues.h"
#include "DSLoggerFactory.h"
#include "IAutoCommitChangedListener.h"
#include "IDataEngine.h"
#include "ILogger.h"
#include "IQueryExecutor.h"
#include "IResult.h"
#include "IResults.h"
#include "NumberConverter.h"
#include "OCIEnvironment.h"
#include "OCIStatement.h"
#include "SqlTypeMetadata.h"
#include "SqlTypeMetadataFactory.h"
#include "SqlData.h"
#include "SqlDataFactory.h"
#include "OracleODBCUtils.h"
#include "Core/DSConnectionUtils.h"
#include <algorithm>
#include <functional>
#include <map>

#if defined(WIN32) || defined(_WIN64)
    #include "OCIConnectionDialog.h"
#endif


using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
//[ORCL-850] : Using keyword nullptr to resolve the Sonar scan issue
OCIConnection::OCIConnection(OCIEnvironment* in_environment, const simba_uint32 in_connectionID) :
    DSCommonConnection(in_environment),
    m_log(CreateConnectionLog(in_connectionID)),
    m_ociService(nullptr),
    m_ociSPool(nullptr),
    m_ociTxn(nullptr),
    m_transactionMode(OCI_TRANS_READWRITE),
    m_isAutoCommitEnabled(false),
    m_cache(nullptr),
    m_stmtCacheMode(OCI_DEFAULT),
    m_ociSession(nullptr),
    errorCode(0),
    m_ociServer(nullptr)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "OCIConnection");

    // Set log's locale to this connection's locale.
    m_log->SetLocale(GetLocale());
    SetConnectionPropertyValues();     
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIConnection::~OCIConnection()
{   
   // [ORCL-850] : Removing ; (empty statement) to resolve Sonar issue
   // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::BeginTransaction()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "BeginTransaction");

    OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();
    sword errCode = OCITransStart(m_ociService, ociError, 0, m_transactionMode);
    CHK_OCI_SUCCESS(ociError, errCode);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::Commit()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "Commit");

    OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();
    sword errCode = OCITransCommit(m_ociService, ociError, OCI_DEFAULT);
    CHK_OCI_SUCCESS(ociError, errCode);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
DSLogger* OCIConnection::GetDSLogger()
{
    return m_log;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::HandleConnect(const DSIConnSettingRequestMap& in_connectionSettings)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "Connect");

    DSProductHelper::CheckLicense();

    // Store the connection settings in case they are needed later.
    m_connectionSettingsMap = in_connectionSettings;
            
    // environment handle (NOT OWN)
    m_ociEnv = GetParentOciEnvironment()->GetOciEnvHandle();

    //error handle (NOT OWN)
    m_ociError = GetParentOciEnvironment()->GetOciErrorHandle();

#ifdef _MSC_VER
    // On windows platform, if Use Tns is set to true we need to read the TNS settings
    // for the registry.
    // On non-windows platforms, the TNS setting is read during verification in
    // UpdateConnectionSettings function.
    if (m_settings.m_useTNS)
    {
        DSConnectionUtils::ReadUTF8StringSetting(
            TNS_KEY,
            in_connectionSettings,
            m_settings.m_TNS,
            DS_REQUIRED_SETTING,
            *m_log);
    }
#endif

    if (m_settings.m_useTNS)
    {
        OracleODBCUtils::ValidateTnsName(m_settings.m_TNS);
        DEBUG_LOG(m_log,
            LOG_NAMESPACE,
            "OCIConnection",
            "Connect",
            "TNS name set to %s",
            m_settings.m_TNS.c_str());
    }
    else
    {

        DEBUG_LOG(m_log,
            LOG_NAMESPACE,
            "OCIConnection",
            "Connect",
            "m_useTNS set to %d",
            m_settings.m_useTNS);

        DSConnectionUtils::ReadUTF8StringSetting(
            HOST_KEY,
            in_connectionSettings,
            m_settings.m_host,
            DS_REQUIRED_SETTING,
            *m_log);

        DSConnectionUtils::ReadPort(
            in_connectionSettings,
            m_settings.m_port,
            DS_REQUIRED_SETTING,
            *m_log);

        DSConnectionUtils::ReadUTF8StringSetting(
            SERVICE_KEY,
            in_connectionSettings,
            m_settings.m_svc,
            DS_REQUIRED_SETTING,
            *m_log);
    }

    simba_string catalogDetails;
    if (DSConnectionUtils::ReadUTF8StringSetting(
        CATALOG_DETAILS_KEY,
        in_connectionSettings,
        catalogDetails,
        DS_OPTIONAL_SETTING,
        *m_log))
    {
        m_settings.m_catalogDetails = OracleODBCUtils::ParseCatalogDetails(simba_wstring::CreateFromUTF8(catalogDetails), GetWarningListener());
    }

    DEBUG_LOG(m_log,
        LOG_NAMESPACE,
        "OCIConnection",
        "Connect",
        "m_isUserFiltrationEnabled set to %s",
        CATALOG_DETAAILS_LITERAL[m_settings.m_catalogDetails].GetAsPlatformString().c_str());

    // Log whether virtual views is enabled or not.
    bool useVirtualviews = false;
    DSConnectionUtils::ReadBooleanSetting(
        USE_VIRTUAL_VIEWS_KEY,
        in_connectionSettings,
        useVirtualviews,
        DS_OPTIONAL_SETTING,
        *m_log);

    DEBUG_LOG(m_log,
        LOG_NAMESPACE,
        "OCIConnection",
        "Connect",
        "useVirutalViews set to %d",
        useVirtualviews);

    DSConnectionUtils::ReadBooleanSetting(
        USE_DYNAMIC_BIND_BUFFER_KEY,
        in_connectionSettings,
        m_settings.m_useDynamicBindBuffer,
        DS_OPTIONAL_SETTING,
        *m_log);

    DSConnectionUtils::ReadBooleanSetting(
        ENABLE_TABLE_TYPE_KEY,
        in_connectionSettings,
        m_settings.m_isTableTypeEnabled,
        DS_OPTIONAL_SETTING,
        *m_log);

    DSConnectionUtils::ReadBooleanSetting(
        SSL_SERVER_DN_MATCH,
        in_connectionSettings,
        m_settings.m_ssl_server_dn_match,
        DS_OPTIONAL_SETTING,
        *m_log);

    DSConnectionUtils::ReadUTF8StringSetting(
        SSL_SERVER_CERT_DN,
        in_connectionSettings,
        m_settings.m_ssl_server_cert_dn,
        DS_OPTIONAL_SETTING,
        *m_log);

    if ((USER_DEFINED_TABLES == m_settings.m_catalogDetails) && m_settings.m_isTableTypeEnabled)
    {
        // [ORCL-850] Modifying m_settings.m_isTableTypeEnabled = 0 to m_settings.m_isTableTypeEnabled = false to resolve Sonar Scan issue
        m_settings.m_isTableTypeEnabled = false;
        WARNING_LOG(m_log,
            LOG_NAMESPACE,
            "OCIConnection",
            "Connect",
            "Since m_catalogDetails is set to %s, m_isTableTypeEnabled is set to %d",
            CATALOG_DETAAILS_LITERAL[m_settings.m_catalogDetails].GetAsPlatformString().c_str(),
            m_settings.m_isTableTypeEnabled);
    }
    else
    {
        DEBUG_LOG(m_log,
            LOG_NAMESPACE,
            "OCIConnection",
            "Connect",
            "m_isTableTypeEnabled set to %d",
            m_settings.m_isTableTypeEnabled);
    }
    

    DSConnectionUtils::ReadBooleanSetting(
        USE_TCPS_KEY,
        in_connectionSettings,
        m_settings.m_useTcps,
        DS_OPTIONAL_SETTING,
        *m_log);

    if (DSConnectionUtils::ReadUInt32Setting(
        MEM_LIMIT_KEY,
        in_connectionSettings,
        m_settings.m_bufferMemoryLimit,
        DS_OPTIONAL_SETTING,
        *m_log))
    {
        try
        {
            if (m_settings.m_bufferMemoryLimit < MIN_FETCH_BUFFER_SIZE || m_settings.m_bufferMemoryLimit > MAX_FETCH_BUFFER_SIZE)
            {
                OCITHROWGEN2(
                    "OCIInvalidFetchBufferSize",
                    NumberConverter::ConvertInt32ToWString(MIN_FETCH_BUFFER_SIZE),
                    NumberConverter::ConvertUInt32ToWString(MAX_FETCH_BUFFER_SIZE));
            }
#if defined(WIN32)
            if (m_settings.m_bufferMemoryLimit > MAX_WIN32_MEM_LIMIT)
            {
                m_settings.m_bufferMemoryLimit = MAX_WIN32_MEM_LIMIT;

                GetLog()->LogDebug(
                    LOG_NAMESPACE,
                    "OCIConnection",
                    "Connect",
                    "Limiting buffer size for Win-32bit application to: %u bytes",
                    MAX_WIN32_MEM_LIMIT);

            }
#endif
        }
        catch (...)
        {
            m_settings.m_bufferMemoryLimit = DEFAULT_MEM_LIMIT;
            GetLog()->LogDebug(
                LOG_NAMESPACE,
                "OCIConnection",
                "Connect",
                "Setting MEMLIM to default value: %u bytes",
                DEFAULT_MEM_LIMIT);
        }
    }
    else
    {
        GetLog()->LogDebug(
            LOG_NAMESPACE,
            "OCIConnection",
            "Connect",
            "Setting MEMLIM to default value: %u bytes",
            DEFAULT_MEM_LIMIT);
    }

    if (DSConnectionUtils::ReadBooleanSetting(
        ENABLE_STMT_CACHE_KEY,
        in_connectionSettings,
        m_settings.m_isStmtCacheEnabled,
        DS_OPTIONAL_SETTING,
        *m_log) && m_settings.m_isStmtCacheEnabled)
    {
        simba_int32 cacheSize;
        if (DSConnectionUtils::ReadInt32Setting(
            STMT_CACHE_SIZE_KEY,
            in_connectionSettings,
            cacheSize,
            DS_OPTIONAL_SETTING,
            *m_log))
        {
            if (cacheSize < MIN_STATMENT_CACHE_SIZE || cacheSize > MAX_STATEMENT_CACHE_SIZE)
            {
                OCITHROWGEN2("OCIInvalidStatementCacheSize", NumberConverter::ConvertUInt32ToWString(MIN_STATMENT_CACHE_SIZE), NumberConverter::ConvertUInt32ToWString(MAX_STATEMENT_CACHE_SIZE));
            }
            else
            {
                m_settings.m_stmtCacheSize = cacheSize;
            }
        }
        else
        {
            m_settings.m_stmtCacheSize = DEFAULT_STATEMENT_CACHE_SIZE;
        }
        m_cache = new OCIStatementCache(m_log, 0);
        m_stmtCacheMode = OCI_LOGON2_STMTCACHE;
    }

    bool autoIPD = false;
    if (DSConnectionUtils::ReadBooleanSetting(
        AUTOMATIC_IPD_KEY,
        in_connectionSettings,
        autoIPD,
        DS_OPTIONAL_SETTING,
        *m_log))
    {
        if (!autoIPD)
        {
            SetProperty(
                DSI_CONN_AUTO_IPD,
                AttributeData::MakeNewUInt32AttributeData(SQL_FALSE));
        }
    }

    DSConnectionUtils::ReadBooleanSetting(
        FORCE_SQL_WCHAR_SUPPORT,
        in_connectionSettings,
        m_settings.m_isForcedSqlWcharSupportEnabled,
        DS_OPTIONAL_SETTING,
        *m_log);

    simba_int32 queryTimeout;
    if (DSConnectionUtils::ReadInt32Setting(
        QUERY_TIMEOUT_KEY,
        in_connectionSettings,
        queryTimeout,
        DS_OPTIONAL_SETTING,
        *m_log))
    {

        if (queryTimeout == MIN_QUERY_TIMEOUT)
        {
            GetLog()->LogDebug(
                LOG_NAMESPACE,
                "OCIConnection",
                "Connect",
                "Query Timeout Disabled");
        }
        else if (queryTimeout == DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT)
        {
            GetLog()->LogDebug(
                LOG_NAMESPACE,
                "OCIConnection",
                "Connect",
                "Query Timeout Disabled: SQL_ATTR_QUERY_TIMEOUT  not currently supported");

            //ToDo:  Implement SQL_ATTR_QUERY_TIMEOUT 
        }
        else if (queryTimeout > DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT)
        {
            m_settings.m_queryTimeout = queryTimeout * THOUSAND_MULTIPLYER;
        }
        else
        {
            OCITHROWGEN2("OCIInvalidQueryTimeout",
                NumberConverter::ConvertInt32ToWString(MIN_QUERY_TIMEOUT),
                NumberConverter::ConvertUInt32ToWString(MAX_QUERY_TIMEOUT));
        }
    }

    if (m_settings.m_useExternalCredentials)
    {// use external credentials with no UID and PWD 
        ExternalCredentialLogin(in_connectionSettings);
    }

    else 
    {// use regular user credentials with  UID and PWD 
        UserCredentialLogin(in_connectionSettings);
    }


    // set OCI's statment caching limit if statement caching 
    // is enabled
    // by default m_stmtCacheSize is set to 20
    if (m_settings.m_isStmtCacheEnabled)
    {
        errorCode = OCIAttrSet(
            m_ociService,
            OCI_HTYPE_SVCCTX,
            (dvoid *)&m_settings.m_stmtCacheSize,
            static_cast<ub4>(sizeof(m_settings.m_stmtCacheSize)),
            OCI_ATTR_STMTCACHESIZE,
            m_ociError);
        CHK_OCI_SUCCESS(m_ociError, errorCode);
    }

    // Create and register a transaction handle.
    
    // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
    errorCode = OCIHandleAlloc(
        m_ociEnv, 
        reinterpret_cast<void**>(&m_trans), 
        OCI_HTYPE_TRANS, 
        0, 
        nullptr);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    errorCode = OCIAttrSet(
        m_ociService,
        OCI_HTYPE_SVCCTX,
        m_trans,
        0,
        OCI_ATTR_TRANS,
        m_ociError);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    // Set any properties that depend on the connection.
    SetConnectedPropertyValues(in_connectionSettings);

    // Update the auto-commit state. This may have been changed from the default since the time
    // of the creation of the connection. For example, someone sets auto-commit off before connect.
    m_isAutoCommitEnabled = 
        GetProperty(DSI_CONN_AUTOCOMMIT)->GetUInt32Value() == DSI_PROP_AUTOCOMMIT_ON;

    // Update the read-only state. See the above comment.
    m_transactionMode = 
        GetProperty(DSI_CONN_ACCESS_MODE)->GetUInt32Value() == DSI_PROP_MODE_READ_ONLY ?
            OCI_TRANS_READONLY :
            OCI_TRANS_READWRITE;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::ExternalCredentialLogin(const DSIConnSettingRequestMap& in_connectionSettings)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "ExternalCredentialLogin");

    // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
    errorCode = OCIHandleAlloc(
        m_ociEnv,
        (void **)(&m_ociServer),
        OCI_HTYPE_SERVER,
        0,
        nullptr);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    errorCode = OCIHandleAlloc(
        m_ociEnv,
        (void **)(&m_ociService),
        OCI_HTYPE_SVCCTX,
        0,
        nullptr);
    CHK_OCI_SUCCESS(m_ociError, errorCode);


    if (m_settings.m_useTNS)
    {
        m_connectionString = m_settings.m_TNS;
    }
    else
    {
        m_connectionString = CreateConnectionString(in_connectionSettings);
    }

    errorCode = OCIServerAttach(
        m_ociServer,
        m_ociError,
        (text *)m_connectionString.c_str(),
        (sb4)m_connectionString.length(),
        (ub4)OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    errorCode = OCIAttrSet(
        m_ociService,
        OCI_HTYPE_SVCCTX,
        (dvoid *)m_ociServer,
        (ub4)0,
        (ub4)OCI_ATTR_SERVER,
        m_ociError);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
    errorCode = OCIHandleAlloc(
        m_ociEnv,
        reinterpret_cast<void**>(&m_ociSession),
        OCI_HTYPE_AUTHINFO,
        0,
        nullptr);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    if (m_settings.m_authenticator == "OAuth")
    {
        UserOAuthLogin(in_connectionSettings);
    }

    errorCode = OCISessionBegin(
        m_ociService,
        m_ociError,
        m_ociSession,
        (ub4)OCI_CRED_EXT,
        (ub4)OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    /* set the session attribute in the service context */
    errorCode = OCIAttrSet(
        (dvoid *)m_ociService,
        (ub4)OCI_HTYPE_SVCCTX,
        (dvoid *)m_ociSession,
        (ub4)0,
        (ub4)OCI_ATTR_SESSION,
        m_ociError);
    CHK_OCI_SUCCESS(m_ociError, errorCode);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::UserCredentialLogin(const DSIConnSettingRequestMap& in_connectionSettings)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "UserCredentialLogin");

    // Extract the user name and password.
    DSConnectionUtils::ReadUTF8StringSetting(
        UID_KEY,
        in_connectionSettings,
        m_settings.m_uid,
        DS_REQUIRED_SETTING,
        *m_log);

    if (!(DSConnectionUtils::ReadUTF8StringSetting(PWD_KEY, in_connectionSettings, m_settings.m_password, DS_OPTIONAL_SETTING, *m_log)))
    {
        simba_string password;
        DSConnectionUtils::ReadUTF8StringSetting(PWDE_KEY, in_connectionSettings, password, DS_REQUIRED_SETTING, *m_log);
        try {
            // decrypt encrypted password to clear text
#if defined(WIN32) || defined(_WIN64)
            OracleODBCUtils::DecryptProperty(password,
                (OracleODBCUtils::IsUserDSN() ? ENCRYPT_DPAPI_CURRENTUSER : ENCRYPT_DPAPI_LOCALMACHINE),
                m_settings.m_password);
#endif
        }
        catch (...)
        {
            password = "";
            ERROR_LOG_SWALLOW_EXCEPTIONS(
                m_log,
                LOG_NAMESPACE,
                "OCIConnection",
                "Connect",
                "Could not read encrypted password");
        }
    }

    if (m_settings.m_useTNS)
    {
        /*To use TNS name to create the connection, use OCISessionPoolCreate() and OCISessionGet()
        to replace OCILogon()
        */
        simba_string tnsname = m_settings.m_TNS;
        OraText *poolname;
        ub4 poolnamelen;

        //alloc handle of session pool
        // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
        errorCode = OCIHandleAlloc(
            m_ociEnv,
            reinterpret_cast<void**>(&m_ociSPool),
            OCI_HTYPE_SPOOL,
            0,
            nullptr);
        CHK_OCI_SUCCESS(m_ociError, errorCode);

        //create session pool
        // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
        errorCode = OCISessionPoolCreate(
            m_ociEnv,
            m_ociError,
            m_ociSPool,
            &poolname,  //output pool name, used for OCISessionGet() call
            &poolnamelen,
            reinterpret_cast<const text*>(tnsname.c_str()),
            static_cast<sb4>(tnsname.length()),
            0,          //ssesMin
            1,          //ssesMax, set to 1 because only want to have the same effect of OCILogon()
            1,          //ssessIncr
            nullptr,       //userid
            0,
            nullptr,       //password, do not set user and password, they will be set in OCISessionGet() call 
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_ociError, errorCode);

        //set user and password before call OCISessionGet()
        //alloc handle of authinfo
        // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
        OCIAuthInfo *authinfo;
        errorCode = OCIHandleAlloc(
            m_ociEnv,
            reinterpret_cast<void**>(&authinfo),
            OCI_HTYPE_AUTHINFO,
            0,
            nullptr);
        CHK_OCI_SUCCESS(m_ociError, errorCode);
        //set user name
        errorCode = OCIAttrSet(
            authinfo,
            OCI_HTYPE_AUTHINFO,
            (dvoid *)m_settings.m_uid.c_str(),
            static_cast<sb4>(m_settings.m_uid.length()),
            OCI_ATTR_USERNAME,
            m_ociError);
        CHK_OCI_SUCCESS(m_ociError, errorCode);
        //set password
        errorCode = OCIAttrSet(
            authinfo,
            OCI_HTYPE_AUTHINFO,
            (dvoid *)m_settings.m_password.c_str(),
            static_cast<sb4>(m_settings.m_password.length()),
            OCI_ATTR_PASSWORD,
            m_ociError);
        CHK_OCI_SUCCESS(m_ociError, errorCode);

        //create connection
        // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
        OraText *taginfo;
        ub4 taginfolen;
        int found = 0;
        errorCode = OCISessionGet(
            m_ociEnv,
            m_ociError,
            &m_ociService,
            authinfo,
            poolname,
            poolnamelen,
            nullptr,
            0,
            &taginfo,
            &taginfolen,
            &found,
            OCI_SESSGET_SPOOL);

        //test check
        switch (errorCode)
        {
        case OCI_SUCCESS_WITH_INFO:
        case OCI_ERROR:
        {
            sb4 error_Code = 0;
            text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];
            OCIErrorGet(
                reinterpret_cast<void*> (m_ociError),
                1,
                nullptr,
                &error_Code,
                errorMsgBuffer,
                static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),
                OCI_HTYPE_ERROR);

        }

        default: {; }
        }

        CHK_OCI_SUCCESS(m_ociError, errorCode);
        // Session pooled connections can also be enabled by setting the chace size to a value > 0 
    }

    else
    {
        //Do not use TNS name, use OCILogon() to create the connection
        //Create the connection string.
        simba_string connectionString = CreateConnectionString(in_connectionSettings);
        // Create a simple logon session, initialize the service context handle (m_ociService).
        errorCode = OCILogon2(
            m_ociEnv,
            m_ociError,
            &m_ociService,
            reinterpret_cast<const text*>(m_settings.m_uid.c_str()),
            static_cast<sb4>(m_settings.m_uid.length()),
            reinterpret_cast<const text*>(m_settings.m_password.c_str()),
            static_cast<sb4>(m_settings.m_password.length()),
            reinterpret_cast<const text*>(connectionString.c_str()),
            static_cast<sb4>(connectionString.length()),
            m_stmtCacheMode);
        CHK_OCI_SUCCESS(m_ociError, errorCode);
    }

    // get server context from service context
    // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
    errorCode = OCIAttrGet(
        m_ociService,
        OCI_HTYPE_SVCCTX,
        &m_ociServer,
        nullptr,
        OCI_ATTR_SERVER,
        m_ociError);
    CHK_OCI_SUCCESS(m_ociError, errorCode);
}

void Simba::OracleOCI::OCIConnection::UserOAuthLogin(const Simba::DSI::DSIConnSettingRequestMap& in_connectionSettings)
{
    // for more information about Token Authentication on OCI 
    // https://docs.oracle.com/en/database/oracle/oracle-database/19/lnoci/introduction.html#GUID-02C903AA-30C9-487E-AD25-9FBF3856D177

    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "UserOAuthLogin");

    DSConnectionUtils::ReadUTF8StringSetting(
        TOKEN,
        in_connectionSettings,
        m_settings.m_token,
        DS_REQUIRED_SETTING,
        *m_log);

    bool isBearerToken = TRUE;
    errorCode = OCIAttrSet(
        (dvoid*)m_ociSession,
        (ub4)OCI_HTYPE_AUTHINFO,
        (dvoid*)&isBearerToken,
        (ub4)sizeof(isBearerToken),
        OCI_ATTR_TOKEN_ISBEARER,
        m_ociError
    );
    CHK_OCI_SUCCESS(m_ociError, errorCode);

    // Set the token on the session handle
    errorCode = OCIAttrSet(
        (dvoid*)m_ociSession,
        (ub4)OCI_HTYPE_AUTHINFO,
        (dvoid*)m_settings.m_token.c_str(),
        (ub4)m_settings.m_token.length(),
        OCI_ATTR_TOKEN,
        m_ociError
    );
    CHK_OCI_SUCCESS(m_ociError, errorCode);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IStatement* OCIConnection::CreateStatement()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "CreateStatement");

    // Setting query timeout
    if (m_settings.m_queryTimeout > DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT)
    {
        // Setting Query Timeout
        errorCode = OCIAttrSet(m_ociService,
            (ub4)OCI_HTYPE_SVCCTX,
            (dvoid *)&m_settings.m_queryTimeout,
            (ub4)0,
            (ub4)OCI_ATTR_CALL_TIMEOUT,
            m_ociError);
        CHK_OCI_SUCCESS(m_ociError, errorCode);

        GetLog()->LogDebug(
            LOG_NAMESPACE,
            "OCIConnection",
            "CreateStatement",
            "Setting query timeout to %d",
            m_settings.m_queryTimeout);

        //Check if server status is set correctly (0- for down, 1- for up)
        // [ORCL-850] : using replacing NULL with nullptr for Sonar scan fix
        ub4 serverStatus = 2;
        errorCode = OCIAttrGet(
            (dvoid *)m_ociServer,
            OCI_HTYPE_SERVER,
            (dvoid *)&serverStatus,
            (ub4 *)nullptr,
            OCI_ATTR_SERVER_STATUS,
            m_ociError);
        CHK_OCI_SUCCESS(m_ociError, errorCode);

        if (serverStatus == OCI_SERVER_NOT_CONNECTED)
        {
            OCITHROWGEN("OCITimeoutLostConnection");
        }

    }

    return new OCIStatement(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::SetToCache(OCIContext *in_context, simba_string & in_modifiedQuerry)
{
     m_cache->CacheLookupPrepare(in_context, in_modifiedQuerry);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::UpdateCacheAndRelease(OCIContext *in_context)
{
    m_cache->CacheUpdate(in_context);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::Disconnect()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "Disconnect");

    if (NULL != m_ociService)
    {
        OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();

        if (m_settings.m_isStmtCacheEnabled)
        {
            delete(m_cache);
        }

        if (m_settings.m_useExternalCredentials)
        {
            errorCode = OCISessionEnd(
                m_ociService,
                ociError,
                m_ociSession,
                (ub4)OCI_DEFAULT);
            CHK_OCI_SUCCESS(ociError, errorCode);

            errorCode = OCIServerDetach(
                m_ociServer,
                ociError,
                OCI_DEFAULT);
            CHK_OCI_SUCCESS(ociError, errorCode);
            errorCode = OCIHandleFree(m_ociSession, OCI_HTYPE_SESSION);
            errorCode = OCIHandleFree(m_ociServer, OCI_HTYPE_SERVER);
        }
        else {

            if (m_settings.m_useTNS)
            {
                // m_ociService is deallocated by OCISessionRelease()
                errorCode = OCISessionRelease(m_ociService, ociError, NULL, 0, OCI_DEFAULT);
                CHK_OCI_SUCCESS(ociError, errorCode);
                m_ociService = NULL;
                // m_ociSPool is deallocated by OCISessionPoolDestroy()
                errorCode = OCISessionPoolDestroy(m_ociSPool, ociError, OCI_DEFAULT);
                CHK_OCI_SUCCESS(ociError, errorCode);
                m_ociSPool = NULL;
            }
            else
            {
                // m_ociService is deallocated by OCILogoff()
                errorCode = OCILogoff(m_ociService, ociError);
                CHK_OCI_SUCCESS(ociError, errorCode);
                m_ociService = NULL;
            }
        }
    }

    m_settings = OCISettings();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
ILogger* OCIConnection::GetLog()
{
    return m_log;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
DSLogger* OCIConnection::CreateConnectionLog(const simba_uint32 in_connectionID)
{
    // Each connection will create its own log file.  This helps in debugging when you are testing 
    // the driver in a multi-threaded environment.
    return DSLoggerFactory::CreateLogger(
        DSProductHelper::GetStandardizedConnectionLogFileName(in_connectionID));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIConnection::PromptDialog(
    DSIConnSettingResponseMap& in_connResponseMap,
    DSIConnSettingRequestMap& io_connectionSettings,
    HWND in_parentWindow,
    PromptType in_promptType)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "PromptDialog");

    // Avoid compiler warnings.
    UNUSED(in_connResponseMap);

#if defined(WIN32) || defined(_WIN64)
    return OCIConnectionDialog::Prompt(
        io_connectionSettings,
        m_log,
        in_parentWindow,
        !(PROMPT_REQUIRED == in_promptType));
#else
    UNUSED(in_parentWindow);
    UNUSED(in_promptType);

    // Unrecognized prompt type.
    return false;
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::Rollback()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "Rollback");

    OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();
    sword errCode = OCITransRollback(m_ociService, ociError, OCI_DEFAULT);
    CHK_OCI_SUCCESS(ociError, errCode);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::SetProperty(DSIConnPropertyKey in_key, AttributeData* in_value)
{
    DSIConnection::SetProperty(in_key, in_value);

    if (DSI_CONN_AUTOCOMMIT == in_key)
    {
        assert(in_value);
        m_isAutoCommitEnabled = in_value->GetUInt32Value() == DSI_PROP_AUTOCOMMIT_ON;

        for (std::vector<IAutoCommitChangedListener*>::iterator iter = m_autoCommitListeners.begin();
             m_autoCommitListeners.end() != iter;
             ++iter)
        {
            (*iter)->NotifyAutoCommitChanged(m_isAutoCommitEnabled);
        }
    }
    else if (DSI_CONN_ACCESS_MODE == in_key)
    {
        m_transactionMode = 
            in_value->GetUInt32Value() == DSI_PROP_MODE_READ_ONLY ?
                OCI_TRANS_READONLY :
                OCI_TRANS_READWRITE;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::ToNativeSQL(const simba_wstring& in_string, simba_wstring& out_string)
{
    // The only translation between ODBC syntax and OCI syntax relates to stored procedures.
    // The ODBC syntax "{call procedure(5)}" would need to be mapped to "begin procedure(5); end;".
    // The ODBC syntax "{call procedure}" would need to be mapped to "begin procedure(); end;".
    // The ODBC syntax "{? = call procedure(5)}" would need to be mapped to "begin ? := retval(5); end;".

    if (in_string.IsNull() || in_string.IsEmpty())
    {
        throw ErrorException(
            DIAG_INVALID_STR_OR_BUFFER_LENGTH,
            ORACLEOCI_ERROR,
            L"OCIInvalidStrOrBuffLen"
        );
    }
    out_string = in_string;
    out_string.LTrim();
    // Either this is an ODBC stored procedure escape sequence, or this is invalid SQL.
    // There is no other way a query can begin with the '{' character.

    if ((out_string.CharAt(0) == L'{') &&
        (out_string.GetLength() > 1))
    {
        // Skip over the initial brace.
        out_string = out_string.Substr(1, out_string.GetLength() - 1);

        // Remove whitespace.
        out_string.Trim();

        // There should be at least 7 characters left in out_string now if it's a valid ODBC
        // function call :
        //   - the word "call"
        //   - a space between call and the procedure name,
        //   - the procedure name
        //   - the closing '}'
        if ((out_string.GetLength() > 6) &&
            (out_string.CharAt(out_string.GetLength() - 1) == L'}'))
        {
            // Check if there's a return value parameter. Skip it and the assignment operation
            // if there is one.
            bool hasRetVal = out_string.CharAt(1) == L'?';
            simba_int32 startOfCall = 0;
            if (hasRetVal)
            {
                startOfCall = out_string.Find("C", 1);
                if (SIMBA_NPOS == startOfCall)
                {
                    startOfCall = out_string.Find("c", 1);
                    if (SIMBA_NPOS == startOfCall)
                    {
                        // CALL not found. Return the original string.
                        out_string = in_string;
                        return;
                    }
                }

                // Another error case is if the distance between the 'C' character and the '}'
                // is shorter than the string "CALL X}".
                if (out_string.GetLength() < (startOfCall + 7))
                {
                    out_string = in_string;
                    return;
                }
            }

            // Verify that the word call is there. If not, just pass through the original string.
            simba_wstring firstFourLetters = out_string.Substr(startOfCall, 4).ToUpper(simba_wstring::LOCALE_US);
            if (firstFourLetters != L"CALL")
            {
                out_string = in_string;
                return;
            }

            // Now that we've confirmed CALL is there, strip off CALL and the trailing brace.
            out_string = out_string.Substr(startOfCall + 4, out_string.GetLength() - startOfCall - 5);

            // Now we have to surround out_string with the BEGIN and END statements.
            // If we had a return value, we have to assign it as well.
            if (hasRetVal)
            {
                out_string = "BEGIN ? := " + out_string + ";END;";
            }
            else
            {
                out_string = "BEGIN " + out_string + ";END;";
            }
        }

        // TODO: Throw a syntax error/access violation error (42000) like the InstantClient does.
    }
    

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::HandleUpdateConnectionSettings(
    const DSIConnSettingRequestMap& in_connectionSettings,
    DSIConnSettingResponseMap& out_connectionSettings)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "UpdateConnectionSettings");
    //[ORCL-850] : removing declaration of unused variable var for sonar fix


    //Check the connection settings, if it contains LOCALE, update the connection locale and set isLocaleSet to true
    if (DSConnectionUtils::UpdateConnectionLocale(in_connectionSettings, GetWarningListener(), *m_log, m_locale))
    {
        m_isLocaleSet = true;
    }

#ifdef _MSC_VER
    // On windows, both TNS and Host setting exist in registry.
    // User can switch between them by setting "Use TNS Service Name" flag on DSN Dialog
    // If Use TNS flag is set, possibly load from registry, do not check conflicts.
    if (DSConnectionUtils::ReadBooleanSetting(
        USE_TNS_KEY,
        in_connectionSettings,
        m_settings.m_useTNS,
        DS_OPTIONAL_SETTING,
        *m_log) && m_settings.m_useTNS)
    {
        VerifyRequiredSetting(TNS_KEY, in_connectionSettings, out_connectionSettings);
    }
#else
    if (DSConnectionUtils::ReadUTF8StringSetting(
        TNS_KEY,
        in_connectionSettings,
        m_settings.m_TNS,
        DS_OPTIONAL_SETTING,
        *m_log))
    {
        m_settings.m_useTNS = true;
    }
#endif

    if (!m_settings.m_useTNS)
    {
        VerifyRequiredSetting(HOST_KEY, in_connectionSettings, out_connectionSettings);
        VerifyRequiredSetting(DS_PORT_KEY, in_connectionSettings, out_connectionSettings);
        VerifyRequiredSetting(SERVICE_KEY, in_connectionSettings, out_connectionSettings);
    }
    VerifyOptionalSetting(MEM_LIMIT_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(ENABLE_STMT_CACHE_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(STMT_CACHE_SIZE_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(USE_TCPS_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(USE_EXTERNAL_CREDENTIALS_KEY, in_connectionSettings, out_connectionSettings);
    
    VerifyOptionalSetting(AUTHENTICATOR, in_connectionSettings, out_connectionSettings);

    DSConnectionUtils::ReadBooleanSetting(
        USE_EXTERNAL_CREDENTIALS_KEY,
        in_connectionSettings,
        m_settings.m_useExternalCredentials,
        DS_OPTIONAL_SETTING,
        *m_log);

    if ((DSConnectionUtils::ReadUTF8StringSetting(
        AUTHENTICATOR,
        in_connectionSettings,
        m_settings.m_authenticator,
        DS_OPTIONAL_SETTING,
        *m_log)) && m_settings.m_authenticator == "OAuth")
    {
        VerifyRequiredSetting(TOKEN, in_connectionSettings, out_connectionSettings);
        m_settings.m_useExternalCredentials = true;
        VerifyRequiredSetting(USE_TCPS_KEY, in_connectionSettings, out_connectionSettings);
        VerifyRequiredSetting(SSL_SERVER_DN_MATCH, in_connectionSettings, out_connectionSettings);
    }
    else
    {
        VerifyOptionalSetting(USE_TCPS_KEY, in_connectionSettings, out_connectionSettings);
        if (!m_settings.m_useExternalCredentials)
        {
            VerifyRequiredSetting(UID_KEY, in_connectionSettings, out_connectionSettings);

            VerifyOptionalSetting(PWDE_KEY, in_connectionSettings, out_connectionSettings);
            if (!(DSConnectionUtils::ReadUTF8StringSetting(PWDE_KEY, in_connectionSettings, m_settings.m_password, DS_OPTIONAL_SETTING, *m_log)))
            {
                VerifyRequiredSetting(PWD_KEY, in_connectionSettings, out_connectionSettings);
            }
        }
    }

    VerifyOptionalSetting(ENABLE_TABLE_TYPE_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(CATALOG_DETAILS_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(AUTOMATIC_IPD_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(FORCE_SQL_WCHAR_SUPPORT, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(QUERY_TIMEOUT_KEY, in_connectionSettings, out_connectionSettings);

    VerifyOptionalSetting(USE_DYNAMIC_BIND_BUFFER_KEY, in_connectionSettings, out_connectionSettings);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::RegisterAutoCommitListener(IAutoCommitChangedListener* in_listener)
{
    m_autoCommitListeners.push_back(in_listener);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::UnregisterAutoCommitListener(IAutoCommitChangedListener* in_listener)
{
    m_autoCommitListeners.erase(
        std::remove(m_autoCommitListeners.begin(), m_autoCommitListeners.end(), in_listener),
        m_autoCommitListeners.end());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::HandleDoReset()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIConnection", "DoReset");

    SetConnectionPropertyValues();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::OnCancel()
{
    try
    {
        OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();
        sword errCode = OCIBreak(m_ociService, ociError);
        CHK_OCI_SUCCESS(ociError, errCode);
    }
    catch (...)
    {
        // Do nothing.
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_string OCIConnection::CreateConnectionString(
    const DSIConnSettingRequestMap& in_connectionSettings)
{
    simba_string connString;
    //[ORCL-850] : removing declaration of unused variable var for sonar fix
    connString.reserve(256);

    // Build the connection string.

    connString.append("(DESCRIPTION = (ADDRESS = (PROTOCOL = ");

    if (m_settings.m_useTcps)
    {
        connString.append("TCPS)(HOST = ");
    }

    else
    {
        connString.append("TCP)(HOST = ");
    }

    connString.append(m_settings.m_host);
    connString.append(")(PORT = ");
    connString.append(NumberConverter::ConvertUInt16ToString(m_settings.m_port));
    connString.append(")) (CONNECT_DATA = (SERVER = DEDICATED) (SERVICE_NAME = ");
    connString.append(m_settings.m_svc);
    connString.append("))");
    if (m_settings.m_ssl_server_dn_match)
    {
        connString.append("(security=(SSL_SERVER_DN_MATCH=TRUE)");
        if (!m_settings.m_ssl_server_cert_dn.empty())
        {
            connString.append("(SSL_SERVER_CERT_DN=");
            connString.append(m_settings.m_ssl_server_cert_dn);
            connString.append(")");
        }
        connString.append(")");
    }
    connString.append(")");

    return connString;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::SetConnectedPropertyValues(
    const DSIConnSettingRequestMap& in_connectionSettings)
{
    using namespace std;

    if (!m_settings.m_useExternalCredentials)
    {
        SetProperty(
            DSI_CONN_USER_NAME,
            AttributeData::MakeNewWStringAttributeData(
                m_settings.m_uid));
    }
    
    if (m_settings.m_useTNS)
    {
        SetProperty(
            DSI_CONN_SERVER_NAME,
            AttributeData::MakeNewWStringAttributeData(
                m_settings.m_TNS));
    }
    else
    {
        SetProperty(
            DSI_CONN_SERVER_NAME,
            AttributeData::MakeNewWStringAttributeData(
                m_settings.m_svc));
    }

    // Get the DBMS version.
    OraText buffer[256];
    OCIError* ociError = GetParentOciEnvironment()->GetOciErrorHandle();
    sword errCode = OCIServerVersion(m_ociService, ociError, buffer, 256, OCI_HTYPE_SVCCTX);
    CHK_OCI_SUCCESS(ociError, errCode);

    // Strip everything but the version.
    simba_string serverVersion(reinterpret_cast<simba_char*>(buffer));
    serverVersion.erase(0, serverVersion.find("Release ") + 8);
    serverVersion.erase(serverVersion.find(" - "));

    // Set object length based on DBMS version.
    // Object name size in oracle has been increased from 30 to 128 from 12.2.0.1.0 version.
    simba_uint16 objLength;
    if ((OracleODBCUtils::DBVersionCompare(serverVersion, ORACLE_DB_VERSION_12_2, m_log)) < 0)
    {
        objLength = 30;
    }
    else
    {
        objLength = 128;
    }
    SetProperty(DSI_CONN_MAX_COLUMN_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));
    SetProperty(DSI_CONN_MAX_CURSOR_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));
    SetProperty(DSI_CONN_MAX_IDENTIFIER_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));
    SetProperty(DSI_CONN_MAX_SCHEMA_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));
    SetProperty(DSI_CONN_MAX_TABLE_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));
    SetProperty(DSI_CONN_MAX_USER_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(objLength));

    // Remove all trailing version sections.
    while (4 < count_if(serverVersion.begin(), serverVersion.end(), bind1st(equal_to<simba_char>(), '.')))
    {
        serverVersion.erase(serverVersion.find_last_of('.'));
    }

    // The version should now be in the format of xx.x.x.x.x.
    simba_size_t firstIndex = serverVersion.find('.');
    simba_size_t secondIndex = serverVersion.find('.', firstIndex + 1);
    if (2 == (secondIndex - firstIndex))
    {
        // Insert another 0 so that the format is now xx.0x.x.x.x, if needed.
        serverVersion.insert(firstIndex + 1, "0");
        ++secondIndex;
    }

    firstIndex = secondIndex;
    secondIndex = serverVersion.find('.', firstIndex + 1);
    if (2 == (secondIndex - firstIndex))
    {
        // Insert another 0 so that the format is now xx.0x.0x.x.x, if needed.
        serverVersion.insert(firstIndex + 1, "0");
        ++secondIndex;
    }

    // Remove the remaining trailing ., so the format is now xx.0x.0xxx.
    serverVersion.erase(
        remove_if(serverVersion.begin() + 6, serverVersion.end(), bind1st(equal_to<simba_char>(), '.')),
        serverVersion.end());

    // Set the DBMS version.
    SetProperty(DSI_CONN_DBMS_VER, AttributeData::MakeNewWStringAttributeData(serverVersion));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnection::SetConnectionPropertyValues()
{
    DSIPropertyUtilities::SetStoredProcedureSupport(this, true);
    DSIPropertyUtilities::SetReadOnly(this, false);
    DSIPropertyUtilities::SetTransactionSupport(this, DSI_TC_DDL_COMMIT);

    SetProperty(DSI_CONN_ALTER_DOMAIN, AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_ALTER_TABLE,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_AT_ADD_COLUMN |
            DSI_AT_ADD_COLUMN_DEFAULT |
            DSI_AT_ADD_CONSTRAINT |
            DSI_AT_ADD_TABLE_CONSTRAINT |
            DSI_AT_DROP_TABLE_CONSTRAINT_CASCADE |
            DSI_AT_CONSTRAINT_NAME_DEFINITION |
            DSI_AT_CONSTRAINT_INITIALLY_DEFERRED |
            DSI_AT_CONSTRAINT_INITIALLY_IMMEDIATE |
            DSI_AT_CONSTRAINT_DEFERRABLE |
            DSI_AT_CONSTRAINT_NON_DEFERRABLE));
    SetProperty(DSI_CONN_CATALOG_LOCATION, AttributeData::MakeNewUInt16AttributeData(0));
    SetProperty(DSI_CONN_CATALOG_NAME, AttributeData::MakeNewWStringAttributeData(L"N"));
    SetProperty(DSI_CONN_CATALOG_NAME_SEPARATOR, AttributeData::MakeNewWStringAttributeData(""));
    SetProperty(DSI_CONN_CATALOG_TERM, AttributeData::MakeNewWStringAttributeData(L""));
    SetProperty(
        DSI_CONN_CATALOG_USAGE,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_CONCAT_NULL_BEHAVIOR,
        AttributeData::MakeNewUInt16AttributeData(DSI_CB_NON_NULL));
    SetProperty(
        DSI_CONN_CONVERT_FUNCTIONS,
        AttributeData::MakeNewUInt32AttributeData(DSI_FN_CVT_CONVERT));
    SetProperty(
        DSI_CONN_CREATE_SCHEMA,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CS_CREATE_SCHEMA |
            DSI_CS_AUTHORIZATION));
    SetProperty(
        DSI_CONN_CREATE_TABLE,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CT_CREATE_TABLE |
            DSI_CT_CONSTRAINT_INITIALLY_DEFERRED |
            DSI_CT_CONSTRAINT_INITIALLY_IMMEDIATE |
            DSI_CT_CONSTRAINT_DEFERRABLE |
            DSI_CT_CONSTRAINT_NAME_DEFINITION |
            DSI_CT_CONSTRAINT_NON_DEFERRABLE |
            DSI_CT_COLUMN_CONSTRAINT |
            DSI_CT_COLUMN_DEFAULT |
            DSI_CT_TABLE_CONSTRAINT));
    SetProperty(
        DSI_CONN_CREATE_VIEW,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CV_CREATE_VIEW |
            DSI_CV_CHECK_OPTION));
    SetProperty(
        DSI_CONN_CURSOR_COMMIT_BEHAVIOR,
        AttributeData::MakeNewUInt16AttributeData(DSI_CB_PRESERVE));
    SetProperty(
        DSI_CONN_CURSOR_ROLLBACK_BEHAVIOR,
        AttributeData::MakeNewUInt16AttributeData(DSI_CB_PRESERVE));
    SetProperty(
        DSI_CONN_CURSOR_SENSITIVITY,
        AttributeData::MakeNewUIntNativeAttributeData(DSI_INSENSITIVE));
    SetProperty(DSI_CONN_DATETIME_LITERALS, AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(DSI_CONN_DBMS_NAME, AttributeData::MakeNewWStringAttributeData("Oracle"));
    SetProperty(
        DSI_CONN_DEFAULT_TXN_ISOLATION,
        AttributeData::MakeNewUInt32AttributeData(DSI_TXN_READ_COMMITTED));
    SetProperty(DSI_CONN_DESCRIBE_PARAMETER, AttributeData::MakeNewWStringAttributeData("Y"));
    SetProperty(DSI_CONN_DROP_TABLE, AttributeData::MakeNewUInt32AttributeData(DSI_DT_DROP_TABLE));
    SetProperty(DSI_CONN_DROP_VIEW, AttributeData::MakeNewUInt32AttributeData(DSI_DV_DROP_VIEW));
    SetProperty(DSI_CONN_IDENTIFIER_CASE, AttributeData::MakeNewUInt16AttributeData(DSI_IC_UPPER));
    SetProperty(DSI_CONN_INDEX_KEYWORDS, AttributeData::MakeNewUInt32AttributeData(DSI_IK_ASC));
    SetProperty(
        DSI_CONN_INFO_SCHEMA_VIEWS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_ISV_COLUMN_PRIVILEGES |
            DSI_ISV_TABLE_PRIVILEGES));
    SetProperty(
        DSI_CONN_KEYWORDS,
        AttributeData::MakeNewWStringAttributeData("ACCESS,AUDIT,BLOB,BFILE,CLOB,NCLOB,CLUSTER,COMMENT,COMPRESS,EXCLUSIVE,FILE,IDENTIFIED,INCREMENT,INITIAL,LOCK,LONG,MAXEXTENTS,MINUS,MODE,MODIFY,NOAUDIT,NOCOMPRESS,NOWAIT,NUMBER,OFFLINE,ONLINE,PCTFREE,RAW,RENAME,RESOURCE,ROW,ROWID,ROWLABEL,ROWNUM,SHARE,START,SUCCESSFUL,SYNONYM,SYSDATE,TRIGGER,UID,VAL"));
    SetProperty(DSI_CONN_MAX_COLUMNS_IN_SELECT, AttributeData::MakeNewUInt16AttributeData(1000));
    SetProperty(DSI_CONN_MAX_COLUMNS_IN_TABLE, AttributeData::MakeNewUInt16AttributeData(1000));
    SetProperty(DSI_CONN_MAX_INDEX_SIZE, AttributeData::MakeNewUInt32AttributeData(123));
    SetProperty(DSI_CONN_MAX_PROCEDURE_NAME_LEN, AttributeData::MakeNewUInt16AttributeData(92));
    SetProperty(DSI_CONN_MULT_RESULT_SETS, AttributeData::MakeNewWStringAttributeData("Y"));
    SetProperty(
        DSI_CONN_NON_NULLABLE_COLUMNS,
        AttributeData::MakeNewUInt16AttributeData(DSI_NNC_NON_NULL));
    SetProperty(
        DSI_CONN_NUMERIC_FUNCTIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_FN_NUM_ABS |
            DSI_FN_NUM_CEILING |
            DSI_FN_NUM_COS |
            DSI_FN_NUM_EXP |
            DSI_FN_NUM_FLOOR |
            DSI_FN_NUM_LOG |
            DSI_FN_NUM_LOG10 |
            DSI_FN_NUM_MOD |
            DSI_FN_NUM_PI |
            DSI_FN_NUM_POWER |
            DSI_FN_NUM_SIGN |
            DSI_FN_NUM_SIN |
            DSI_FN_NUM_SQRT |
            DSI_FN_NUM_TAN |
            DSI_FN_NUM_TRUNCATE));
    SetProperty(
        DSI_CONN_OJ_CAPABILITIES,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_OJ_LEFT |
            DSI_OJ_RIGHT |
            DSI_OJ_NESTED |
            DSI_OJ_NOT_ORDERED |
            DSI_OJ_INNER |
            DSI_OJ_ALL_COMPARISON_OPS));
    SetProperty(DSI_CONN_PROCEDURE_TERM, AttributeData::MakeNewWStringAttributeData(L"Procedure"));
    SetProperty(DSI_CONN_ROW_UPDATES, AttributeData::MakeNewWStringAttributeData("Y"));
    SetProperty(DSI_CONN_SCHEMA_TERM, AttributeData::MakeNewWStringAttributeData(L"Owner"));
    SetProperty(DSI_CONN_SPECIAL_CHARACTERS, AttributeData::MakeNewWStringAttributeData("$#"));
    SetProperty(DSI_CONN_SQL92_DATETIME_FUNCTIONS, AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SQL92_PREDICATES,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_SP_EXISTS |
            DSI_SP_ISNOTNULL |
            DSI_SP_ISNULL |
            DSI_SP_COMPARISON |
            DSI_SP_BETWEEN |
            DSI_SP_IN |
            DSI_SP_LIKE));
    SetProperty(
        DSI_CONN_SQL92_RELATIONAL_JOIN_OPERATORS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SQL92_REVOKE,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SQL92_ROW_VALUE_CONSTRUCTOR,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SQL92_STRING_FUNCTIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SQL92_VALUE_EXPRESSIONS,
        AttributeData::MakeNewUInt32AttributeData(DSI_SVE_CASE));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_BIGINT_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_SMALLINT |
            DSI_CVT_INTEGER | 
            DSI_CVT_BIGINT |
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_BINARY_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_BIT_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE | 
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_CHAR_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE | 
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT | 
            DSI_CVT_DATE | 
            DSI_CVT_TIMESTAMP));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_GUID_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_DATE_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_VARCHAR |
            DSI_CVT_DATE | 
            DSI_CVT_TIMESTAMP));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_DECIMAL_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE | 
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR |  
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_DOUBLE_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_FLOAT_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_INTEGER_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_INTERVAL_YEAR_MONTH_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_INTERVAL_DAY_TIME_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_LONGVARBINARY_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_LONGVARCHAR_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_NUMERIC_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_REAL_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_SMALLINT_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR |
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_TIME_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_TIMESTAMP_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_VARCHAR |
            DSI_CVT_DATE | 
            DSI_CVT_TIMESTAMP));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_TINYINT_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData( 
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT |
            DSI_CVT_DOUBLE | 
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_VARBINARY_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_VARCHAR_CONVERSIONS, 
        AttributeData::MakeNewUInt32AttributeData(
            DSI_CVT_CHAR | 
            DSI_CVT_NUMERIC | 
            DSI_CVT_DECIMAL | 
            DSI_CVT_INTEGER | 
            DSI_CVT_SMALLINT | 
            DSI_CVT_DOUBLE |
            DSI_CVT_FLOAT | 
            DSI_CVT_REAL | 
            DSI_CVT_VARCHAR | 
            DSI_CVT_BIT | 
            DSI_CVT_TINYINT | 
            DSI_CVT_BIGINT | 
            DSI_CVT_DATE | 
            DSI_CVT_TIMESTAMP));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_WCHAR_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_WLONGVARCHAR_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_SUPPORTED_SQL_WVARCHAR_CONVERSIONS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_AUTO_IPD, 
        AttributeData::MakeNewUInt32AttributeData(SQL_TRUE));
    SetProperty(
        DSI_CONN_SYSTEM_FUNCTIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_FN_SYS_USERNAME |
            DSI_FN_SYS_IFNULL));
    SetProperty(DSI_CONN_TABLE_TERM, AttributeData::MakeNewWStringAttributeData("Table"));
    SetProperty(
        DSI_CONN_TIMEDATE_ADD_INTERVALS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_TIMEDATE_DIFF_INTERVALS,
        AttributeData::MakeNewUInt32AttributeData(0));
    SetProperty(
        DSI_CONN_TIMEDATE_FUNCTIONS,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_FN_TD_NOW |
            DSI_FN_TD_CURDATE | 
            DSI_FN_TD_CURTIME | 
            DSI_FN_TD_DAYNAME | 
            DSI_FN_TD_DAYOFMONTH |
            DSI_FN_TD_DAYOFWEEK | 
            DSI_FN_TD_DAYOFYEAR |
            DSI_FN_TD_MONTH | 
            DSI_FN_TD_QUARTER |
            DSI_FN_TD_WEEK | 
            DSI_FN_TD_YEAR |
            DSI_FN_TD_HOUR |
            DSI_FN_TD_MINUTE | 
            DSI_FN_TD_SECOND |
            DSI_FN_TD_MONTHNAME));
    SetProperty(
        DSI_CONN_TXN_ISOLATION_OPTION,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_TXN_READ_COMMITTED |
            DSI_TXN_SERIALIZABLE));
    SetProperty(
        DSI_CONN_APP_CHAR_ENCODING,
        AttributeData::MakeNewInt16AttributeData(ENC_UTF8));
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
std::vector<simba_wstring>::const_iterator OCIConnection::NegotiateDSIIVersion(
    const simba_wstring& in_serverDSIIVersion,
    const std::vector<simba_wstring>& in_clientSupportedVersions,
    bool in_clientHasPlugins,
    simba_wstring& out_dsiiConfig)
{
    return std::find(in_clientSupportedVersions.begin(), in_clientSupportedVersions.end(), "1.0");
}

