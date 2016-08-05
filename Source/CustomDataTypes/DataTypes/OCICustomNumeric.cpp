// =================================================================================================
///  @file OCICustomNumeric.cpp
///
///  Implementation of the class OCICustomNumeric.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCICustomNumeric.h"

#include "SqlTypeMetadata.h"
#include "OracleOCI.h"
#include "OCIContext.h"

using namespace Simba::OracleOCI;

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Assign the uint64 value to the numeric.
///
/// @param in_value         The value to assign.
/// @param io_numeric       The numeric to assign to.
////////////////////////////////////////////////////////////////////////////////////////////////////
inline void AssignUInt64(simba_uint64 in_value, TDWExactNumericType& io_numeric)
{
    io_numeric = in_value;
    /*
    memcpy(io_numeric.Word, &in_value, sizeof(in_value));

    if (io_numeric.Word[3] != ARITHMETIC_PLUS)
    {
        io_numeric.Word[4] = ARITHMETIC_PLUS;
        io_numeric.Size = 5u;
    }
    else
    {
        io_numeric.Size =
            (io_numeric.Word[2] != ARITHMETIC_PLUS) ? 4u :
            (io_numeric.Word[1] != ARITHMETIC_PLUS) ? 3u : 2u;
    }
    */
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Calculate the base 10 value of the passed in byte.
///
/// Specialization for positive numbers.
///
/// @param in_value         The original byte value.
///
/// @return The corresponding base 10 value.
////////////////////////////////////////////////////////////////////////////////////////////////////
template <bool SignT>
inline simba_int32 CalculateBase10Value(simba_byte in_value)
{
    return in_value - 1u;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// Specialization for negative numbers.
////////////////////////////////////////////////////////////////////////////////////////////////////
template <>
inline simba_int32 CalculateBase10Value<false>(simba_byte in_value)
{
    return 101u - in_value;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Convert the Oracle number format to a TDWExactNumericType.
///
/// @param in_mantissaLen   The length of the mantissa.
/// @param in_buffer        The mantissa value. (NOT OWN)
/// @param io_numeric       The numeric to populate.
////////////////////////////////////////////////////////////////////////////////////////////////////
template <bool SignT>
inline void ConvertToTDWNumeric(
    simba_uint8 in_length,
    simba_byte* in_buffer,
    TDWExactNumericType& io_numeric)
{
    // Get the base-100 digit for the exponent.
    simba_int8 exponent = *reinterpret_cast<simba_int8*>(in_buffer);

    simba_string tempStr;
    simba_uint8 in_mantissaLen;
    if (SignT)
    {
        // Length - 1 since first byte is exponent.
        in_mantissaLen = in_length - 1;
    }
    else
    {
        // Length - 2 since first byte is exponent, and the last byte is a tag value.
        in_mantissaLen = in_length - 2;
        tempStr.append("-");
    }

    
    while (in_mantissaLen--)
    {
        simba_int32 value = CalculateBase10Value<SignT>(*(++in_buffer));
        tempStr.append(NumberConverter::ConvertToString(value));
    }
    
    simba_int16 signValue = 1;
    simba_int32 scale = 0;
    if (SignT)
    {
        // Calculate the exponent and set the scale. The exponent is a base-100 digit with an 
        // offset of 65. (MSB is sign bit, so subtract 128).
        exponent -= 193; // 128 + 65

                         // Set the scale. Since the value is 0.mantissa * 100^exponent, adjust the exponent to
                         // treat it as mantissa * 100^exponent (subtraction of length) and since the numeric scale
                         // is base 10, multiply by two to convert from base 100.
        scale = (exponent - in_length + 2) * 2;
    }
    else
    {
        // Calculate the exponent and set the scale. The exponent for negative values is an inverted
        // base-100 digit with an offset of 65. (MSB is sign bit, so subtract 128). Because it's
        // inverted, use 255 - exponent.
        exponent = 62 - exponent; // 255 - exponent - 65 - 128 = 62 - exponent

                                  // Set the scale. Since the value is 0.mantissa * 100^exponent, adjust the exponent to
                                  // treat it as mantissa * 100^exponent (subtraction of length) and since the numeric scale
                                  // is base 10, multiply by two to convert from base 100.
        scale = (exponent - in_length + 3) * 2;
    }
    if (scale != 0)
    {
        tempStr.append("e");
        if (SignT)
        {
            tempStr.append("+");
        }
        else
        {
            tempStr.append("-");
        }
        tempStr.append(NumberConverter::ConvertToString(scale));
    }
    TDWExactNumericType numeric(tempStr);
    io_numeric = numeric;
    



    /*
    // Calculate the length of mantissa that will fit in a uint64.
    simba_uint8 curMantissaLen = simba_min(in_mantissaLen, 9u);
    in_mantissaLen -= curMantissaLen;

    // Accumulate the value that will fit in the uint64.
    simba_uint64 tempValue = 0u;
    while (curMantissaLen--)
    {
        tempValue *= 100u;
        tempValue += CalculateBase10Value<SignT>(*(++in_buffer));
    }

    // Assign the value to the numeric.
    AssignUInt64(tempValue, io_numeric);

    if (0u != in_mantissaLen)
    {
        TDWExactNumericType tempNumeric;
        do
        {
            // There is more data in the Oracle number, so loop and add as much data as will fit in
            // a uint64 each time.
            curMantissaLen = simba_min(in_mantissaLen, 9u);
            in_mantissaLen -= curMantissaLen;
            tempValue = 0u;

            // Update the scale of the original numeric so that the next addition will slot in beneath
            // the existing value. Note the *2 because the Oracle exponent is base 100 while the TDW
            // numeric Scale is base 10.
            for (simba_uint16 i = 0; i < curMantissaLen; i++)
            {
                io_numeric *= 100u;
            }
            //io_numeric.MultiplyByTenToThePowerOf(curMantissaLen * 2u);

            // Accumulate the value that will fit in the uint64.
            while (curMantissaLen--)
            {
                tempValue *= 100u;
                tempValue += CalculateBase10Value<SignT>(*(++in_buffer));
            }

            // Assign the value to a temporary numeric.
            AssignUInt64(tempValue, tempNumeric);

            // Add the temporary numeric to the original numeric.
            io_numeric += tempNumeric;

        } while (0u != in_mantissaLen);
    }

    simba_int16 signValue = 1;
    simba_int32 scale = 0;
    if (SignT)
    {
        // Calculate the exponent and set the scale. The exponent is a base-100 digit with an 
        // offset of 65. (MSB is sign bit, so subtract 128).
        exponent -= 193; // 128 + 65

                         // Set the scale. Since the value is 0.mantissa * 100^exponent, adjust the exponent to
                         // treat it as mantissa * 100^exponent (subtraction of length) and since the numeric scale
                         // is base 10, multiply by two to convert from base 100.
        scale = (exponent - in_length + 2) * 2;
    }
    else
    {
        // Calculate the exponent and set the scale. The exponent for negative values is an inverted
        // base-100 digit with an offset of 65. (MSB is sign bit, so subtract 128). Because it's
        // inverted, use 255 - exponent.
        exponent = 62 - exponent; // 255 - exponent - 65 - 128 = 62 - exponent

                                  // Set the scale. Since the value is 0.mantissa * 100^exponent, adjust the exponent to
                                  // treat it as mantissa * 100^exponent (subtraction of length) and since the numeric scale
                                  // is base 10, multiply by two to convert from base 100.
        scale = (exponent - in_length + 3) * 2;

        io_numeric.Negate();
    }

    // ************ TDWExactNumericType::SetScale work around start
    // since SetScale is not working, we have to adjust the precision manually.
    if (scale > 0)
    {
        for (simba_uint16 i = 0; i < scale; i++)
        {
            io_numeric *= 10;
        }
    }
    else if (scale < 0)
    {
        for (simba_uint16 i = 0; i < -(scale); i++)
        {
            io_numeric /= 10;
        }
    }

    // after adjust the precision, the TDWExactNumericType may store a huge number inside the word,
    // so we have to create another TDWExactNumericType to reduce the size of the word, 
    // otherwise we will receive overflow error when we convert to any int data type.
    simba_string str = io_numeric.ToString(true);
    TDWExactNumericType numeric(str);
    io_numeric = numeric;
    // ************ TDWExactNumericType::SetScale work around end
    */
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Convert an Oracle Number to TDWExactNumericType.
///
/// @param in_buffer        The source raw Oracle Number buffer. (NOT OWN)
/// @param out_numeric      The target SDK numeric.
////////////////////////////////////////////////////////////////////////////////////////////////////
void ConvertToNumeric(simba_byte* in_buffer, TDWExactNumericType& out_numeric)
{
    // Oracle NUMBER format:
    // 1st byte is length.
    // Next byte is the Exponent. Stored in base-100.
    // Next 1 to 20 bytes is the Mantissa. Each byte is a base-100 digit.

    // Don't do a NULL check here as it was done earlier.
    const simba_uint8 length = *in_buffer;

    // Next byte is the Exponent. The MSB is the sign bit: 1 for positive numbers, 0 for
    // negative numbers.
    const simba_uint8 sign = *(++in_buffer) & 128;

    if (sign)
    {
        // Length - 1 since first byte is exponent.
        ConvertToTDWNumeric<true>(length, in_buffer, out_numeric);
    }
    else
    {
        // Length - 2 since first byte is exponent, and the last byte is a tag value.
        ConvertToTDWNumeric<false>(length, in_buffer, out_numeric);
    }
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCICustomNumeric::OCICustomNumeric(SqlTypeMetadata* in_metadata) :
    SqlData(in_metadata),
    m_buffer(NULL),
    m_isInitialized(false)
{
    m_length = static_cast<simba_uint32>(sizeof(TDWExactNumericType));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCICustomNumeric::~OCICustomNumeric()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void* OCICustomNumeric::GetBuffer()
{
    assert(!IsNull());

    // Perform the conversion from Oracle NUMBER to SDK numeric.
    // NOTE: We assume that if m_buffer is NULL, we're actually getting a buffer for a parameter.
    // otherwise we're doing retrieval from Oracle.
    if (m_buffer && !m_isInitialized)
    {
        ConvertToNumeric(m_buffer->GetBuffer(), m_numericBuffer);
        m_isInitialized = true;
    }

    return &m_numericBuffer;
}
