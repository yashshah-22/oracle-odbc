//==================================================================================================
///  @file OCIMainDialog.h
///
///  Definition of the class OCIMainDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIMAINDIALOG_H_
#define _SIMBA_ORACLEOCI_OCIMAINDIALOG_H_

#include "OCIDSNConfiguration.h"
#include "DSBaseDialog.h"
#include "DSProductHelper.h"

namespace Simba
{
namespace OracleOCI
{

    /// @brief This class encapsulates the functionality of the DSN configuration dialog.
    class OCIMainDialog : public Simba::DriverSupport::DSBaseDialog
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCIMainDialog() {}

        /// @brief Pops up the dialog. 
        /// 
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        /// @param in_configSettings    The settings modified by the dialog.
        ///
        /// @return Returns true if the user OKed the dialog; false, if they cancelled it.
        static bool Show(
            HWND in_parentWindow, 
            OCIDSNConfiguration& in_configSettings);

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

        /// @brief This function is passed to the Win32 dialog functions as a callback for Tab pages,
        /// and will call out CheckEnableButtons() when required field changed.
        ///
        /// @param hwndPage             The window handle of the Tab page.
        /// @param message              Used to control the window action.
        /// @param wParam               Specifies the type of action the user performed.
        /// @param lParam               Specifies additional message-specific information.
        static INT_PTR ActionProc_Pages(
            HWND hwndPage,
            UINT message,
            WPARAM wParam,
            LPARAM lParam);

        /// @brief The initialize function to set the pair of the window handle of the dialog and
        /// the resource ID used to create the dialog
        /// @param in_hwnd              The window handle.
        /// @param in_ResID             The resource ID.
        static void AddHwndResidPair(HWND in_hwnd, UINT in_ResID);

        /// @brief Clear all the window handles in the vector
        static void ClearHwndResidPair();

        /// @brief Enable or disable the buttons based on the contents of the edit controls.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void CheckEnableButtons(HWND in_dialogHandle);

        /// @brief Enable or disable the edit fields based on the use TNS.
        ///
        static void CheckEnableFieldsTns();

        /// @brief Enable or disable the PWD and UID fields based on the use External Credentails.
        ///
        static void CheckExternalCredentials();

        /// @brief Enable or disable the statment cache size fields based on the Enable Statment Caching.
        ///
        static void CheckStmtCaching(HWND in_dialogHandle);

        /// @brief Action taken when users click on the cancel button.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void DoCancelAction(HWND in_dialogHandle);

        /// @brief Show the Logging dialog.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void DoLoggingDialogAction(HWND in_dialogHandle);

        /// @brief Action taken when users click on the ok button.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void DoOkAction(HWND in_dialogHandle);

        /// @brief Test the connection represented by the dialog.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void DoTestAction(HWND in_dialogHandle);

        /// @brief Initialize all of the components of the dialog.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        /// @param in_lParam            Specifies additional message-specific information.
        static void Initialize(HWND in_dialogHandle, LPARAM in_lParam);

        /// @brief Initializes all of the static text of the dialog.
        ///
        /// @param in_dialogHandle      The window handle of the dialog.
        /// @param in_isConnDialog      Flag indicating if this should load as a connection dialog.
        static void InitializeText(HWND in_dialogHandle, bool in_isConnDialog);

        /// @brief Save the dialog settings into the configuration.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        static void SaveSettings(HWND in_dialogHandle);

        /// @brief Load the settings from the current configuration into the dialog.
        ///
        /// @param in_dialogHandle      The window handle of the dialog.
        static void LoadSettings(HWND in_dialogHandle);

        /// @brief Helper method for get window handle from resource ID.
        /// @param in_resID      The resource ID.
        static HWND GetHwndFromResID(UINT in_resID);

        /// @brief Helper method for setting value to a dialog.
        ///
        /// @param in_dialogHandle      The handle to the dialog that created in_dialog.
        /// @param in_keyValue          The Key value for the checkbox
        /// @param in_value				The fill value for the checkbox
        static void SetValueToCheckBox(HWND in_dialogHandle, const int& in_keyValue, simba_wstring in_value);
    };
}
}

#endif
