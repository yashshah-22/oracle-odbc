package com.simba.ociclientplugin.sinks;

import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt32Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;

public final class DayToSecondJDBCDataSinkAdapter extends DayToMinuteJDBCDataSinkAdapter
    implements IJDBCDataSink
{
    private static final class Serializer extends DayToMinuteJDBCDataSinkAdapter.Serializer
    {
        private final WriteableUInt32Field m_secondField;
        private final WriteableUInt32Field m_fractionField;
        
        public Serializer(SerializerBuilder builder, short sqlType)
        {
            super(builder, sqlType);
            
            m_secondField = builder.addUInt32Field();
            m_fractionField = builder.addUInt32Field();
        }

        @Override
        public void set(DSITimeSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_secondField.setUInt32(toSet.getSecond());
                m_fractionField.setUInt32(toSet.getFraction());
            }
        }
    }
    
    public DayToSecondJDBCDataSinkAdapter(
        SerializerBuilder builder,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(builder, new Serializer(builder, meta.getType()), meta, warningListener);
    }
}
