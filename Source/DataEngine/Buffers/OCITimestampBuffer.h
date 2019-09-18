// =================================================================================================
///  @file OCITimestampBuffer.h
///
///  Definition of the Class OCITimestampBuffer
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCITIMESTAMPBUFFER_H_
#define _SIMBA_ORACLEOCI_OCITIMESTAMPBUFFER_H_

#include "OCIInternalBuffer.h"

#include "OCIContext.h"
#include "OCISTCTimestampTZToCharCvt.h"
#include "SqlData.h"
#include "TDWTimestamp.h"

namespace Simba
{
namespace Support
{
    class SqlData;
}
}

namespace Simba
{
namespace OracleOCI
{
    enum TimestampType
    {
        // Normal timestamp buffer, no timezone.
        TS_NORMAL,

        // Timestamp with timezone.
        TS_TIMEZONE,

        // Timestamp with local timezone.
        TS_LOCALTIMEZONE
    };

    /// @brief Encapsulates Oracle timestamp type buffers.
    class OCITimestampBuffer : public OCIInternalBuffer
    {
        friend class OCISTCTimestampTZToCharCvt<simba_char*>;
        friend class OCISTCTimestampTZToCharCvt<wchar_t*>;
        friend class OCISTCTimestampToBinaryCvt;

    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_context       The context to use to create the object. (NOT OWN)
        /// @param in_type          The type of timestamp buffer to create.
        /// @param in_rowSize       The number of rows to be stored in the buffer per fetch.
        OCITimestampBuffer(
            OCIContext* in_context,
            TimestampType in_type = TS_NORMAL,
            simba_uint32 in_rowSize = 1);

        /// @brief Override Constructor for array-fetching.
        ///
        /// @param in_context       The context to use to create the object. (NOT OWN)
        /// @param in_type          The type of timestamp buffer to create.
       // OCITimestampBuffer(OCIContext* in_context, TimestampType in_type = TS_NORMAL);

        /// @brief Destructor.
        virtual ~OCITimestampBuffer();

        /// @brief Convert a TDW Timestamp to an ORACLE_DATE.
        ///
        /// @param in_timestamp     The source timestamp.
        void ConvertFromTimestamp(const TDWTimestamp& in_timestamp);

        /// @brief Moves the current row position pointer forward in the buffer.
      //  void MoveToNextRow();

        /// @brief Convert from an ORACLE_DATE to a TDW Timestamp.
        ///
        /// @param in_context       The context to use for OCI calls. (NOT OWN)
        /// @param in_src           The source OCI DateTime. (NOT OWN)
        /// @param out_timestamp    The target Timestamp object. (NOT OWN)
        static inline void ConvertToTimestamp(
            OCIContext* in_context,
            OCIDateTime* in_src, 
            TDWTimestamp* out_timestamp)
        {
            // We have to allocate these fields here to retrieve them from OCI because the equivalent 
            // fields in the TDWTimestamp are not the same size. The size of the fraction matches.
            ub1 hour;
            ub1 minute;
            ub1 sec;

            sword err = OCIDateTimeGetTime(
                in_context->m_envHandle,
                in_context->m_errorHandle,
                in_src,
                &hour,
                &minute,
                &sec,
                &out_timestamp->Fraction);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            out_timestamp->Hour = hour;
            out_timestamp->Minute = minute;
            out_timestamp->Second = sec;

            // The sizes of the month and day are different between OCI and TDWTimestamp
            // so we have to allocate fields here to retrieve them from OCI.
            ub1 month;
            ub1 day;

            err = OCIDateTimeGetDate(
                in_context->m_envHandle,
                in_context->m_errorHandle,
                in_src,
                &out_timestamp->Year,
                &month,
                &day);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            out_timestamp->Month = month;
            out_timestamp->Day = day;
        }

        /// @brief Convert from an ORACLE_DATE to a TDW Timestamp.
        ///
        /// @param in_data          The target SqlData object. (NOT OWN)
        inline void ConvertToTimestamp(SqlData* in_data)
        {
            ConvertToTimestamp(reinterpret_cast<TDWTimestamp*>(in_data->GetBuffer()));
        }

        /// @brief Convert from an ORACLE_DATE to a TDW Timestamp.
        ///
        /// @param in_data          The target timestamp object. (NOT OWN)
        inline void ConvertToTimestamp(TDWTimestamp* in_data)
        {
            ConvertToTimestamp(
                m_context,
                *reinterpret_cast<OCIDateTime**>(m_bufferAtRow),
                in_data);
        }

    // Private =====================================================================================
    private:
        // The context for the object. (NOT OWN)
        OCIContext* m_context;

        // The type of the timestamp.
        TimestampType m_type;
    };
}
}

#endif
