// =================================================================================================
///  @file ACPDesktop.java
///
///  Implementation of the Class ACPDesktop.
///
///  Copyright (C) 2020 Simba Technologies Incorporated
// =================================================================================================

package adapterconnectionprep;

import core.ConfigurationProperties;
import core.MGSGlobalConfig;
import core.MGSGlobalHelper;
import core.MGSTestUtils;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;
import org.openqa.selenium.By;
import org.openqa.selenium.support.ui.ExpectedConditions;
import org.openqa.selenium.support.ui.WebDriverWait;

import e2e.Constants.Constants;
import e2e.Constants.ConstantsSideBar.TAB_TAGS;

import java.io.IOException;

@RunWith(JUnit4.class)
public class ACPDesktop extends ACPBase
{
    @Override
    public void before() throws Exception
    {
        super.before();
        
        // Move directly to the tab.
        MGSTestUtils.navigateSideBar(m_mgs, TAB_TAGS.ADAPTER);
    }

    /*
     * Tests  ======================================================================================
     */
    @Test
    public void setup() throws Exception
    {
        String pathToNewCatalog = String.format("file:///%s/catalogs/%s", Constants.SCRIPT_BASE, "AdapterCatalogValidPackage.json");
        MGSTestUtils.replaceCatalog(m_mgs, pathToNewCatalog);

        if (System.getProperty("os.name").startsWith("Windows"))
        {
            System.out.println("Installing Oracle ODBC Test Adapter...");
            installAdapterAddLicense(ACPConstants.ORACLE_WIN_ADAPTER_64_PATH, ACPConstants.ORACLE_WIN_LIC_PATH);
        }
        else
        {
            MGSTestUtils.replaceGSAConnectionTimeout(m_mgs, "7200");
           
            System.out.println("Installing Oracle ODBC Test Adapter...");
            installAdapterAddLicense(ACPConstants.ORACLE_MAC_ADAPTER_PATH, ACPConstants.ORACLE_MAC_LIC_PATH);
        }

        // create oracle connection profile
        ConfigurationProperties OracleProps = new ConfigurationProperties();

        OracleProps.addProperty("#UID #input-text", ACPConstants.ORACLE_AUTH_UID);
        OracleProps.addProperty("#PWD #input-text", ACPConstants.ORACLE_AUTH_PWD);
        
        OracleProps.addProperty("#SVC #input-text", ACPConstants.ORACLE_SVC);
        OracleProps.addProperty("#HOST #input-text", ACPConstants.ORACLE_GDSN_SECURE_HOST);
        OracleProps.addProperty("#PORT #input-text", ACPConstants.ORACLE_PORT);


        createGDSN(false,
                "Bamboo DSN",
                ACPConstants.ORACLE_ADAPTER_TITLE,
                true, OracleProps,"");
    }
}
