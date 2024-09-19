package com.simba.ociclientplugin.sinks;

import com.simba.serverdsiiplugin.data.Serializer;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.data.WriteableUInt8Field;
import com.simba.serverdsiiplugin.exceptions.PluginException;

abstract class SpanSerializer
{
    private WriteableUInt8Field m_signField;
    private Serializer m_serializer;
    
    protected SpanSerializer completeConstruction(SerializerBuilder builder) throws PluginException
    {
        assert builder != null;
        assert m_signField == null;
        
        m_signField = builder.addUInt8Field();
        assert m_signField != null;
        
        m_serializer = builder.build();
        
        return this;
    }
    
    protected final void SetNull()
    {
        m_serializer.setNull();
    }
    
    protected final void setSignField(boolean isNegative)
    {
        m_signField.setBoolean(isNegative);
    }
}
