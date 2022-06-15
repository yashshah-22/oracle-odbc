// =================================================================================================
///  @file ACPConstants.java
///
///  Implementation of the Class ACPConstants.
///
///  Copyright (C) 2019 Simba Technologies Incorporated
// =================================================================================================

package adapterconnectionprep;

import core.MGSGlobalHelper;

public class ACPConstants
{
    public static final String GMS_HOST = MGSGlobalHelper.isGatewayEnterprise() ? "192.168.222.45" : "192.168.222.51";

    public static final String GMS_PORT = "9999";

    // --------------- Oracle ODBC ---------------
    /**
     * The Oracle ODBC adapter version.
     */
    public static final String ORACLE_VERSION = "1.0.0.1000";
    /**
     * The flag to check for angles for oracle
     */
    public static final boolean IS_A4O = System.getenv("DRV_PRODUCT").equals("SIMBA_AORC");;
    /**
     * The Oracle ODBC adapter name.
     */
    public static final String ORACLE_NAME = IS_A4O ? "SimbaAnglesForOracleAdapter" : "SimbaOracleAdapter";

    /**
     * The path to the Oracle ODBC Adapter 64-bit.
     */
    public static final String ORACLE_WIN_ADAPTER_64_PATH = System.getProperty("user.dir") + "\\Adapters\\windows\\" + ACPConstants.ORACLE_NAME + "_" + ACPConstants.ORACLE_VERSION + "_Win64.zip";

    /**
     * The path to the Oracle ODBC Adapter for Mac.
     */
    public static final String ORACLE_MAC_ADAPTER_PATH = System.getProperty("user.dir") + "/Adapters/mac/" + ACPConstants.ORACLE_NAME + "_" + ACPConstants.ORACLE_VERSION + "_OSX_universal.tar.gz";

    /**
     * Oracle ODBC license file name.
     */
    public static final String ORACLE_LICENSE_FILE = IS_A4O ? "GatewayAnglesForOracleAdapter.lic" : "GatewayOracleAdapter.lic";

    /**
     * The Oracle ODBC license path.
     */
    public static final String ORACLE_WIN_LIC_PATH = System.getProperty("user.dir") + "\\Licenses\\Oracle\\windows\\perpetual\\" + ACPConstants.ORACLE_LICENSE_FILE;

    public static final String ORACLE_MAC_LIC_PATH = System.getProperty("user.dir") + "/Licenses/Oracle/mac/perpetual/" + ACPConstants.ORACLE_LICENSE_FILE;

    /**
     * Title.
     */
    public static final String ORACLE_ADAPTER_TITLE = IS_A4O ? "Angles for Oracle" : "Oracle";

    /**
     * Oracle ODBC Host
     */
    public static final String ORACLE_GDSN_SECURE_HOST = "10.54.3.57";

    /**
     * Oracle ODBC AUTH Settings
     */

    public static final String ORACLE_AUTH_UID = "ssltest";

    public static final String ORACLE_AUTH_PWD = "Sunshine4u";
    
    /**
     * Oracle ODBC Compulsory Properties
     */
     
     public static final String ORACLE_SVC = "orcl.simba.ad";
     
     public static final String ORACLE_PORT = "1521";
}
