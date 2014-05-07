// =================================================================================================
///  @file MainDialog_Windows.cpp
///
///  Implementation of the Class MainDialog
///
///  Copyright (C) 2009-2011 Simba Technologies Incorporated
// =================================================================================================

#include "MainDialog.h"

#include "ConfigSettings.h"
#include "ConfigDialogException.h"
#include "ConfigMessageSource.h"
#include "AutoArrayPtr.h"
#include "OracleODBCUtils.h"
#include "resource.h"

#include <ShlObj.h>
#include <odbcinst.h>

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;

namespace
{
// Static Map Initializers =========================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
// @brief Construct a map that maps } character to }} escape sequence.
//
// @return The map.
////////////////////////////////////////////////////////////////////////////////////////////////////
std::map<simba_char, simba_string> CreateRBraceToEscapeSequenceMap()
{
    std::map<simba_char, simba_string> charMap;
    charMap['}'] = "}}";
    return charMap;
}

// Internal variables ==============================================================================
// Maps } character to }} escape sequence.
const std::map<simba_char, simba_string> RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP = 
    CreateRBraceToEscapeSequenceMap();
// Points to the end of RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP.
const std::map<simba_char, simba_string>::const_iterator RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP_END = 
    RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP.end();

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
// @brief Replace } characters in the specified string with the escape sequence }} then enclose the
// escaped string with {}.
//
// @param in_str                            The string to escape then enclose with braces.
//
// @return The escaped string enclosed with braces.
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring EscapeRBraceThenEncloseWithBraces(const simba_wstring& in_str)
{
    simba_string resultStr;

    if (0 != in_str.GetLength())
    {
        const simba_string utf8Str = in_str.GetAsUTF8();
        OracleODBCUtils::EscapeCharactersInString(
            RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP, 
            RBRACE_CHAR_TO_ESCAPE_SEQUENCE_MAP_END, 
            &utf8Str[0], 
            utf8Str.size(), 
            resultStr);
    }

    resultStr = "{" + resultStr + "}";
    return simba_wstring(
        reinterpret_cast<const simba_byte*>(
            &resultStr[0]), 
        resultStr.size(), 
        OCI_CHAR_ENCODING);
}
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
MainDialog::MainDialog()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR MainDialog::ActionProc(
    HWND hwndDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    // This static variable might be disturbing to you.
    // However, the lParam (used to pass the dialog context) is only available during the 
    // WM_INITDIALOG message.
    // All other messages (WM_COMMAND, WM_DESTROY, etc.) do not have access to this.
    // Therefore, we will preserve a static pointer accessible only within this procedure, to 
    // permit access to the context during subsequent messaging from the dialog box.
    // See Programming Windows 5th Edition pg 509
    static ConfigSettings* configSettings = NULL;

    INT_PTR returnValue = static_cast<INT_PTR> (true);    

    // Switch through the different messages that can be sent to the dialog by Windows and take the
    // appropriate action.
    switch (message) 
    { 
        case WM_INITDIALOG:
        {
            configSettings = reinterpret_cast<ConfigSettings*>(lParam);
            MainDialog::Initialize(hwndDlg, configSettings);
            break;
        }

        case WM_COMMAND:
        {
            // The user has done some action on the dialog box.
            WORD controlIdentifier = LOWORD(wParam);
            WORD controlNotification = HIWORD(wParam);
            
            switch (controlIdentifier)
            {
                case IDOK:
                {
                    // OK button pressed.
                    DoOkAction(hwndDlg, configSettings);
                    break;
                }

                case IDCANCEL:
                {
                    // Cancel button pressed.
                    DoCancelAction(hwndDlg);
                    break;
                }

                case IDC_EDIT_DSN:
                case IDC_EDIT_PORT:
                case IDC_EDIT_IP:
                case IDC_EDIT_SVC:
                {
                    // Only changes to required fields will be checked for disabling/enabling of 
                    // OK button.
                    if (EN_CHANGE == controlNotification)
                    {
                        // Enable/Disable the OK button if required fields are filled/empty.
                        CheckEnableOK(hwndDlg);
                    }

                    break;
                }

                case IDC_BUTTON_TEST:
                {
                    DoTestAction(hwndDlg, configSettings);
                    break;
                }

                default:
                {
                    // Unknown command.
                    returnValue = static_cast<INT_PTR> (false);
                    break;
                }
            }
            break;
        }

        case WM_DESTROY:
        case WM_NCDESTROY:
        {
            // WM_DESTROY - Destroy the dialog box. No action needs to be taken.
            // WM_NCDESTROY - Sent after the dialog box has been destroyed.  No action needs to be taken.
            break;
        }

        default:
        {
            // Unrecognized message.
            returnValue = static_cast<INT_PTR> (false);
            break;
        }
    } 

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::Dispose(HWND in_dialogHandle)
{
    // Avoid compiler warnings.
    UNUSED(in_dialogHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool MainDialog::Show(
    HWND in_parentWindow, 
    simba_handle in_moduleHandle, 
    ConfigSettings& in_configSettings,
    bool edit_DSN)
{
    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    // Show the dialog box and get if the user pressed OK or cancel.
    INT_PTR userOK = DialogBoxParam(
        reinterpret_cast<HINSTANCE>(in_moduleHandle),
        MAKEINTRESOURCE(IDD_OCIConnDLG_NEW),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&in_configSettings));

    // Return true/false depending on what the user pressed in the dialog box.
    return (1 == userOK);
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::Initialize(HWND in_dialogHandle, ConfigSettings* in_configSettings)
{
    CenterDialog(in_dialogHandle);

    SetWindowText(in_dialogHandle,L"Simba Oracle ODBC Driver DSN Setup");

    if (NULL != in_configSettings)
    {
        // Set the DSN textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_DSN, 
            in_configSettings->GetDSN().GetAsPlatformWString().c_str());

        // Set the PWD textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_PWD, 
            in_configSettings->GetPWD().GetAsPlatformWString().c_str());

        // Set the UID textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_UID, 
            in_configSettings->GetUID().GetAsPlatformWString().c_str());

        // Set the Host textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_IP, 
            in_configSettings->GetHost().GetAsPlatformWString().c_str());

        // Set the Port textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_PORT, 
            in_configSettings->GetPort().GetAsPlatformWString().c_str());

