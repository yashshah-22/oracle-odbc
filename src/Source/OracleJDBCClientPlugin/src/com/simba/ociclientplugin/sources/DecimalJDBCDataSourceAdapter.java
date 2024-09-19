package com.simba.ociclientplugin.sources;

import java.math.BigDecimal;
import java.math.BigInteger;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Arrays;

import com.simba.dsi.core.utilities.impl.future.DecimalJDBCDataSource;
import com.simba.ociclientplugin.Plugin;
import com.simba.serverdsiiplugin.data.Deserializer;
import com.simba.serverdsiiplugin.data.DeserializerBuilder;
import com.simba.serverdsiiplugin.data.ReadableInt32Field;
import com.simba.serverdsiiplugin.data.ReadableInt8Field;
import com.simba.serverdsiiplugin.data.ReadableUInt16Field;
import com.simba.serverdsiiplugin.data.ReadableUInt32Field;
import com.simba.serverdsiiplugin.data.DeserializerBuilder.EventHandler;
import com.simba.serverdsiiplugin.exceptions.PluginException;
import com.simba.support.IWarningListener;
import com.simba.support.exceptions.ErrorException;

public class DecimalJDBCDataSourceAdapter extends DecimalJDBCDataSource {
    
    private static final EventHandler s_noOpEventHandler = new EventHandler()
    {
        @Override
        public void onCleared() throws PluginException
        {
            // Do nothing.
        }

        @Override
        public void onRowsDeserialized(int rows) throws PluginException
        {
            // Do nothing.
        }

        @Override
        public void onRowChanged(int row) throws PluginException
        {
            // Do nothing.
        }
    };
    
    private final Deserializer m_deserializer;
    private final ByteBuffer m_tempBuff;
    private final ReadableUInt16Field m_wordCount;
    private final ReadableInt8Field m_overflow;
    private final int NUM_WORDS;
    private final int WORD_SIZE;
    private final ReadableUInt32Field[] m_words;
    private final ReadableInt32Field m_scale;
    private final ReadableInt8Field m_sign;
    
    public DecimalJDBCDataSourceAdapter(DeserializerBuilder builder, IWarningListener warningListener) throws PluginException
    {
        super(warningListener,Plugin.getConversionConfig());
        NUM_WORDS = 14;
        WORD_SIZE = Integer.SIZE / Byte.SIZE;
        m_words = new ReadableUInt32Field[NUM_WORDS];
        for (int i = 0; i < NUM_WORDS; i++)
        {
            m_words[i] = builder.addUInt32Field();
        }
        
        m_wordCount = builder.addUInt16Field();
        m_sign = builder.addInt8Field();
        m_overflow = builder.addInt8Field();
        m_scale = builder.addInt32Field();
        m_deserializer = builder.build(false, s_noOpEventHandler);
        m_tempBuff =
            ByteBuffer.allocate((WORD_SIZE * NUM_WORDS) + 1).order(ByteOrder.BIG_ENDIAN);
        
    }
    
    

    @Override
    public BigDecimal get() throws ErrorException {
        
        if (m_deserializer.isNull())
        {
            return null;
        }
        
        final int numWords = m_wordCount.getUInt16();
        
        // Just a zero
        if (numWords == 0)
        {
            return BigDecimal.valueOf(0);
        }
        assert !m_overflow.getBoolean() && (numWords <= NUM_WORDS);
        
        // BigInteger checks the first byte and if it's 0 then it interprets it as positive.
        // Fill in as many zeroes as needed to produce the correct pattern.
        final int zeroBytePrefixSize = (WORD_SIZE * (NUM_WORDS - numWords)) + 1;
        Arrays.fill(m_tempBuff.array(), 0, zeroBytePrefixSize, (byte)0);
        m_tempBuff.position(zeroBytePrefixSize);
        
        for (int i = numWords - 1; i >= 0; i--)
        {
            m_tempBuff.putInt((int)m_words[i].getUInt32());
        }

        final BigInteger bi = new BigInteger(m_tempBuff.array());
        final BigDecimal bd = new BigDecimal(bi, -m_scale.getInt32());

        // In C++ the numbers are stored as positive but in java they are stored as two's complement
        if (m_sign.getInt8() < 0)
        {
            return bd.negate();
        }
        
        return bd;
    }
    

}
