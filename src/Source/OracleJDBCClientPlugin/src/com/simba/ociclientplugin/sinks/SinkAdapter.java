package com.simba.ociclientplugin.sinks;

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

import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.dsi.exceptions.IncorrectTypeException;
import com.simba.dsi.exceptions.future.UnsupportedException;
import com.simba.serverdsiiplugin.data.DataSink;
import com.simba.serverdsiiplugin.data.SqlTypeWrapper;
import com.simba.serverdsiiplugin.exceptions.ConversionFailed;
import com.simba.serverdsiiplugin.exceptions.IncorrectType;
import com.simba.serverdsiiplugin.exceptions.Unsupported;
import com.simba.support.exceptions.ErrorException;
import com.simba.ociclientplugin.Plugin;

public final class SinkAdapter implements DataSink
{
    private final IJDBCDataSink m_wrapped;
    private final Plugin m_parentPlugin; 
    
    public SinkAdapter(IJDBCDataSink in_toWrap, Plugin in_parentPlugin)
    {
        if ((in_toWrap == null) || (in_parentPlugin == null)) throw null;
        m_wrapped = in_toWrap;
        m_parentPlugin = in_parentPlugin;
    }

    private static abstract class ExceptionWrapper
    {
        public void execute(IJDBCDataSink in_wrapped, Object param1) throws IncorrectType, ConversionFailed, SQLException, Unsupported
        {
            execute(in_wrapped, param1, null);
        }
        
        public void execute(IJDBCDataSink in_wrapped, Object param1, Object param2) throws IncorrectType, ConversionFailed, SQLException, Unsupported
        {
            execute(in_wrapped, param1, param2, null);
        }
        
        public void execute(IJDBCDataSink in_wrapped, Object param1, Object param2, Object param3) throws IncorrectType, ConversionFailed, SQLException, Unsupported
        {
            try
            {
                doExecute(in_wrapped, param1, param2, param3);
            }
            catch (IncorrectTypeException e)
            {
                throw new IncorrectType(e);
            }
            catch (com.simba.dsi.exceptions.ConversionFailed e)
            {
                throw new ConversionFailed(e);
            }
            catch (ErrorException e)
            {
                throw new SQLException(e);
            }
            catch (UnsupportedException e)
            {
                throw new Unsupported(e);
            }
        }
        
        public void executeSupportedConv(IJDBCDataSink in_wrapped, Object param1) throws IncorrectType, SQLException, ConversionFailed
        {
            executeSupportedConv(in_wrapped, param1, null);
        }
        
        public void executeSupportedConv(IJDBCDataSink in_wrapped, Object param1, Object param2) throws IncorrectType, SQLException, ConversionFailed
        {
            executeSupportedConv(in_wrapped, param1, param2, null);
        }
        
        public void executeSupportedConv(IJDBCDataSink in_wrapped, Object param1, Object param2, Object param3) throws IncorrectType, SQLException, ConversionFailed
        {
            try
            {
                execute(in_wrapped, param1, param2, param3);
            }
            catch (Unsupported e)
            {
                assert false;
            }
        }
        
        protected abstract void doExecute(IJDBCDataSink in_wrapped, Object param1, Object param2, Object param3) throws SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException; 
    }

