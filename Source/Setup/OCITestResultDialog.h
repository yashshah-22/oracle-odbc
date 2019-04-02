//==================================================================================================
///  @file OCITestResultDialog.h
///
///  Definition of the class OCITestResultDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCITESTRESULTDIALOG_H_
#define _SIMBA_ORACLEOCI_OCITESTRESULTDIALOG_H_

#include "OCIBaseDialog.h"
#include "DSProductHelper.h"

namespace Simba
{
namespace Support
{
    class ILogger;
}
}

namespace Simba
{
namespace OracleOCI
{
    typedef struct _TestSettings
    {
        // The logger to use for the test dialog. (NOT OWN)
        ILogger* m_log;

        // The host to test.
        simba_wstring m_host;

        // The port to test.
        simba_wstring m_port;

        // The user to test.
        simba_wstring m_user;

        // The password to test.
        simba_wstring m_password;

        // The service name to test.
        simba_wstring m_serviceName;

        // The TNS name to test.
        simba_wstring m_tnsName;

        // The statement cache size.
        simba_wstring m_statementCacheSize;

        // The statement cache size.
        simba_wstring m_memlim;

        // The enable statement caching flag. 
        bool m_enableStatementCaching;

        // The using TNS flag to test.
        bool m_useTNS;

        // The using ExternalCredentials flag to test.
        bool m_useExternalCredentials;

        // The using useTcps flag to test.
        bool m_useTcps;
        
        // The disableAutoIPD flag to test.
        bool m_disableAutoIPD;

        /// @brief Generate a connection string from the settings.
        ///
        /// @return The generated connection string.
        simba_wstring GenerateConnectionString() const
        {
            static const simba_wstring EQUALS("=");
            static const simba_wstring SEMICOLON(";");

            simba_wstring connStr = "DRIVER=";

            connStr += OCIBaseDialog::EscapeRBraceAndWrapInBraces(Simba::DriverSupport::DSProductHelper::GetDriverName()) + SEMICOLON;

            if (m_useExternalCredentials)
            {
                connStr += USE_EXTERNAL_CREDENTIALS_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("true") + SEMICOLON;
            }
            else
            {
                connStr += UID_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_user) + SEMICOLON;
                connStr += PWD_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_password) + SEMICOLON;
                connStr += USE_EXTERNAL_CREDENTIALS_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("false") + SEMICOLON;
            }

            if (m_useTNS)
            {
                connStr += TNS_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_tnsName) + SEMICOLON;
                connStr += USE_TNS_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("true") + SEMICOLON;
            }
            else
            {
                connStr += HOST_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_host) + SEMICOLON;
                connStr += DS_PORT_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_port) + SEMICOLON;
                connStr += SERVICE_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_serviceName) + SEMICOLON;
            }

            if (m_useTcps)
            {
                connStr += USE_TCPS_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("true") + SEMICOLON;
            }

            if (m_enableStatementCaching)
            {
                connStr += STMT_CACHE_SIZE_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_statementCacheSize) + SEMICOLON;
                connStr += MEM_LIMIT_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces(m_memlim) + SEMICOLON;
                connStr += ENABLE_STMT_CACHE_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("true") + SEMICOLON;
            }
            else
            {
                connStr += ENABLE_STMT_CACHE_KEY + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("false") + SEMICOLON;
            }

            if (m_disableAutoIPD)
            {
                connStr += DISABLE_DEFAULT_AUTO_IPD + EQUALS + OCIBaseDialog::EscapeRBraceAndWrapInBraces("true") + SEMICOLON;
            }
            
            return connStr;
        }
    } TestSettings;

    /// @brief This class encapsulates the functionality of the test results dialog.
    class OCITestResultDialog : public OCIBaseDialog
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCITestResultDialog() {}

        /// @brief Pops up the dialog. 
        /// 
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        /// @param in_settings          The settings for the connection to use.
        ///
        /// @return Returns true if the user OKed the dialog; false, if they cancelled it.
        static bool Show(HWND in_parentWindow, TestSettings& in_settings);

    // Private =====================================================================================
    private:
        /// @brief This function is passed to the Win32 dialog functions as a callback, and will 
        /// call out to the appropriate Do*Action functions.
        ///
        /// @param hwndDlg              The window handle of the dialog.
        /// @param message              Used to control the window action.
        /// @param wParam               Specifies the type of action the user performed.
        /// @param lParam               Specifies additional message-specific information.
        static INT_PTR ActionProc(
            HWND hwndDlg,
            UINT message,
            WPARAM wParam,
            LPARAM lParam);

        /// @brief Action taken when users click on the ok button.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void DoOkAction(HWND in_dialogHandle);

        /// @brief Initialize all of the components of the dialog.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        /// @param in_lParam            Specifies additional message-specific information.
        static void Initialize(HWND in_dialogHandle, LPARAM in_lParam);

        /// @brief Initializes all of the static text of the dialog.
        ///
        /// @param in_dialogHandle      The window handle of the dialog.
        static void InitializeText(HWND in_dialogHandle);
    };
}
}

#endif
