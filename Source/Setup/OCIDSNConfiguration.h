//==================================================================================================
///  @file OCIDSNConfiguration.h
///
///  Definition of the class OCIDSNConfiguration.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIDSNCONFIGURATION_H_
#define _SIMBA_ORACLEOCI_OCIDSNCONFIGURATION_H_

#include "OracleOCI.h"
#include "IConnection.h" // For DSIConnSettingRequestMap

namespace Simba
{
namespace OracleOCI
{
    static const simba_wstring s_emptyVal(L"");
    enum ConfigType
    {
        CT_NEW_DSN,
        CT_EXISTING_DSN,
        CT_CONNECTION
    };

    // Configuration Map
    typedef std::map<
        simba_wstring, 
        simba_wstring, 
        simba_wstring::CaseInsensitiveComparator> ConfigurationMap;

    /// @brief OCIDSNConfiguration class encapsulates the logic of DSN entry creation and
    /// modification.
    class OCIDSNConfiguration
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor. 
        ///
        /// @param in_driverDescription     Driver description. This is the entry of the driver in 
        ///                                 'ODBCINST/ODBC Drivers'. 
        /// @param in_logger                The logger to use for this object. (NOT OWN)
        OCIDSNConfiguration(const simba_wstring& in_driverDescription, ILogger* in_logger);

        /// @brief Destructor.
        ~OCIDSNConfiguration() {}

        /// @brief Get if the configuration is a new DSN, modifying an existing DSN, or a connection.
        ///
        /// @return The configuration type.
        ConfigType GetConfigType() const;

        /// @brief Gets the description of the DSN entry.
        /// 
        /// @return The DSN description.
        const simba_wstring& GetDescription() const;

        /// @brief Get the Driver name.
        ///
        /// @return The configured Driver name.
        const simba_wstring& GetDriver() const;

        /// @brief Gets the name of the DSN entry.
        /// 
        /// @return The DSN name.
        const simba_wstring& GetDSN() const;

        /// @brief Gets the Host of the DSN entry.
        ///
        /// @return The Host value.
        const simba_wstring& GetHost() const;

        /// @brief Get the logger for the configuration object.
        ///
        /// @return The logger object. (NOT OWN)
        ILogger* GetLog()
        {
            return m_logger;
        }

        /// @brief Gets the logging level of the driver.
        ///
        /// @return The logging level.
        const simba_wstring& GetLogLevel() const;

        /// @brief Gets the maximum number of log files to use in rotation.
        ///
        /// @return The maximum number of log files to use in rotation.
        const simba_wstring& GetLogMaxNum() const;

        /// @brief Gets the maximum size in MB of log files for rotation.
        ///
        /// @return The maximum size in MB of log files for rotation.
        const simba_wstring& GetLogMaxSize() const;

        /// @brief Gets the logging namespace of the driver.
        ///
        /// @return The logging namespace.
        const simba_wstring& GetLogNamespace() const;

        /// @brief Gets the logging path of the driver.
        ///
        /// @return The logging path.
        const simba_wstring& GetLogPath() const;

        /// @brief Gets the Password of the DSN entry.
        ///
        /// @return The Password value.
        const simba_wstring& GetPassword() const;

        /// @brief Gets the Port of the DSN entry.
        ///
        /// @return The Port value.
        const simba_wstring& GetPort() const;

        /// @brief Gets the service name of the DSN entry.
        ///
        /// @return The service name value.
        const simba_wstring& GetServiceName() const;

        /// @brief Gets the User of the DSN entry.
        ///
        /// @return The User value.
        const simba_wstring& GetUser() const;

        /// @brief Gets the TNS name of the DSN entry.
        ///
        /// @return The TNS name.
        const simba_wstring& GetTNS() const;

        /// @brief Gets the use TNS flag of the DSN entry.
        ///
        /// @return The use TNS flag.
        bool GetUseTNS() const;

        /// @brief Gets the Enable Table Types flag of the DSN entry.
        ///
        /// @return The Enable Table Types flag.
        bool GetEnableTableTypes() const;

        /// @brief Gets the Enable User Filteration flag of the DSN entry.
        ///
        /// @return The Enable User Filteration flag.
        bool GetEnableUserFilteration() const;

        /// @brief Gets the Disable Default Auto IPD flag of the DSN entry.
        ///
        /// @return The Disable Default Auto IPD flag.
        bool GetDisableDefaultAutoIPD() const;

        /// @brief Gets the EnableStmtCache Types flag of the DSN entry.
        ///
        /// @return The Enable Table Types flag.
        bool GetEnableStmtCache() const;

        /// @brief Gets the Statement cache size from the DSN entry.
        ///
        /// @return The Enable Table Types flag.
        const simba_wstring& GetStmtCacheSize() const;

        /// @brief Gets the Fetch Buffer size (MEMLIM)size from the DSN entry.
        ///
        /// @return the Fetch Buffer size.
        const simba_wstring& GetMemlim() const;

        /// @brief Gets the UseExternalCredentials flag of the DSN enrty.
        ///
        /// @return the UseExternalCredentials flag.
        bool GetUseExternalCredentials() const;

        /// @brief Gets the UseTcps flag of the DSN enrty.
        ///
        /// @return the UseTcps flag.
        bool GetUseTcps() const;

        /// @brief Loads the DSN entry specified by the arguments from the registry
        ///
        /// @param in_attributeString       List of attributes in the form of keyword-value pairs.
        ///                                 The list is passed into ConfigDSN. NOTE that the DSN
        ///                                 value is always expected to be in the list.
        void Load(const simba_wstring& in_attributeString);

