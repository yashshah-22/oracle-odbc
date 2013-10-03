// =================================================================================================
///  @file OCIConnectionDialog.h
///
///  DSIConnection Dialog implementation.
///
///  Copyright (C) 2009-2011 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCICONNECTIONDIALOG_H_
#define _SIMBA_ORACLEOCI_OCICONNECTIONDIALOG_H_

#include "OracleOCI.h"
#include "OCIConnection.h"

namespace Simba
{
namespace OracleOCI
{
    // Identifier used to store and retrieve the input connection map.
    #define OCI_CONN_PROP L"InputMap"

    /// @brief Get the setting request map from the dialog.
    ///
    /// @param in_handle    The dialog handle.
    #define GET_CONF(in_handle)                                                                    \
        reinterpret_cast<Simba::DSI::DSIConnSettingRequestMap*> (GetProp((in_handle), OCI_CONN_PROP));

    /// @brief Class encapsulating the functions to operate the connection dialog.
    class OCIConnectionDialog
    {
    // Public Static ===============================================================================
    public:
        /// @brief Displays a dialog box that prompts the user for settings for this connection.
        ///
        /// The return value for this method indicates if the user completed the process by 
        /// clicking OK on the dialog box (return true), or if the user aborts the process by 
        /// clicking CANCEL on the dialog box (return false).
        /// 
        /// @param io_connectionSettings    The connection settings map updated with settings that
        ///                                 are still needed and were not supplied.
        /// @param in_parentWindow          Handle to the parent window to which this dialog
        ///                                 belongs.
        /// @param in_isRequired            Flag indicating if only required settings are enabled.
        /// 
        /// @return True if the user clicks OK on the dialog box; false if the user clicks CANCEL.
        static bool Prompt(
            Simba::DSI::DSIConnSettingRequestMap& io_connectionSettings,
            HWND in_parentWindow,
            bool in_isRequired);

    // Private Static ==============================================================================
    private:
        /// @brief The DialogProc function is an application-defined callback function used
        /// with the DialogBox/DialogBoxParam families of functions. 
        ///
        /// It processes messages sent to a modal or modeless dialog box. 
        ///
        /// @param in_hDlg                  The window handle of the dialog.
        /// @param in_message               Used to control the window action.
        /// @param in_wParam                Specifies the type of action the user performed.
        /// @param in_lParam                Specifies additional message-specific information.
        /// 
        /// @return TRUE if it processed the message; FALSE if it did not.
        static INT_PTR __stdcall PromptFunctionRequired(
            HWND in_hDlg,
            UINT in_message,
            WPARAM in_wParam,
            LPARAM in_lParam);

        /// @brief The DialogProc function is an application-defined callback function used
        /// with the DialogBox/DialogBoxParam families of functions. 
        ///
        /// It processes messages sent to a modal or modeless dialog box. 
        ///
        /// @param in_hDlg                  The window handle of the dialog.
        /// @param in_message               Used to control the window action.
        /// @param in_wParam                Specifies the type of action the user performed.
        /// @param in_lParam                Specifies additional message-specific information.
        /// 
        /// @return TRUE if it processed the message; FALSE if it did not.
        static INT_PTR __stdcall PromptFunctionOptional(
            HWND in_hDlg,
            UINT in_message,
            WPARAM in_wParam,
            LPARAM in_lParam);

        /// @brief Checks if the OK button should be enabled and sets it to the correct state.
        ///
        /// @param in_hWndDlg               The window handle of the dialog.
        static void CheckEnableOk(HWND in_hWndDlg);

        /// @brief Handle the commands sent to the dialog.
        ///
        /// @param in_hWndDlg               The window handle of the dialog.
        /// @param in_wParam                Specifies additional message-specific information.
        ///
        /// @return TRUE if the message processed; FALSE otherwise.
        static BOOL CommandHandler(HWND in_hWndDlg, WPARAM in_wParam);

        /// @brief Action taken when the user clicks on the Cancel button.
        ///
        /// @param in_dialogHandle          The window handle of the dialog.
        static void DoCancelAction(HWND in_dialogHandle);

        /// @brief Action taken when the user clicks on the OK button.
        ///
        /// @param in_dialogHandle          The window handle of the dialog.
        static void DoOkAction(HWND in_dialogHandle);

        /// @brief Initialize all of the components of the dialog.
        ///
        /// Sets the required information, if available in the connection string, to read-only.
        /// Requests the required information that is not available in the connection string.
        ///
        /// @param in_hWndDlg               The window handle of the dialog.
        /// @param in_lParam                Specifies additional message-specific information.
        /// @param in_disableOptional       True to disable optional fields; false otherwise.
        ///
        /// @return TRUE if focus wasn't changed; FALSE otherwise.
        static BOOL Initialize(HWND in_hWndDlg, LPARAM in_lParam, bool in_disableOptional);

        /// @brief Initializes all of the static text of the dialog.
        ///
        /// @param in_dialogHandle          The window handle of the dialog.
        static void InitializeText(HWND in_dialogHandle);
    };
}
}

#endif
