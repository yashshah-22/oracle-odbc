// =================================================================================================
///  @file CharToIntervalTypesConversion.h
///
///  Definition of utility conversion functions used in common by various character types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#include "UnicodeStringTypesConversion.h"
#include "TypedDataWrapperDefns.h"
#include "TDWIntervalConversionMapping.h"
#include "SupportException.h"
#include "TDWTypeToDataTypeMapping.h"
#include "IntervalParserFacade.h"
#include  "IntervalParser.h"

#include <limits>

namespace
{
    // Required fields for year-month qualifiers.
    const simba_uint32 g_hasYear = 1 << 0;
    const simba_uint32 g_hasMonth = 1 << 1;

    const simba_uint32 g_yearFields = g_hasYear;
    const simba_uint32 g_monthFields = g_hasMonth;
    const simba_uint32 g_yearMonthFields = g_hasYear | g_hasMonth;

    // Required fields for day-time qualifiers.
    const simba_uint32 g_hasDay = 1 << 0;
    const simba_uint32 g_hasHour = 1 << 1;
    const simba_uint32 g_hasMinute = 1 << 2;
    const simba_uint32 g_hasSecond = 1 << 3;

    const simba_uint32 g_dayFields = g_hasDay;
    const simba_uint32 g_hourFields = g_hasHour;
    const simba_uint32 g_minuteFields = g_hasMinute;
    const simba_uint32 g_secondFields = g_hasSecond;
    const simba_uint32 g_dayHourFields = g_hasDay | g_hasHour;
    const simba_uint32 g_dayMinuteFields = g_dayHourFields | g_hasMinute;
    const simba_uint32 g_daySecondFields = g_dayMinuteFields | g_hasSecond;
    const simba_uint32 g_hourMinuteFields = g_hasHour | g_hasMinute;
    const simba_uint32 g_hourSecondFields = g_hourMinuteFields | g_hasSecond;
    const simba_uint32 g_minuteSecondFields = g_hasMinute | g_hasSecond;
}

namespace Simba
{
namespace Support
{
    /// @brief Structure containing a year and optional month as well as a positive/negative 
    ///    indicator.
    struct YearMonthValueStruct
    {
        simba_uint32 m_firstValue;
        simba_uint32 m_secondValue;
        simba_uint32 m_leadingPrecision;
        bool m_hasOneField;
        bool m_isNegative;
        bool m_hasLeadingFieldPrecision;
        simba_uint32 m_presentFields;

        /// @brief Constructor.
        YearMonthValueStruct() :
            m_firstValue(0),
            m_secondValue(0),
            m_leadingPrecision(0),
            m_hasOneField(true),
            m_isNegative(false),
            m_hasLeadingFieldPrecision(false),
            m_presentFields(0)
        {
            ; // Do nothing.
        }
    };

    /// @brief Structure containing date/time information with fractional time precision and a 
    ///    positive/negative indicator.
    struct DaySecondValueStruct
    {
        simba_uint32 Day;
        simba_uint32 Hour;
        simba_uint32 Minute;
        simba_uint32 Second;
        simba_uint32 Fraction;
        simba_uint8 NumFields;
        simba_uint32 m_leadingPrecision;
        simba_uint16 m_secondsPrecision;
        bool IsNegative;
        bool m_hasLeadingFieldPrecision;
        bool m_hasSecondsPrecision;
        simba_uint32 m_presentFields;

        /// @brief Constructor.
        DaySecondValueStruct() :
            Day(0),
            Hour(0),
            Minute(0),
            Second(0),
            Fraction(0),
            NumFields(0),
            m_leadingPrecision(0),
            m_secondsPrecision(0),
            IsNegative(false),
            m_hasLeadingFieldPrecision(false),
            m_hasSecondsPrecision(false),
            m_presentFields(0)
        {
            ; // Do nothing.
        }
    };

    /// @brief Enumerated value of all possible conversion result states.
    enum ConversionStatus {
        SUCCESS,
        INVALID_CHAR_VAL_FOR_CAST,
        OVERFLOW_INVALID,
        OVERFLOW_TOO_SMALL,
        OVERFLOW_TOO_LARGE,
        FRACTIONAL_TRUNCATION_ROUNDED_UP,
        FRACTIONAL_TRUNCATION_ROUNDED_DOWN,
        FRAC_TRUNCATION,
        FAIL
    };

namespace CharToIntervalTypesConversion
{
    
    /// @brief Checks returned conversion status enum and posts correct error msg to listener.
    ///
    /// @param in_status Conversion error status to be posted.
    /// @param in_listener  Listener in which to post possible conversion error/warning
    ///  (only one per conversion is allowed).
    inline void ConvertErrorPosting(
        ConversionStatus in_status,
        IConversionListener& in_listener)
    {
        switch (in_status)
        {
            case INVALID_CHAR_VAL_FOR_CAST:
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                break;
            case OVERFLOW_INVALID:
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
                break;
            case OVERFLOW_TOO_SMALL:
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
                break;
            case OVERFLOW_TOO_LARGE:
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
                break;
            case FRACTIONAL_TRUNCATION_ROUNDED_UP:
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                break;
            case FRACTIONAL_TRUNCATION_ROUNDED_DOWN:
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                break;
            default:
                assert(false);
        }
    }
    
    /// @brief Checks returned conversion status enum and posts correct error msg to listener.
    ///
    /// @param in_status Conversion error status to be posted.
    /// @param in_listener  Listener in which to post possible conversion error/warning
    ///  (only one per conversion is allowed).
    inline void ConvertWarningToErrorPosting(
        ConversionStatus in_status,
        IConversionListener& in_listener)
    {
        switch (in_status)
        {
        case INVALID_CHAR_VAL_FOR_CAST:
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            break;
        case OVERFLOW_INVALID:
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            break;
        case OVERFLOW_TOO_SMALL:
        case FRACTIONAL_TRUNCATION_ROUNDED_UP:
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            break;
        case OVERFLOW_TOO_LARGE:
        case FRACTIONAL_TRUNCATION_ROUNDED_DOWN :
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            break;
        default:
            assert(false);
        }
    }

    /// @brief Converts a string to an integer of type T.
    ///
    /// This function will parse the input string as an integer of type T, finishing upon the first of:
    /// A) Reaching in_strEnd.
    /// B) Parsing maxSize characters.
    /// C) Coming across a non-digit character.
    ///
    /// NOTE: maxSize MUST be small enough so that no string of size maxSize can possibly
    ///  overflow type T. No overflow checking is done by this function.
    ///
    ///  Also, we must have maxSize > 0 and in_stringBegin < in_stringEnd. This function will throw
    ///  an exception if there isn't at least one digit to parse.
    ///
    /// @param in_string The start of the string to parse.
    /// @param in_strEnd One past the end of the string to parse.
    /// @param out_parsedEnd One past the end of the portion of the string which was parsed.
    /// @param out_result  The parsed value.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    template <typename T, simba_size_t maxSize>
    ConversionStatus ConvertDigitStringToNum(
        const simba_char*& io_stringBegin,
        const simba_char* in_stringEnd,
        T& out_result)
    {
        assert(io_stringBegin);
        assert(in_stringEnd);
        
        // This function should only be used for integers.
        assert(std::numeric_limits<T>::is_integer);
        
        // Disable warnings about conditional expressions being constant.
        SIMBA_DISABLE_MSVC_WARNING_BEGIN(4127);
            // This function should only be used for strings which cannot cause overflow for the given type.
            assert(maxSize <= static_cast<simba_size_t>(std::numeric_limits<T>::digits10));
        SIMBA_DISABLE_MSVC_WARNING_END();
        
        if (!maxSize || (io_stringBegin >= in_stringEnd))
        {
            // There must be at least one digit to parse.
            return INVALID_CHAR_VAL_FOR_CAST;
        }
        
        simba_size_t toConsume = simba_min(maxSize, static_cast<simba_size_t>(in_stringEnd - io_stringBegin));
        const simba_char * const beyondLast = io_stringBegin + toConsume;
        
        // Take care of first digit separately.
        simba_char firstDigit = *io_stringBegin;
        if ((firstDigit < '0') || (firstDigit > '9'))
        {
            // There must be at least one digit to parse.
            return INVALID_CHAR_VAL_FOR_CAST;
        }
        out_result = firstDigit - '0';
        ++io_stringBegin;
        
        for (; io_stringBegin != beyondLast; ++io_stringBegin)
        {
            simba_char currDigit = *io_stringBegin;
            if ((currDigit < '0') || (currDigit > '9'))
            {
                break;
            }
            
            out_result *= 10;
            out_result += currDigit - '0';
        }
        
        return SUCCESS;
    }
    
