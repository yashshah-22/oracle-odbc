// =================================================================================================
///  @file OCIMetadataSource.h
///
///  Definition of the class OCIMetadataSource.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIMETADATASOURCE_H_
#define _SIMBA_ORACLEOCI_OCIMETADATASOURCE_H_

#include "OracleOCI.h"
#include "DSIMetadataSource.h"

#include "AutoPtr.h"
#include "EncodingInfo.h"
#include "IResult.h"
#include "IWStringConverter.h"
#include "OCIContext.h"
#include "OCIStringColumn.h"
#include "OCIWVarCharColumn.h"
#include "SqlData.h"

#include <map>
#include <utility>
#include <vector>

#define ESCAPE_CLAUSE L" ESCAPE '\\' "

namespace Simba
{
namespace OracleOCI
{
    // OCI can't fetch null value from the database. So we use -100 as the null value for integer. 
    //Note: THIS MUST ONLY BE USED FOR THE CATALOG FUNCTIONS.
    #define OCI_MD_RS_NULL_VALUE -100

    // Typedef for an integer with an indicator.
    typedef std::pair<simba_int32, sb2> IntCell;

    // @brief Helper function to check whether the specified IntCell has NULL value.
    //
    // @param in_intCell                    The IntCell.
    //
    // @return True if it has NULL value, false other wise.

    static inline bool IsNull(const IntCell& in_intCell)
    {
        return (OCI_IND_NULL == in_intCell.second) || (OCI_MD_RS_NULL_VALUE == in_intCell.first);
    }

    /// @brief Inline helper function to convert an integer to a SqlData object.
    ///
    /// @param in_source            The source integer.
    /// @param io_target            The target SqlData object. (NOT OWN)
    template <typename T>
    void ConvertIntTo(IntCell& in_source, SqlData* io_target)
    {
        assert(io_target);
        if (IsNull(in_source))
        {
            io_target->SetNull(true);
        }
        else
        {
            *reinterpret_cast<T*>(io_target->GetBuffer()) =
                static_cast<T>(in_source.first);
        }
    }

    /// @brief Base metadata source class for OCI metadata source implementations.
    class OCIMetadataSource : public Simba::DSI::DSIMetadataSource
    {
    // logger for stmtrelease error state
    ILogger* m_log;
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_restrictions      Restrictions that may be applied to the metadata table
        /// @param in_context           The OCI context. (NOT OWN)
        /// @param in_settings          The settings for the connection to use.
        /// @param in_logger            The Logger. (NOT OWN)
        OCIMetadataSource(
            Simba::DSI::DSIMetadataRestrictions& in_restrictions,
            OCIContext* in_context,
            const OCISettings& in_settings,
            ILogger* in_logger);

        /// @brief Destructor.
        virtual ~OCIMetadataSource();

        /// @brief Closes the DSI's internal result cursor and clears associated memory.
        virtual void CloseCursor();

        /// @brief Traverses the result set, moving on to the next row.
        ///
        /// @param in_direction     Direction to traverse through a result set.
        /// @param in_offset        Number of bytes in the data to skip.
        ///
        /// @return True if there are more rows to traverse; false if there are no more rows left.
        virtual bool Move(Simba::DSI::DSIDirection in_direction, simba_signed_native in_offset);

    // Protected ===================================================================================
    protected:
        /// @brief Bind the specified integer to the specified column.
        ///
        /// @param in_number            The integer to bind to.
        /// @param in_colNumber         The column number to bind to.
        void BindIntColumn(IntCell& in_number, ub4 in_colNumber);

        inline simba_string ConvertASCIIToTargetEncoding(const char* in_data)
        {
            const simba_uint32 length(static_cast<simba_uint32>(strlen(in_data)));
            if (!length)
            {
                return simba_string();
            }

            const simba_uint32 bufferLength((length + 1) * m_targetCodeUnitSize);

            simba_string result(bufferLength, '\0');
            const bool succeeded(
                m_wStringCvt->ConvertFromASCIIString(
                    in_data,
                    length,
                    &result[0],
                    bufferLength,
                    m_targetEncoding,
                    false));
            SIMBASSERT(succeeded);

            return result;
        }

        /// @brief Inline helper function to convert an ASCII string to a NUL-terminated unicode
        /// string.
        ///
        /// @param in_sourceBuffer      The source ASCII cell.
        /// @param in_maxSize           The maximum size to fetch, in bytes.
        /// @param io_target            The target SqlData object. (NOT OWN)
        ///
        /// @return true if an error occurred; false otherwise.
        inline bool ConvertASCIIToUnicode(
            OCIStringColumn& in_source,
            simba_signed_native in_maxSize,
            SqlData* io_target)
        {
            assert(io_target);

            if (OCI_IND_NULL == in_source.m_cellIndicator)
            {
                io_target->SetNull(true);
                return false;
            }

            simba_char* sourceBuffer = in_source.GetString();
            assert(sourceBuffer);

            simba_uint32 length = static_cast<simba_uint32>(strlen(sourceBuffer));

            // MAINTENANCE NOTE: Note that the two branches below are essentially the same, except
            // they use different string length variables to avoid some assignments in performance
            // sensitive code.
            if (static_cast<simba_signed_native>(length) > in_maxSize)
            {
                const simba_uint32 bufferLength =
                    static_cast<simba_uint32>((in_maxSize + 1) * m_targetCodeUnitSize);
                io_target->SetLength(bufferLength);

                // Convert from ASCII to a Unicode string.
                assert(in_maxSize <= SIMBA_INT32_MAX);
                return m_wStringCvt->ConvertFromASCIIString(
                    sourceBuffer,
                    static_cast<simba_int32>(in_maxSize),
                    io_target->GetBuffer(),
                    bufferLength,
                    m_targetEncoding);
            }

            const simba_uint32 bufferLength = (length + 1) * m_targetCodeUnitSize;
            io_target->SetLength(bufferLength);

            // Convert from ASCII to a Unicode string.
            m_wStringCvt->ConvertFromASCIIString(
                sourceBuffer,
                length,
                io_target->GetBuffer(),
                bufferLength,
                m_targetEncoding);

            return false;
        }

