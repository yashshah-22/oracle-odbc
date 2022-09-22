package com.simba.ociclientplugin.sinks;

import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt32Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;

public class DayToHourJDBCDataSinkAdapter extends SingleFieldDaySecondJDBCDataSinkAdapter
    implements IJDBCDataSink
{
    protected static class Serializer extends SingleFieldDaySecondJDBCDataSinkAdapter.Serializer
    {
        private final WriteableUInt32Field m_hourField;
        
        public Serializer(SerializerBuilder builder, short sqlType)
        {
            super(builder, sqlType);
            
            m_hourField = builder.addUInt32Field();
        }
        
        @Override
        public void set(DSITimeSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_hourField.setUInt32(toSet.getHour());
            }
        }
    }
    
    public DayToHourJDBCDataSinkAdapter(
        SerializerBuilder builder,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        this(builder, new Serializer(builder, meta.getType()), meta, warningListener);
    }
    
    protected DayToHourJDBCDataSinkAdapter(
        SerializerBuilder builder,
        Serializer serializer,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(builder, serializer, meta, warningListener);
    }
}
