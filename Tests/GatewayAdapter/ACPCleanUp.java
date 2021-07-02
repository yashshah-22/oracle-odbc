// =================================================================================================
///  @file ACPCleanUp.java
///
///  Implementation of the Class ACPCleanUp.
///
///  Copyright (C) 2020 Simba Technologies Incorporated
// =================================================================================================

package adapterconnectionprep;

import core.MGSGlobalHelper;
import core.MGSTestUtils;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;

import java.io.IOException;

@RunWith(JUnit4.class)
public class ACPCleanUp extends ACPBase
{
    private final String[] GDSNList = {"Bamboo DSN"};

    @Override
    public void before() throws Exception
    {
        super.before();

        setupSSLAndGMS();
    }

    /*
     * Tests  ======================================================================================
     */
    @Test
    public void setup() throws IOException
    {

        for (String gdsn : GDSNList)
        {
            MGSTestUtils.DeleteGDSNFromServer(gdsn, "", ACPConstants.GMS_HOST, ACPConstants.GMS_PORT);
        }
    }
}