    private static ExceptionWrapper s_nullSetter =                  new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object sqlType, Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException {   in_wrapped.setNull((Integer)sqlType); } };
    private static ExceptionWrapper s_nullSetterWithName =          new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object sqlType, Object typeName,    Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException {   in_wrapped.setNull((Integer)sqlType, (String)typeName); } };
    private static ExceptionWrapper s_objectSetter =                new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object sqlType,     Object scaleOrLength)   throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException {
                                                                                                                                                                                                                                                                                                                                                        if ((sqlType == null) && (scaleOrLength == null))
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObject(toSet);
                                                                                                                                                                                                                                                                                                                                                        else if (sqlType == null)
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObjectWithScaleOrLength(toSet, (Integer)scaleOrLength);
                                                                                                                                                                                                                                                                                                                                                        else if (scaleOrLength == null)
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObject(toSet, (Integer)sqlType);
                                                                                                                                                                                                                                                                                                                                                        else
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObject(toSet, (Integer)sqlType, (Integer)scaleOrLength);
                                                                                                                                                                                                                                                                                                                                                    } };
    private static ExceptionWrapper s_objectSetterWithTypeWrapper = new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object typeWrapper, Object scaleOrLength)   throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException {   
                                                                                                                                                                                                                                                                                                                                                        if (scaleOrLength == null)
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObject(toSet, (com.simba.dsi.dataengine.utilities.SqlTypeWrapper)typeWrapper);
                                                                                                                                                                                                                                                                                                                                                        else
                                                                                                                                                                                                                                                                                                                                                            in_wrapped.setObject(toSet, (com.simba.dsi.dataengine.utilities.SqlTypeWrapper)typeWrapper, (Integer)scaleOrLength);
                                                                                                                                                                                                                                                                                                                                                    } };
    private static ExceptionWrapper s_booleanSetter =               new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setBoolean((Boolean)toSet); } };
    private static ExceptionWrapper s_byteSetter =                  new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setByte((Byte)toSet); } };
    private static ExceptionWrapper s_shortSetter =                 new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setShort((Short)toSet); } };
    private static ExceptionWrapper s_intSetter =                   new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setInt((Integer)toSet); } };
    private static ExceptionWrapper s_longSetter =                  new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setLong((Long)toSet); } };
    private static ExceptionWrapper s_floatSetter =                 new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setFloat((Float)toSet); } };
    private static ExceptionWrapper s_doubleSetter =                new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setDouble((Double)toSet); } };
    private static ExceptionWrapper s_bigDecimalSetter =            new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setBigDecimal((BigDecimal)toSet); } };
    private static ExceptionWrapper s_bytesSetter =                 new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setBytes((byte[])toSet); } };
    private static ExceptionWrapper s_stringSetter =                new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setString((String)toSet); } };
    private static ExceptionWrapper s_dateSetter =                  new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setDate((Date)toSet); } };
    private static ExceptionWrapper s_timeSetter =                  new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setTime((Time)toSet); } };
    private static ExceptionWrapper s_timestampSetter =             new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object unused1,     Object unused2)         throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setTimestamp((Timestamp)toSet); } };
    private static ExceptionWrapper s_dateSetterWithCal =           new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object cal,         Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setDate((Date)toSet, (Calendar)cal); } };
    private static ExceptionWrapper s_timeSetterWithCal =           new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object cal,         Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setTime((Time)toSet, (Calendar)cal); } };
    private static ExceptionWrapper s_timestampSetterWithCal =      new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object cal,         Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setTimestamp((Timestamp)toSet, (Calendar)cal); } };
    private static ExceptionWrapper s_asciiStreamSetter =           new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object length,      Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { if (length instanceof Integer) in_wrapped.setAsciiStream((InputStream)toSet, (Integer)length); else if (length instanceof Long) in_wrapped.setAsciiStream((InputStream)toSet, (Long)length); else in_wrapped.setAsciiStream((InputStream)toSet); } };
    private static ExceptionWrapper s_binaryStreamSetter =          new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object length,      Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { if (length instanceof Integer) in_wrapped.setBinaryStream((InputStream)toSet, (Integer)length); else if (length instanceof Long) in_wrapped.setBinaryStream((InputStream)toSet, (Long)length); else in_wrapped.setBinaryStream((InputStream)toSet); } };
    private static ExceptionWrapper s_characterStreamSetter =       new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object length,      Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { if (length instanceof Integer) in_wrapped.setCharacterStream((Reader)toSet, (Integer)length); else if (length instanceof Long) in_wrapped.setCharacterStream((Reader)toSet, (Long)length); else in_wrapped.setCharacterStream((Reader)toSet); } };
    private static ExceptionWrapper s_unicodeStreamSetter =         new ExceptionWrapper() { @Override protected void doExecute(IJDBCDataSink in_wrapped, Object toSet,   Object length,      Object unused)          throws  SQLException, IncorrectTypeException, com.simba.dsi.exceptions.ConversionFailed, ErrorException, UnsupportedException { in_wrapped.setUnicodeStream((InputStream)toSet, (Integer)length); } };
    
    @Override
    public void setNull(int sqlType) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_nullSetter.execute(m_wrapped, sqlType);
    }

    @Override
    public void setBoolean(boolean x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_booleanSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setByte(byte x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_byteSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setShort(short x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_shortSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setInt(int x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_intSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setLong(long x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_longSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setFloat(float x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_floatSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setDouble(double x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_doubleSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setBigDecimal(BigDecimal x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_bigDecimalSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setString(String x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_stringSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setBytes(byte[] x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_bytesSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setDate(Date x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_dateSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setTime(Time x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_timeSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setTimestamp(Timestamp x) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_timestampSetter.executeSupportedConv(m_wrapped, x);
    }

    @Override
    public void setAsciiStream(InputStream x, int length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_asciiStreamSetter.execute(m_wrapped, x, length);
    }

    @Override
    public void setUnicodeStream(InputStream x, int length)
        throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_unicodeStreamSetter.execute(m_wrapped, x, length);
    }

    @Override
    public void setBinaryStream(InputStream x, int length)
        throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_binaryStreamSetter.execute(m_wrapped, x, length);
    }

    @Override
    public void setObject(Object x, int targetSqlType) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetter.execute(m_wrapped, x, targetSqlType);
    }

    @Override
    public void setObjectWithScaleOrLength(Object x, int scaleOrLength) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetter.execute(m_wrapped, x, null, scaleOrLength);
    }

    @Override
    public void setObject(Object x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetter.execute(m_wrapped, x);
    }

    @Override
    public void setCharacterStream(Reader reader, int length) throws SQLException, IncorrectType, ConversionFailed, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_characterStreamSetter.execute(m_wrapped, reader, length);
    }

    @Override
    public void setRef(Ref x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setBlob(Blob x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setClob(Clob x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setDate(Date x, Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_dateSetterWithCal.executeSupportedConv(m_wrapped, x, cal);
    }

    @Override
    public void setTime(Time x, Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_timeSetterWithCal.executeSupportedConv(m_wrapped, x, cal);
    }

    @Override
    public void setTimestamp(Timestamp x, Calendar cal) throws IncorrectType, ConversionFailed, SQLException
    {
        m_parentPlugin.checkIfClosed();
        s_timestampSetterWithCal.executeSupportedConv(m_wrapped, x, cal);
    }

    @Override
    public void setNull(int sqlType, String typeName) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_nullSetterWithName.execute(m_wrapped, sqlType, typeName);
    }

    @Override
    public void setURL(URL x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setRowId(RowId x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setNString(String value) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setNCharacterStream(Reader value, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setNClob(NClob value) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setClob(Reader reader, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setBlob(InputStream inputStream, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setNClob(Reader reader, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setSQLXML(SQLXML xmlObject) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setObject(Object x, int targetSqlType, int scaleOrLength) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetter.execute(m_wrapped, x, targetSqlType, scaleOrLength);
    }

    @Override
    public void setAsciiStream(InputStream x, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_asciiStreamSetter.execute(m_wrapped, x, length);
    }

    @Override
    public void setBinaryStream(InputStream x, long length)
        throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_binaryStreamSetter.execute(m_wrapped, x, length);
    }

    @Override
    public void setCharacterStream(Reader reader, long length) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_characterStreamSetter.execute(m_wrapped, reader, length);
    }

    @Override
    public void setAsciiStream(InputStream x)
        throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_asciiStreamSetter.execute(m_wrapped, x);
    }

    @Override
    public void setBinaryStream(InputStream x) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_binaryStreamSetter.execute(m_wrapped, x);
    }

    @Override
    public void setCharacterStream(Reader reader) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_characterStreamSetter.execute(m_wrapped, reader);
    }

    @Override
    public void setNCharacterStream(Reader value) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setClob(Reader reader) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setBlob(InputStream inputStream) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setNClob(Reader reader) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        throw new Unsupported();
    }

    @Override
    public void setObject(Object x, SqlTypeWrapper targetSqlType, int scaleOrLength) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetterWithTypeWrapper.execute(m_wrapped, x, targetSqlType, scaleOrLength);
    }

    @Override
    public void setObject(Object x, SqlTypeWrapper targetSqlType) throws IncorrectType, ConversionFailed, SQLException, Unsupported
    {
        m_parentPlugin.checkIfClosed();
        s_objectSetterWithTypeWrapper.execute(m_wrapped, x, targetSqlType);
    }
}
