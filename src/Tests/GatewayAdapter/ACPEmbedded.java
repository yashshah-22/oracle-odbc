// =================================================================================================
///  @file ACPEmbedded.java
///
///  Implementation of the Class ACPEmbedded.
///
///  Copyright (C) 2019-2020 Simba Technologies Incorporated
// =================================================================================================

package adapterconnectionprep;

import core.ConfigurationProperties;
import core.MGSTestUtils;
import e2e.Constants.ConstantsSideBar;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;

import java.io.IOException;

@RunWith(JUnit4.class)
public class ACPEmbedded extends ACPBase
{
    @Override
    public void before() throws Exception
    {
        super.before();

        setupSSLAndGMS();
        MGSTestUtils.selectLatestGMS(m_mgs, true);

        // Move directly to the tab.
        MGSTestUtils.navigateSideBar(m_mgs, ConstantsSideBar.TAB_TAGS.GDSN);
    }

    /*
     * Tests  ======================================================================================
     */
    @Test
    public void setup() throws IOException
    {
        // create sql server connection profile
        ConfigurationProperties OracleProps = new ConfigurationProperties();

        OracleProps.addProperty("#UID #input-text", ACPConstants.ORACLE_AUTH_UID);
        OracleProps.addProperty("#PWD #input-text", ACPConstants.ORACLE_AUTH_PWD);

        createGDSN(false,
                "Bamboo DSN",
                ACPConstants.ORACLE_ADAPTER_TITLE,
                true, OracleProps,
                "#AuthenticationType .btn-group-toggle.btn-group > .btn:nth-child(1)");
    }
}