    /// @brief Parse an interval field (other than fractional seconds) into a simba_uint32.
    ///
    /// @param io_stringBegin  The beginning of the string to parse.
    ///  Will point one past the end of the portion of string parsed upon return.
    ///
    /// @param in_stringEnd One past the end of the buffer pointed to by io_stringBegin.
    /// @param in_isLeadingField Whether the field being parsed is a leading field.
    /// Determines max # of characters to parse.
    /// (9 for leading fields, 2 for non-leading fields)
    /// @param in_isIntervalNegative Whether the interval being parsed is negative
    /// @param out_fieldValue  Will be set to the parsed value upon return.
    ///
    /// This function will parse some prefix of the buffer specified by [io_stringBegin, in_stringEnd).
    /// It will stop upon encountering any non-digit character, or once it has parsed 9 characters for
    /// leading fields, or 2 characters for non-leading fields.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    inline ConversionStatus ParseIntervalField(
        const simba_char*& io_stringBegin,
        const simba_char* in_stringEnd,
        bool in_isLeadingField,
        bool in_isIntervalNegative,
        simba_uint32& out_fieldValue)
    {
        ConversionStatus error = SUCCESS;
        if (in_isLeadingField)
        {
            error = ConvertDigitStringToNum<simba_uint32, 9>(
            io_stringBegin,
            in_stringEnd,
            out_fieldValue);
        }
        else
        {
            error = ConvertDigitStringToNum<simba_uint32, 2>(
            io_stringBegin,
            in_stringEnd,
            out_fieldValue);
        }
        
        if (SUCCESS != error)
        {
            return error;
        }
        
        if (io_stringBegin < in_stringEnd && NumberConverter::IsDigit(*io_stringBegin))
        {
            if (in_isLeadingField)
            {
                if (in_isIntervalNegative)
                {
                    return OVERFLOW_TOO_SMALL;
                }
                else
                {
                    return OVERFLOW_TOO_LARGE;
                }
            }
            else
            {
                return INVALID_CHAR_VAL_FOR_CAST;
            }
        }
        
        return SUCCESS;
    }
    
    /// @brief Parse an interval fractional seconds field into a simba_uint32.
    ///
    /// @param io_stringBegin  The beginning of the string to parse.
    /// @param in_stringEnd One past the end of the buffer pointed to by io_stringBegin.
    /// @param out_fieldValue  Will be set to the parsed value upon return.
    ///
    /// This function will parse the buffer specified by [io_stringBegin, in_stringEnd).
    /// If this buffer is more than 9 characters long, or contains a non-digit character,
    /// it will return a non-successful ConversionStatus
    ///
    inline ConversionStatus ParseFractionalSeconds(
        const simba_char* io_stringBegin,
        const simba_char* in_stringEnd,
        simba_uint32& out_fieldValue)
    {
        ConversionStatus error = SUCCESS;
        error =
        ConvertDigitStringToNum<simba_uint32, 9>(io_stringBegin, in_stringEnd, out_fieldValue);
        
        if (SUCCESS != error)
        {
            return error;
        }
        
        if (io_stringBegin < in_stringEnd)
        {
            while (io_stringBegin < in_stringEnd)
            {
                if (!NumberConverter::IsDigit(*io_stringBegin++))
                {
                    // If there are any non-digit characters in the unparsed portion,
                    // we should return this error.
                    return INVALID_CHAR_VAL_FOR_CAST;
                }
            }
            
            // Otherwise the field was just too long.
            return OVERFLOW_INVALID;
        }
        
        return SUCCESS;
    }

    /// @brief Checks if the daytime values provided matches the fields in the interval qualifier.
    ///
    /// @param in_type The target type.
    /// @param in_target The target data object.
    ///
    /// @return True if all values present, or false if missing or have extra values.
    inline bool HasValuesForFields(
        const IntervalType& in_type,
        const simba_uint32 in_presentFields)
    {
        switch (in_type)
        {
            case YEAR:
            {
                return in_presentFields == g_yearFields;
            }
            case MONTH:
            {
                return in_presentFields == g_monthFields;
            }
            case YEAR_TO_MONTH:
            {
                return in_presentFields == g_yearMonthFields;
            }
            case DAY:
            {
                return in_presentFields == g_dayFields;
            }
            case HOUR:
            {
                return in_presentFields == g_hourFields;
            }
            case MINUTE:
            {
                return in_presentFields == g_minuteFields;
            }
            case SECOND:
            {
                return in_presentFields == g_secondFields;
            }
            case DAY_TO_HOUR:
            {
                return in_presentFields == g_dayHourFields;
            }
            case DAY_TO_MINUTE:
            {
                return in_presentFields == g_dayMinuteFields;
            }
            case DAY_TO_SECOND:
            {
                return in_presentFields == g_daySecondFields;
            }
            case HOUR_TO_MINUTE:
            {
                return in_presentFields == g_hourMinuteFields;
            }
            case HOUR_TO_SECOND:
            {
                return in_presentFields == g_hourSecondFields;
            }
            case MINUTE_TO_SECOND:
            {
                return in_presentFields == g_minuteSecondFields;
            }
            default:
            {
                return false;
            }
        }

    }

    /// @brief Checks if the trailing fields in Daytime interval literals conform to Gregorian constraints.
    ///
    /// @param in_type The target type.
    /// @param in_target The target data object.
    ///
    /// @return True if all trailing values are Gregorian, or false if any aren't.
    inline bool IsDaytimeGregorian(
        const IntervalType& in_type,
        const DaySecondValueStruct& in_target)
    {
        // Note: Logic for Year-month literals is already handled during parse time since its
        // trailing field can be easily inferred (MONTH is the only possible trailing field)
        switch (in_type)
        {
            case DAY_TO_HOUR:
            {
                return TDW_INTERVAL_MAX_HOUR >= in_target.Hour;
            }
            case DAY_TO_MINUTE:
            {
                return TDW_INTERVAL_MAX_HOUR >= in_target.Hour &&
                       TDW_INTERVAL_MAX_MINUTE >= in_target.Minute;
            }
            case DAY_TO_SECOND:
            {
                return TDW_INTERVAL_MAX_HOUR >= in_target.Hour &&
                       TDW_INTERVAL_MAX_MINUTE >= in_target.Minute &&
                       TDW_INTERVAL_MAX_SECOND >= in_target.Second;
            }
            case HOUR_TO_MINUTE:
            {
                return TDW_INTERVAL_MAX_MINUTE >= in_target.Minute;
            }
            case HOUR_TO_SECOND:
            {
                return TDW_INTERVAL_MAX_MINUTE >= in_target.Minute &&
                       TDW_INTERVAL_MAX_SECOND >= in_target.Second;
            }
            case MINUTE_TO_SECOND:
            {
                return TDW_INTERVAL_MAX_SECOND >= in_target.Second;
            }
            default:
            {
                return true;
            }
        }
    }

    /// @brief Corrects values placed in incorrect fields of DaySecond structs after parsing. 
    ///
    /// @param in_type The target type.
    /// @param in_target The DaySecond structure.
    inline void CorrectFields(
        const IntervalType& in_type,
        DaySecondValueStruct& io_target)
    {
        // Note: Because of how the parser works, for values in the form of xx:xx, there is
        // no way to differentiate between HH:MM and MM:SS during parse time, so
        // it assumes HH:MM. Therefore this needs to be corrected if target type is
        // SECOND or MINUTE TO SECOND.

        // Similarly, single daytime values are put into the Day field so correct that.
        // If it's just a single value, the parser works by just temporarily placing it into DAY, 
        // since there's no way to differentiate it from the other fields during parsing. 
        switch (in_type)
        {
            case HOUR:
            case HOUR_TO_MINUTE:
            case HOUR_TO_SECOND:
            {
                if (g_dayFields == io_target.m_presentFields)
                {
                    io_target.Hour = io_target.Day;
                    io_target.Day = 0;
                    io_target.m_presentFields = g_hourFields;
                }
                break;
            }
            case MINUTE:
            {
                if (g_dayFields == io_target.m_presentFields)
                {
                    io_target.Minute = io_target.Day;
                    io_target.Day = 0;
                    io_target.m_presentFields = g_minuteFields;
                }
                break;
            }
            case SECOND:
            {
                if (g_dayFields == io_target.m_presentFields)
                {
                    io_target.Second = io_target.Day;
                    io_target.Day = 0;
                    io_target.m_presentFields = g_secondFields;
                }
                else if (g_hourMinuteFields == io_target.m_presentFields)
                {
                    io_target.Second = io_target.Minute;
                    io_target.Minute = io_target.Hour;
                    io_target.Hour = 0;
                    io_target.m_presentFields = g_minuteSecondFields;
                }
                break;
            }
            case MINUTE_TO_SECOND:
            {
                if (g_dayFields == io_target.m_presentFields)
                {
                    io_target.Minute = io_target.Day;
                    io_target.Day = 0;
                    io_target.m_presentFields = g_minuteFields;
                }
                else if (g_hourMinuteFields == io_target.m_presentFields)
                {
                    io_target.Second = io_target.Minute;
                    io_target.Minute = io_target.Hour;
                    io_target.Hour = 0;
                    io_target.m_presentFields = g_minuteSecondFields;
                }
                break;
            }
            default:
            {
                // Do nothing.
            }
        }
       
    }

