//==================================================================================================
///  @file OCIMainDialog.cpp
///
///  Implementation of the class OCIMainDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIMainDialog.h"

#include "DSBaseResource.h"
#include "DSTestResultDialog.h"
#include "ILogger.h"
#include "NumberConverter.h"
#include "DSDialogConsts.h"
#include "OracleODBCUtils.h"
#include "DSResourceHelper.h"
#include "OracleODBCProductVersion.h"
#include "DSProductHelper.h"
#include "DSSetupException.h"
#include "resource.h"
#include "DSLoggingDialog.h"
#include <shlobj.h>

namespace
{
    typedef struct _hwndrespair
    {
        HWND hwnd;
        UINT resID;
        _hwndrespair(HWND h, UINT r) :hwnd(h), resID(r) {};
    } HwndResPair;

    static std::vector<HwndResPair> HwndResPairs;
}

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace std;

#define TAB_DRIVER      0
#define TAB_OPT         1
#define TAB_MTDT        2

// Static ==========================================================================================
//Driver tab dialog handler
static HWND hwndDriverTab;

//Optimization tab dialog Handler
static HWND hwndOptimizationTab;

//Metadata tab dialog Handler
static HWND hwndMetadataTab;

// The tab controller's handler
static HWND hwndTabCtrl;

