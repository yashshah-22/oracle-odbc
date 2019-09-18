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
#include "DSDSNConfiguration.h" // For DSIConnSettingRequestMap

namespace Simba
{
namespace OracleOCI
{
    /// @brief OCIDSNConfiguration class encapsulates the logic of DSN entry creation and
    /// modification.
    class OCIDSNConfiguration : public Simba::DriverSupport::DSDSNConfiguration
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_driverDescription         Driver description. 
        ///                                     This is the entry of the driver in
        ///                                     'ODBCINST/ODBC Drivers'.
        /// @param in_logger                    The logger to use for this object. (NOT OWN)
        /// @param in_configType                The way the configuration will be used.
        /// @param in_enableOptionalSettings    Indicates if optional settings should be enabled.
        OCIDSNConfiguration(
            const simba_wstring& in_driverDescription,
            ILogger* in_logger,
            Simba::DriverSupport::ConfigType in_configType,
            bool in_enableOptionalSettings = true);

        /// @brief Destructor.
        ~OCIDSNConfiguration() {}

        /// @brief Indicate if the drop-downs have been set or not.
        ///
        /// @param in_combo				   Combo box index.
        /// @param in_isDropDownsSet       True if the dropdowns have been set; false otherwise.
        void DropdownSet(const simba_wstring& in_combo, bool in_isDropDownSet)
        {
            m_isDropDownSet[in_combo] = in_isDropDownSet;
        }

        /// @brief Retrieves any Driver specific properties as a vector of ConfigurationPairs,
        ///        where each pair represents the key for the property and its default value (empty
        ///        string if there is none).
        ///
        /// @return The vector of Driver specific keys with their default values.
        virtual std::vector<Simba::DriverSupport::ConfigurationPair> GetDefaultDriverProperties();

        /// @brief Clears the attribute if it's present in the map.
        ///
        /// @param in_attributeKey          The attribute to clear.
        void ClearAttribute(const simba_wstring& in_attributeKey);

        /// @brief Get a specfic attribute from the DSDSNConfiguration's config map.
        ///
        /// @param in_attributeKey			The attribute key to get the value for
        /// @return The value for the attribute key stored in the map or null
        const simba_wstring& GetAttribute(const simba_wstring& in_attributeKey) const;

        /// @brief Set an attribute in the DSDSN's configuration map.
        ///
        /// @Param in_attributeKey			The attributeKey.
        /// @Param in_attributeValue		The value to set against the attribute key NOT OWN
        void SetAttribute(
            const simba_wstring& in_attributeKey,
            const simba_wstring& in_attributeValue);

        /// @brief Clears all attributes in the DSDSN's configuration map.
        ///
        void ClearMap();

        /// @brief Set an attribute from a checkbox in the DSDSN's configuration map.
        ///
        /// @Param in_attributeKey			The attributeKey.
        /// @Param in_attributeValue		The value to set against the attribute key NOT OWN
        void SetAttributeCheckbox(
            const simba_wstring& in_attributeKey,
            bool in_attributeValue);

        /// @brief Determine if a particular dialog drop-down has been set.
        ///
        /// @param in_combo					Combo box index.
        /// @return True if set; false otherwise.
        bool HasSetDropdown(const simba_wstring& in_combo)
        {
            return m_isDropDownSet[in_combo];
        }

        /// @brief Returns true if the configuration mode is User DSN only, false otherwise.
        ///
        /// @return True if the configuration mode is User DSN only, false otherwise.
        bool IsUserDSN() const
        {
            return m_isUserDSN;
        }

        /// @brief Retrieve the connection string generated the current configuration stored in the
        ///        map
        /// 
        /// @return  The connection string generated from the map containing the settings variables
        simba_wstring GetConnectionString() const;

        /// @brief Updates the configuration map with the new settings from the configuration dialog
        void UpdateConfigurationMap();

        // Private =====================================================================================
    private:
        // Flag indicating if the drop-downs have been set.
        std::map<simba_wstring, bool>  m_isDropDownSet;

        // True if the configuration mode is USER, false if SYSTEM or BOTH.
        bool m_isUserDSN;

        // Configuration map that stores the new settings from the configuration dialog
        DriverSupport::ConfigurationMap m_updatedConfigMap;
    };
}
}

#endif
