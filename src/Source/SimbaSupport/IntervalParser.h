// =================================================================================================
///  @file IntervalParser.h
///
///  Definition of the Class IntervalParser
///
///  Copyright 2016 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_INTERVAL_PARSER_H_
#define _SIMBA_INTERVAL_PARSER_H_

#include "Simba.h"
#include "string.h"
#include "IntervalBisonParser.hpp"
#include "IntervalFlexScanner.h"

namespace Simba 
{
namespace Support
{
	class IntervalParser;
}
}

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// simba_interval_parser_parse
///
/// Exposes entry point into bison parser
////////////////////////////////////////////////////////////////////////////////////////////////////
int simba_interval_parser_parse(Simba::Support::IntervalParser* );
void simba_interval_parser_error(Simba::Support::IntervalParser* , char const *);

namespace Simba
{
namespace Support
{
    enum IntervalType {
        INVALIDINTERVALTYPE = -1,
        MONTH,
        YEAR,
        YEAR_TO_MONTH,
        DAY,
        HOUR,
        MINUTE,
        SECOND,
        DAY_TO_HOUR,
        DAY_TO_MINUTE,
        DAY_TO_SECOND,
        HOUR_TO_MINUTE,
        HOUR_TO_SECOND,
        MINUTE_TO_SECOND
    };

    /// A structure to hold information about Interval Data.
    struct IntervalData {

        /// Type of the interval.
	    IntervalType m_intervalType;

        /// Holds the interval value extracted from the Interval String.
	    simba_string m_intervalValue;

        /// Holds the sign of the interval. 0 for positive and 1 for negative interval value.
        /// Default value is 0
		simba_uint8 m_signValue;
        
        /// The value of the leading precision. Default value is 2.
        simba_uint32 m_leadingPrecision;

        /// The value of the seconds precision. Default value is 6.
        /// For interval types other than SECOND, it is set to 0.
        simba_uint16 m_secondsPrecison;

		/// If the Interval Literal has Leading Precision, this value is set to true.
		///	Default Value is false
		bool m_hasLeadingPrecision;
		
		/// If the Interval Literal has Seconds Precision this value is set to true.
		///	Default Value is false
		bool m_hasSecondsPrecision;
		
        /// @brief Constructor. Sets defaults values.
        IntervalData() :
            m_intervalType(INVALIDINTERVALTYPE),
            m_intervalValue(""),
            m_signValue(0),
            m_leadingPrecision(2),
            m_secondsPrecison(6),
			m_hasLeadingPrecision(false),
			m_hasSecondsPrecision(false)
        {
            ;   // Do nothing.
        }

		/// @Constructor
		IntervalData(
			IntervalType intervalType,
			simba_string intervalValue,
			simba_uint8 signValue,
            simba_uint32 leadingPrecision,
            simba_uint16 secondsPrecision,
			bool hasLeadingPrecision,
			bool hasSecondsPrecison):
			m_intervalType(intervalType),
			m_intervalValue(intervalValue),
			m_signValue(signValue),
			m_leadingPrecision(leadingPrecision),
			m_secondsPrecison(secondsPrecision),
			m_hasLeadingPrecision(hasLeadingPrecision),
			m_hasSecondsPrecision(hasSecondsPrecison)
		{

		}

    };

    /// @brief Helper Class that uses scanner and parser to parse the Interval Strings.
    class IntervalParser 
    {
		/// Make the Bison Parser's parse and error methods friend  to let them access the private 
		/// GetScanner, GetIntervalData and m_errorMessages while parsing and error reporting
		friend int ::simba_interval_parser_parse(Simba::Support::IntervalParser*);
		friend void ::simba_interval_parser_error(Simba::Support::IntervalParser*, char const *);
    // Public ======================================================================================
    public:

		/// @brief Constructor.
		/// 
		/// @exception ErrorException if the lexer initialization failed.
        IntervalParser();
        
		/// @brief Destructor.
        ~IntervalParser();

        /// @brief This method returns the error message from the most recent Call to Parse Method.
        ///   If the Call to Last Parse method returns false, then this would return the actual error
        ///   from Bison Parser. 
        simba_wstring& GetLastErrorMessage();

		/// @brief Parses the interval string and returns the IntervalData struct that has parsed data 
        /// @param in_intervalString		Interval Literal String that needs to parsed.
		/// @param out_intervalData (NOT OWN) IntervalData that needs to be filled by Parser.
		/// 
		/// @return true if parsing is successful, false if Parsing failed. Call GetLastErrorMessage()
        ///         to see the actual error message.
		bool Parse(const simba_char* in_intervalString, IntervalData& out_intervalData);
	
	// Private =====================================================================================
    private:

		/// Returns m_scanner, the current initiated scanner, or NULL if no scanner
		yyscan_t GetScanner();

		/// @brief This method gives the access to IntervalData to be filled by IntervalBisonParser.
		/// 
		/// @return IntervalData to be filled for the parser.
		IntervalData& GetIntervalData();

        /// Pointer to argument IntervalData from Parse Method, should not be null (NOT OWN)
        IntervalData* m_intervalData;
        
        /// Pointer to void. Generic opaque object used by Flex to store internal data.
        yyscan_t m_scanner;

		/// Buffer state to use with yylex().
		YY_BUFFER_STATE m_bufferState;

		/// errorMessages while parsing
		std::vector<simba_wstring> m_errorMessages;
    };
}
}


#endif
