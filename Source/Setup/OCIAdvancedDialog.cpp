//==================================================================================================
///  @file OCIAdvancedDialog.cpp
///
///  Implementation of the class OCIAdvancedDialog.
///
///  Copyright (C) 2018 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIAdvancedDialog.h"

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

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIAdvancedDialog::Show(HWND in_parentWindow, OCIDSNConfiguration& in_configSettings)
{
    in_configSettings.GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIAdvancedDialog", "Show");

    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    return (false != DialogBoxParam(
        OCIResourceHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_ADVANCED_1),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&in_configSettings)));
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCIAdvancedDialog::ActionProc(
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
            if ((HIWORD(wParam) == BN_CLICKED) && (IDC_ENABLE_STMT_CACHING == LOWORD(wParam)))
            {
                bool enablestatementcaching = IsDlgButtonChecked(hwndDlg, IDC_ENABLE_STMT_CACHING);
                EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_STMT_CACHE_SIZE), enablestatementcaching);
                CheckEnableButtons(hwndDlg);
                break;
            }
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
            case IDC_ENABLE_STMT_CACHING:
            case IDC_EDIT_STMT_CACHE_SIZE:
            case IDC_EDIT_MEMLIM:
            case IDC_EDIT_ROUNDTRIPTIMEOUT:
            {
                // Only changes to required fields will be checked for disabling/enabling of 
                // OK button.
                // Enable/Disable the OK button if required fields are filled/empty.
                CheckEnableButtons(hwndDlg);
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
            "OCIAdvancedDialog",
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
            "OCIAdvancedDialog",
            "ActionProc",
            e);
        ShowErrorDialog(hwndDlg, e);
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIAdvancedDialog::CheckEnableButtons(HWND in_dialogHandle)
{
    bool enableOK = true;
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);
    enableOK = !IsEditEmpty(in_dialogHandle, IDC_EDIT_MEMLIM) && !IsEditEmpty(in_dialogHandle, IDC_EDIT_ROUNDTRIPTIMEOUT);
    bool usecache = IsDlgButtonChecked(in_dialogHandle, IDC_ENABLE_STMT_CACHING);
    if (usecache)
    {
        enableOK = !IsEditEmpty(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE);
    }
    // If any required fields are empty, then disable the OK button.
    EnableWindow(GetDlgItem(in_dialogHandle, IDOK), enableOK);
}



////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIAdvancedDialog::DoCancelAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);

    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIAdvancedDialog", "DoCancelAction");

    EndDialog(in_dialogHandle, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIAdvancedDialog::DoOkAction(HWND in_dialogHandle)
{
    OCIDSNConfiguration* config = GET_CONFIG(in_dialogHandle, OCIDSNConfiguration);
    assert(config);
    simba_wstring dialogString;
    config->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIAdvancedDialog", "DoOkAction");
    config->SetEnableStmtCaching(IsDlgButtonChecked(in_dialogHandle, IDC_ENABLE_STMT_CACHING));
    config->SetDisableDefaultAutoIPD(IsDlgButtonChecked(in_dialogHandle, IDC_DISABLE_DEFAULT_AUTO_IPD));
    if (config->GetEnableStmtCache())
    {
        try {
            dialogString = GetEditText(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE);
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
                config->SetStmtCacheSize(GetEditText(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE));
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

        dialogString = GetEditText(in_dialogHandle, IDC_EDIT_MEMLIM);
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
            config->SetMemlim(GetEditText(in_dialogHandle, IDC_EDIT_MEMLIM));
        }
    }

    catch (...)
    {
        OCITHROWGEN2("OCIInvalidFetchBufferSize", 
            NumberConverter::ConvertUInt32ToWString(MIN_FETCH_BUFFER_SIZE), 
            NumberConverter::ConvertUInt32ToWString(MAX_FETCH_BUFFER_SIZE));
    }

    try {
        dialogString = GetEditText(in_dialogHandle, IDC_EDIT_ROUNDTRIPTIMEOUT);
        if (dialogString.IsEmpty()) {
            OCITHROWGEN2("OCIInvalidRoundTripTimeout", 
                NumberConverter::ConvertInt32ToWString(MIN_ROUND_TRIP_TIMEOUT),
                NumberConverter::ConvertUInt32ToWString(MAX_ROUND_TRIP_TIMEOUT));
        }

     const INT32 roundTripTimeoutVal = NumberConverter::ConvertStringToInt32(dialogString.GetAsUTF8());
       
        if ((roundTripTimeoutVal < MIN_ROUND_TRIP_TIMEOUT || roundTripTimeoutVal > MAX_ROUND_TRIP_TIMEOUT))
        {
            OCITHROWGEN2("OCIInvalidRoundTripTimeout",
                NumberConverter::ConvertInt32ToWString(MIN_ROUND_TRIP_TIMEOUT),
                NumberConverter::ConvertUInt32ToWString(MAX_ROUND_TRIP_TIMEOUT));
        }
        else
        {
           config->SetRoundTripTimeout(GetEditText(in_dialogHandle, IDC_EDIT_ROUNDTRIPTIMEOUT));
        }
    }
    catch (...)
    {
        OCITHROWGEN2("OCIInvalidRoundTripTimeout",
            NumberConverter::ConvertInt32ToWString(MIN_ROUND_TRIP_TIMEOUT), 
            NumberConverter::ConvertUInt32ToWString(MAX_ROUND_TRIP_TIMEOUT));
    }
    EndDialog(in_dialogHandle, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIAdvancedDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam)
{
    // Store handle to connect information.
    OCIDSNConfiguration* settings = reinterpret_cast<OCIDSNConfiguration*>(in_lParam);
    assert(settings);
    SetProp(in_dialogHandle, CONF_PROP, reinterpret_cast<HANDLE>(settings));

    settings->GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIAdvancedDialog", "Initialize");

    OCIBaseDialog::CenterDialog(in_dialogHandle);
    if (DSProductHelper::GetVendorName().IsEqual("Simba"))
    {
        // Only set the icon to the Simba one if the Vendor is Simba.
        OCIBaseDialog::SetIcon(in_dialogHandle, IDI_ICON1);
    }
    SetEditText(in_dialogHandle, IDC_EDIT_MEMLIM, settings->GetMemlim());
    SetEditText(in_dialogHandle, IDC_EDIT_ROUNDTRIPTIMEOUT, settings->GetRoundTripTimeout());
    CheckDlgButton(in_dialogHandle, IDC_ENABLE_STMT_CACHING, settings->GetEnableStmtCache() ? BST_CHECKED : BST_UNCHECKED);
    SetEditText(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE, settings->GetStmtCacheSize());
    if (settings->GetEnableStmtCache())
    {
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE), TRUE);

    }
    else
    {
        EnableWindow(GetDlgItem(in_dialogHandle, IDC_EDIT_STMT_CACHE_SIZE), FALSE);

    }
    CheckDlgButton(in_dialogHandle, IDC_DISABLE_DEFAULT_AUTO_IPD, settings->GetDisableDefaultAutoIPD() ? BST_CHECKED : BST_UNCHECKED);

}

////////////////////////////////////////////////////////////////////////////////////////////////////
