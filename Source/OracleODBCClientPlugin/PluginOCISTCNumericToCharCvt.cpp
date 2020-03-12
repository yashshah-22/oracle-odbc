// =================================================================================================
///  @file PluginOCISTCNumericToCharCvt.cpp
///
///  Implementation of the class PluginOCISTCNumericToCharCvt
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCISTCNumericToCharCvt.h"

#include "OracleODBCCustomConverters.h"

#include "OCICustomNumeric.h"

#include "EncodingInfo.h"

#include "IWStringConverter.h"

#include "Platform.h"

namespace
{
    static const simba_char s_digitPairs[201] =
    {
        "00010203040506070809"
        "10111213141516171819"
        "20212223242526272829"
        "30313233343536373839"
        "40414243444546474849"
        "50515253545556575859"
        "60616263646566676869"
        "70717273747576777879"
        "80818283848586878889"
        "90919293949596979899"
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Get the length of the negative sign, if there is one.
    ///
    /// Specialization for positive numbers.
    ///
    /// @return The length of the negative sign.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <bool SignT>
    inline simba_int32 GetSignLength()
    {
        return 0;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Specialization for negative numbers.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_int32 GetSignLength<false>()
    {
        return 1;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Convert the base 100 value to character digits.
    ///
    /// Specialization for positive numbers.
    ///
    /// @param io_targetPtr     The target string pointer. (NOT OWN)
    /// @param in_value         The original byte value.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <bool SignT>
    inline void ConvertDigits(simba_char*& io_targetPtr, simba_byte in_value)
    {
        in_value -= 1u;

#if defined(WIN32) || defined(linux) || defined(PLATFORM_DARWIN)
        // This will only work on systems that allow unaligned memory access.
        *reinterpret_cast<simba_int16*>(io_targetPtr) =
            *reinterpret_cast<const simba_int16*>(s_digitPairs + (2 * (in_value % 100u)));
#else
        memcpy(io_targetPtr, s_digitPairs + (2 * (in_value % 100u)), 2);
#endif

        io_targetPtr += 2;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Specialization for negative numbers.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertDigits<false>(simba_char*& io_targetPtr, simba_byte in_value)
    {
        in_value = 101u - in_value;

#if defined(WIN32) || defined(linux) || defined(PLATFORM_DARWIN)
        // This will only work on systems that allow unaligned memory access.
        *reinterpret_cast<simba_int16*>(io_targetPtr) =
            *reinterpret_cast<const simba_int16*>(s_digitPairs + (2 * (in_value % 100u)));
#else
        memcpy(io_targetPtr, s_digitPairs + (2 * (in_value % 100u)), 2);
#endif

        io_targetPtr += 2;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Set the sign for character values.
    ///
    /// Specialization for positive numbers.
    ///
    /// @param io_targetPtr     The target string pointer. (NOT OWN)
    /// @param io_capacity      The capacity of io_targetPtr, in bytes.
    /// @param in_codeUniteSize The code unit size.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <bool SignT>
    inline void SetNegativeSign(
        simba_char*& io_targetPtr,
        simba_signed_native& io_capacity,
        simba_uint32 in_codeUnitSize)
    {
        ; // Do nothing.
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Specialization for negative numbers.
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void SetNegativeSign<false>(
        simba_char*& io_targetPtr,
        simba_signed_native& io_capacity,
        simba_uint32 in_codeUnitSize)
    {
        *(io_targetPtr++) = '-';
        io_capacity -= in_codeUnitSize;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Convert Oracle numeric to character string.
    ///
    /// @param in_buffer        The source buffer. (NOT OWN)
    /// @param in_length        The length of the source buffer.
    /// @param in_scale         The scale of the source numeric.
    /// @param in_codeUnitSize  The size of a code unit for the encoding of the SqlCData.
    /// @param io_targetBuffer  The buffer to write the ASCII data to. (NOT OWN)
    /// @param in_target        The target SqlCData buffer.
    ///
    /// @return The result of the conversion. (OWN)
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <bool SignT>
    ConversionResult* ConvertToChar(
        const simba_byte* in_buffer,
        simba_uint32 in_length,
        simba_int32 in_scale,
        simba_int32 in_codeUnitSize,
        simba_char* io_targetBuffer,
        //SqlCData& in_target)
        uintptr_t in_targetDataBufferLength, // GetCapacity()
        intptr_t* in_targetLengthBuffer) // SetConvertedLength()

    {
        // Capacity is space in bytes. Adjust for code unit size as appropriate.
        simba_signed_native capacity = in_targetDataBufferLength;//in_target.GetMetadata()->GetCapacity();

        // The capacity returned by SqlCTypeMetadata includes space for the NUL-terminator.
        // Remove this space.
        capacity -= in_codeUnitSize;

        if (0 == in_length)
        {
            // Just a zero.
            //in_target.SetConvertedLength(in_codeUnitSize);
            *in_targetLengthBuffer = in_codeUnitSize;

            if (2 * in_codeUnitSize > capacity)
            {
                // There is not enough space to hold the zero.
                return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
            }

            //in_target.SetLength(2 * in_codeUnitSize);
            *in_targetLengthBuffer = 2 * in_codeUnitSize;
            *io_targetBuffer++ = '0';
            *io_targetBuffer = '\0';
            return NULL;
        }

        // Create a temporary buffer for the converted number.
        simba_char charBuffer[40];
        simba_char* charBufferPtr = charBuffer;

        // Convert the Oracle NUMBER to a character string.
        while (in_length--)
        {
            ConvertDigits<SignT>(charBufferPtr, *(++in_buffer));
        }

        // Calculate the total length of the string.
        simba_int32 numWholeDigits = static_cast<simba_int32>(charBufferPtr - charBuffer);
        if (('0' == charBuffer[0]) &&
            (-in_scale < numWholeDigits))
        {
            // Discount the leading zero, if there is one. Because Oracle stores digits in base-100, if
            // there is an odd number of digits then the leading digit will be 0. For example, 345 would
            // be reported as 0345.
            --numWholeDigits;
            charBufferPtr = charBuffer + 1;
        }
        else
        {
            charBufferPtr = charBuffer;
        }

        simba_int32 numDigits = numWholeDigits;
        simba_int32 length = numWholeDigits + GetSignLength<SignT>();
        simba_int32 numFractionalDigits = 0;
        if (in_scale >= 0)
        {
            length += in_scale;

            //in_target.SetConvertedLength(length * in_codeUnitSize);
            *in_targetLengthBuffer = length * in_codeUnitSize;

            if ((length * in_codeUnitSize) > capacity)
            {
                // Not enough space to set the whole digits of the value.
                return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
            }
        }
        else
        {
            // Trim off the trailing 0, if it exists, as Oracle only gives even scales.
            if ('0' == charBuffer[numDigits - 1])
            {
                --numWholeDigits;
                --numDigits;
                --length;
                ++in_scale;
            }

            numFractionalDigits = -in_scale;
            if (-in_scale > numWholeDigits)
            {
                numWholeDigits = 0u;
                length = -in_scale + 1 + GetSignLength<SignT>();
                //in_target.SetConvertedLength(length * in_codeUnitSize);
                *in_targetLengthBuffer = length * in_codeUnitSize;
            }
            else
            {
                // The negative scale is less than the number of digits, so the decimal place should be 
                // placed in the digit string.
                numWholeDigits += in_scale;

                // Account for the decimal point.
                ++length;
                //in_target.SetConvertedLength(length * in_codeUnitSize);
                *in_targetLengthBuffer = length * in_codeUnitSize;

                if ((numWholeDigits + GetSignLength<SignT>()) > capacity)
                {
                    // Not enough space to set the whole digits of the value.
                    return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
                }
            }
        }

        //in_target.SetLength((length + 1) * in_codeUnitSize);
        *in_targetLengthBuffer = (length + 1) * in_codeUnitSize;

        // Set the negative sign, if there is one.
        SetNegativeSign<SignT>(io_targetBuffer, capacity, in_codeUnitSize);

        // Copy the whole digits.
        memcpy(io_targetBuffer, charBufferPtr, numWholeDigits);

        if (0 == in_scale)
        {
            io_targetBuffer[numWholeDigits] = '\0';
            return NULL;
        }

        if (0 < in_scale)
        {
            // Copy the trailing zeros.
            memset(io_targetBuffer + numDigits, '0', in_scale);
            io_targetBuffer[numWholeDigits + in_scale] = '\0';

            return NULL;
        }

        // Set the decimal point for the fraction.
        io_targetBuffer[numWholeDigits] = '.';
        io_targetBuffer += numWholeDigits + 1;

        capacity -= (numWholeDigits + 1) * in_codeUnitSize;

        // Check for fractional truncation.
        ConversionResult* result = NULL;

        if (0 == numWholeDigits)
        {
            // Set the leading zeros.
            simba_int32 numLeadingZeros = -in_scale - numDigits;
            if ((numLeadingZeros * in_codeUnitSize) > capacity)
            {
                // Fractional truncation.
                if (SignT)
                {
                    // Positive.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                }
                else
                {
                    // Negative.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                }

                numLeadingZeros = capacity / in_codeUnitSize;
                numDigits = 0;
            }
            else if (numDigits > (capacity - numLeadingZeros))
            {
                // Fractional truncation.
                if (SignT)
                {
                    // Positive.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                }
                else
                {
                    // Negative.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                }

                numDigits = capacity / in_codeUnitSize - numLeadingZeros;
            }

            memset(io_targetBuffer, '0', numLeadingZeros);
            io_targetBuffer += numLeadingZeros;

            // Set the numeric.
            memcpy(io_targetBuffer, charBufferPtr, numDigits);
            io_targetBuffer[numDigits] = '\0';
        }
        else
        {
            if ((numFractionalDigits * in_codeUnitSize) > capacity)
            {
                // Fractional truncation.
                if (SignT)
                {
                    // Positive.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                }
                else
                {
                    // Negative.
                    result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                }

                numFractionalDigits = capacity;
            }

            // Copy the trailing part of the numeric; 
            // eliminating all insignificant zeros to the right of the decimal place.
            while (*(charBufferPtr + numFractionalDigits) == '0')
            {
                numFractionalDigits--;
            }

            memcpy(io_targetBuffer, charBufferPtr + numWholeDigits, numFractionalDigits);
            io_targetBuffer[numFractionalDigits] = '\0';
        }

        return result;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCNumericToCharCvt::PluginOCISTCNumericToCharCvt(ServerDSIIPluginEncodingConverterV1* in_encConverter,
                                                           const ServerDSIIPluginCMetadataV1* in_cType) : 
                                    m_encConverter(in_encConverter),
                                    m_cType(in_cType)
{
    VTable = &s_vtable;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCNumericToCharCvt::~PluginOCISTCNumericToCharCvt()
{
    if (m_encConverter)
    {
        m_encConverter->VTable->Free(m_encConverter);
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCNumericToCharCvt::CreateVTable()
{
    ServerDSIIPluginSQLToCConverterV1_VT result =
    {
        SERVER_DSII_PLUGIN_SQL_TO_C_CONVERTER_VERSION,
        &Convert,
        &Free
    };

    return result;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCISTCNumericToCharCvt::Convert(
    struct ServerDSIIPluginSQLToCConverterV1* in_this,
    ServerDSIIPluginConversionDiagListenerV1* in_diagnosticListener,
    uintptr_t in_numValues,
    const ServerDSIIPluginSqlCell* in_sourceValues,
    void* in_targetDataBuffer,
    uintptr_t in_targetDataBufferLength, // GetCapacity() 
    uintptr_t in_dataStride,
    intptr_t* in_targetLengthBuffer,
    uintptr_t in_lengthStride)
{
    const ServerDSIIPluginErrorV1* err;
    PluginOCISTCNumericToCharCvt* _this = static_cast<PluginOCISTCNumericToCharCvt*>(in_this);
    int row = 0;
    while (row < in_numValues)
    {
        //const TDWExactNumericType* sourceSQLDate = reinterpret_cast<const TDWExactNumericType*>(in_sourceValues->Data);
        //const simba_string* sourceSQLDate2 = reinterpret_cast<const simba_string*>(in_sourceValues->Data);
        const simba_byte* buffer = 
                        reinterpret_cast<Simba::OracleOCI::OCICustomNumeric*>(&in_sourceValues)->GetInternalBuffer();
        assert(buffer);

        if (_this->m_cType)
        {
            // Only set the code unit size if the target metadata has changed, otherwise assume the
            // target encoding remains constant. 
            //m_targetMeta = targetMetadata;
            _this->m_codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(static_cast<EncodingType>(_this->m_cType->VTable->GetEncoding(_this->m_cType)));
        }


        if (!buffer)
        {
            *in_targetLengthBuffer = SERVER_DSII_PLUGIN_LENGTH_NULL;
        }
        //else if (!_this->m_encConverter)
        else 
        {
            size_t lengthWritten = 0;

            // Encodings with a code unit size of 1 can be copied directly into the data buffer the
            // application supplies (in_target.GetBufferAtOffset()) because they degenerate to ASCII.
            simba_char* targetBuffer;
            if (1 == _this->m_codeUnitSize)
            {
                targetBuffer = reinterpret_cast<simba_char*>(in_targetDataBuffer);
            }
            else
            {
                // Code unit sizes larger than 1 do not degenerate to ASCII. Do conversion instead.
                _this->m_asciiBuffer.resize(in_targetDataBufferLength / _this->m_codeUnitSize);
                targetBuffer = (!_this->m_asciiBuffer.empty() ? &_this->m_asciiBuffer[0] : NULL);
            }

            const simba_uint8 length = *buffer;

            // Next byte is the Exponent. The MSB is the sign bit: 1 for positive numbers, 0 for
            // negative numbers.
            const simba_uint8 sign = *(++buffer) & 128;

            // Get the base-100 digit for the exponent.
            simba_int8 scale = *reinterpret_cast<const simba_int8*>(buffer);

            ConversionResult* result = NULL;
            if (sign)
            {
                // Calculate the exponent and set the scale. The exponent is a base-100 digit with an 
                // offset of 65. (MSB is sign bit, so subtract 128).
                scale -= 193; // 128 + 65

                              // Calculate the final scale. Since the value is 0.mantissa * 100^exponent, adjust the 
                              // exponent to treat it as mantissa * 100^exponent (subtraction of length) and since the 
                              // numeric scale is base 10, multiply by two to convert from base 100.

                              // Length - 1 since first byte is exponent.
                result = ConvertToChar<true>(
                    buffer,
                    length - 1,
                    (scale - length + 2) * 2,
                    _this->m_codeUnitSize,
                    targetBuffer,
                    //in_target);
                    in_targetDataBufferLength, // GetCapacity()
                    in_targetLengthBuffer); // SetConvertedLength()
            }
            else
            {
                // Calculate the exponent and set the scale. The exponent for negative values is an inverted
                // base-100 digit with an offset of 65. (MSB is sign bit, so subtract 128). Because it's
                // inverted, use 255 - exponent.
                scale = 62 - scale; // 255 - exponent - 65 - 128 = 62 - exponent

                                    // Calculate the final scale. Since the value is 0.mantissa * 100^exponent, adjust the 
                                    // exponent to treat it as mantissa * 100^exponent (subtraction of length) and since the 
                                    // numeric scale is base 10, multiply by two to convert from base 100.

                                    // Length - 2 since first byte is exponent, and the last byte is a tag value.
                result = ConvertToChar<false>(
                    buffer,
                    length - 2,
                    (scale - length + 3) * 2,
                    _this->m_codeUnitSize,
                    targetBuffer,
                    //in_target);
                    in_targetDataBufferLength, // GetCapacity()
                    in_targetLengthBuffer); // SetConvertedLength()
            }

            if (1 < _this->m_codeUnitSize)
            {
                // Conversion is required.
                Simba::Support::Platform::GetPlatform()->GetWStringConverter()->ConvertFromASCIIString(
                    targetBuffer,
                    //(in_target.GetLength() - 1) / _this->m_codeUnitSize,
                    (in_targetDataBufferLength - 1) / _this->m_codeUnitSize,
                    //in_target.GetBufferAtOffset(),
                    in_targetDataBuffer,
                    //targetMetadata->GetCapacity(),
                    in_targetDataBufferLength,
                    //targetMetadata->GetEncoding());
                    static_cast<EncodingType>(_this->m_cType->VTable->GetEncoding(_this->m_cType)));
            }

            //return result;
            if (result)
            {
                in_diagnosticListener->VTable->PostDiagnostic(
                                in_diagnosticListener,
                                false,
                                row,
                                "Output string data right truncation: string data is too big for the output data buffer and has been truncated.",
                                { "01004" },
                                10160);
            }
        }
        //else
        //{
        //    // Need to do encoding conversion
        //    //const int timestampMax = 40;
        //    char tempBuffer[timestampMax];
        //    size_t lengthWritten = 0;
        //    int result = ORCL_CONV_SUCCESS;
        //    /*result = ORCLNumericToCCharCVT(tempBuffer,
        //        timestampMax,
        //        lengthWritten,
        //        *buffer,
        //        _this->m_sourcePrecision);*/
        //    assert(result == ORCL_CONV_SUCCESS); 

        //    err = _this->m_encConverter->VTable->SetSource(_this->m_encConverter, tempBuffer, lengthWritten);
        //    if (err)return err;
        //    err = _this->m_encConverter->VTable->SetTarget(_this->m_encConverter, in_targetDataBuffer, in_targetDataBufferLength);
        //    if (err)return err;
        //    intptr_t lengthConverted;
        //    err = _this->m_encConverter->VTable->Convert(_this->m_encConverter, true, &lengthConverted);
        //    if (err)return err;

        //    *in_targetLengthBuffer = lengthConverted;
        //    if (_this->m_encConverter->VTable->HasTargetDataLeft(_this->m_encConverter))
        //    {
        //        in_diagnosticListener->VTable->PostDiagnostic(
        //            in_diagnosticListener,
        //            false,
        //            row,
        //            "Output string data right truncation: string data is too big for the output data buffer and has been truncated.",
        //            { "01004" },
        //            10160);
        //    }
        //    _this->m_encConverter->VTable->ReInitialize(_this->m_encConverter);
        //}

        // Prep for next row
        row++;
        ++in_sourceValues;
        in_targetDataBuffer = reinterpret_cast<char*>(in_targetDataBuffer) + in_dataStride;
        in_targetLengthBuffer = reinterpret_cast<intptr_t*>(reinterpret_cast<char*>(in_targetLengthBuffer) + in_lengthStride);
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
void SSDP_CALLBACK PluginOCISTCNumericToCharCvt::Free(struct ServerDSIIPluginSQLToCConverterV1* in_this)
{
    delete static_cast<PluginOCISTCNumericToCharCvt*>(in_this);
}

ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCNumericToCharCvt::s_vtable = PluginOCISTCNumericToCharCvt::CreateVTable();
