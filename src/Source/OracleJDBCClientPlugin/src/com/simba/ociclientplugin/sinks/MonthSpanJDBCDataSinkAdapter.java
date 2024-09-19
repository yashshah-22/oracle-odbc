package com.simba.ociclientplugin.sinks;

import com.simba.dsi.core.utilities.SqlType;
import com.simba.dsi.core.utilities.impl.future.MonthSpanJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSIMonthSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.dsi.exceptions.ConversionFailed;
import com.simba.ociclientplugin.Plugin;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt32Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;

public class MonthSpanJDBCDataSinkAdapter extends MonthSpanJDBCDataSink
{
    private final Serializer m_serializer;
    
    private static abstract class Serializer extends SpanSerializer
    {
        public void set(DSIMonthSpan toSet)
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
    
    private static class YearSerializer extends Serializer
    {
        private final WriteableUInt32Field m_yearField;
        
        public YearSerializer(SerializerBuilder builder)
        {
            this.m_yearField = builder.addUInt32Field();
        }
        
        @Override
        public void set(DSIMonthSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_yearField.setUInt32(toSet.getYear());
            }
        }
    }
    
    private static final class MonthSerializer extends Serializer
    {
        private final WriteableUInt32Field m_monthField;
        
        public MonthSerializer(SerializerBuilder builder)
        {
            this.m_monthField = builder.addUInt32Field();
        }
        
        @Override
        public void set(DSIMonthSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_monthField.setUInt32(toSet.getMonth());
            }
        }
    }
    
    private static final class YearMonthSerializer extends YearSerializer
    {
        private final WriteableUInt32Field m_monthField;
        
        public YearMonthSerializer(SerializerBuilder builder)
        {
            super(builder);
            this.m_monthField = builder.addUInt32Field();
        }
        
        @Override
        public void set(DSIMonthSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                m_monthField.setUInt32(toSet.getMonth());
            }
        }
    }
    
    private static Serializer createSerializer(SerializerBuilder builder, TypeMetadata meta) throws PluginException
    {
        switch (meta.getType())
        {
            case SqlType.TYPE_SQL_INTERVAL_YEAR_TO_MONTH:
            {
                return new YearMonthSerializer(builder);
            }
            
            case SqlType.TYPE_SQL_INTERVAL_MONTH:
            {
                return new MonthSerializer(builder);
            }
            
            case SqlType.TYPE_SQL_INTERVAL_YEAR:
            {
                return new YearSerializer(builder);
            }
                
            default:
            {
                throw new PluginException("Unexpected SQL type " + meta.getType());
            }
        }
    }

    public MonthSpanJDBCDataSinkAdapter(
        SerializerBuilder builder,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(warningListener, meta, Plugin.getConversionConfig());
        
        m_serializer = createSerializer(builder, meta);
    }

    @Override
    protected void doSet(DSIMonthSpan toSet) throws ErrorException, ConversionFailed
    {
        m_serializer.set(toSet);
    }
}
