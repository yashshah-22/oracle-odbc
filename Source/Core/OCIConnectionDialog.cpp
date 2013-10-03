// =================================================================================================
///  @file OCIConnectionDialog.cpp
///
///  DSIConnection Dialog implementation.
///
///  Copyright (C) 2009-2011 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIConnectionDialog.h"

#include "AutoArrayPtr.h"
#include "DSIDriverSingleton.h"
#include "IDriver.h"
#include "resource.h"
#include "Variant.h"

#include <atlstr.h>
#include <shlwapi.h>
#include <shlobj.h>

using namespace Simba::DSI;
using namespace Simba::OracleOCI;

#define OCI_MAX_STRING_SIZE 255

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// Helper to center the dialog box within its parent window.
///
/// @param in_dialogHandle      The dialog-box window handle.
////////////////////////////////////////////////////////////////////////////////////////////////////
static void CenterDialog(HWND in_dialogHandle)
{
    // Get the parent window of the dialog.
    HWND hParentWnd = GetParent(in_dialogHandle);
    if (NULL == hParentWnd)
    {
        hParentWnd = GetDesktopWindow();
    }

    assert(NULL != hParentWnd);

    // Get the parent and current window rectangles.
    RECT parentRect, dlgRect;
    GetWindowRect(hParentWnd, &parentRect);
    GetWindowRect(in_dialogHandle, &dlgRect);

    // Determine the parent and current window dimensions.
    simba_int32 wparentWidth = parentRect.right - parentRect.left;
    simba_int32 wparentHeight = parentRect.bottom - parentRect.top;
    simba_int32 wdlgWidth = dlgRect.right - dlgRect.left;
    simba_int32 wdlgHeight = dlgRect.bottom - dlgRect.top;

    // Determine the current window coordinates.
    simba_int32 wdlgXPos = (wparentWidth - wdlgWidth) / 2 + parentRect.left;
    simba_int32 wdlgYPos = (wparentHeight - wdlgHeight) / 2 + parentRect.top;

    // Ensure that the coordinates are positive and reasonable.
    simba_int32 wscreenWidth  = GetSystemMetrics(SM_CXSCREEN);
    simba_int32 wscreenHeight = GetSystemMetrics(SM_CYSCREEN);

    if (0 > wdlgXPos)
    {
        wdlgXPos = 0;
    }
    else if ((wdlgXPos + wdlgWidth) > wscreenWidth)
    {
        wdlgXPos = wscreenWidth - wdlgWidth;
    }

    if (0 > wdlgYPos)
    {
        wdlgYPos = 0;
    }
    else if ((wdlgYPos + wdlgHeight) > wscreenHeight)
    {
        wdlgYPos = wscreenHeight - wdlgHeight;
    }

    // Reposition the window to the new location.
    MoveWindow(in_dialogHandle, wdlgXPos, wdlgYPos, wdlgWidth, wdlgHeight, 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Fetches the trimmed text from an Edit component.
///
/// @param in_dialogHandle      The handle to the dialog.
/// @param in_component         The component identifier to get the text from.
/// @param in_isTrim            True if whitespace should be trimmed from the text; false
///                             if it should not be trimmed.
///
/// @return The trimmed edit text.
////////////////////////////////////////////////////////////////////////////////////////////////////
static simba_wstring GetEditText(
    HWND in_dialogHandle,
    simba_int32 in_component,
    bool in_isTrim = true)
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

    // Retrieve the selected text.
    GetDlgItemText(
        in_dialogHandle, 
        in_component, 
        buffer.Get(),
        static_cast<simba_int32> (textLength) + 1);

    simba_wstring text(buffer.Get());

    // Trim any excess whitespace.
    if (in_isTrim)
    {
        text.Trim();
    }

    return text;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Set the text for the specified edit box.
///
/// @param in_dialogHandle      The handle associated with the edit box.
/// @param in_connSettings      The settings to take the values for the edit box from. (NOT OWN)
/// @param in_key               The key of the value to request.
/// @param in_componentId       The identifier of the edit box to set.
////////////////////////////////////////////////////////////////////////////////////////////////////
inline void SetEditText(
    HWND in_dialogHandle,
    DSIConnSettingRequestMap* in_connSettings, 
    const simba_wstring& in_key, 
    simba_int32 in_componentId)
{
    assert(in_connSettings);
    Simba::DSI::DSIConnSettingRequestMap::const_iterator itr = in_connSettings->find(in_key);
    if (itr != in_connSettings->end())
    {
        std::wstring value(itr->second.GetWStringValue().GetAsPlatformWString());
        SetDlgItemText(in_dialogHandle, in_componentId, value.c_str());
    }
}

// Public Static ===================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIConnectionDialog::Prompt(
    DSIConnSettingRequestMap& io_connectionSettings, 
    HWND in_parentWindow, 
    bool in_isRequired)
{
    if (in_isRequired)
    {
        // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
        // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
        return (false != DialogBoxParam(
            reinterpret_cast<HINSTANCE> (DSIDriverSingleton::GetDSIDriver()->GetInstanceID()),
            MAKEINTRESOURCE(IDD_OCIConnDLG),
            in_parentWindow,
            &OCIConnectionDialog::PromptFunctionRequired,
            LPARAM(&io_connectionSettings)));
    }

    // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
    // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
    return (false != DialogBoxParam(
        reinterpret_cast<HINSTANCE> (DSIDriverSingleton::GetDSIDriver()->GetInstanceID()),
        MAKEINTRESOURCE(IDD_OCIConnDLG),
        in_parentWindow,
        &OCIConnectionDialog::PromptFunctionOptional,
        LPARAM(&io_connectionSettings)));
}

// Private Static ==================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCIConnectionDialog::PromptFunctionRequired(
    HWND in_dialogHandle, 
    UINT in_message, 
    WPARAM in_wParam, 
    LPARAM in_lParam)
{
    BOOL returnCode = FALSE;

    switch (in_message)
    {
        case WM_INITDIALOG:
        {
            returnCode = Initialize(in_dialogHandle, in_lParam, true);
            break;
        }

        case WM_COMMAND:
        {
            returnCode = CommandHandler(in_dialogHandle, in_wParam);
            break;
        }

        case WM_DESTROY:
        {
            // Do nothing.
            break;
        }
    }

    return returnCode;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCIConnectionDialog::PromptFunctionOptional(
    HWND in_dialogHandle, 
    UINT in_message, 
    WPARAM in_wParam, 
    LPARAM in_lParam)
{
    BOOL returnCode = FALSE;

    switch (in_message)
    {
        case WM_INITDIALOG:
        {
            returnCode = Initialize(in_dialogHandle, in_lParam, false);
            break;
        }

        case WM_COMMAND:
        {
            returnCode = CommandHandler(in_dialogHandle, in_wParam);
            break;
        }

        case WM_DESTROY:
        {
            // Do nothing.
            break;
        }
    }

    return returnCode;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnectionDialog::CheckEnableOk(HWND in_dialogHandle)
{
    // Check that the required fields are populated.
    simba_wstring host(GetEditText(in_dialogHandle, IDC_EDIT_IP));
    bool isEnabled = (0 != host.GetLength());

    if (isEnabled)
    {
        simba_wstring port(GetEditText(in_dialogHandle, IDC_EDIT_PORT));
        isEnabled = (0 != port.GetLength());
    }

    if (isEnabled)
    {
        simba_wstring service(GetEditText(in_dialogHandle, IDC_EDIT_SVC));
        isEnabled = (0 != service.GetLength());
    }

    // Enable/disable the OK button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), isEnabled);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
BOOL OCIConnectionDialog::CommandHandler(HWND in_dialogHandle, WPARAM in_wParam)
{
    BOOL returnValue = TRUE;

    switch (LOWORD(in_wParam))
    {
        case IDOK:
        {
            DoOkAction(in_dialogHandle);
            break;
        }

        case IDCANCEL:
        {
            DoCancelAction(in_dialogHandle);
            break;
        }

        default:
        {
            returnValue = FALSE;
            break;
        }
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnectionDialog::DoCancelAction(HWND in_dialogHandle)
{
    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnectionDialog::DoOkAction(HWND in_dialogHandle)
{
    // Retrieve the connection setting map.
    DSIConnSettingRequestMap* connSettings = GET_CONF(in_dialogHandle);
    assert(connSettings);

    // Store the settings.
    (*connSettings)[HOST_KEY] = GetEditText(in_dialogHandle, IDC_EDIT_IP);
    (*connSettings)[PORT_KEY] = GetEditText(in_dialogHandle, IDC_EDIT_PORT);
    (*connSettings)[SERVICE_KEY] = GetEditText(in_dialogHandle, IDC_EDIT_SVC);
    (*connSettings)[PWD_KEY] = GetEditText(in_dialogHandle, IDC_EDIT_PWD);
    (*connSettings)[UID_KEY] = GetEditText(in_dialogHandle, IDC_EDIT_UID);

    EndDialog(in_dialogHandle, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
BOOL OCIConnectionDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam, bool in_disableOptional)
{
    UNUSED(in_disableOptional);

    // Store handle to connect information.
    Simba::DSI::DSIConnSettingRequestMap* connSettings = 
        reinterpret_cast<DSIConnSettingRequestMap*>(in_lParam);
    SetProp(in_dialogHandle, OCI_CONN_PROP, reinterpret_cast<HANDLE>(connSettings));

    InitializeText(in_dialogHandle);
    CenterDialog(in_dialogHandle);

    SetEditText(in_dialogHandle, connSettings, DSN_KEY, IDC_EDIT_DSN);
    SetEditText(in_dialogHandle, connSettings, HOST_KEY, IDC_EDIT_IP);
    SetEditText(in_dialogHandle, connSettings, PORT_KEY, IDC_EDIT_PORT);
    SetEditText(in_dialogHandle, connSettings, SERVICE_KEY, IDC_EDIT_SVC);
    SetEditText(in_dialogHandle, connSettings, UID_KEY, IDC_EDIT_UID);
    SetEditText(in_dialogHandle, connSettings, PWD_KEY, IDC_EDIT_PWD);

    // Set the focus to the HOST text control.
    SetFocus(GetDlgItem(in_dialogHandle, IDC_EDIT_IP));

    CheckEnableOk(in_dialogHandle);

    // Return false to indicate that focus has been changed.
    return FALSE;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIConnectionDialog::InitializeText(HWND in_dialogHandle)
{
    CString loadString;
    loadString.LoadString(IDS_TITLE_CONN);
    SetWindowText(in_dialogHandle, loadString);

    loadString.LoadString(IDS_STATIC_DSN);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_DSN, loadString);

    loadString.LoadString(IDS_STATIC_IP);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_IP, loadString);

    loadString.LoadString(IDS_STATIC_PORT);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_PORT, loadString);

    loadString.LoadString(IDS_STATIC_SVC);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_SVC, loadString);

    loadString.LoadString(IDS_STATIC_UID);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_UID, loadString);

    loadString.LoadString(IDS_STATIC_PWD);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_PWD, loadString);

    loadString.LoadString(IDS_BUTTON_OK);
    SetDlgItemText(in_dialogHandle, IDOK, loadString);

    loadString.LoadString(IDS_BUTTON_CANCEL);
    SetDlgItemText(in_dialogHandle, IDCANCEL, loadString);
}
