//==================================================================================================
///  @file OCIMainDialog.cpp
///
///  Implementation of the class OCIMainDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIMainDialog.h"

#include "DSBaseResource.h"
#include "ILogger.h"
#include "NumberConverter.h"
#include "OCIDialogConsts.h"
#include "OCILoggingDialog.h"
#include "OCIResourceHelper.h"
#include "OCISetupException.h"
#include "OracleODBCProductVersion.h"
#include "DSProductHelper.h"
#include "DSSetupException.h"
#include "resource.h"
#include "OCIAdvancedDialog.h"
#include <shlobj.h>

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace std; 

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIMainDialog::Show(
    HWND in_parentWindow, 
    OCIDSNConfiguration& in_configSettings, 
    bool in_onlyRequired /* = false */)
{
    in_configSettings.GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "Show");

    DialogSettings settings(in_configSettings, in_onlyRequired);

    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    // Show the dialog box and get if the user pressed OK or cancel.
    // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
    // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
    return (false != DialogBoxParam(
        OCIResourceHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_DSN_CONFIG),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&settings)));
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCIMainDialog::ActionProc(
    HWND hwndDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    INT_PTR returnValue = static_cast<INT_PTR> (true);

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

                if ((HIWORD(wParam) == BN_CLICKED) && (IDC_CHECK_TNSNAME == LOWORD(wParam)))
                {
                    // Enable/Disable edit fields when switch between using TNS or not
                    CheckEnableFieldsTns(hwndDlg);
                    // Enable/Disable the OK button if required fields are filled/empty.
                    CheckEnableButtons(hwndDlg);
                    break;
                }

                if ((HIWORD(wParam) == BN_CLICKED) && (IDC_CHECK_USEEXTERNALCREDENTIALS == LOWORD(wParam)))
                {
                    // Enable/Disable edit for PWD and UID
                    CheckExternalCredentials(hwndDlg);
                    // Enable/Disable the OK button if required fields are filled/empty.
                    CheckEnableButtons(hwndDlg);
                    break;
                }
                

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

                    case IDC_BUTTON_LOGGING:
                    {
                        DoLoggingDialogAction(hwndDlg);
                        break;
                    }

                    case IDC_BUTTON_ADVANCED:
                    {
                        DoAdvancedDialogAction(hwndDlg);
                        break;
                    }
                    case IDC_BUTTON_TEST:
                    {
                        DoTestAction(hwndDlg);
                        break;
                    }

                    case IDC_EDIT_DSN:
                    case IDC_EDIT_HOST:
                    case IDC_EDIT_PORT:
                    case IDC_EDIT_PWD:
                    case IDC_EDIT_UID:
                    case IDC_EDIT_SVCNAME:
                    case IDC_EDIT_TNSNAME:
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
                // WM_NCDESTROY - Sent after the dialog box has been destroyed.  No action needs to 
                // be taken.
                break;
            }

            default:
            {
                // Unrecognized message.
                returnValue = static_cast<INT_PTR> (false);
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
            "OCIMainDialog",
            "ActionProc",
            "%s",
            errMsg.c_str());// COPY AND USE THIS FOR VALIDATION 
        ShowErrorDialog(hwndDlg, wErrMsg);
    }
    catch (ErrorException& e)
    {
        OCIDSNConfiguration* config = GET_CONFIG(hwndDlg, OCIDSNConfiguration);
        assert(config);
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "ActionProc",
            e);
        ShowErrorDialog(hwndDlg, e);
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckEnableButtons(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    bool enableOK = !IsEditEmpty(in_dialogHandle, IDC_EDIT_DSN);

    if (!IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USEEXTERNALCREDENTIALS))
    {
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_UID);
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_PWD);
    }

    if (IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_TNSNAME))
    {
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_TNSNAME);
    }
    else
    {
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_HOST);
        enableOK = enableOK && !IsEditEmpty(in_dialogHandle, IDC_EDIT_SVCNAME);
    }

    // If any required fields are empty, then disable the OK and test button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), enableOK);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_TEST), enableOK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckEnableFieldsTns(HWND in_dialogHandle)
{
    bool usetns = IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_TNSNAME);

    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_HOST), !usetns);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_PORT), !usetns);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_SVCNAME), !usetns);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_CHECK_USETCPS), !usetns);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_TNSNAME), usetns);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckExternalCredentials(HWND in_dialogHandle)
{
    bool useExternalCredentials = IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USEEXTERNALCREDENTIALS);

    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_PWD), !useExternalCredentials);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_UID), !useExternalCredentials);

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoCancelAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoCancelAction");

    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoLoggingDialogAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoLoggingDialogAction");

    OCILoggingDialog loggingDialog;
    loggingDialog.Show(in_dialogHandle, *config);
}
////////////////////////////////////////////////////////////////////////////////////////////////////

