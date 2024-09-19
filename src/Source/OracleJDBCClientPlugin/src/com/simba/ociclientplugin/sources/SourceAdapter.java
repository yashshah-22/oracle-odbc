package com.simba.ociclientplugin.sources;

import java.io.InputStream;
import java.io.Reader;
import java.math.BigDecimal;
import java.net.URL;
import java.sql.Blob;
import java.sql.Clob;
import java.sql.Date;
import java.sql.NClob;
import java.sql.Ref;
import java.sql.RowId;
import java.sql.SQLException;
import java.sql.SQLXML;
import java.sql.Time;
import java.sql.Timestamp;
import java.util.Calendar;
import java.util.Map;

import com.simba.dsi.core.utilities.impl.future.ConvertingJDBCDataSource;
import com.simba.dsi.exceptions.IncorrectTypeException;
import com.simba.dsi.exceptions.future.UnsupportedException;
import com.simba.serverdsiiplugin.data.DataSource;
import com.simba.serverdsiiplugin.exceptions.ConversionFailed;
import com.simba.serverdsiiplugin.exceptions.IncorrectType;
import com.simba.serverdsiiplugin.exceptions.Unsupported;
import com.simba.support.exceptions.ErrorException;
import com.simba.ociclientplugin.Plugin;

public final class SourceAdapter implements DataSource
{
    private final ConvertingJDBCDataSource m_wrapped;
    private final Plugin m_parentPlugin;
    
    public SourceAdapter(ConvertingJDBCDataSource in_toWrap, Plugin in_parentPlugin)
    {
        m_wrapped = in_toWrap;
        m_parentPlugin = in_parentPlugin;
    }

    @Override
    public RegistrationResult checkOutputParameterRegistration(
        OutputParameterRegistration registration) throws SQLException
    {
        m_parentPlugin.checkIfClosed();
        switch (m_wrapped.supportsRegistration(convert(registration)))
        {
            case CONVERSION_TO_REGISTERED_TYPE_NOT_SUPPORTED:
                return RegistrationResult.CONVERSION_TO_REGISTERED_TYPE_NOT_SUPPORTED;
            case REGISTERED_TYPE_NOT_SUPPORTED:
                return RegistrationResult.REGISTERED_TYPE_NOT_SUPPORTED;
            case REGISTRATION_SUCEEDED:
                return RegistrationResult.REGISTRATION_SUCEEDED;
            default:
                throw new RuntimeException("Should never happen!");
        }
    }

    private com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration convert(
        OutputParameterRegistration registration)
    {
        if (registration.getSqlType() instanceof Integer)
        {
            final int sqlType = (int)(Integer)registration.getSqlType();
            if (registration.getScale() != null)
            {
                return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType, (int)registration.getScale());
            }
            else if (registration.getTypeName() != null)
            {
                return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType, registration.getTypeName());
            }
            
            return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType);
        }

        final Object sqlType = registration.getSqlType();
        if (registration.getScale() != null)
        {
            return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType, (int)registration.getScale());
        }
        else if (registration.getTypeName() != null)
        {
            return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType, registration.getTypeName());
        }
        
        return new com.simba.dsi.dataengine.interfaces.future.IJDBCExecution.OutputParameterRegistration(sqlType);
    }

    @Override
    public boolean wasNull() throws SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.wasNull();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
    }

    @Override
    public String getString() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getString();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public boolean getBoolean() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBoolean();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public byte getByte() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getByte();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public short getShort() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getShort();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public int getInt() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getInt();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public long getLong() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getLong();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public float getFloat() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getFloat();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public double getDouble() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getDouble();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public BigDecimal getBigDecimal(int scale) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBigDecimal(scale);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public byte[] getBytes() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBytes();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Date getDate() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getDate();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Time getTime() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getTime();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Timestamp getTimestamp() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getTimestamp();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public InputStream getAsciiStream() throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getAsciiStream();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public InputStream getUnicodeStream() throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getUnicodeStream();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public InputStream getBinaryStream() throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBinaryStream();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Object getObject() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getObject();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Reader getCharacterStream() throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getCharacterStream();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public BigDecimal getBigDecimal() throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBigDecimal();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Object getObject(Map<String, Class<?>> map) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getObject(map);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Ref getRef() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getRef();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Blob getBlob() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getBlob();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Clob getClob() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getClob();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Date getDate(Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getDate(cal);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Time getTime(Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getTime(cal);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public Timestamp getTimestamp(Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getTimestamp(cal);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
    }

    @Override
    public URL getURL() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getURL();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public RowId getRowId() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getRowId();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public NClob getNClob() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getNClob();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public SQLXML getSQLXML() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getSQLXML();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public String getNString() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getNString();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public Reader getNCharacterStream() throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getNCharacterStream();
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

    @Override
    public <T> T getObject(Class<T> type) throws IncorrectType, SQLException, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        
        try
        {
            return m_wrapped.getObject(type);
        }
        catch (ErrorException e)
        {
            throw new SQLException(e);
        }
        catch (IncorrectTypeException e)
        {
            throw new IncorrectType(e);
        }
        catch (com.simba.dsi.exceptions.ConversionFailed e)
        {
            throw new ConversionFailed(e);
        }
        catch (UnsupportedException e)
        {
            throw new Unsupported(e);
        }
    }

}