// Intermediate Cache Value
static simba_wstring stmtCacheSize;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIMainDialog::Show(
    HWND in_parentWindow, 
    OCIDSNConfiguration& in_configSettings)
{
    in_configSettings.GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "Show");

    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    // Show the dialog box and get if the user pressed OK or cancel.
    // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
    // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
    return (false != DialogBoxParam(
        DSProductHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_DSN_CONFIG),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&in_configSettings)));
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

            case WM_NOTIFY:
            {
                LRESULT nSel;

                UINT uNotify = ((LPNMHDR)lParam)->code;
                //Switching on the tab number thats returned
                switch (uNotify)
                {
                case TCN_SELCHANGE:
                {
                    nSel = SendMessage(hwndTabCtrl, TCM_GETCURSEL, 0, 0);
                    if (nSel == TAB_DRIVER)
                    {
                        ShowWindow(hwndDriverTab, SW_SHOW);
                        ShowWindow(hwndOptimizationTab, SW_HIDE);
                        ShowWindow(hwndMetadataTab, SW_HIDE);
                    }
                    else if (nSel == TAB_OPT)
                    {
                        ShowWindow(hwndDriverTab, SW_HIDE);
                        ShowWindow(hwndOptimizationTab, SW_SHOW);
                        ShowWindow(hwndMetadataTab, SW_HIDE);
                    }
                    else if (nSel == TAB_MTDT)
                    {
                        ShowWindow(hwndDriverTab, SW_HIDE);
                        ShowWindow(hwndOptimizationTab, SW_HIDE);
                        ShowWindow(hwndMetadataTab, SW_SHOW);
                    }
                }

                //Unexpected value returned from the notify
                default:
                {
                    returnValue = static_cast<INT_PTR> (false);
                    break;
                }
                }
                break;
            }

            case WM_COMMAND:
            {               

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

                    case IDC_BUTTON_TEST:
                    {
                        DoTestAction(hwndDlg);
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
    catch (DSSetupException& e)
    {
        const simba_wstring wErrMsg = e.GetErrorMsg();
        const simba_string errMsg = wErrMsg.GetAsUTF8();

        OCIDSNConfiguration* config = GET_CONF(hwndDlg, OCIDSNConfiguration);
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
        OCIDSNConfiguration* config = GET_CONF(hwndDlg, OCIDSNConfiguration);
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
INT_PTR OCIMainDialog::ActionProc_Pages(
    HWND hwndPage,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    INT_PTR returnValue = static_cast<INT_PTR>(true);
    HWND hwndDlg = GetParent(hwndPage);

    if (WM_COMMAND == message)
    {
        switch (LOWORD(wParam))
        {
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

            case IDC_ENABLE_STMT_CACHING:
            {
                CheckStmtCaching(hwndDlg);
                CheckEnableButtons(hwndDlg);
                break;
            }

            case IDC_CHECK_TNSNAME:
            {
                CheckEnableFieldsTns();
                CheckEnableButtons(hwndDlg);
            }

            case IDC_CHECK_USEEXTERNALCREDENTIALS:
            {
                CheckExternalCredentials();
                CheckEnableButtons(hwndDlg);
            }

            case IDC_EDIT_STMT_CACHE_SIZE:
            case IDC_EDIT_MEMLIM:
            case IDC_EDIT_QUERY_TIMEOUT:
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
                returnValue = static_cast<INT_PTR>(false);
                break;
            }
        }
    }
    else
    {
        returnValue = static_cast<INT_PTR>(false);
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::AddHwndResidPair(HWND in_hwnd, UINT in_ResID)
{
    HwndResPairs.push_back(HwndResPair(in_hwnd, in_ResID));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::ClearHwndResidPair()
{
    HwndResPairs.clear();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckEnableButtons(HWND in_dialogHandle)
{

    bool enableOK = !IsEditEmpty(hwndDriverTab, IDC_EDIT_DSN);

    if (!IsDlgButtonChecked(hwndDriverTab, IDC_CHECK_USEEXTERNALCREDENTIALS))
    {
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_UID);
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_PWD);
    }

    if (IsDlgButtonChecked(hwndDriverTab, IDC_CHECK_TNSNAME))
    {
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_TNSNAME);
    }
    else
    {
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_HOST);
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_PORT);
        enableOK = enableOK && !IsEditEmpty(hwndDriverTab, IDC_EDIT_SVCNAME);
    }

    enableOK = enableOK && !IsEditEmpty(hwndOptimizationTab, IDC_EDIT_MEMLIM) && !IsEditEmpty(hwndOptimizationTab, IDC_EDIT_QUERY_TIMEOUT);
    bool usecache = IsDlgButtonChecked(hwndOptimizationTab, IDC_ENABLE_STMT_CACHING);
    if (usecache)
    {
        enableOK = enableOK &&  !IsEditEmpty(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE);
    }

    // If any required fields are empty, then disable the OK and test button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), enableOK);
    EnableWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_TEST), enableOK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckEnableFieldsTns()
{
    bool usetns = IsDlgButtonChecked(hwndDriverTab, IDC_CHECK_TNSNAME);

    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_HOST), !usetns);
    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_PORT), !usetns);
    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_SVCNAME), !usetns);
    EnableWindow(GetDlgItem(hwndDriverTab, IDC_CHECK_USETCPS), !usetns);
    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_TNSNAME), usetns);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckExternalCredentials()
{
    bool useExternalCredentials = IsDlgButtonChecked(hwndDriverTab, IDC_CHECK_USEEXTERNALCREDENTIALS);

    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_PWD), !useExternalCredentials);
    EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_UID), !useExternalCredentials);

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::CheckStmtCaching(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    bool enableStmtCaching = IsDlgButtonChecked(hwndOptimizationTab, IDC_ENABLE_STMT_CACHING);

    EnableWindow(GetDlgItem(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE), enableStmtCaching);
    if (enableStmtCaching)
    {
        simba_wstring cacheSize = config->GetAttribute(STMT_CACHE_SIZE_KEY);
        if (cacheSize.IsEqual(L"") && stmtCacheSize.IsEqual(L""))
        {
            SetEditText(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE, NumberConverter::ConvertInt16ToWString(DEFAULT_STATEMENT_CACHE_SIZE));
        }
        else if (!(stmtCacheSize.IsEqual(L"") || stmtCacheSize.IsNull()))
        {
            SetEditText(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE, stmtCacheSize);
        }
        else
        {
            SetEditText(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE, cacheSize);
        }       
    }
    else
    {
        stmtCacheSize = GetEditText(hwndOptimizationTab, IDC_EDIT_STMT_CACHE_SIZE);
    }

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoCancelAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoCancelAction");

    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoLoggingDialogAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoLoggingDialogAction");

    DSLoggingDialog::Show(in_dialogHandle, *config);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoOkAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoOkAction");

    try
    {
        SaveSettings(in_dialogHandle);
        EndDialog(in_dialogHandle, true);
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
        
        // Clear the settings value to avoid loading disabled fields
        config->ClearMap();
    }
    catch (ErrorException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIMainDialog", 
            "DoOkAction",
            e);
        ShowErrorDialog(in_dialogHandle, e);

        // Clear the settings value to avoid loading disabled fields
        config->ClearMap();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::DoTestAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "DoTestAction");

    try
    {
        SaveSettings(in_dialogHandle);
        DSTestResultDialog::Show(in_dialogHandle, *config);

        // Clear the settings value to avoid loading disabled fields
        config->ClearMap();
    }
    catch (DSSetupException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "DoTestAction",
            "%s",
            e.GetErrorMsg());
        DSBaseDialog::ShowErrorDialog(in_dialogHandle, e.GetErrorMsg());

        // Clear the settings value to avoid loading disabled fields
        config->ClearMap();
    }
    catch (ErrorException& e)
    {
        config->GetLog()->LogError(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "DoTestAction",
            e);
        ShowErrorDialog(in_dialogHandle, e);

        // Clear the settings value to avoid loading disabled fields
        config->ClearMap();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam)
{
    // Store handle to connect information.
    OCIDSNConfiguration* config = reinterpret_cast<OCIDSNConfiguration*>(in_lParam);
    assert(config);

    SetProp(in_dialogHandle, DS_CONF_PROP, reinterpret_cast<HANDLE>(config));

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "Initialize");

    //Initialize the optional settings tabs
    hwndTabCtrl = GetDlgItem(in_dialogHandle, IDC_TAB);

    hwndDriverTab = CreateDialogParam(
        DSProductHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_TAB_DSN),
        in_dialogHandle,
        reinterpret_cast<DLGPROC>(ActionProc_Pages),
        in_lParam);
    hwndOptimizationTab = CreateDialogParam(
        DSProductHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_TAB_OPT),
        in_dialogHandle,
        reinterpret_cast<DLGPROC>(ActionProc_Pages),
        in_lParam);
    hwndMetadataTab = CreateDialogParam(
        DSProductHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_TAB_MTDT),
        in_dialogHandle,
        reinterpret_cast<DLGPROC>(ActionProc_Pages),
        in_lParam);



    TCITEM tci;
    CString string;

    tci.mask = TCIF_TEXT;
    DSResourceHelper::LoadStringResource(IDS_TITLE_TAB_DSN, string);
    tci.pszText = string.GetBuffer();
    TabCtrl_InsertItem(hwndTabCtrl, TAB_DRIVER, &tci);

    DSResourceHelper::LoadStringResource(IDS_TITLE_TAB_OPT, string);
    tci.pszText = string.GetBuffer();
    TabCtrl_InsertItem(hwndTabCtrl, TAB_OPT, &tci);

    DSResourceHelper::LoadStringResource(IDS_TITLE_TAB_MTDT, string);
    tci.pszText = string.GetBuffer();
    TabCtrl_InsertItem(hwndTabCtrl, TAB_MTDT, &tci);

    // Reset the vector before adding tab window handles [ORCL-543]
    OCIMainDialog::ClearHwndResidPair();

    OCIMainDialog::AddHwndResidPair(in_dialogHandle, IDD_DIALOG_DSN_CONFIG);
    OCIMainDialog::AddHwndResidPair(hwndDriverTab, IDD_DIALOG_TAB_DSN);
    OCIMainDialog::AddHwndResidPair(hwndOptimizationTab, IDD_DIALOG_TAB_OPT);
    OCIMainDialog::AddHwndResidPair(hwndMetadataTab, IDD_DIALOG_TAB_MTDT);

    DSBaseDialog::CenterDialog(in_dialogHandle);
    if (DSProductHelper::GetVendorName().IsEqual("Simba"))
    {
        // Only set the icon to the Simba one if the Vendor is Simba.
        DSBaseDialog::SetIcon(in_dialogHandle, IDI_ICON1);
    }
    InitializeText(in_dialogHandle, (CONFIG_CONNECTION == config->GetConfigType()));

    // Restrict the length of the edit boxes.
    SetMaxLength(hwndDriverTab, IDC_EDIT_DSN, DSDialogConsts::MaxDsnLength);
    SetMaxLength(hwndDriverTab, IDC_EDIT_DESC, DSDialogConsts::MaxDescLength);

    // Initialize Catalog Details Combo Box
    for (simba_size_t i = 0; i < (sizeof(CATALOG_DETAAILS_LITERAL) / sizeof(CATALOG_DETAAILS_LITERAL[0])); i++)
    {
        AddComboItem(hwndMetadataTab, IDC_COMBO_CATALOG_DETAILS, CATALOG_DETAAILS_LITERAL[i]);
    }

    // Intialize checked by default check-boxes
    CheckDlgButton(hwndMetadataTab, IDC_AUTO_IPD, BST_CHECKED);

    LoadSettings(in_dialogHandle);

    if (CONFIG_CONNECTION == config->GetConfigType())
    {
        config->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Showing a connection dialog.");


        EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_DESC), FALSE);

        // Hide some of the configuration settings and disable others if this is a connection
        // dialog.
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_TEST), FALSE);
        ShowWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_TEST), SW_HIDE);
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_LOGGING), FALSE);
        ShowWindow(GetDlgItem(in_dialogHandle, IDC_BUTTON_LOGGING), SW_HIDE);
    }
    else if (CONFIG_MODIFYDSN == config->GetConfigType())
    {
        config->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Modifying existing DSN.");

        // Disable editing the DSN name when not creating a new DSN.
        EnableWindow(GetDlgItem(hwndDriverTab, IDC_EDIT_DSN), FALSE);
    }
    else
    {
        config->GetLog()->LogTrace(
            LOG_NAMESPACE,
            "OCIMainDialog",
            "Initialize",
            "Creating a new DSN.");
    }

    // Enable/Disable edit fields according to using TNS
    CheckEnableFieldsTns();

    // Enable/Disable edit UID and PWD according to using External Credentials
    CheckExternalCredentials();

    // Enable/Disable edit statment cache size according to enable statement caching
    CheckStmtCaching(in_dialogHandle);

    // Check to make sure that the required fields are filled.
    CheckEnableButtons(in_dialogHandle);

    ShowWindow(hwndDriverTab, SW_SHOW);
    ShowWindow(hwndOptimizationTab, SW_HIDE);
    ShowWindow(hwndMetadataTab, SW_HIDE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::InitializeText(HWND in_dialogHandle, bool in_isConnDialog)
{
    CString string;

    if (in_isConnDialog)
    {
        DSResourceHelper::LoadStringResource(IDS_CONN_MAIN_TITLE, string);
    }
    else
    {
        DSResourceHelper::LoadStringResource(IDS_MAIN_TITLE, string);
    }
    string = CString((DSProductHelper::GetDriverName() + " ").GetAsPlatformString().c_str()) + string;
    SetWindowText(in_dialogHandle, string);

    CString version("v");
    version += VER_PRODUCTVERSION_STR;
#if (1 == PLATFORM_IS_64_BIT)
    DSResourceHelper::LoadStringResource(IDS_STATIC_VERSION_64, string);
#else
    DSResourceHelper::LoadStringResource(IDS_STATIC_VERSION_32, string);
#endif
    version += string;
    SetDlgItemText(in_dialogHandle, IDC_STATIC_VERSION, version);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::SaveSettings(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIMainDialog", "SaveSettings");

    // Driver Tab
    HWND hwnd = GetHwndFromResID(IDD_DIALOG_TAB_DSN);
    config->SetAttribute(DSN_CONFIG_KEY_DSN, GetEditText(hwnd, IDC_EDIT_DSN));
    config->SetAttribute(DS_DESC_KEY, GetEditText(hwnd, IDC_EDIT_DESC));
    config->SetAttributeCheckbox(USE_TNS_KEY, IsDlgButtonChecked(hwnd, IDC_CHECK_TNSNAME));
    config->SetAttributeCheckbox(USE_EXTERNAL_CREDENTIALS_KEY, IsDlgButtonChecked(hwnd, IDC_CHECK_USEEXTERNALCREDENTIALS));

    if (IsDlgButtonChecked(hwnd, IDC_CHECK_TNSNAME) == BST_CHECKED)
    {
        config->SetAttribute(TNS_KEY, GetEditText(hwnd, IDC_EDIT_TNSNAME));
    }
    else
    {
        config->SetAttribute(HOST_KEY, GetEditText(hwnd, IDC_EDIT_HOST));
        simba_wstring port = GetEditText(hwnd, IDC_EDIT_PORT);
        try
        {
            NumberConverter::ConvertWStringToUInt16(port, true);
            config->SetAttribute(DS_PORT_KEY, port);
        }
        catch (ErrorException&)
        {
            // Throwing common error from DSMessages.xml
            DSTHROWGEN1(L"DSInvalidPortError", DS_PORT_KEY);
        }
        config->SetAttribute(SERVICE_KEY, GetEditText(hwnd, IDC_EDIT_SVCNAME));
        config->SetAttributeCheckbox(USE_TCPS_KEY, IsDlgButtonChecked(hwnd, IDC_CHECK_USETCPS));
    }

    if (IsDlgButtonChecked(hwnd, IDC_CHECK_USEEXTERNALCREDENTIALS) == BST_UNCHECKED)
    {
        config->SetAttribute(UID_KEY, GetEditText(hwnd, IDC_EDIT_UID));
        const simba_wstring password = GetEditText(hwnd, IDC_EDIT_PWD).GetAsPlatformString();
        if (config->IsDSNConfiguration())
        {
            if (password.IsEmpty())
            {
                config->ClearAttribute(PWD_KEY);
            }
            else
            {
                // When configuring DSN, save encrypted password and clear other fields.
                EncryptionMethod encMethod = config->IsUserDSN() ? ENCRYPT_DPAPI_CURRENTUSER : ENCRYPT_DPAPI_LOCALMACHINE;
                simba_string encrypted;
                OracleODBCUtils::EncryptProperty(
                    password.GetAsPlatformString(),
                    encMethod,
                    encrypted);
                DEBUG_LOG(config->GetLog(), LOG_NAMESPACE, "OCIMainDialog", "SaveSettings",
                    config->IsUserDSN() ? "User DSN: Encrypting password for current user" :
                    "System or System/User DSN: Encrypting password for users on local machine");
                config->SetAttribute(PWDE_KEY, encrypted);
            }
            config->ClearAttribute(PWD_KEY);
        }
        else
        {
            config->SetAttribute(PWD_KEY, password);
        }
    }

    // Optimization Tab
    hwnd = GetHwndFromResID(IDD_DIALOG_TAB_OPT);
    simba_wstring dialogString;
    config->SetAttributeCheckbox(ENABLE_STMT_CACHE_KEY, IsDlgButtonChecked(hwnd, IDC_ENABLE_STMT_CACHING));
    if (IsDlgButtonChecked(hwnd, IDC_ENABLE_STMT_CACHING) == BST_CHECKED)
    {
        try {
            dialogString = GetEditText(hwnd, IDC_EDIT_STMT_CACHE_SIZE);
            if (dialogString.IsEmpty()) {
                OCITHROWGEN1("OCIInvalidStatementCacheSize", NumberConverter::ConvertUInt32ToWString(1));
            }
            const UINT16 statementCacheSizeVal = NumberConverter::ConvertStringToUInt16(dialogString.GetAsUTF8());

            if ((statementCacheSizeVal < 1))
            {
                OCITHROWGEN1("OCIInvalidStatementCacheSize", NumberConverter::ConvertUInt32ToWString(1));
            }
            else
            {
                config->SetAttribute(STMT_CACHE_SIZE_KEY, GetEditText(hwnd, IDC_EDIT_STMT_CACHE_SIZE));
            }

        }
        catch (...)
        {
            OCITHROWGEN2("OCIInvalidStatementCacheSize",
                NumberConverter::ConvertUInt32ToWString(1),
                NumberConverter::ConvertUInt32ToWString(MAX_STATEMENT_CACHE_SIZE));
        }
    }

    try {

        dialogString = GetEditText(hwnd, IDC_EDIT_MEMLIM);
        if (dialogString.IsEmpty()) {
            OCITHROWGEN2("OCIInvalidFetchBufferSize",
                NumberConverter::ConvertUInt32ToWString(MIN_FETCH_BUFFER_SIZE),
                NumberConverter::ConvertUInt32ToWString(MAX_FETCH_BUFFER_SIZE));
        }

        const UINT64 fetchBufferSizeVal = NumberConverter::ConvertStringToUInt32(dialogString.GetAsUTF8());

        if ((fetchBufferSizeVal < MIN_FETCH_BUFFER_SIZE || fetchBufferSizeVal > MAX_FETCH_BUFFER_SIZE))
        {
            OCITHROWGEN2("OCIInvalidFetchBufferSize",
                NumberConverter::ConvertUInt32ToWString(MIN_FETCH_BUFFER_SIZE),
                NumberConverter::ConvertUInt32ToWString(MAX_FETCH_BUFFER_SIZE));
        }
        else
        {
            config->SetAttribute(MEM_LIMIT_KEY, GetEditText(hwnd, IDC_EDIT_MEMLIM));
        }
    }

    catch (...)
    {
        OCITHROWGEN2("OCIInvalidFetchBufferSize",
            NumberConverter::ConvertUInt32ToWString(MIN_FETCH_BUFFER_SIZE),
            NumberConverter::ConvertUInt32ToWString(MAX_FETCH_BUFFER_SIZE));
    }
    
    try {

        dialogString = GetEditText(hwnd, IDC_EDIT_QUERY_TIMEOUT);
        if (dialogString.IsEmpty()) {
            OCITHROWGEN2("OCIInvalidQueryTimeout",
                NumberConverter::ConvertInt32ToWString(MIN_QUERY_TIMEOUT),
                NumberConverter::ConvertInt32ToWString(MAX_QUERY_TIMEOUT));
        }

        const INT32 fetchBufferSizeVal = NumberConverter::ConvertStringToInt32(dialogString.GetAsUTF8());

        if ((fetchBufferSizeVal < MIN_QUERY_TIMEOUT || fetchBufferSizeVal > MAX_QUERY_TIMEOUT))
        {
            OCITHROWGEN2("OCIInvalidQueryTimeout",
                NumberConverter::ConvertInt32ToWString(MIN_QUERY_TIMEOUT),
                NumberConverter::ConvertInt32ToWString(MAX_QUERY_TIMEOUT));
        }
        else
        {
            config->SetAttribute(QUERY_TIMEOUT_KEY, GetEditText(hwnd, IDC_EDIT_QUERY_TIMEOUT));
        }
    }

    catch (...)
    {
        OCITHROWGEN2("OCIInvalidQueryTimeout",
            NumberConverter::ConvertInt32ToWString(MIN_QUERY_TIMEOUT),
            NumberConverter::ConvertInt32ToWString(MAX_QUERY_TIMEOUT));
    }
    config->SetAttributeCheckbox(USE_DYNAMIC_BIND_BUFFER_KEY, IsDlgButtonChecked(hwnd, IDC_CHECK_USE_DYNAMIC_BIND_BUFFER));

    // Metadata Tab
    hwnd = GetHwndFromResID(IDD_DIALOG_TAB_MTDT);
    config->SetAttributeCheckbox(ENABLE_TABLE_TYPE_KEY, IsDlgButtonChecked(hwnd, IDC_ENABLE_TABLE_TYPE));
    config->SetAttributeCheckbox(AUTOMATIC_IPD_KEY, IsDlgButtonChecked(hwnd, IDC_AUTO_IPD));
    config->SetAttributeCheckbox(FORCE_SQL_WCHAR_SUPPORT, IsDlgButtonChecked(hwnd, IDC_FORCE_SQL_WCHAR));
    config->SetAttribute(CATALOG_DETAILS_KEY, CATALOG_DETAAILS_LITERAL[GetSelectedComboIndex(hwnd, IDC_COMBO_CATALOG_DETAILS)]);

    config->UpdateConfigurationMap();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::LoadSettings(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONF(in_dialogHandle, OCIDSNConfiguration);
    assert(config);
    simba_wstring key;

    // Driver Tab
    HWND hwnd = GetHwndFromResID(IDD_DIALOG_TAB_DSN);
    SetEditText(hwnd, IDC_EDIT_DSN, config->GetDSN());
    SetEditText(hwnd, IDC_EDIT_DESC, config->GetDescription());
    SetEditText(hwnd, IDC_EDIT_HOST, config->GetAttribute(HOST_KEY));
    SetEditText(hwnd, IDC_EDIT_PORT, config->GetAttribute(DS_PORT_KEY));
    SetEditText(hwnd, IDC_EDIT_SVCNAME, config->GetAttribute(SERVICE_KEY));
    SetValueToCheckBox(hwnd, IDC_CHECK_TNSNAME, config->GetAttribute(USE_TNS_KEY));
    SetEditText(hwnd, IDC_EDIT_TNSNAME, config->GetAttribute(TNS_KEY));
    SetEditText(hwnd, IDC_EDIT_UID, config->GetAttribute(UID_KEY));

    simba_wstring password = config->GetAttribute(PWD_KEY);
    if (password.IsEmpty() && !(password = config->GetAttribute(PWDE_KEY)).IsEmpty())
    {
        try
        {
            EncryptionMethod encMethod = config->IsUserDSN() ? ENCRYPT_DPAPI_CURRENTUSER : ENCRYPT_DPAPI_LOCALMACHINE;
            simba_string decrypted;
            OracleODBCUtils::DecryptProperty(
                password.GetAsPlatformString(),
                encMethod,
                decrypted);
            SetEditText(hwnd, IDC_EDIT_PWD, decrypted);
        }
        catch (ErrorException& e)
        {
            password.Clear();
            ShowErrorDialog(hwnd, e);
        }
    }
    else
    {
        SetEditText(hwnd, IDC_EDIT_PWD, password);
    }

    SetValueToCheckBox(hwnd, IDC_CHECK_USEEXTERNALCREDENTIALS, config->GetAttribute(USE_EXTERNAL_CREDENTIALS_KEY));
    SetValueToCheckBox(hwnd, IDC_CHECK_USETCPS, config->GetAttribute(USE_TCPS_KEY));

    // Optimization Tab
    hwnd = GetHwndFromResID(IDD_DIALOG_TAB_OPT);
    SetValueToCheckBox(hwnd, IDC_ENABLE_STMT_CACHING, config->GetAttribute(ENABLE_STMT_CACHE_KEY));
    SetEditText(hwnd, IDC_EDIT_STMT_CACHE_SIZE, config->GetAttribute(STMT_CACHE_SIZE_KEY));
    SetEditText(hwnd, IDC_EDIT_MEMLIM, config->GetAttribute(MEM_LIMIT_KEY));
    SetEditText(hwnd, IDC_EDIT_QUERY_TIMEOUT, config->GetAttribute(QUERY_TIMEOUT_KEY));
    SetValueToCheckBox(hwnd, IDC_CHECK_USE_DYNAMIC_BIND_BUFFER, config->GetAttribute(USE_DYNAMIC_BIND_BUFFER_KEY));

    // Metadata Tab
    hwnd = GetHwndFromResID(IDD_DIALOG_TAB_MTDT);
    SetValueToCheckBox(hwnd, IDC_ENABLE_TABLE_TYPE, config->GetAttribute(ENABLE_TABLE_TYPE_KEY));
    SetValueToCheckBox(hwnd, IDC_AUTO_IPD, config->GetAttribute(AUTOMATIC_IPD_KEY));
    SetValueToCheckBox(hwnd, IDC_FORCE_SQL_WCHAR, config->GetAttribute(FORCE_SQL_WCHAR_SUPPORT));
    simba_wstring catalogDetails = config->GetAttribute(CATALOG_DETAILS_KEY);
    SendDlgItemMessage(hwnd, IDC_COMBO_CATALOG_DETAILS, CB_SETCURSEL, OracleODBCUtils::ParseCatalogDetails(catalogDetails), 0);

}

////////////////////////////////////////////////////////////////////////////////////////////////////
HWND OCIMainDialog::GetHwndFromResID(UINT in_resID)
{
    for (int i = 0; i < HwndResPairs.size(); i++)
    {
        if (HwndResPairs[i].resID == in_resID)
        {
            return HwndResPairs[i].hwnd;
        }
    }
    return NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMainDialog::SetValueToCheckBox(HWND in_dialogHandle, const int& in_keyValue, simba_wstring in_value)
{
    if (in_value.IsEqual("1"))
    {
        CheckDlgButton(in_dialogHandle, in_keyValue, BST_CHECKED);
    }
}