        // Set the Service textbox.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_EDIT_SVC, 
            in_configSettings->GetService().GetAsPlatformWString().c_str());

        // Set the driver version number.
        SetDlgItemText(
            in_dialogHandle, 
            IDC_DRIVER_VER, 
            (simba_wstring(L"V.") + 
                DSProductHelper::GetVersionNumber()).GetAsPlatformWString().c_str());
    }

    // Check to make sure that the required fields are filled.
    CheckEnableOK(in_dialogHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::DoCancelAction(HWND in_dialogHandle)
{
    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::DoOkAction(HWND in_dialogHandle, ConfigSettings* in_configSettings)
{
    // End dialog at the end of the OK action, unless there is a recoverable exception.
    bool endDialog = true;

    if (NULL != in_configSettings)
    {
        try
        {
            // Verify and set the DSN
            simba_wstring text = MainDialog::GetEditText(IDC_EDIT_DSN, in_dialogHandle);

            if (SQLValidDSN(text.GetAsPlatformString().c_str()))
            {
                in_configSettings->SetDSN(text);            
            }
            else
            {
                throw ConfigDialogException("DSNError");
            }
            
            // Set the PWD.
            in_configSettings->SetPWD(GetEditText(IDC_EDIT_PWD, in_dialogHandle));

            // Set the UID.
            in_configSettings->SetUID(GetEditText(IDC_EDIT_UID, in_dialogHandle));
            
            // Set the Host.
            in_configSettings->SetHost(GetEditText(IDC_EDIT_IP, in_dialogHandle));

            // Set the Port.
            in_configSettings->SetPort(GetEditText(IDC_EDIT_PORT, in_dialogHandle));

            // Set the Service.
            in_configSettings->SetService(GetEditText(IDC_EDIT_SVC, in_dialogHandle));

            // Save the settings to the registry.
            in_configSettings->WriteConfiguration();
        }
        catch(ConfigDialogException& exception)
        {
            // Display the error message.
            ConfigMessageSource messageSource;

            MessageBox(
                NULL,
                exception.GetMessageText(&messageSource, DEFAULT_LOCALE_STR).GetAsPlatformWString().c_str(),
                in_configSettings->GetDSN().GetAsPlatformWString().c_str(),
                MB_ICONEXCLAMATION | MB_OK);

            endDialog = false;
        }
    }

    if (endDialog)
    {
        EndDialog(in_dialogHandle, true);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::DoTestAction(HWND in_dialogHandle, ConfigSettings* in_configSettings)
{
    simba_wstring connStr = simba_wstring(SETTING_DRIVER) + 
        L"=" + 
        in_configSettings->GetDriver() + ";";
    connStr += simba_wstring(SETTING_HOST) + 
        L"=" + 
        EscapeRBraceThenEncloseWithBraces(GetEditText(IDC_EDIT_IP, in_dialogHandle)) + L";";
    connStr += simba_wstring(SETTING_PORT) + 
        L"=" + 
        EscapeRBraceThenEncloseWithBraces(GetEditText(IDC_EDIT_PORT, in_dialogHandle)) + L";";
    connStr += simba_wstring(SETTING_SVC) + 
        L"=" + 
        EscapeRBraceThenEncloseWithBraces(GetEditText(IDC_EDIT_SVC, in_dialogHandle)) + L";";
    connStr += simba_wstring(SETTING_UID) + 
        L"=" + 
        EscapeRBraceThenEncloseWithBraces(GetEditText(IDC_EDIT_UID, in_dialogHandle)) + L";";
    connStr += simba_wstring(SETTING_PWD) + 
        L"=" + 
        EscapeRBraceThenEncloseWithBraces(GetEditText(IDC_EDIT_PWD, in_dialogHandle)) + L";";

    SQLHANDLE sqlenvhandle = NULL;
    SQLHANDLE sqlconnectionhandle = NULL;
    SQLWCHAR retconstring[1024];

    boolean connected = 
        (SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &sqlenvhandle)))
        && (SQL_SUCCEEDED(SQLSetEnvAttr(
            sqlenvhandle,
            SQL_ATTR_ODBC_VERSION, 
            (SQLPOINTER)SQL_OV_ODBC3, 
            0)))
        && (SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, sqlenvhandle, &sqlconnectionhandle)))
        && (SQL_SUCCEEDED(SQLDriverConnectW(
            sqlconnectionhandle, 
            NULL, 
            (SQLWCHAR*)connStr.GetAsPlatformWString().c_str(), 
            SQL_NTS, 
            retconstring, 
            1024,
            NULL,
            SQL_DRIVER_NOPROMPT)));

    if (connected)
    {
        MessageBox(
            NULL,
            L"Successfully connected.",
            L"Connection Test",
            MB_ICONINFORMATION | MB_OK);
    }
    else
    {
        simba_wstring errMsg = L"Failed to connect:\r\n";

        SQLWCHAR sqlState[6], Msg[SQL_MAX_MESSAGE_LENGTH];
        SQLSMALLINT i = 1;
        SQLSMALLINT msgLen;
        SQLINTEGER nativeError;
        while (SQLGetDiagRecW(
            SQL_HANDLE_DBC, 
            sqlconnectionhandle, 
            i, 
            sqlState, 
            &nativeError, 
            Msg, 
            sizeof(Msg), 
            &msgLen) != SQL_NO_DATA)
        {
            errMsg += simba_wstring(L"SQLSTATE: ") + sqlState + L" Error: " + Msg + L"\r\n";
            i++;
        }

        MessageBox(
            NULL,
            errMsg.GetAsPlatformWString().c_str(),
            L"Connection Test",
            MB_ICONERROR | MB_OK);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// Check the lengths of the required fields.
////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::CheckEnableOK(HWND in_dialogHandle)
{
    simba_wstring controlText = GetEditText(IDC_EDIT_DSN, in_dialogHandle);    
    bool enableOK = (0 != controlText.GetLength());

    // If any required fields are empty, then disable the OK button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), enableOK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void MainDialog::CenterDialog(HWND in_dialogHandle)
{
    // Get the parent window, or the desktop if there is no parent.
    HWND parentWindowHandle = GetParent(in_dialogHandle);

    if (NULL == parentWindowHandle)
    {
        parentWindowHandle = GetDesktopWindow();
    }

    RECT parentRect;
    RECT dialogRect;

    // Get the rectangles for the parent and the dialog.
    GetWindowRect(parentWindowHandle, &parentRect);
    GetWindowRect(in_dialogHandle, &dialogRect);

    // Get the height and width of the dialog.
    simba_int32 width = dialogRect.right - dialogRect.left;
    simba_int32 height = dialogRect.bottom - dialogRect.top;

    // Determine the top left point for the new centered position of the dialog.
    // The computations are a bit odd to avoid negative numbers, which would result in overflow.
    simba_int32 leftPoint = 
        ((parentRect.left * 2) + (parentRect.right - parentRect.left) - width) / 2;

    simba_int32 topPoint = 
        ((parentRect.top * 2) + (parentRect.bottom - parentRect.top) - height) / 2;

    // Ensure that the dialog stays on the screen.
    RECT desktopRect;

    GetWindowRect(GetDesktopWindow(), &desktopRect);

    // Horizontal adjustment.
    if (desktopRect.left > leftPoint)
    {
        leftPoint = desktopRect.left;
    }
    else if (desktopRect.right < (leftPoint + width))
    {
        leftPoint = desktopRect.right - width;
    }

    // Vertical adjustment.
    if (desktopRect.top > topPoint)
    {
        topPoint = desktopRect.top;
    }
    else if (desktopRect.bottom < (topPoint + height))
    {
        topPoint = desktopRect.top - height;
    }

    // Place the dialog.
    MoveWindow(in_dialogHandle, leftPoint, topPoint, width, height, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring MainDialog::GetEditText(simba_int32 in_component, HWND in_dialogHandle)
{
    // Get the length of the selection.
    LRESULT textLength = SendDlgItemMessage(
        in_dialogHandle, 
        in_component, 
        WM_GETTEXTLENGTH, 
        0, 
        0);
    if (CB_ERR == textLength)
    {
        // An error happened, so just return an empty string.
        return L"";
    }

    // Allocate a buffer for the selection.
    AutoArrayPtr<wchar_t> buffer(textLength + 1);

    int textLength2 = (int)(textLength);

    // Retrieve the selected text.
    GetDlgItemText(
        in_dialogHandle, 
        in_component, 
        buffer.Get(),
        textLength2 + 1);

    // Trim off spaces.
    std::wstring text = MainDialog::Trim(buffer.Get(), L" \t");

    return simba_wstring(text.c_str());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
std::wstring MainDialog::Trim(const std::wstring& in_string, const std::wstring& in_what) 
{
    if (0 == in_string.length())
    {
        return in_string;
    }

    simba_size_t beginning = in_string.find_first_not_of(in_what);
    simba_size_t ending = in_string.find_last_not_of(in_what);

    if (-1 == beginning)
    {
        return std::wstring(L"");
    }

    return std::wstring(in_string, beginning, ending - beginning + 1);
}