void OCIMainDialog::DoAdvancedDialogAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoAdvancedDialogAction");

    OCIAdvancedDialog advancedDialog;
    advancedDialog.Show(in_dialogHandle, *config);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoOkAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoOkAction");

    try
    {
        config->SetDSN(GetEditText(in_dialogHandle, IDC_EDIT_DSN));
        config->SetDescription(GetEditText(in_dialogHandle, IDC_EDIT_DESC));
        config->SetUseTNS(IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_TNSNAME));
        config->SetEnableTableTypes(IsDlgButtonChecked(in_dialogHandle, IDC_ENABLE_TABLE_TYPE));
        config->SetUseExternalCredentials(IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USEEXTERNALCREDENTIALS));

        if (!config->GetUseExternalCredentials())
        { // if External Credentials are not used,then Set the UID and PWD 
            config->SetUser(GetEditText(in_dialogHandle, IDC_EDIT_UID));
            config->SetPassword(GetEditText(in_dialogHandle, IDC_EDIT_PWD));
        }

        if (config->GetUseTNS())
        {
            config->SetTNS(GetEditText(in_dialogHandle, IDC_EDIT_TNSNAME));
        }
        else
        {
            config->SetPort(GetEditText(in_dialogHandle, IDC_EDIT_PORT));
            config->SetHost(GetEditText(in_dialogHandle, IDC_EDIT_HOST));
            config->SetServiceName(GetEditText(in_dialogHandle, IDC_EDIT_SVCNAME));
            config->SetUseTcps(IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USETCPS));
        }

        EndDialog(in_dialogHandle, true);
    }
    catch (OCISetupException& e)
    {
        const simba_wstring wErrMsg = e.GetErrorMsg();
        const simba_string errMsg = wErrMsg.GetAsUTF8();

        config->GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIMainDialog", 
            "DoOkAction",
            "%s",
            errMsg.c_str());
        ShowErrorDialog(in_dialogHandle, wErrMsg);
    }
    catch (DSSetupException& e)
    {
        const simba_wstring wErrMsg = e.GetErrorMsg();
        const simba_string errMsg = wErrMsg.GetAsUTF8();

        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "DoOkAction",
            "%s",
            errMsg.c_str());
        ShowErrorDialog(in_dialogHandle, wErrMsg);
    }
    catch (ErrorException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIMainDialog", 
            "DoOkAction",
            e);
        ShowErrorDialog(in_dialogHandle, e);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoTestAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoTestAction");

    try
    {
        TestSettings testSettings = GetSettings(in_dialogHandle);

        OCITestResultDialog testDialog;
        testDialog.Show(in_dialogHandle, testSettings);
    }
    catch (OCISetupException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "DoTestAction",
            "%s",
            e.GetErrorMsg());
        OCIBaseDialog::ShowErrorDialog(in_dialogHandle, e.GetErrorMsg());
    }
    catch (ErrorException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "DoTestAction",
            e);
        ShowErrorDialog(in_dialogHandle, e);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
