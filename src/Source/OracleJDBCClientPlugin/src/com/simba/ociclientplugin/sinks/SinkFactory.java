package com.simba.ociclientplugin.sinks;

import com.simba.dsi.core.utilities.SqlType;
import com.simba.dsi.dataengine.interfaces.future.IJDBCDataSink;
import com.simba.serverdsiiplugin.data.DataSink;
import com.simba.serverdsiiplugin.data.SerializerBuilder;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.serverdsiiplugin.metadata.TypeMetadata;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;
import com.simba.ociclientplugin.Plugin;
import com.simba.ociclientplugin.sources.IntervalDSJDBCDataSourceAdapter;

public final class SinkFactory
{
    public static DataSink create(
        final Plugin in_parentPlugin,
        final TypeMetadata meta,
        final SerializerBuilder builder,
        final IWarningListener listener) throws PluginException
    {
        try
        {
            IJDBCDataSink ds = doCreate(meta, builder, listener);
            if (null == ds)
            {
                return null;
            }
            return new SinkAdapter(ds, in_parentPlugin);
        }
        catch (ErrorException e)
        {
            throw new PluginException(e);
        }
    }
    
    private static IJDBCDataSink doCreate(
        TypeMetadata meta,
        SerializerBuilder builder,
        IWarningListener listener) throws PluginException, ErrorException
    {
        switch (meta.getSQLType())        
        {
            case SqlType.TYPE_SQL_INTERVAL_YEAR_TO_MONTH:
            {
                return new MonthSpanJDBCDataSinkAdapter(builder, toSenMetadata(meta), listener);
            }
            
            case SqlType.TYPE_SQL_INTERVAL_DAY_TO_SECOND:
            {
                return new DayToSecondJDBCDataSinkAdapter(builder, toSenMetadata(meta), listener);
            }
            
            default:
            {
                return null;
            }
        }
    }

    private static com.simba.dsi.dataengine.utilities.TypeMetadata toSenMetadata(TypeMetadata meta) throws ErrorException
    {
        // TODO: Actually save the user data type & related fields, and use them during testing.
        return com.simba.dsi.dataengine.utilities.TypeMetadata.createTypeMetadata(
            meta.getSQLType(),
            meta.getPrecision(),
            meta.getScale(),
            meta.getLengthOrIntervalPrecision().intValue(),
            !meta.isUnsigned());
    }
}