    /// @brief Corrects values placed in incorrect fields of YearMonth structs after parsing. 
    ///
    /// @param in_type The target type.
    /// @param in_target The YearMonth structure.
    inline void CorrectFields(
        const IntervalType& in_type,
        YearMonthValueStruct& io_target)
    {
        switch (in_type)
        {
            case MONTH:
            {
                // YearMonth structure differentiates using First Value and Second Value
                // so it is already in the right place. Just correct the present fields.
                if (g_yearFields == io_target.m_presentFields)
                {
                    io_target.m_presentFields = g_monthFields;
                }
            }
            default:
            {
                // Do nothing.
            }
        }
    }
    
    /// @brief Convert from a character string to a day second interval.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param io_target The target data object.
    /// @param in_type The target type.
    /// @param in_precision The target fractional precision.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    inline ConversionStatus CharToDaySecondInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        DaySecondValueStruct& io_target,
        const IntervalType& in_type,
        simba_int16 in_precision = 0)
    {
        // Look for a negative sign.
        io_target.IsNegative = !LTrimAndGetSign(in_sourceBuffer, in_sourceLength);

        // Find the first non-digit value to determine what sort of literal is being parsed.
        simba_size_t index = 0;
        while ((index < in_sourceLength) &&
        NumberConverter::IsDigit(in_sourceBuffer[index]))
        {
            ++index;
        }
        
        // Strip the trailing whitespace.
        for (; (in_sourceLength > 0) && (' ' == in_sourceBuffer[in_sourceLength - 1]); --in_sourceLength);
        
        if (0 == in_sourceLength)
        {
            return INVALID_CHAR_VAL_FOR_CAST;
        }
        
        // Use an indicator to determine what type of literal is being parsed.
        enum IntervalFieldType
        {
            DAY,
            HOUR,
            MINUTE,
            SECOND,
            FRACTION
        };
        
        IntervalFieldType indicator = DAY;
        
        if (index < in_sourceLength)
        {
            switch (in_sourceBuffer[index])
            {
                // Treat single field values and days the same.
                case TDW_DAYHOUR_SEPARATOR:
                {
                    indicator = DAY;
                    break;
                }
                
                case TDW_HOURSECOND_SEPARATOR:
                {
                    // Determine if this is an hour for the leading field, or a minute.
                    ++index;
                    while ((index < in_sourceLength) &&
                    NumberConverter::IsDigit(in_sourceBuffer[index]))
                    {
                        ++index;
                    }
                    
                    if ((index < in_sourceLength) &&
                    TDW_SECONDFRACTION_SEPARATOR == in_sourceBuffer[index])
                    {
                        indicator = MINUTE;
                    }
                    else
                    {
                        indicator = HOUR;
                    }
                    break;
                }
                
                case TDW_SECONDFRACTION_SEPARATOR:
                {
                    indicator = SECOND;
                    break;
                }
                
                default:
                {
                    return INVALID_CHAR_VAL_FOR_CAST;
                }
            }
        }
        
        try
        {
            // Create a flag to indicate a field before the current field has been parsed, so length
            // restrictions should be enforced.
            bool hasLeadingField = false;
            
            const simba_char* parseStart = in_sourceBuffer;
            const simba_char* const parseEnd = parseStart + in_sourceLength;
            
            while (parseStart < parseEnd)
            {
                io_target.NumFields++;
                
                switch (indicator)
                {
                    case DAY:
                    {
                        ConversionStatus convResult = ParseIntervalField(
                            parseStart,
                            parseEnd,
                            true,
                            io_target.IsNegative,
                            io_target.Day);
                        
                        if (SUCCESS != convResult)
                        {
                            return convResult;
                        }
                        
                        hasLeadingField = true;
                        io_target.m_presentFields |= g_dayFields;
                        indicator = HOUR;
                        
                        // Verify the next separator if not at the end of the string.
                        if ((parseStart < parseEnd) &&
                            (TDW_DAYHOUR_SEPARATOR != *parseStart))
                        {
                            return INVALID_CHAR_VAL_FOR_CAST;
                        }
                        break;
                    }
                    
                    case HOUR:
                    {
                        ConversionStatus convResult = ParseIntervalField(
                            parseStart,
                            parseEnd,
                            !hasLeadingField,
                            io_target.IsNegative,
                            io_target.Hour);

                        if (SUCCESS != convResult)
                        {
                            return convResult;
                        }
                        
                        hasLeadingField = true;
                        io_target.m_presentFields |= g_hourFields;
                        indicator = MINUTE;
                        
                        // Verify the next separator if not at the end of the string.
                        if ((parseStart < parseEnd) &&
                            (TDW_HOURSECOND_SEPARATOR != *parseStart))
                        {
                            return INVALID_CHAR_VAL_FOR_CAST;
                        }
                        break;
                    }
                    
                    case MINUTE:
                    {
                        ConversionStatus convResult = ParseIntervalField(
                            parseStart,
                            parseEnd,
                            !hasLeadingField,
                            io_target.IsNegative,
                            io_target.Minute);

                        if (SUCCESS != convResult)
                        {
                            return convResult;
                        }
                        
                        hasLeadingField = true;
                        io_target.m_presentFields |= g_minuteFields;
                        indicator = SECOND;
                        
                        // Verify the next separator if not at the end of the string.
                        if ((parseStart < parseEnd) &&
                            (TDW_HOURSECOND_SEPARATOR != *parseStart))
                        {
                            return INVALID_CHAR_VAL_FOR_CAST;
                        }
                        break;
                    }
                    
                    case SECOND:
                    {
                        ConversionStatus convResult = ParseIntervalField(
                            parseStart,
                            parseEnd,
                            !hasLeadingField,
                            io_target.IsNegative,
                            io_target.Second);

                        if (SUCCESS != convResult)
                        {
                            return convResult;
                        }
                        
                        hasLeadingField = true;
                        io_target.m_presentFields |= g_secondFields;
                        indicator = FRACTION;
                        
                        // Verify the next separator if not at the end of the string.
                        if ((parseStart < parseEnd) &&
                            (TDW_SECONDFRACTION_SEPARATOR != *parseStart))
                        {
                            return INVALID_CHAR_VAL_FOR_CAST;
                        }
                        break;
                    }
                    
                    case FRACTION:
                    {
                        if (!hasLeadingField)
                        {
                            // There should never be only a fraction, it should have a leading second.
                            return INVALID_CHAR_VAL_FOR_CAST;
                        }
                        
                        // The difference between precision and the fraction's length.
                        simba_int64 precisionDiff = in_precision - (parseEnd - parseStart);
                        
                        ConversionStatus convResult =
                        ParseFractionalSeconds(parseStart, parseEnd, io_target.Fraction);
                        
                        if (SUCCESS != convResult)
                        {
                            return convResult;
                        }
                        
                        if (precisionDiff > 0)
                        {
                            // Adjust the precision of the fractional component to so if a value of
                            // ".05" was given with a precision of 6, it will have a fractional value of
                            // 50000 instead of 5.
                            io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(precisionDiff));
                        }
                        
                        return SUCCESS;
                    }
                    
                    default:
                    {
                        return INVALID_CHAR_VAL_FOR_CAST;
                    }
                }
                
                // Skip the separator.
                ++parseStart;
            }

            // Place values back into correct fields after parsing them into the struct.
            CorrectFields(in_type, io_target);
        }
        catch (ErrorException&)
        {
            return INVALID_CHAR_VAL_FOR_CAST;
        }
        
