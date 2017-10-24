//==================================================================================================
///  @file OCITestResultDialog.cpp
///
///  Implementation of the class OCITestResultDialog.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCITestResultDialog.h"

#include "DSBaseResource.h"
#include "ILogger.h"
#include "OCIDialogConsts.h"
#include "OCIResourceHelper.h"
#include "OCISetupException.h"
#include "ODBCConnection.h"
#include "OracleODBCUtils.h"
#include "resource.h"

#include <atlstr.h>

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace std; 

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCITestResultDialog::Show(HWND in_parentWindow, TestSettings& in_settings)
{
    assert(in_settings.m_log);
    in_settings.m_log->LogFunctionEntrance(LOG_NAMESPACE, "OCITestResultDialog", "Show");

    // Use the windows functions to show a dialog box which returns true if the user OK'ed it, 
    // false otherwise.

    // Show the dialog box and get if the user pressed OK or cancel.
    // MAINTENANCE NOTE: "false !=" is added to avoid compiler warning:
    // warning C4800: 'INT_PTR' : forcing value to bool 'true' or 'false' (performance warning)
    return (false != DialogBoxParam(
        OCIResourceHelper::GetModuleInstance(),
        MAKEINTRESOURCE(IDD_DIALOG_TESTRESULT_1),
        in_parentWindow,
        reinterpret_cast<DLGPROC>(ActionProc),
        reinterpret_cast<LPARAM>(&in_settings)));
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
INT_PTR OCITestResultDialog::ActionProc(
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

        TestSettings* config = GET_CONFIG(hwndDlg, TestSettings);
        assert(config);
        config->m_log->LogError(
            LOG_NAMESPACE,
            "OCITestResultDialog",
            "ActionProc",
            "%s",
            errMsg.c_str());
        ShowErrorDialog(hwndDlg, wErrMsg);
    }
    catch (ErrorException& e)
    {
        TestSettings* config = GET_CONFIG(hwndDlg, TestSettings);
        assert(config);
        config->m_log->LogError(
            LOG_NAMESPACE,
            "OCITestResultDialog",
            "ActionProc",
            e);
        ShowErrorDialog(hwndDlg, e);
    }

    return returnValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITestResultDialog::DoOkAction(HWND in_dialogHandle)
{
    TestSettings* config = GET_CONFIG(in_dialogHandle, TestSettings);
    assert(config);

    config->m_log->LogFunctionEntrance(LOG_NAMESPACE, "OCITestResultDialog", "DoOkAction");

    EndDialog(in_dialogHandle, true);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITestResultDialog::Initialize(HWND in_dialogHandle, LPARAM in_lParam)
{
    TestSettings* settings = reinterpret_cast<TestSettings*>(in_lParam);
    assert(settings);
    SetProp(in_dialogHandle, CONF_PROP, reinterpret_cast<HANDLE>(settings));

    settings->m_log->LogFunctionEntrance(LOG_NAMESPACE, "OCITestResultDialog", "Initialize");

    OCIBaseDialog::CenterDialog(in_dialogHandle);
	if (DSProductHelper::GetVendorName().IsEqual("Simba"))
	{
		// Only set the icon to the Simba one if the Vendor is Simba.
		OCIBaseDialog::SetIcon(in_dialogHandle, IDI_ICON1);
	}
    InitializeText(in_dialogHandle);

    simba_wstring resultDetail;
    try
    {
        SetCursorHourglass();

        simba_wstring connString = settings->GenerateConnectionString();
        settings->m_log->LogInfo(
            LOG_NAMESPACE, 
            "OCITestResultDialog", 
            "Initialize",
            "Test with connection string: '%s'",
            connString.GetAsPlatformString().c_str());

        ODBCConnection connection;
        connection.Connect(connString);

        settings->m_log->LogInfo(
            LOG_NAMESPACE, 
            "OCITestResultDialog", 
            "Initialize",
            "Test connected successfully.");

        resultDetail = OCIResourceHelper::LoadStringResource(IDS_TEST_SUCCESS_1);
    }
    catch (ErrorException& e)
    {
        simba_wstring errorMsg = GetErrorMessage(e);
        settings->m_log->LogError(
            LOG_NAMESPACE, 
            "OCITestResultDialog", 
            "Initialize", 
            "%s", 
            errorMsg.GetAsPlatformString().c_str());
        resultDetail = OCIResourceHelper::LoadStringResource(IDS_TEST_FAILURE_1) + errorMsg;
    }

    SetCursorArrow();

    // Set the text boxes.
    SetEditText(in_dialogHandle, IDC_EDIT_TESTRESULT_1, resultDetail);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITestResultDialog::InitializeText(HWND in_dialogHandle)
{
    CString string;
    OCIResourceHelper::LoadStringResource(IDS_TEST_RESULT_TITLE_1, string);
    SetWindowText(in_dialogHandle, string);

    OCIResourceHelper::LoadStringResource(IDS_BUTTON_OK_1, string);
    SetDlgItemText(in_dialogHandle, IDOK, string);
}
