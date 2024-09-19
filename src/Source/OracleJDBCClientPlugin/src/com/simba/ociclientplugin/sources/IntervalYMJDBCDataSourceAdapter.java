package com.simba.ociclientplugin.sources;

import com.simba.dsi.core.utilities.impl.future.MonthSpanJDBCDataSource;
import com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration;
import com.simba.dsi.dataengine.utilities.DSIMonthSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.ociclientplugin.Plugin;
import com.simba.serverdsiiplugin.data.Deserializer;
import com.simba.serverdsiiplugin.data.DeserializerBuilder;
import com.simba.serverdsiiplugin.data.ReadableUInt32Field;
import com.simba.serverdsiiplugin.data.ReadableUInt8Field;
import com.simba.serverdsiiplugin.data.DeserializerBuilder.EventHandler;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;

public class IntervalYMJDBCDataSourceAdapter extends MonthSpanJDBCDataSource {
    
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
    
    private final ReadableUInt32Field m_yearField;
    private final ReadableUInt32Field m_monthField;
    private final ReadableUInt8Field m_isNegativeField;
    private final Deserializer m_deserializer;
    
    public IntervalYMJDBCDataSourceAdapter(DeserializerBuilder builder, TypeMetadata meta, IWarningListener warningListener) throws PluginException
    {
        super(warningListener, meta, Plugin.getConversionConfig());
        m_yearField = builder.addUInt32Field();
        m_monthField = builder.addUInt32Field();
        m_isNegativeField = builder.addUInt8Field();
        m_deserializer = builder.build(false, s_noOpEventHandler);
    }
    
    @Override
    public DSIMonthSpan get() throws ErrorException
    {
        if (m_deserializer.isNull())
        {
            return null;
        }
        
        return new DSIMonthSpan(
            getSqlType(),
            (int)m_yearField.getUInt32(),
            (int)m_monthField.getUInt32(),
            m_isNegativeField.getBoolean());
    }


}
