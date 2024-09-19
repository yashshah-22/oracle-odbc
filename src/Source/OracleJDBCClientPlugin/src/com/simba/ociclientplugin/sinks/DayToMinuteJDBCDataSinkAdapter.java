package com.simba.ociclientplugin.sinks;

import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt32Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;

public class DayToMinuteJDBCDataSinkAdapter extends DayToHourJDBCDataSinkAdapter
    implements IJDBCDataSink
{
    protected static class Serializer extends DayToHourJDBCDataSinkAdapter.Serializer
    {
        private final WriteableUInt32Field m_minuteField;
        
        public Serializer(SerializerBuilder builder, short sqlType)
        {
            super(builder, sqlType);
            
            m_minuteField = builder.addUInt32Field();
        }

        @Override
        public void set(DSITimeSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_minuteField.setUInt32(toSet.getMinute());
            }
        }
    }
    
    public DayToMinuteJDBCDataSinkAdapter(
        SerializerBuilder builder,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        this(builder, new Serializer(builder, meta.getType()), meta, warningListener);
    }
    
    protected DayToMinuteJDBCDataSinkAdapter(
        SerializerBuilder builder,
        Serializer serializer,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(builder, serializer, meta, warningListener);
    }
}