        return SUCCESS;
    }

    /// @brief Convert from a character string to a year month interval.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param io_target The target data object.
    /// @param in_type The target type.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    inline ConversionStatus CharToYearMonthInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        YearMonthValueStruct& io_target,
        const IntervalType& in_type)
    {
        // Look for a negative sign.
        io_target.m_isNegative = !LTrimAndGetSign(in_sourceBuffer, in_sourceLength);

        // Strip the trailing whitespace.
        for (; (in_sourceLength > 0) && (' ' == in_sourceBuffer[in_sourceLength - 1]); --in_sourceLength);

        try
        {
            const simba_char* parseEnd = in_sourceBuffer;
            const simba_char* const bufferEnd = in_sourceBuffer + in_sourceLength;
            ConversionStatus error = ParseIntervalField(
                parseEnd,
                bufferEnd,
                true,
                io_target.m_isNegative,
                io_target.m_firstValue);

            if (SUCCESS != error)
            {
                return error;
            }

            if (parseEnd == bufferEnd)
            {
                io_target.m_hasOneField = true;
                io_target.m_secondValue = 0;
                io_target.m_presentFields = g_yearFields;
            }
            else
            {
                // There is some unparsed string remaining. Try to parse as a year-month interval.
                assert(parseEnd < bufferEnd);
                simba_char separator = *parseEnd;

                if (TDW_YEARMONTH_SEPARATOR == separator)
                {
                    ++parseEnd;
                    io_target.m_hasOneField = false;
                    io_target.m_presentFields = g_yearMonthFields;

                    error = ParseIntervalField(
                        parseEnd,
                        bufferEnd,
                        false,
                        io_target.m_isNegative,
                        io_target.m_secondValue);

                    if (SUCCESS != error)
                    {
                        return error;
                    }

                    if ((parseEnd != bufferEnd) || (TDW_INTERVAL_MAX_MONTH < io_target.m_secondValue))
                    {
                        return INVALID_CHAR_VAL_FOR_CAST;
                    }
                }
                else if (NumberConverter::IsDigit(separator))
                {
                    // The first field was too long.
                    if (io_target.m_isNegative)
                    {
                        return OVERFLOW_TOO_SMALL;
                    }
                    else
                    {
                        return OVERFLOW_TOO_LARGE;
                    }
                }
                else
                {
                    return INVALID_CHAR_VAL_FOR_CAST;
                }
            }

            // Place values back into correct fields after parsing them into the struct.
            CorrectFields(in_type, io_target);
        }
        catch (ErrorException&)
        {
            return INVALID_CHAR_VAL_FOR_CAST;
        }

        return SUCCESS;
    }

    /// @brief Convert from a character string that has Interval Literals to a day second interval.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param io_target The target data object.
    /// @param in_intervalParser Parser to Parse IntervalLiterals
    /// @param in_precision The target fractional precision.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    inline ConversionStatus CharIntervalLiteralToDaySecondInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        DaySecondValueStruct& io_target,
        IntervalType in_intervalType,
        IntervalParserFacade& in_intervalParser,
        simba_int16 in_precision = 0)
    {
        // Try to parse the interval literal using the parser and extract the value, 
        // if parsing fails then treat as if it were a normal interval value.
        IntervalData parsedIntervalData;
        simba_string intervalToParse = simba_string(in_sourceBuffer, in_sourceLength);
        bool isParseSuccessful = in_intervalParser.Parse(intervalToParse.c_str(), parsedIntervalData);
        ConversionStatus result = FAIL;
        if (isParseSuccessful)
        {
            //set the leading and seconds field, if they are present in the interval literal.
            io_target.m_hasLeadingFieldPrecision = parsedIntervalData.m_hasLeadingPrecision;
            io_target.m_leadingPrecision = parsedIntervalData.m_leadingPrecision;
            io_target.m_hasSecondsPrecision = parsedIntervalData.m_hasSecondsPrecision;
            io_target.m_secondsPrecision = parsedIntervalData.m_secondsPrecison;

            // If the value extracted from the Interval has Seconds Fractional precision use it.
            in_precision = io_target.m_hasSecondsPrecision ? io_target.m_secondsPrecision : in_precision;
            result = CharToDaySecondInterval(parsedIntervalData.m_intervalValue.c_str(),
                parsedIntervalData.m_intervalValue.size(), io_target, 
                parsedIntervalData.m_intervalType, in_precision);

            io_target.IsNegative = parsedIntervalData.m_signValue == 1;

            // Interval Conversion Mismatch, Interval found in the Interval Literal is different from
            // the Interval Type that is being converted.
            // Each field specified in the interval qualifier must have a corresponding decimal
            // value in the interval literal, or else it's considered invalid.
            // Each trailing field must conform to the Gregorian calendar constraints.
            if (parsedIntervalData.m_intervalType != in_intervalType || 
                !HasValuesForFields(parsedIntervalData.m_intervalType, io_target.m_presentFields) || 
                !IsDaytimeGregorian(parsedIntervalData.m_intervalType, io_target))
            {
                result = INVALID_CHAR_VAL_FOR_CAST;
            }
        }
        else
        {
            result = CharToDaySecondInterval(in_sourceBuffer, in_sourceLength, io_target, 
                in_intervalType, in_precision);
        }

        return result;
    }

    /// @brief Converts from a character string that has Interval Literals to a year month interval.
    /// 
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param io_target The target data object.
    /// @param in_intervalType  callers target interval type.
    /// @param in_intervalParser Parser to parse the IntervalLiterals.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    inline ConversionStatus CharIntervalLiteralToYearMonthInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        YearMonthValueStruct& io_target,
        IntervalType in_intervalType,
        IntervalParserFacade& in_intervalParser)
    {
        IntervalData parsedIntervalData;
        simba_string intervalToParse = simba_string(in_sourceBuffer, in_sourceLength);
        bool isParseSuccessful = in_intervalParser.Parse(intervalToParse.c_str(), parsedIntervalData);
        ConversionStatus result = FAIL;
        if (isParseSuccessful)
        {
            result = CharToYearMonthInterval(parsedIntervalData.m_intervalValue.c_str(),
                parsedIntervalData.m_intervalValue.size(), io_target, parsedIntervalData.m_intervalType);

            // fill the leading precision if the Interval literal has one.
            io_target.m_hasLeadingFieldPrecision = parsedIntervalData.m_hasLeadingPrecision;
            io_target.m_leadingPrecision = parsedIntervalData.m_leadingPrecision;
            io_target.m_isNegative = parsedIntervalData.m_signValue == 1;

            // Interval Conversion Mismatch, Interval found in the Interval Literal is different from
            // the Interval Type that is being converted.
            // Each field specified in the interval qualifier must have a corresponding decimal
            // value in the interval literal, or else it's considered invalid.
            if (parsedIntervalData.m_intervalType != in_intervalType ||
                !HasValuesForFields(parsedIntervalData.m_intervalType, io_target.m_presentFields))
            {
                result = INVALID_CHAR_VAL_FOR_CAST;
            }
        }
        else
        {
            result = CharToYearMonthInterval(in_sourceBuffer, in_sourceLength, io_target, in_intervalType);
        }

        return result;
    }
    
    /// @brief Get the leading field precision for the specified interval type
    ///
    /// @param IntervalTypeT  The type of the interval.
    /// @param io_interval  The target interval.
    ///
    /// @return The precision of the leading field.
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const SQL_INTERVAL_STRUCT& io_interval)
    {
        // This should never be called.
        assert(false);
        SITHROW_INVALID_OPR("Convert");
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWSingleFieldInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Value);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWDayHourInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Day);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWDayMinuteInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Day);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWDaySecondInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Day);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWHourMinuteInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Hour);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWHourSecondInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Hour);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWMinuteSecondInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Minute);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWSecondInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Second);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <TDWType IntervalTypeT>
    inline simba_uint8 GetLeadingFieldPrecision(const TDWYearMonthInterval& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(io_interval.Year);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.day));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.day));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.day));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.day));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.hour));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.hour));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.hour));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.minute));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.minute));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_MONTH>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.year_month.month));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.day_second.second));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_YEAR>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.year_month.year));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint8 GetLeadingFieldPrecision<TDW_C_INTERVAL_YEAR_TO_MONTH>(
        const SQL_INTERVAL_STRUCT& io_interval)
    {
        return NumberConverter::GetNumberOfDigits(
            static_cast<simba_uint32>(io_interval.intval.year_month.year));
    }

    /// @brief Adjust the precision of the interval so that it is adjusted to be accurate with
    /// 9 digits of precision.
    ///
    /// @param in_interval  The interval to adjust. (NOT OWN)
    /// @param in_targetPrecision  The target precision to adjust to.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    template <typename IntervalT>
    inline ConversionStatus AdjustFractionalPrecision(
        IntervalT& in_interval,
        simba_int16 in_targetPrecision)
    {
        // Adjust the precision to be correct for the interval struct.
        simba_int16 numFractionDigits = NumberConverter::GetNumberOfDigits(in_interval.Fraction);

        if ((in_interval.Fraction > 0) && (numFractionDigits > in_targetPrecision))
        {
            // Truncate the fraction.
            in_interval.Fraction /= static_cast<simba_uint32>(simba_pow10(
                numFractionDigits - in_targetPrecision));

            if (in_interval.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        return SUCCESS;
    }

    /// @brief Checks Whether the leading precision of the Target Interval Object is within 
    ///        the in_lengthOrIntervalPrecision.
    ///
    /// @param in_tdwInterval  The Target Interval Object.
    /// @param in_lengthOrIntervalPrecision  target's leading number of digits.
    ///
    /// @return Conversion status is SUCCESS in case of success, or OVERFLOW_TOO_SMALL and
    ///         OVERFLOW_TOO_SMALL in case of leading precision exceeds the given precision.
    template <TDWType TDWTypeT, typename TDWIntervalT>
    inline ConversionStatus CheckLeadingPrecision(
        TDWIntervalT& in_tdwInterval,
        simba_unsigned_native in_lengthOrIntervalPrecision)
    {
        simba_unsigned_native leadingPrecision = GetLeadingFieldPrecision<TDWTypeT>(in_tdwInterval);
        if (in_lengthOrIntervalPrecision < leadingPrecision)
        {
            if (in_tdwInterval.IsNegative)
            {
                return OVERFLOW_TOO_SMALL;
            }
            else
            {
                return OVERFLOW_TOO_LARGE;
            }
        }

        return SUCCESS;
    }

    /// @brief Convert from a character string to an interval.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param io_target The target data object.
    ///
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    template <TDWType TargetT, typename IntervalT>
    inline ConversionStatus CharToInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        IntervalT& io_target,
        IntervalParserFacade& in_intervalParser);
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToYearInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        YearMonthValueStruct yearMonth;
        ConversionStatus result = CharIntervalLiteralToYearMonthInterval(in_sourceBuffer, in_sourceLength,
            yearMonth, YEAR, in_intervalParser);

        io_target.Value = yearMonth.m_firstValue;
        io_target.IsNegative = yearMonth.m_isNegative;

        if ((SUCCESS == result) && !yearMonth.m_hasOneField)
        {
            if (yearMonth.m_isNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && yearMonth.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, yearMonth.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_YEAR, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToYearInterval<TDW_C_INTERVAL_YEAR>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_YEAR, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToYearInterval<TDW_SQL_INTERVAL_YEAR>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToMonthInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        YearMonthValueStruct yearMonth;
        ConversionStatus result = CharIntervalLiteralToYearMonthInterval(in_sourceBuffer, in_sourceLength,
            yearMonth, MONTH, in_intervalParser);

        if (yearMonth.m_hasOneField)
        {
            // If there is only one value, it will be placed into the first field.
            io_target.Value = yearMonth.m_firstValue;
        }
        else
        {
            io_target.Value = (yearMonth.m_firstValue * MONTHS_PER_YEAR) + yearMonth.m_secondValue;
        }

        io_target.IsNegative = yearMonth.m_isNegative;

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && yearMonth.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, yearMonth.m_leadingPrecision);
        }

        return result;
    }


    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_MONTH, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMonthInterval<TDW_C_INTERVAL_MONTH>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_MONTH, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMonthInterval<TDW_SQL_INTERVAL_MONTH>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToYearToMonthInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWYearMonthInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        YearMonthValueStruct yearMonth;
        ConversionStatus result = CharIntervalLiteralToYearMonthInterval(in_sourceBuffer, in_sourceLength,
            yearMonth, YEAR_TO_MONTH, in_intervalParser);

        io_target.Year = yearMonth.m_firstValue;
        io_target.Month = (yearMonth.m_hasOneField) ? 0 : yearMonth.m_secondValue;
        io_target.IsNegative = yearMonth.m_isNegative;

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && yearMonth.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, yearMonth.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_YEAR_TO_MONTH, TDWYearMonthInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWYearMonthInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToYearToMonthInterval<TDW_C_INTERVAL_YEAR_TO_MONTH>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_YEAR_TO_MONTH, TDWYearMonthInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWYearMonthInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToYearToMonthInterval<TDW_SQL_INTERVAL_YEAR_TO_MONTH>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToDayInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer, in_sourceLength,
            daySecond, DAY, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Value = daySecond.Day +
            (daySecond.Hour / HOURS_PER_DAY) +
            (daySecond.Minute / MINUTES_PER_DAY) +
            (daySecond.Second / SECONDS_PER_DAY);
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Hour % HOURS_PER_DAY)) ||
            (0 != (daySecond.Minute % MINUTES_PER_DAY)) ||
            (0 != (daySecond.Second % SECONDS_PER_DAY)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;

    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_DAY, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayInterval<TDW_C_INTERVAL_DAY>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_DAY, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayInterval<TDW_SQL_INTERVAL_DAY>(in_sourceBuffer, in_sourceLength,
            io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToDayToHourInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayHourInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer,
            in_sourceLength, daySecond, DAY_TO_HOUR, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        simba_uint32 tempValue = daySecond.Hour +
            (daySecond.Minute / MINUTES_PER_HOUR) +
            (daySecond.Second / SECONDS_PER_HOUR);
        io_target.Hour = tempValue % HOURS_PER_DAY;
        io_target.Day = daySecond.Day + (tempValue / HOURS_PER_DAY);
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Minute % MINUTES_PER_HOUR)) ||
            (0 != (daySecond.Second % SECONDS_PER_HOUR)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDWDayHourInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayHourInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToHourInterval<TDW_C_INTERVAL_DAY_TO_HOUR>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDWDayHourInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayHourInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToHourInterval<TDW_SQL_INTERVAL_DAY_TO_HOUR>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToDayToMinuteInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer,
            in_sourceLength, daySecond, DAY_TO_MINUTE, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        // If the interval is HH:MM, then the hours should be converted to days as the leading field
        // is not constrained to [0-23].
        simba_uint32 tempValue = daySecond.Minute + (daySecond.Second / SECONDS_PER_MINUTE);
        io_target.Minute = tempValue % MINUTES_PER_HOUR;
        tempValue = daySecond.Hour + (tempValue / MINUTES_PER_HOUR);
        io_target.Hour = tempValue % HOURS_PER_DAY;
        io_target.Day = daySecond.Day + (tempValue / HOURS_PER_DAY);
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Second % SECONDS_PER_MINUTE)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is an Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDWDayMinuteInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToMinuteInterval<TDW_C_INTERVAL_DAY_TO_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDWDayMinuteInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWDayMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToMinuteInterval<TDW_SQL_INTERVAL_DAY_TO_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToHourInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer,
            in_sourceLength, daySecond, HOUR, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Value = (daySecond.Day * HOURS_PER_DAY) +
            daySecond.Hour +
            (daySecond.Minute / MINUTES_PER_HOUR) +
            (daySecond.Second / SECONDS_PER_HOUR);
        
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Minute % MINUTES_PER_HOUR)) ||
            (0 != (daySecond.Second % SECONDS_PER_HOUR)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_HOUR, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourInterval<TDW_C_INTERVAL_HOUR>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_HOUR, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourInterval<TDW_SQL_INTERVAL_HOUR>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToHourToMinuteInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWHourMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer,
            in_sourceLength, daySecond, HOUR_TO_MINUTE, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        simba_uint32 tempValue = daySecond.Minute + (daySecond.Second / SECONDS_PER_MINUTE);
        io_target.Minute = tempValue % MINUTES_PER_HOUR;
        io_target.Hour = (daySecond.Day * HOURS_PER_DAY) +
            daySecond.Hour +
            (tempValue / MINUTES_PER_HOUR);
        
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Second % SECONDS_PER_MINUTE)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDWHourMinuteInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWHourMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourToMinuteInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDWHourMinuteInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWHourMinuteInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourToMinuteInterval<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToMinuteInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(in_sourceBuffer,
            in_sourceLength, daySecond, MINUTE, in_intervalParser);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Value = (daySecond.Day * MINUTES_PER_DAY) +
            (daySecond.Hour * MINUTES_PER_HOUR) +
            daySecond.Minute +
            (daySecond.Second / SECONDS_PER_MINUTE);
        
        io_target.IsNegative = daySecond.IsNegative;

        if ((0 != (daySecond.Second % SECONDS_PER_MINUTE)) ||
            (0 != daySecond.Fraction))
        {
            if (daySecond.IsNegative)
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_UP;
            }
            else
            {
                return FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
            }
        }

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field truncation
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_C_INTERVAL_MINUTE, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMinuteInterval<TDW_C_INTERVAL_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToInterval<TDW_SQL_INTERVAL_MINUTE, TDWSingleFieldInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        TDWSingleFieldInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMinuteInterval<TDW_SQL_INTERVAL_MINUTE>(in_sourceBuffer,
            in_sourceLength, io_target, in_intervalParser);
    }

    /// @brief Convert from a character string to an interval with fractional seconds.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param in_precision The precision of the fractional seconds.
    /// @param io_target The target data object.
    /// @param in_intervalParser Parser to parse Interval literals.
    /// 
    /// @return Conversion status in case of error, or SUCCESS in case of success.
    template <TDWType TargetT, typename IntervalT>
    inline ConversionStatus CharToIntervalSeconds(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        IntervalT& io_target,
        IntervalParserFacade& in_intervalParser);
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToDayToSecondInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWDaySecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(
            in_sourceBuffer,
            in_sourceLength,
            daySecond,
            DAY_TO_SECOND,
            in_intervalParser,
            in_precision);

        if (SUCCESS != result)
        {
            return result;
        }

        // If the interval is does not have a leading day, then the fields are not constrained so
        // convert them as appropriate.
        io_target.Fraction = daySecond.Fraction;
        io_target.Second = daySecond.Second % SECONDS_PER_MINUTE;
        simba_uint32 tempVariable = daySecond.Minute + (daySecond.Second / SECONDS_PER_MINUTE);
        io_target.Minute = tempVariable % MINUTES_PER_HOUR;
        tempVariable = daySecond.Hour + (tempVariable / MINUTES_PER_HOUR);
        io_target.Hour = tempVariable % HOURS_PER_DAY;
        io_target.Day = daySecond.Day + (tempVariable / HOURS_PER_DAY);
        io_target.IsNegative = daySecond.IsNegative;

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field precision and seconds field precision.
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        if ((SUCCESS == result) && daySecond.m_hasSecondsPrecision)
        {
            result = AdjustFractionalPrecision(io_target, daySecond.m_secondsPrecision);

            //If fractional truncation occurs from interval literal fractional precision,
            //result would hold it and would be posted to listener later. If specified 
            // precision is larger, then raise the Fraction.
            if (in_precision > daySecond.m_secondsPrecision)
            {
                io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(in_precision
                    - daySecond.m_secondsPrecision));
            }
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_C_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWDaySecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToSecondInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_SQL_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWDaySecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToDayToSecondInterval<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToHourToSecondInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWHourSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(
            in_sourceBuffer,
            in_sourceLength,
            daySecond,
            HOUR_TO_SECOND,
            in_intervalParser,
            in_precision);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Fraction = daySecond.Fraction;
        io_target.Second = daySecond.Second % SECONDS_PER_MINUTE;
        simba_uint32 tempVariable = daySecond.Minute + (daySecond.Second / SECONDS_PER_MINUTE);
        io_target.Minute = tempVariable % MINUTES_PER_HOUR;
        io_target.Hour = (daySecond.Day * HOURS_PER_DAY) +
            daySecond.Hour +
            (tempVariable / MINUTES_PER_HOUR);
        
        io_target.IsNegative = daySecond.IsNegative;

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field precision and seconds field precision.
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        if ((SUCCESS == result) && daySecond.m_hasSecondsPrecision)
        {
            result = AdjustFractionalPrecision(io_target, daySecond.m_secondsPrecision);

            //If fractional truncation occurs from interval literal fractional precision,
            //result would hold it and would be posted to listener later. If specified 
            // precision is larger, then raise the Fraction.
            if (in_precision > daySecond.m_secondsPrecision)
            {
                io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(in_precision
                    - daySecond.m_secondsPrecision));
            }
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_C_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWHourSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourToSecondInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWHourSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToHourToSecondInterval<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToMinuteToSecondInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWMinuteSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(
            in_sourceBuffer,
            in_sourceLength,
            daySecond,
            MINUTE_TO_SECOND,
            in_intervalParser,
            in_precision);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Minute = (daySecond.Day * MINUTES_PER_DAY) +
            (daySecond.Hour * MINUTES_PER_HOUR) +
            daySecond.Minute +
            (daySecond.Second / SECONDS_PER_MINUTE);
        io_target.Second = daySecond.Second % SECONDS_PER_MINUTE;
        io_target.Fraction = daySecond.Fraction;
        
        io_target.IsNegative = daySecond.IsNegative;

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field precision and seconds field precision.
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        if ((SUCCESS == result) && daySecond.m_hasSecondsPrecision)
        {
            result = AdjustFractionalPrecision(io_target, daySecond.m_secondsPrecision);

            //If fractional truncation occurs from interval literal fractional precision,
            //result would hold it and would be posted to listener later. If specified 
            // precision is larger, then raise the Fraction.
            if (in_precision > daySecond.m_secondsPrecision)
            {
                io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(in_precision
                    - daySecond.m_secondsPrecision));
            }
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWMinuteSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMinuteToSecondInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWMinuteSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToMinuteToSecondInterval<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template<TDWType TDWTypeT>
    inline ConversionStatus CharToSecondsInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        DaySecondValueStruct daySecond;
        ConversionStatus result = CharIntervalLiteralToDaySecondInterval(
            in_sourceBuffer,
            in_sourceLength,
            daySecond,
            SECOND,
            in_intervalParser,
            in_precision);

        if (SUCCESS != result)
        {
            return result;
        }

        io_target.Second = (daySecond.Day * SECONDS_PER_DAY) +
            (daySecond.Hour * SECONDS_PER_HOUR) +
            (daySecond.Minute * SECONDS_PER_MINUTE) +
            daySecond.Second;
        io_target.Fraction = daySecond.Fraction;
        
        io_target.IsNegative = daySecond.IsNegative;

        // If input is a Interval Literal, then it can have leading field precision.
        // so check for the leading field precision and seconds field precision.
        if ((SUCCESS == result) && daySecond.m_hasLeadingFieldPrecision)
        {
            result = CheckLeadingPrecision<TDWTypeT>(io_target, daySecond.m_leadingPrecision);
        }

        if ((SUCCESS == result) && daySecond.m_hasSecondsPrecision)
        {
            result = AdjustFractionalPrecision(io_target, daySecond.m_secondsPrecision);

            //If fractional truncation occurs from interval literal fractional precision,
            //result would hold it and would be posted to listener later. If specified 
            // precision is larger, then raise the Fraction.
            if (in_precision > daySecond.m_secondsPrecision)
            {
                io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(in_precision
                    - daySecond.m_secondsPrecision));
            }

            /*
            // If result is SUCCESS, Provided Interval Literal has valid leading and Fractional Precisions.
            // Now scale the Fractional Part as per the precision provided in SqlMetaData
            if (SUCCESS == result)
            {
                simba_int32 numOfDigitsToScale = in_precision - daySecond.m_secondsPrecision;
                // Ok to scale up the Fractional part if SqlMetaData Precision is large.
                if (numOfDigitsToScale >= 0)
                {
                    io_target.Fraction *= static_cast<simba_uint32>(simba_pow10(numOfDigitsToScale));
                }

                // Scale down only if there is a non zero digit. 
                // If in_precision is less than the number nonzero digits then there is fractional truncation.
                // it will be caught one step down.
                else
                {
                    while (numOfDigitsToScale < 0 && (io_target.Fraction % 10 == 0))
                    {
                        numOfDigitsToScale++;
                        io_target.Fraction /= 10;
                    }
                }
            }
            */
        }

        return result;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_C_INTERVAL_SECOND, TDWSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToSecondsInterval<TDW_C_INTERVAL_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline ConversionStatus CharToIntervalSeconds<TDW_SQL_INTERVAL_SECOND, TDWSecondInterval>(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        simba_int16 in_precision,
        TDWSecondInterval& io_target,
        IntervalParserFacade& in_intervalParser)
    {
        return CharToSecondsInterval<TDW_SQL_INTERVAL_SECOND>(
            in_sourceBuffer,
            in_sourceLength,
            in_precision,
            io_target,
            in_intervalParser);
    }

    /// @brief Copy the value from the TDW interval struct to the SQL interval struct.
    ///
    /// @param in_source The source interval struct.
    /// @param io_target The target SQL interval struct. (NOT OWN)
    template <TDWType TDWTypeT, typename IntervalT>
    inline void CopyValue(const IntervalT& in_source, SQL_INTERVAL_STRUCT* io_target)
    {
        // This should never be called.
        assert(false);
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_DAY, TDWSingleFieldInterval>(
        const TDWSingleFieldInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_DAY;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.day = in_source.Value;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_DAY_TO_HOUR, TDWDayHourInterval>(
        const TDWDayHourInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_DAY_TO_HOUR;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.day = in_source.Day;
        io_target->intval.day_second.hour = in_source.Hour;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_DAY_TO_MINUTE, TDWDayMinuteInterval>(
        const TDWDayMinuteInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_DAY_TO_MINUTE;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.day = in_source.Day;
        io_target->intval.day_second.hour = in_source.Hour;
        io_target->intval.day_second.minute = in_source.Minute;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
        const TDWDaySecondInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_DAY_TO_SECOND;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.day = in_source.Day;
        io_target->intval.day_second.hour = in_source.Hour;
        io_target->intval.day_second.minute = in_source.Minute;
        io_target->intval.day_second.second = in_source.Second;
        io_target->intval.day_second.fraction = in_source.Fraction;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_HOUR, TDWSingleFieldInterval>(
        const TDWSingleFieldInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_HOUR;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.hour = in_source.Value;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDWHourMinuteInterval>(
        const TDWHourMinuteInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_HOUR_TO_MINUTE;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.hour = in_source.Hour;
        io_target->intval.day_second.minute = in_source.Minute;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
        const TDWHourSecondInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.hour = in_source.Hour;
        io_target->intval.day_second.minute = in_source.Minute;
        io_target->intval.day_second.second = in_source.Second;
        io_target->intval.day_second.fraction = in_source.Fraction;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_MINUTE, TDWSingleFieldInterval>(
        const TDWSingleFieldInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_MINUTE;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.minute = in_source.Value;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
        const TDWMinuteSecondInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.minute = in_source.Minute;
        io_target->intval.day_second.second = in_source.Second;
        io_target->intval.day_second.fraction = in_source.Fraction;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_MONTH, TDWSingleFieldInterval>(
        const TDWSingleFieldInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_MONTH;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.year_month.month = in_source.Value;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_SECOND, TDWSecondInterval>(
        const TDWSecondInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_SECOND;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.day_second.second = in_source.Second;
        io_target->intval.day_second.fraction = in_source.Fraction;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_YEAR, TDWSingleFieldInterval>(
        const TDWSingleFieldInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_YEAR;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.year_month.year = in_source.Value;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CopyValue<TDW_C_INTERVAL_YEAR_TO_MONTH, TDWYearMonthInterval>(
        const TDWYearMonthInterval& in_source,
        SQL_INTERVAL_STRUCT* io_target)
    {
        io_target->interval_type = SQL_IS_YEAR_TO_MONTH;
        io_target->interval_sign = (in_source.IsNegative) ? SQL_TRUE : SQL_FALSE;
        io_target->intval.year_month.year = in_source.Year;
        io_target->intval.year_month.month = in_source.Month;
    }

    /// @brief Helper to convert char to the specified C interval type.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param in_target The target data object.
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    ///
    template <TDWType TDWTypeT, typename TDWIntervalT>
    inline void ConvertToSqlInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade& in_intervalParser)
    {
        assert(in_sourceBuffer);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWIntervalT));

        TDWIntervalT* tdwInterval = static_cast<TDWIntervalT*>(in_target);

        // Convert from char to interval.
        ConversionStatus result = CharToInterval<TDWTypeT>(in_sourceBuffer, in_sourceLength,
            *tdwInterval, in_intervalParser);

        // Check for leading field truncation.
        if (result == SUCCESS)
        {
            result = CheckLeadingPrecision<TDWTypeT>(*tdwInterval, in_lengthOrIntervalPrecision);
            //If an overflow occurs return.
            if (result != SUCCESS)
            {
                ConvertWarningToErrorPosting(result, in_listener);
                return;
            }
        }

        // Check for validity.
        if (!tdwInterval->IsValid())
        {
            ConvertWarningToErrorPosting(INVALID_CHAR_VAL_FOR_CAST, in_listener);
            return;
        }

        if (SUCCESS != result)
        {
            ConvertWarningToErrorPosting(result, in_listener);
        }
    }

    /// @brief Helper to convert char to the specified C interval type.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param in_target The target data object.
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    ///
    template <TDWType TDWTypeT, typename TDWIntervalT>
    inline void ConvertToCInterval(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade& in_intervalParser)
    {
        assert(in_sourceBuffer);
        
        SQL_INTERVAL_STRUCT* targetInterval = static_cast<SQL_INTERVAL_STRUCT*>(in_target);
        assert(targetInterval);

        memset(targetInterval, 0, sizeof(*targetInterval));
        
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_INTERVAL_STRUCT));
        
        // Convert from char to interval.
        TDWIntervalT tdwInterval;
        ConversionStatus result = CharToInterval<TDWTypeT>(in_sourceBuffer, in_sourceLength,
            tdwInterval, in_intervalParser);
        
        // Check for leading field truncation.
        if (result == SUCCESS)
        {
            result = CheckLeadingPrecision<TDWTypeT>(tdwInterval, in_lengthOrIntervalPrecision);
            //If an overflow occurs, then return.
            if (result != SUCCESS)
            {
                ConvertWarningToErrorPosting(result, in_listener);
                return;
            }
        }
        
        // Check for validity.
        if (!tdwInterval.IsValid())
        {
            ConvertErrorPosting(INVALID_CHAR_VAL_FOR_CAST, in_listener);
            return;
        }
        
        if (SUCCESS != result)
        {
            ConvertErrorPosting(result, in_listener);
        }
        
        // No errors, so copy into the target.
        CopyValue<TDWTypeT>(tdwInterval, targetInterval);
    }
    
    /// @brief Helper to convert char to the specified C interval type, adjusting the seconds precision.
    ///
    /// @param in_sourceBuffer      The source data buffer. (NOT OWN)
    /// @param in_sourceLength      The length in bytes of in_sourceBuffer.
    /// @param in_target            The target data object.
    /// @param io_targetLength      The target data length.
    /// @param in_targetPrecision   The target data precision.
    /// @param in_lengthOrIntervalPrecision
    ///                             The target number of digits for the fractional component.
    ///
    /// @param in_listener          Listener in which to post possible conversion error/warning
    ///                             (only one per conversion is allowed).
    template <TDWType TDWTypeT, typename TDWIntervalT>
    inline void ConvertToSqlIntervalSeconds(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade& in_intervalParser)
    {
        assert(in_sourceBuffer);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWIntervalT));

        TDWIntervalT* tdwInterval = static_cast<TDWIntervalT*>(in_target);

        simba_int16 precision = in_targetPrecision;
        ConversionStatus result(
            CharToIntervalSeconds<TDWTypeT>(in_sourceBuffer, in_sourceLength, precision,
                *tdwInterval, in_intervalParser));

        if ((SUCCESS != result) && (FRACTIONAL_TRUNCATION_ROUNDED_UP != result) 
            && (FRACTIONAL_TRUNCATION_ROUNDED_DOWN != result))
        {
            ConvertWarningToErrorPosting(result, in_listener);
            return;
        }
        
        //At this point result can have only fractional truncation error if any.
        //Store any fractional truncation warnings from the Interval literals.
        ConversionStatus resultFractionalTruncError;
        resultFractionalTruncError = result;

        // Check for leading field truncation.
        result = CheckLeadingPrecision<TDWTypeT>(*tdwInterval, in_lengthOrIntervalPrecision);
        //If an overflow occurs, then return.
        if (result != SUCCESS)
        {
            ConvertWarningToErrorPosting(result, in_listener);
            return;
        }

        // Check for validity.
        if (!tdwInterval->IsValid())
        {
            ConvertWarningToErrorPosting(INVALID_CHAR_VAL_FOR_CAST, in_listener);
            return;
        }

        if (SUCCESS != result)
        {
            ConvertWarningToErrorPosting(result, in_listener);
        }

        // Adjust the precision of the interval, possible truncation warnings can be returned.
        if (resultFractionalTruncError == SUCCESS)
        {
            resultFractionalTruncError = AdjustFractionalPrecision(*tdwInterval, precision);
        }

        if ((SUCCESS != resultFractionalTruncError) && (SUCCESS == result))
        {
            ConvertWarningToErrorPosting(resultFractionalTruncError, in_listener);
            return;
        }
    }

    /// @brief Helper to convert char to the specified C interval type, adjusting the seconds precision.
    ///
    /// @param in_sourceBuffer  The source data buffer. (NOT OWN)
    /// @param in_sourceLength  The length in bytes of in_sourceBuffer.
    /// @param in_target The target data object.
    /// @param in_listener  Listener in which to post possible conversion error/warning
    ///  (only one per conversion is allowed).
    ///
    template <TDWType TDWTypeT, typename TDWIntervalT>
    inline void ConvertToCIntervalSeconds(
        const simba_char* in_sourceBuffer,
        simba_size_t in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade& in_intervalParser)
    {
        assert(in_sourceBuffer);
        
        SQL_INTERVAL_STRUCT* targetInterval =
        static_cast<SQL_INTERVAL_STRUCT*>(in_target);
        assert(targetInterval);
        
        memset(targetInterval, 0, sizeof(*targetInterval));

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_INTERVAL_STRUCT));
        
        // Convert from char to interval.
        TDWIntervalT tdwInterval;
        simba_int16 precision = in_targetPrecision;
        ConversionStatus result(
        CharToIntervalSeconds<TDWTypeT>(in_sourceBuffer, in_sourceLength, precision,
            tdwInterval, in_intervalParser));
        
        if ((SUCCESS != result) && (FRACTIONAL_TRUNCATION_ROUNDED_UP != result)
            && (FRACTIONAL_TRUNCATION_ROUNDED_DOWN != result))
        {
            ConvertErrorPosting(result, in_listener);
            return;
        }
        
        //To store any fractional truncation warnings from the Interval literals.
        ConversionStatus result2;
        result2 = result;

        result = CheckLeadingPrecision<TDWTypeT>(tdwInterval, in_lengthOrIntervalPrecision);
        //If an overflow occurs, then return.
        if (result != SUCCESS)
        {
            ConvertWarningToErrorPosting(result, in_listener);
            return;
        }
        
        // Check for validity.
        if (!tdwInterval.IsValid())
        {
            ConvertErrorPosting(INVALID_CHAR_VAL_FOR_CAST, in_listener);
            return;
        }
        
        if (SUCCESS != result)
        {
            ConvertErrorPosting(result, in_listener);
        }
        
        if (result2 == SUCCESS)
        {
            // Adjust the precision of the interval, possible truncation warnings can be returned.
            result2 = AdjustFractionalPrecision(tdwInterval, precision);
        }
        
        if ((SUCCESS != result2) && (SUCCESS == result))
        {
            ConvertErrorPosting(result2, in_listener);
        }
        
        // No fatal errors, so copy into the target.
        CopyValue<TDWTypeT>(tdwInterval, targetInterval);
    }
    
    /// @brief Helper to convert characters string to the specified C interval type.
    ///
    /// @param in_sourceBuffer  Source data buffer. (NOT OWN)
    /// @param in_sourceLength  Length in bytes of in_sourceBuffer.
    /// @param in_target Target data object.
    /// @param io_targetLength  At input, capacity of the target buffer. At output, length
    /// of the converted value.
    /// @param in_targetPrecision  Precision of the target.
    /// @param in_lengthOrIntervalPrecision Length in bytes or precision of the field (coming
    ///  from the original SqlCData)
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    /// @param in_intervalParser Parser to parse the Interval Literals.
    ///
    template <TDWType TDWTypeT>
    inline void ConvertCharToSqlInterval(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser = NULL)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToSqlInterval<TDWTypeT>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToSqlInterval<TDWTypeT, typename TDWTypeMapping<TDWTypeT>::DataType>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    /// @brief Helper to convert characters string to the specified C interval type.
    ///
    /// @param in_sourceBuffer  Source data buffer. (NOT OWN)
    /// @param in_sourceLength  Length in bytes of in_sourceBuffer.
    /// @param in_target Target data object.
    /// @param io_targetLength  At input, capacity of the target buffer. At output, length
    /// of the converted value.
    /// @param in_targetPrecision  Precision of the target.
    /// @param in_lengthOrIntervalPrecision Length in bytes or precision of the field (coming
    ///  from the original SqlCData)
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    /// @param in_intervalParser Parser to parse the Interval Literals.
    ///
    template <TDWType TDWTypeT>
    inline void ConvertCharToCInterval(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser = NULL)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToCInterval<TDWTypeT>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToCInterval<TDWTypeT, typename TDWIntervalConversionMapping<TDWTypeT>::DataType>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToCInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToCInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToSqlInterval<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToSqlInterval<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToCInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToCInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToSqlInterval<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToSqlInterval<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    /// @brief Helper to convert a wide characters string to the specified C interval type.
    ///
    /// @param in_sourceBuffer  Source data buffer. (NOT OWN)
    /// @param in_sourceLength  Length in bytes of in_sourceBuffer.
    /// @param in_target Target data object.
    /// @param io_targetLength  At input, capacity of the target buffer. At output, length
    /// of the converted value.
    /// @param in_targetPrecision  Precision of the target.
    /// @param in_lengthOrIntervalPrecision Length in bytes or precision of the field (coming
    ///  from the original SqlCData)
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    /// @param in_intervalParser Parser to parser the Interval literals.
    /// 
    template <TDWType TDWTypeT>
    inline void ConvertWCharToCInterval(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser = NULL)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToCInterval<TDWTypeT>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToCInterval<TDWTypeT, typename TDWIntervalConversionMapping<TDWTypeT>::DataType>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    /// @brief Helper to convert a wide characters string to the specified C interval type.
    ///
    /// @param in_sourceBuffer  Source data buffer. (NOT OWN)
    /// @param in_sourceLength  Length in bytes of in_sourceBuffer.
    /// @param in_target Target data object.
    /// @param io_targetLength  At input, capacity of the target buffer. At output, length
    /// of the converted value.
    /// @param in_targetPrecision  Precision of the target.
    /// @param in_lengthOrIntervalPrecision Length in bytes or precision of the field (coming
    ///  from the original SqlCData)
    /// @param in_listener  Listener in which to post possible conversion error/warning
    /// (only one per conversion is allowed).
    /// @param in_intervalParser Parser to parse the interval literals.
    /// 
    template <TDWType TDWTypeT>
    inline void ConvertWCharToSqlInterval(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser = NULL)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToSqlInterval<TDWTypeT>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToSqlInterval<TDWTypeT, typename TDWTypeMapping<TDWTypeT>::DataType>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToCInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToCInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToCInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToCInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
   ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToCInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToCInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToSqlInterval<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToSqlInterval<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToCInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToCInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToCInterval<TDW_C_INTERVAL_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToCInterval<TDW_C_INTERVAL_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_SECOND, TDWSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertCharToSqlInterval<TDW_SQL_INTERVAL_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertCharToSqlInterval<TDW_SQL_INTERVAL_SECOND>(
                in_source,
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_SECOND, TDWSecondInterval>(
                static_cast<const simba_char*>(in_source),
                in_sourceLength,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToCInterval<TDW_C_INTERVAL_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToCInterval<TDW_C_INTERVAL_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToCIntervalSeconds<TDW_C_INTERVAL_SECOND, TDWSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_SECOND>(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener,
        IntervalParserFacade* in_intervalParser)
    {
        if (in_intervalParser == NULL)
        {
            IntervalParserFacade intervalParser;
            ConvertWCharToSqlInterval<TDW_SQL_INTERVAL_SECOND>(
                in_source,
                in_sourceLength,
                in_sourceEncoding,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                &intervalParser);
        }
        else
        {
            // Convert from Unicode to ASCII.
            AutoArrayPtr<simba_char> buffer =
                UnicodeStringTypesConversion::ConvertToChar(
                    static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertToSqlIntervalSeconds<TDW_SQL_INTERVAL_SECOND, TDWSecondInterval>(
                buffer.Get(),
                buffer.GetLength() - 1,
                in_target,
                io_targetLength,
                in_targetPrecision,
                in_lengthOrIntervalPrecision,
                in_listener,
                *in_intervalParser);
        }
    }

}
}
}
