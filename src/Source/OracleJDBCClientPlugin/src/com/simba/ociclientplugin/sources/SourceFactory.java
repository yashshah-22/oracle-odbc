package com.simba.ociclientplugin.sources;

import java.sql.SQLType;
import java.sql.Types;

import com.simba.serverdsiiplugin.data.DataSource;
import com.simba.serverdsiiplugin.data.DeserializerBuilder;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.serverdsiiplugin.metadata.TypeMetadata;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;
import com.simba.dsi.core.utilities.SqlType;
import com.simba.dsi.core.utilities.impl.future.ConvertingJDBCDataSource;
import com.simba.ociclientplugin.Plugin;

public final class SourceFactory
{
    public static DataSource create(
        final Plugin in_parentPlugin,
        final TypeMetadata meta,
        final DeserializerBuilder builder,
        final IWarningListener listener) throws PluginException, ErrorException
    {
        try
        {
            ConvertingJDBCDataSource cds = doCreate(meta, builder, listener);
            if (null == cds)
            {
                return null;
            }
            return new SourceAdapter(cds, in_parentPlugin);
        }
        catch (ErrorException e)
        {
            throw new PluginException(e);
        }
    }
    
    private static ConvertingJDBCDataSource doCreate(
            TypeMetadata meta,
            DeserializerBuilder builder,
            IWarningListener listener) throws PluginException, ErrorException
    {
        switch (meta.getSQLType())
        {
            case Types.DECIMAL:
            {
                return new DecimalJDBCDataSourceAdapter(builder, listener);
            }
            
            case SqlType.TYPE_SQL_INTERVAL_DAY_TO_SECOND:
            {
                return new IntervalDSJDBCDataSourceAdapter(builder, toSenMetadata(meta), listener);
            }
            
            case SqlType.TYPE_SQL_INTERVAL_YEAR_TO_MONTH:
            {
                return new IntervalYMJDBCDataSourceAdapter(builder, toSenMetadata(meta), listener);
            }
            default:
            {
                return null;
            }
        }
    }

    private static com.simba.dsi.dataengine.utilities.TypeMetadata toSenMetadata(TypeMetadata columnOrParamMeta) throws ErrorException
    {
        // TODO: Actually save the user data type & related fields, and use them during testing.
        return com.simba.dsi.dataengine.utilities.TypeMetadata.createTypeMetadata(
            columnOrParamMeta.getSQLType(),
            columnOrParamMeta.getPrecision(),
            columnOrParamMeta.getScale(),
            columnOrParamMeta.getLengthOrIntervalPrecision().intValue(),
            !columnOrParamMeta.isUnsigned());
    }
}
