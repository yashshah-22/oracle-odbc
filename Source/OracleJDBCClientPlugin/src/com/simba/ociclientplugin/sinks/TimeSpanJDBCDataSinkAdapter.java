package com.simba.ociclientplugin.sinks;

import com.simba.dsi.core.utilities.impl.future.TimeSpanJDBCDataSink;
import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.ociclientplugin.Plugin;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;

public abstract class TimeSpanJDBCDataSinkAdapter extends TimeSpanJDBCDataSink implements IJDBCDataSink
{
    protected static abstract class TimeSpanSerializer extends SpanSerializer
    {
        public void set(DSITimeSpan toSet)
        {
            if (toSet == null)
            {
                SetNull();
            }
            else
            {
                setSignField(toSet.isNegative());
            }
        }
    }
    
    private final TimeSpanSerializer m_serializer;
    
    protected TimeSpanJDBCDataSinkAdapter(
        TimeSpanSerializer serializer,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(warningListener, meta, Plugin.getConversionConfig());
        if (serializer == null) throw null;
        m_serializer = serializer;
    }
    
    protected final TimeSpanSerializer getSerializer()
    {
        return m_serializer;
    }

    @Override
    protected final void doSet(DSITimeSpan toSet) throws ErrorException
    {
        getSerializer().set(toSet);
    }
}
