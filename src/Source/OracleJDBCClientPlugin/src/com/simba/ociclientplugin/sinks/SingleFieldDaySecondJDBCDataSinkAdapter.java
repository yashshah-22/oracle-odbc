package com.simba.ociclientplugin.sinks;

import java.lang.reflect.Method;
import java.util.Collections;
import java.util.HashMap;
import java.util.Map;

import com.simba.dsi.core.utilities.SqlType;
import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.dataengine.utilities.DSITimeSpan;
import com.simba.dsi.dataengine.utilities.TypeMetadata;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt32Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;

public class SingleFieldDaySecondJDBCDataSinkAdapter extends TimeSpanJDBCDataSinkAdapter
    implements IJDBCDataSink
{
    private static final Map<Short, Method> s_sqlTypeToGetterMap;
    
    static
    {
        final short[] sqlTypes = { SqlType.TYPE_SQL_INTERVAL_DAY, SqlType.TYPE_SQL_INTERVAL_HOUR, SqlType.TYPE_SQL_INTERVAL_MINUTE};
        final String[] fieldNames = { "Day", "Hour", "Minute" };
        final Map<Short, Method> map = new HashMap<Short, Method>();
        for (int i = 0; i < sqlTypes.length; i++)
        {
            try
            {
                map.put(sqlTypes[i], DSITimeSpan.class.getDeclaredMethod("get" + fieldNames[i]));
            }
            catch (Exception e)
            {
                throw new RuntimeException(e);
            }
        }
        
        s_sqlTypeToGetterMap = Collections.unmodifiableMap(map);
    }
    
    protected static class Serializer extends TimeSpanSerializer
    {
        private final WriteableUInt32Field m_valueField;
        private final Method m_getterMethod;
        
        public Serializer(SerializerBuilder builder, short sqlType)
        {
            m_valueField = builder.addUInt32Field();
            m_getterMethod = s_sqlTypeToGetterMap.get(sqlType);
            
            if (m_getterMethod == null)
            {
                throw new RuntimeException("Unexpected SQL type " + sqlType);
            }
        }
        
        @Override
        public void set(DSITimeSpan toSet)
        {
            super.set(toSet);
            
            if (toSet != null)
            {
                try
                {
                    m_valueField.setUInt32(((Integer)m_getterMethod.invoke(toSet)).longValue());
                }
                catch (Exception e)
                {
                    throw new RuntimeException(e);
                }
            }
        }

        @Override
        protected final TimeSpanSerializer completeConstruction(SerializerBuilder builder) throws PluginException
        {
            return (TimeSpanSerializer)super.completeConstruction(builder);
        }
    }
    
    public SingleFieldDaySecondJDBCDataSinkAdapter(
        SerializerBuilder builder,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        this(
            builder,
            new Serializer(builder, meta.getType()),
            meta,
            warningListener);
    }
    
    protected SingleFieldDaySecondJDBCDataSinkAdapter(
        SerializerBuilder builder,
        Serializer serializer,
        TypeMetadata meta,
        IWarningListener warningListener) throws PluginException
    {
        super(
            serializer.completeConstruction(builder),
            meta,
            warningListener);
    }
}
