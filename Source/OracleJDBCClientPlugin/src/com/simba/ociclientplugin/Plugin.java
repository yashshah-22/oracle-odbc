package com.simba.ociclientplugin;

import java.sql.SQLWarning;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

import com.simba.serverdsiiplugin.WarningListener;
import com.simba.serverdsiiplugin.data.DataSink;
import com.simba.serverdsiiplugin.data.DataSource;
import com.simba.serverdsiiplugin.data.DeserializerBuilder;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.serverdsiiplugin.metadata.TypeMetadata;
import com.simba.support.ILogger;
import com.simba.support.IMessageSource;
import com.simba.support.IWarningListener;
import com.simba.support.LogLevel;
import com.simba.support.Warning;
import com.simba.dsi.core.impl.DSILogger;
import com.simba.dsi.core.utilities.impl.future.ConversionConfig;
import com.simba.ociclientplugin.sinks.SinkFactory;
import com.simba.ociclientplugin.sources.SourceFactory;

public final class Plugin implements com.simba.serverdsiiplugin.Plugin
{
    private final String m_version;
    private final AtomicBoolean m_isClosed = new AtomicBoolean();
    private static final ConversionConfig s_conversionConfig = new ConversionConfig() {
        @Override
        public boolean padLeadingIntervalFields() {
            return false;
        }
    };
    
    public Plugin(String in_version)
    {
        m_version = in_version;
    }
    
    @Override
    public String getVersion()
    {
        return m_version;
    }
    
    public static ConversionConfig getConversionConfig()
    {
        return s_conversionConfig;
    }

    @Override
    public DataSource createDataSource(
        TypeMetadata columnOrParamMeta,
        DeserializerBuilder builder,
        WarningListener listener)
    {
        checkIfClosed();
        try
        {
            return SourceFactory.create(
                this,
                columnOrParamMeta,
                builder,
                toSenListener(listener));
        }
        catch (Exception e)
        {
            throw new RuntimeException(e);
        }
    }

    @Override
    public DataSink createDataSink(
        TypeMetadata columnOrParamMeta,
        SerializerBuilder builder,
        WarningListener listener) throws PluginException
    {
        checkIfClosed();
        return SinkFactory.create(
            this,
            columnOrParamMeta,
            builder,
            toSenListener(listener));
    }

    @Override
    public void close()
    {
        m_isClosed.set(true);
    }
    
    public void checkIfClosed()
    {
        if (m_isClosed.get())
        {
            throw new RuntimeException("Closed!");
        }
    }

    private static IWarningListener toSenListener(final WarningListener in_listener)
    {
        return new IWarningListener()
        {
            @Override
            public void setLocale(Locale locale)
            {
                throw new RuntimeException("Not supported!");
            }
            
            @Override
            public void postWarning(Warning warning)
            {
                in_listener.postWarning(
                    new SQLWarning(
                        warning.getMessage(),
                        warning.getCustomState(),
                        warning.getNativeErrorCode()));
            }
            
            @Override
            public List<Warning> getWarnings()
            {
                return Collections.emptyList();
            }
            
            @Override
            public IMessageSource getMessageSource()
            {
                throw new RuntimeException("Not supported!");
            }
            
            @Override
            public Locale getLocale()
            {
                throw new RuntimeException("Not supported!");
            }
        };
    }
}