        /// @brief Load the connection into the configuration.
        ///
        /// @param in_connectionSettings    The settings to load.
        void LoadConnectionSettings(
            const Simba::DSI::DSIConnSettingRequestMap& in_connectionSettings);

        /// @brief Loads the DSN defaults into the configuration object.
        void LoadDefaults();

        /// @brief Retrieve the configuration and load it into the settings.
        ///
        /// @param out_connectionSettings   The settings to load from the configuration.
        void RetrieveConnectionSettings(
            Simba::DSI::DSIConnSettingRequestMap& out_connectionSettings);

        /// @brief Saves the DSN entry into the registry.
        void Save();

        /// @brief Sets the name of the DSN entry.
        ///
        /// @param in_dsn                   New DSN name.
        void SetDSN(const simba_wstring& in_dsn);

        /// @brief Sets the description of the DSN entry being created/edited.
        ///
        /// @param in_description           New DESCRIPTION value.
        void SetDescription(const simba_wstring& in_description);

        /// @brief Sets the Host of the DSN entry.
        ///
        /// @param in_host                  New Host value.
        void SetHost(const simba_wstring& in_host);

        /// @brief Sets the logging level of the driver
        ///
        /// @param in_level                 New logging level value.
        void SetLogLevel(const simba_wstring& in_level);

        /// @brief Sets the maximum number of log files to use in rotation.
        ///
        /// @param in_maxNum                The maximum number of log files to use in rotation.
        void SetLogMaxNum(const simba_wstring& in_maxNum);

        /// @brief Sets the maximum size in MB of log files for rotation.
        ///
        /// @param in_maxSize               The maximum size in MB of log files for rotation.
        void SetLogMaxSize(const simba_wstring& in_maxSize);

        /// @brief Sets the logging namespace of the driver
        ///
        /// @param in_namespace             New logging namespace value.
        void SetLogNamespace(const simba_wstring& in_namespace);

        /// @brief Sets the logging path of the driver
        ///
        /// @param in_path                  New logging path value.
        void SetLogPath(const simba_wstring& in_path);

        /// @brief Sets the Password of the DSN entry.
        ///
        /// @param in_password              New Password value.
        void SetPassword(const simba_wstring& in_password);

        /// @brief Sets the Port of the DSN entry.
        ///
        /// @param in_port                  New Port value.
        void SetPort(const simba_wstring& in_port);

        /// @brief Sets the service name of the DSN entry.
        ///
        /// @param in_serviceName           New service name value.
        void SetServiceName(const simba_wstring& in_serviceName);

        /// @brief Sets the User of the DSN entry.
        ///
        /// @param in_user                  New User value.
        void SetUser(const simba_wstring& in_user);

        /// @brief Sets the TNS name of the DSN entry.
        ///
        /// @param in_tns                  New TNS name value.
        void SetTNS(const simba_wstring& in_tns);

        /// @brief Sets the use TNS flag of the DSN entry.
        ///
        /// @param in_usetns                  the flag of use TNS
        void SetUseTNS(bool in_usetns);

        /// @brief Sets the Enable Table Types flag of the DSN entry.
        ///
        /// @param in_enableTableTypes        the flag of Enable Table Types.
        void SetEnableTableTypes(bool in_enableTableTypes);

        /// @brief Sets the Enable User Filteration flag of the DSN entry.
        ///
        /// @param in_enableUserFilteration        the flag of Enable User Filteration.
        void SetEnableUserFilteration(bool in_enableUserFilteration);

        /// @brief Sets the Disable Default Auto IPD flag of the DSN entry.
        ///
        /// @param in_disableDefaultAutoIPD        the flag of Disable Default Auto IPD.
        void SetDisableDefaultAutoIPD(const bool in_disableDefaultAutoIPD);

        /// @brief Sets the EnableStmtCaching flag of the DSN entry.
        ///
        /// @param in_EnableStmtCaching        the flag of Enable Table Types.
        void SetEnableStmtCaching(bool in_EnableStmtCaching);

        /// @brief Sets the size of the statement cache from the DSN entry.
        ///
        /// @param in_stmtCacheSize        the size of the statement cache.
        void SetStmtCacheSize(simba_wstring& in_stmtCacheSize);

        /// @brief Sets the size of the Fetch Buffer (MEMLIM) from the DSN entry.
        ///
        /// @param in_memlim        the max size of the fetch buffer.
        void SetMemlim(simba_wstring& in_memlim);

        /// @brief Sets the UseExternalCredentials flag of the DSN entry.
        ///
        /// @param in_useExternalCredentials        The flag of to determine if ExternalCredentials
        ///                                         are to be used for authentication
        void SetUseExternalCredentials(bool in_useExternalCredentials);

        /// @brief Sets the EnableStmtCaching flag of the DSN entry.
        ///
        /// @param in_EnableStmtCaching        the used to set the protocol to TCP/TCPS.
        void SetUseTcps(bool in_tcps);
    // Private =====================================================================================
    private:
        /// @brief Load the logging properties for the driver.
        void LoadLoggingProperties();

        /// @brief Parses attribute list in order to find the value of the DSN attribute.
        ///
        /// @param in_attributeString       List of attributes in the form of keyword-value pairs.
        void ParseDSNAttribute(const simba_wstring& in_attributeString);

        // The collection of configuration settings.
        ConfigurationMap m_configuration;

        // The name of the driver being configured. Note that this is not the path, it is the
        // name of the driver.
        simba_wstring m_driver;

        // The logger to use for this configuration object. (NOT OWN)
        ILogger* m_logger;

        // Enum specifying the type of configuration.
        ConfigType m_configType;
    };
}
}

#endif
