package com.simba.ociclientplugin.sources;

import com.simba.dsi.core.utilities.impl.future.TimeSpanJDBCDataSource;
import com.simba.ociclientplugin.Plugin;
import com.simba.serverdsiiplugin.data.Deserializer;
import com.simba.serverdsiiplugin.data.DeserializerBuilder;
import com.simba.serverdsiiplugin.data.ReadableUInt8Field;
import com.simba.serverdsiiplugin.data.ReadableUInt32Field;
import com.simba.serverdsiiplugin.data.DeserializerBuilder.EventHandler;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;

public class IntervalDSJDBCDataSourceAdapter extends TimeSpanJDBCDataSource {
    
    private static final EventHandler s_noOpEventHandler = new EventHandler()
    {
        @Override
        public void onCleared() throws PluginException
        {
            // Do nothing.
        }

        @Override
        public void onRowsDeserialized(int rows) throws PluginException
        {
            // Do nothing.
        }

        @Override
        public void onRowChanged(int row) throws PluginException
        {
            // Do nothing.
        }
    };
    
    private final ReadableUInt32Field m_dayField;
    private final ReadableUInt32Field m_hourField;
    private final ReadableUInt32Field m_minuteField;
    private final ReadableUInt32Field m_secondField;
    private final ReadableUInt32Field m_fractionField;
    private final ReadableUInt8Field m_isNegativeField;
    private final Deserializer m_deserializer;

    public IntervalDSJDBCDataSourceAdapter(DeserializerBuilder builder, TypeMetadata meta, IWarningListener warningListener) throws PluginException
    {
        super(warningListener, meta, Plugin.getConversionConfig());
        
        m_dayField = builder.addUInt32Field();
        m_hourField = builder.addUInt32Field();
        m_minuteField = builder.addUInt32Field();
        m_secondField = builder.addUInt32Field();
        m_fractionField = builder.addUInt32Field();
        m_isNegativeField = builder.addUInt8Field();
        m_deserializer = builder.build(false, s_noOpEventHandler);
        
    }
    
    @Override
    public final DSITimeSpan get() throws ErrorException
    {
        if (m_deserializer.isNull())
        {
            return null;
        }
        
        return new DSITimeSpan(
            getSqlType(),
            (int)m_dayField.getUInt32(),
            (int)m_hourField.getUInt32(),
            (int)m_minuteField.getUInt32(),
            (int)m_secondField.getUInt32(),
            (int)m_fractionField.getUInt32(),
            m_isNegativeField.getBoolean());
    }

}
