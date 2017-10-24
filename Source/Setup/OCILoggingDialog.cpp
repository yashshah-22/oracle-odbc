//==================================================================================================
///  @file OCILoggingDialog.cpp
///
///  Implementation of the class OCILoggingDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCILoggingDialog.h"

#include "DSBaseResource.h"
#include "DSILog.h"
#include "NumberConverter.h"
#include "OCIDialogConsts.h"
#include "OCIResourceHelper.h"
#include "OCISetupException.h"
#include "DSProductHelper.h"
#include "resource.h"

#include <atlstr.h>

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace std; 

// Static ==========================================================================================
const wchar_t* LOG_LEVELS[] = 
{
    L"LOG_OFF",
    L"LOG_FATAL",
    L"LOG_ERROR",
    L"LOG_WARNING",
    L"LOG_INFO",
    L"LOG_DEBUG",
    L"LOG_TRACE"
};

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCILoggingDialog::Show(HWND in_parentWindow, OCIDSNConfiguration& in_configSettings)
{
    in_configSettings.GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCILoggingDialog", "Show");

    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    // Show the dialog box and get if the user pressed OK or cancel.
    // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
    // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
    return (false != DialogBoxParam(
        OCIResourceHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_LOGGING_1),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&in_configSettings)));
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCILoggingDialog::ActionProc(
    HWND hwndDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    INT_PTR returnValue = static_cast<INT_PTR>(true);

    try
    { 
        // Switch through the different messages that can be sent to the dialog by Windows and take 
        // the appropriate action.
        switch (message) 
        { 
            case WM_INITDIALOG:
            {
                Initialize(hwndDlg, lParam);
                break;
            }

            case WM_COMMAND:
            {
                // The user has done some action on the dialog box.
                switch (LOWORD(wParam))
                {
                    case IDOK:
                    {
                        // OK button pressed.
                        DoOkAction(hwndDlg);
                        break;
                    }

                    case IDCANCEL:
                    {
                        // Cancel button pressed.
                        DoCancelAction(hwndDlg);
                        break;
                    }

                    case IDC_EDIT_LOGNAMESPACE:
                    case IDC_EDIT_LOGPATH_1:
                    case IDC_EDIT_LOGSIZE_1:
                    case IDC_EDIT_LOGNUM_1:
                    {
                        // Only changes to required fields will be checked for disabling/enabling of 
                        // OK button.
                        if (EN_CHANGE == HIWORD(wParam))
                        {
                            // Enable/Disable the OK button if required fields are filled/empty.
                            CheckEnableButtons(hwndDlg);
                        }

                        break;
                    }

                    case IDC_COMBO_LOGLEVEL_1:
                    {
                        if (CBN_SELCHANGE == HIWORD(wParam))
                        {
                            // If the logging level combo box has changed, check if the logging 
                            // options should be enabled or disabled.
                            CheckEnableLoggingOptions(hwndDlg);
                        }

                        break;
                    }

                    default:
                    {
                        // Unknown command.
                        returnValue = static_cast<INT_PTR>(false);
                        break;
                    }
                }
                break;
            }

            case WM_DESTROY:
            case WM_NCDESTROY:
            {
                // WM_DESTROY - Destroy the dialog box. No action needs to be taken.
                // WM_NCDESTROY - Sent after the dialog box has been destroyed.  No action needs to 
                // be taken.
                break;
            }

            default:
            {
                // Unrecognized message.
                returnValue = static_cast<INT_PTR>(false);
                break;
            }
        } 
    }
    catch (OCISetupException& e)
    {
        const simba_wstring wErrMsg = e.GetErrorMsg();
        const simba_string errMsg = wErrMsg.GetAsUTF8();

        OCIDSNConfiguration* config = GET_CONFIG(hwndDlg, OCIDSNConfiguration);
        assert(config);
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCILoggingDialog",
            "ActionProc",
            "%s",
            errMsg.c_str());
        ShowErrorDialog(hwndDlg, wErrMsg);
    }
    catch (ErrorException& e)
    {
        OCIDSNConfiguration* config = GET_CONFIG(hwndDlg, OCIDSNConfiguration);
        assert(config);
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCILoggingDialog",
            "ActionProc",
            e);
        ShowErrorDialog(hwndDlg, e);
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::CheckEnableButtons(HWND in_dialogHandle)
{
    bool isLoggingEnabled = (0 != SendDlgItemMessage(
        in_dialogHandle, 
        IDC_COMBO_LOGLEVEL_1, 
        CB_GETCURSEL, 
        0, 
        0));
    bool enableOK = true;

    if (isLoggingEnabled)
    {
        enableOK = !IsEditEmpty(in_dialogHandle, IDC_EDIT_LOGPATH_1);
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_LOGSIZE_1);
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_LOGNUM_1);
    }

    // If any required fields are empty, then disable the OK button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), enableOK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::CheckEnableLoggingOptions(HWND in_dialogHandle)
{
    // Disable or enable the logging fields depending on the logging level. If the level is LOG_OFF,
    // disable the other options.
    bool isLoggingEnabled = (0 != SendDlgItemMessage(
        in_dialogHandle, 
        IDC_COMBO_LOGLEVEL_1, 
        CB_GETCURSEL, 
        0, 
        0));

    // Get the components and set the enabled status of each.
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_LOGPATH_1), isLoggingEnabled);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_LOGNAMESPACE), isLoggingEnabled);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_LOGNUM_1), isLoggingEnabled);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_LOGSIZE_1), isLoggingEnabled);

    CheckEnableButtons(in_dialogHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::DoCancelAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCILoggingDialog", "DoCancelAction");

    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::DoOkAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCILoggingDialog", "DoOkAction");

    // Record the logging level
    LRESULT index = SendDlgItemMessage(
        in_dialogHandle, 
        IDC_COMBO_LOGLEVEL_1, 
        CB_GETCURSEL, 
        0, 
        0);

    config->SetLogLevel(
        NumberConverter::ConvertInt32ToWString(static_cast<simba_int32>(index + LOG_MIN)));
    config->SetLogPath(GetEditText(in_dialogHandle, IDC_EDIT_LOGPATH_1));
    config->SetLogNamespace(GetEditText(in_dialogHandle, IDC_EDIT_LOGNAMESPACE));
    config->SetLogMaxSize(GetEditText(in_dialogHandle, IDC_EDIT_LOGSIZE_1));
    config->SetLogMaxNum(GetEditText(in_dialogHandle, IDC_EDIT_LOGNUM_1));

    EndDialog(in_dialogHandle, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam)
{
    // Store handle to connect information.
    OCIDSNConfiguration* settings = reinterpret_cast<OCIDSNConfiguration*>(in_lParam);
    assert(settings);
    SetProp(in_dialogHandle, CONF_PROP, reinterpret_cast<HANDLE>(settings));

    settings->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCILoggingDialog", "Initialize");

    OCIBaseDialog::CenterDialog(in_dialogHandle);
	if (DSProductHelper::GetVendorName().IsEqual("Simba"))
	{
		// Only set the icon to the Simba one if the Vendor is Simba.
		OCIBaseDialog::SetIcon(in_dialogHandle, IDI_ICON1);
	}
    InitializeText(in_dialogHandle);

    // Clear the contents of the log level combo-box.
    SendDlgItemMessage(
        in_dialogHandle, 
        IDC_COMBO_LOGLEVEL_1, 
        CB_RESETCONTENT, 
        0, 
        0);

    // Fill in the log level combo-box.
    for (simba_int32 level = LOG_MIN; LOG_MAX >= level; ++level)
    {
        SendDlgItemMessage(
            in_dialogHandle,
            IDC_COMBO_LOGLEVEL_1,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(LOG_LEVELS[level - LOG_MIN]));
    }

    // Set the selection to the correct level.
    SendDlgItemMessage(
        in_dialogHandle, 
        IDC_COMBO_LOGLEVEL_1, 
        CB_SETCURSEL, 
        Simba::DSI::DSILog::ConvertStringToLogLevel(settings->GetLogLevel()) - LOG_MIN, 
        0);

    // Set the log file textbox.
    SetEditText(in_dialogHandle, IDC_EDIT_LOGPATH_1, settings->GetLogPath());
    SetEditText(in_dialogHandle, IDC_EDIT_LOGNAMESPACE, settings->GetLogNamespace());
    SetEditText(in_dialogHandle, IDC_EDIT_LOGNUM_1, settings->GetLogMaxNum());
    SetEditText(in_dialogHandle, IDC_EDIT_LOGSIZE_1, settings->GetLogMaxSize());

    CheckEnableLoggingOptions(in_dialogHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCILoggingDialog::InitializeText(HWND in_dialogHandle)
{
    CString string;
    OCIResourceHelper::LoadStringResource(IDS_LOGGING_TITLE_1, string);
    SetWindowText(in_dialogHandle, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_LOGLEVEL_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_LOGLEVEL_1, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_LOGPATH_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_LOGPATH_1, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_LOGNAMESPACE_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_LOGNAMESPACE_1, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_ROTATION_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_ROTATION_1, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_LOGNUM_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_LOGNUM_1, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_LOGSIZE_1, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_LOGSIZE_1, string);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_OK_1, string);
    SetDlgItemText(in_dialogHandle, IDOK, string);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_CANCEL_1, string);
    SetDlgItemText(in_dialogHandle, IDCANCEL, string);
}