TestSettings OCIMainDialog::GetSettings(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "GetSettings");

    TestSettings settings;

    settings.m_log = config->GetLog();
    settings.m_host = GetEditText(in_dialogHandle, IDC_EDIT_HOST);
    settings.m_port = GetEditText(in_dialogHandle, IDC_EDIT_PORT);
    settings.m_user = GetEditText(in_dialogHandle, IDC_EDIT_UID);
    settings.m_password = GetEditText(in_dialogHandle, IDC_EDIT_PWD);
    settings.m_serviceName = GetEditText(in_dialogHandle, IDC_EDIT_SVCNAME);
    settings.m_tnsName = GetEditText(in_dialogHandle, IDC_EDIT_TNSNAME);
    settings.m_useTNS = IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_TNSNAME);
    settings.m_enableStatementCaching = config->GetEnableStmtCache();
    settings.m_statementCacheSize = config->GetStmtCacheSize();
    settings.m_disableAutoIPD = config->GetDisableDefaultAutoIPD();
    settings.m_memlim = config->GetMemlim();
    settings.m_useExternalCredentials = IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USEEXTERNALCREDENTIALS);
    settings.m_useTcps = IsDlgButtonChecked(in_dialogHandle, IDC_CHECK_USETCPS);

    return settings;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam)
{
    // Store handle to connect information.
    DialogSettings* dialogSettings = reinterpret_cast<DialogSettings*>(in_lParam);
    assert(dialogSettings);

    OCIDSNConfiguration* settings = &dialogSettings->m_configSettings;
    SetProp(in_dialogHandle, CONF_PROP, reinterpret_cast<HANDLE>(settings));

    settings->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "Initialize");

    OCIBaseDialog::CenterDialog(in_dialogHandle);
    if (DSProductHelper::GetVendorName().IsEqual("Simba"))
    {
        // Only set the icon to the Simba one if the Vendor is Simba.
        OCIBaseDialog::SetIcon(in_dialogHandle, IDI_ICON1);
    }
    InitializeText(in_dialogHandle, (CT_CONNECTION == settings->GetConfigType()));

    // Restrict the length of the DSN edit box.
    SendDlgItemMessage(
        in_dialogHandle,
        IDC_EDIT_DSN,
        EM_SETLIMITTEXT,
        OCIDialogConsts::MaxDsnLength,
        0);

    // Restrict the length of the description edit box.
    SendDlgItemMessage(
        in_dialogHandle,
        IDC_EDIT_DESC,
        EM_SETLIMITTEXT,
        OCIDialogConsts::MaxDescLength,
        0);

    // Set the text and check boxes.
    SetEditText(in_dialogHandle, IDC_EDIT_DSN, settings->GetDSN());
    SetEditText(in_dialogHandle, IDC_EDIT_DESC, settings->GetDescription());
    SetEditText(in_dialogHandle, IDC_EDIT_HOST, settings->GetHost());
    SetEditText(in_dialogHandle, IDC_EDIT_PORT, settings->GetPort());
    SetEditText(in_dialogHandle, IDC_EDIT_SVCNAME, settings->GetServiceName());
    SetEditText(in_dialogHandle, IDC_EDIT_UID, settings->GetUser());
    SetEditText(in_dialogHandle, IDC_EDIT_PWD, settings->GetPassword());
    SetEditText(in_dialogHandle, IDC_EDIT_TNSNAME, settings->GetTNS());
    CheckDlgButton(in_dialogHandle, IDC_CHECK_TNSNAME, settings->GetUseTNS() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(in_dialogHandle, IDC_ENABLE_TABLE_TYPE, settings->GetEnableTableTypes() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(in_dialogHandle, IDC_CHECK_USEEXTERNALCREDENTIALS, settings->GetUseExternalCredentials() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(in_dialogHandle, IDC_CHECK_USETCPS, settings->GetUseTcps() ? BST_CHECKED : BST_UNCHECKED);

    if (CT_EXISTING_DSN == settings->GetConfigType())
    {
        settings->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Modifying existing DSN.");

        // Disable editing the DSN name when not creating a new DSN.
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_DSN), FALSE);
    }
    else if (CT_NEW_DSN == settings->GetConfigType())
    {
        settings->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Creating a new DSN.");
    }
    else
    {
        settings->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Showing a connection dialog.");

        // Hide some of the configuration settings and disable others if this is a connection
        // dialog.
        if (!settings->GetDSN().IsEmpty())
        {
            EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_DSN), FALSE);
        }
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_DESC), FALSE);
        ShowWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_TEST), SW_HIDE);
        ShowWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_LOGGING), SW_HIDE);

        if (dialogSettings->m_onlyRequired)
        {
            // Port is an optional setting.
            EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_PORT), FALSE);
        }
    }

    // Enable/Disable edit fields according to using TNS or not
    CheckEnableFieldsTns(in_dialogHandle);

    // Enable/Disable edit fields according to using TNS or not
    CheckExternalCredentials(in_dialogHandle);

    // Check to make sure that the required fields are filled.
    CheckEnableButtons(in_dialogHandle);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::InitializeText(HWND in_dialogHandle, bool in_isConnDialog)
{
    CString string;

    if (in_isConnDialog)
    {
        OCIResourceHelper::LoadStringResource(IDS_CONN_MAIN_TITLE, string);
    }
    else
    {
        OCIResourceHelper::LoadStringResource(IDS_MAIN_TITLE, string);
    }
    string = CString((DSProductHelper::GetDriverName() + " ").GetAsPlatformString().c_str()) + string;
    SetWindowText(in_dialogHandle, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_DSN, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_DSN, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_DESC, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_DESC, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_HOST, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_HOST, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_PORT, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_PORT, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_SVCNAME, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_SVCNAME, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_CREDENTIALS, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_CREDENTIALS, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_UID, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_UID, string);

    OCIResourceHelper::LoadStringResource(IDS_STATIC_PWD, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_PWD, string); 

    OCIResourceHelper::LoadStringResource(IDC_STATIC_STMT_CACHE_SIZE, string);
    SetDlgItemText(in_dialogHandle, IDC_STATIC_STMT_CACHE_SIZE, string);

    CString version("v");
    version += VER_PRODUCTVERSION_STR;
#if (1 == PLATFORM_IS_64_BIT)
    OCIResourceHelper::LoadStringResource(IDS_STATIC_VERSION_64, string);
#else
    OCIResourceHelper::LoadStringResource(IDS_STATIC_VERSION_32, string);
#endif
    version += string;
    SetDlgItemText(in_dialogHandle, IDC_STATIC_VERSION, version);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_TEST, string);
    SetDlgItemText(in_dialogHandle, IDC_BUTTON_TEST, string);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_OK_1, string);
    SetDlgItemText(in_dialogHandle, IDOK, string);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_CANCEL_1, string);
    SetDlgItemText(in_dialogHandle, IDCANCEL, string);
}