        /// @brief Inline helper function to convert an ASCII string to a NUL-terminated unicode
        /// string.
        ///
        /// @param in_sourceBuffer      The source ASCII buffer.
        /// @param in_maxSize           The maximum size to fetch, in bytes.
        /// @param io_target            The target SqlData object. (NOT OWN)
        ///
        /// @return true if an error occurred; false otherwise.
        inline bool ConvertASCIIToUnicode(
            const simba_string& in_source,
            simba_signed_native in_maxSize,
            SqlData* io_target)
        {
            assert(io_target);

            simba_uint32 length = static_cast<simba_uint32>(in_source.size());

            // MAINTENANCE NOTE: Note that the two branches below are essentially the same, except
            // they use different string length variables to avoid some assignments in performance
            // sensitive code.
            if (static_cast<simba_signed_native>(length) > in_maxSize)
            {
                const simba_uint32 bufferLength = 
                    static_cast<simba_uint32>((in_maxSize + 1) * m_targetCodeUnitSize);
                io_target->SetLength(bufferLength);

                // Convert from ASCII to a Unicode string.
                assert(in_maxSize <= SIMBA_INT32_MAX);
                bool wasTruncated = m_wStringCvt->ConvertFromASCIIString(
                    in_source.c_str(),
                    static_cast<simba_int32>(in_maxSize),
                    io_target->GetBuffer(),
                    bufferLength,
                    m_targetEncoding);

                // Remove the NULL indicator from the value.
                io_target->SetLength(bufferLength - m_targetCodeUnitSize);

                return wasTruncated;
            }

            const simba_uint32 bufferLength = (length + 1) * m_targetCodeUnitSize;
            io_target->SetLength(bufferLength);

            // Convert from ASCII to a Unicode string.
            m_wStringCvt->ConvertFromASCIIString(
                in_source.c_str(),
                length,
                io_target->GetBuffer(),
                bufferLength,
                m_targetEncoding);

            // Remove the NULL indicator from the value.
            io_target->SetLength(bufferLength - m_targetCodeUnitSize);

            return false;
        }

        /// @brief Helper function which prepares and executes m_query.
        /// 
        /// This function should be called from the subclass after m_query is generated.
        void ExecQuery();

        void PrepareAndBind();

        /// @brief Inline helper function to copy character (wide or non-wide) from the given
        /// source buffer to the given destination buffer.
        /// 
        /// @param in_source    The source buffer. (NOT OWN)
        /// @param in_dest      The target SqlData. (NOT OWN)
        /// @param in_offset    Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize   Maximum number of bytes of data to return in in_dest.
        /// @param in_length    The length, in bytes, to copy from in_source to in_dest. in_length _MUST_
        ///                     be the full length of the source data (in_offset has not been subtracted
        ///                     yet).
        /// 
        /// @return True if the data was truncated, false otherwise.
        inline bool CopyCharData(
            OCIWVarCharColumn& in_source, 
            SqlData* in_dest, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize)
        {
            if (OCI_IND_NULL == in_source.m_cellIndicator)
            {
                in_dest->SetNull(true);
                return false;
            }

            return CopyVarLenData(in_source.m_cellBinding, in_source.m_cellLength, *in_dest, in_offset, in_maxSize);
        }

        inline bool CopyVarLenData(
            const void* in_source,
            simba_size_t in_sourceLength,
            SqlData& in_dest,
            simba_signed_native in_offset,
            simba_signed_native in_maxSize)
        {
            bool isTruncated = false;
            simba_size_t length = in_sourceLength - static_cast<simba_unsigned_native>(in_offset);
            if ((Simba::DSI::RETRIEVE_ALL_DATA != in_maxSize) && (static_cast<simba_unsigned_native>(in_maxSize) < length))
            {
                length = in_maxSize;
                isTruncated = true;
            }

            in_dest.SetLength(static_cast<simba_uint32>(length));
            memcpy(in_dest.GetBuffer(), static_cast<const char*>(in_source) + in_offset, length);

            return isTruncated;
        }

        /// @brief Inline helper function to copy character (wide or non-wide) from the given
        /// source buffer to the given destination buffer.
        /// 
        /// @param in_value    The variable value given by user to be bound to the query.
        /// @param in_sqlType  The OCI data type.
        /// 
        /// @return The simba_wstring of the place holder.
        simba_wstring Restriction(simba_wstring in_value, ub4 in_sqlType);

        // The data engine context. (NOT OWN)
        OCIContext* m_context;

        // Query.
        simba_wstring m_query;

        // Cache the IWStringConverter. (NOT OWN)
        IWStringConverter* m_wStringCvt;

        // Cache the target encoding.
        EncodingType m_targetEncoding;

        // The target code unit size.
        simba_uint8 m_targetCodeUnitSize;

        // Total number of actual restrictions given by the user
        ub4 m_restrictionCount;

        // Flag to set CatalogDetails 
        CatalogDetails m_catalogDetails;

        // Store the restrictions and its SQL type
        std::vector<std::pair<simba_string, ub4> > m_restrictionsMap;
    };
}
}

#endif
