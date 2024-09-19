package com.simba.ociclientplugin;

import java.util.Collections;
import java.util.Date;
import java.util.Set;
import java.util.UUID;

import com.simba.dsi.core.impl.DSILogger;
import com.simba.serverdsiiplugin.Plugin;
import com.simba.serverdsiiplugin.PluginFactory;
import com.simba.serverdsiiplugin.PluginFactorySource;
import com.simba.serverdsiiplugin.WarningListener;
import com.simba.support.ILogger;
import com.simba.support.LogLevel;
import com.simba.support.LogUtilities;
import com.simba.support.exceptions.DiagState;
import com.simba.support.exceptions.ErrorException;

public class PluginFactorySourceImpl implements PluginFactorySource
{
    private final int RELEASE_YEAR = 2022;
    private final int RELEASE_MONTH = 9;
    private final int RELEASE_DAY_OF_MONTH = 30;
    private final int DATE_YEAR_OFFSET = 1900;
    private final UUID s_ociClientType = UUID.fromString("02af2520-5c2c-4ae8-be08-a1ed21739b91");
    
    @Override
    public PluginFactory getFactoryFor(UUID in_dsiiType)
    {
        ILogger logger = new DSILogger(
                "OCICustomPlugin.log",
                LogLevel.TRACE);
        ErrorException error = new ErrorException(
                DiagState.DIAG_GENERAL_WARNING, 
                0, 
                "ENTERED getFactoryFor!");
        LogUtilities.logDebug(error, logger);
        if (s_ociClientType.equals(in_dsiiType))
        {
            return new PluginFactory()
            {
                @Override
                public Set<String> getSupportedDSIIVersions()
                {
                    return Collections.singleton("1.0");
                }
                
                @SuppressWarnings("deprecation")
                @Override
                public Date getReleaseDate()
                {
                    return new Date(
                        RELEASE_YEAR - DATE_YEAR_OFFSET,
                        RELEASE_MONTH,
                        RELEASE_DAY_OF_MONTH);
                }
                
                @Override
                public Plugin createInstance(
                    String dsiiVersion,
                    String dsiiConfig,
                    WarningListener warningListener)
                {
                    return new com.simba.ociclientplugin.Plugin(dsiiVersion);
                }
            };
        }
        
        return null;
    }
}
