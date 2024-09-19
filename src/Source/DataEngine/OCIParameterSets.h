// =================================================================================================
///  @file OCIParameterSets.h
///
///  Definition of the structs for parameter set and parameter array.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIPARAMETERSETS_H_
#define _SIMBA_ORACLEOCI_OCIPARAMETERSETS_H_

#include "OracleOCI.h"

#include "AutoVector.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Buffer for storing an array of values for a parameter.
    struct OCIParamArray
    {
    // Public ======================================================================================
    public:
        /// @brief Parameterized constructor.
        ///
        /// A buffer of at least in_maxValueSize * in_numParamSets is allocated to store the array 
        /// of values. Each array element is allocated in_maxValueSize bytes but may or may not use
        /// up the entire allocated space. Unused space is skipped over by OCI.
        ///
        /// @param in_ociSqlType            The OCI SQL type of the parameter.
        /// @param in_numParamSets          The number of parameter sets.
        /// @param in_maxValueSize          The max size in byte of any array elements.
        /// @param in_isCharBinary          Flag to check if data type of parameter is char/binary
        OCIParamArray(
            ub2 in_ociSqlType, 
            simba_unsigned_native in_numParamSets, 
            simba_uint32 in_maxValueSize,
            bool in_isCharBinary) :
                m_numParamSets(in_numParamSets),
                m_maxValueSize(in_maxValueSize),
                m_ociSqlType(in_ociSqlType), 
                m_isBound(false),
                m_isCharBinary(in_isCharBinary)
        {
            m_nullIndicators.resize(in_numParamSets, OCI_IND_NULL);
            m_valueLens.resize(in_numParamSets, 0);
            m_valueBuffOffsets.resize(in_numParamSets);
            if (m_isCharBinary)
            {
                m_charBinaryDataBuffer.resize(in_numParamSets);
            }
            else
            {
                m_dataBuff.resize(in_numParamSets * in_maxValueSize);
                InitValueBuffOffsets();
            }
        }

        /// @brief Destructor.
        ~OCIParamArray()
        {
            ; // Do nothing.
        }

        /// @brief Reset the buffer to forget about any existing parameter array values and
        /// allocate a larger buffer if necessary based on in_numParamSets and in_maxValueSize.
        ///
        /// @param in_numParamSets          The number of parameter sets.
        /// @param in_maxValueSize          The max size in byte of any array elements.
        /// @param in_isCharBinary          Flag to check if data type of parameter is char/binary
        void Reset(simba_unsigned_native in_numParamSets, simba_uint32 in_maxValueSize, bool in_isCharBinary)
        {
            m_isCharBinary = in_isCharBinary;

            // Resize char/binary buffer if required.
            if (m_isCharBinary)
            {
                if (m_charBinaryDataBuffer.size() < in_numParamSets)
                {
                    m_charBinaryDataBuffer.resize(in_numParamSets);
                }
            }
            else
            {
                //// clear char/binary buffer since its not required
                //if (m_charBinaryDataBuffer.size() > 0)
                //{
                //    m_charBinaryDataBuffer.resize(0);
                //}

                // Resize the buffer if the current buffer is not big enough.
                if (m_dataBuff.size() < (in_numParamSets * in_maxValueSize))
                {
                    m_dataBuff.resize(in_numParamSets * in_maxValueSize);

                    // If we resized the buffer the previous bind against OCI is no longer valid so we
                    // will have to bind again.
                    m_isBound = false;
                }
            }
            

            // If the parameter set size increased we have to allocate larger vectors for array
            // element length indicators, null indicators, and value offset indicators. Also we have
            // to bind against OCI again as the previous bind bay be invalid after the resize.
            if (m_numParamSets <in_numParamSets)
            {
                m_valueLens.resize(in_numParamSets);
                m_nullIndicators.resize(in_numParamSets);
                m_valueBuffOffsets.resize(in_numParamSets);
                m_isBound = false;
            }

            // Initialize these vectors with default values.
            std::fill(m_valueLens.begin(), m_valueLens.end(), 0);
            std::fill(m_nullIndicators.begin(), m_nullIndicators.end(), OCI_IND_NULL);

            // The previous offsets are invalid if the max value size changes and/or the number of
            // paramsets increases. 
            const bool isUpdateValueBuffOffsets = 
                (m_numParamSets < in_numParamSets) || 
                (m_maxValueSize != in_maxValueSize);

            m_numParamSets = in_numParamSets;

            //If there is change in the max Value size then the Parameter needs to be rebound.
            if (m_maxValueSize != in_maxValueSize)
            {
                m_isBound = false;
                m_maxValueSize = in_maxValueSize;
            }

            // Update the param value offsets if necessary.
            if (isUpdateValueBuffOffsets && !m_isCharBinary)
            {
                InitValueBuffOffsets();
            }
        }

        /// @brief Gets the start of the buffer for the parameter value of the specified paramset.
        /// 
        /// @param in_zeroBasedParamSetNum  The zero based paramset index.
        ///
        /// @return Pointer to the beginning of the parameter value buffer. (NOT OWN)
        simba_byte* GetValueBuff(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            // m_dataBuff.size() = 0 indicates all data being inputted is NULL.
            if (m_dataBuff.size() == 0)
            {
                return NULL;
            }
            return GetBufferOf<std::vector<simba_byte>, simba_byte>(m_dataBuff) + 
                m_valueBuffOffsets[in_zeroBasedParamSetNum];
        }

        /// @brief Gets the max size in bytes of any value in the parameter array.
        /// 
        /// @return The max size in bytes of any value in the parameter array.
        sb4 GetMaxDataSize() const
        {
            return m_maxValueSize;
        }

        /// @brief Gets the NULL value indicator for the specified parameter value in the
        /// parameter array.
        ///
        /// @param in_zeroBasedParamSetNum  The zero based parameter set index.
        /// 
        /// @return The NULL value indicator for the specified parameter value.
        sb2 GetNullIndicator(simba_unsigned_native in_zeroBasedParamSetNum) const
        {
            return m_nullIndicators[in_zeroBasedParamSetNum];
        }

        /// @brief Gets the vector of NULL value indicators for the parameter array.
        ///
        /// @return The vector of NULL value indicators for the parameter array.
        std::vector<sb2>& GetNullIndicators()
        {
            return m_nullIndicators;
        }

        /// @bried Get the char/binary param buffer
        ///
        /// @return The m_charBinaryDataBuffer vector
        std::vector< std::vector<simba_byte> > GetCharBinaryDataBuffer() const
        {
            return m_charBinaryDataBuffer;
        }

        /// @brief Gets the OCI SQL type of the parameter.
        ///
        /// @return The OCI SQL type of the parameter.
        ub2 GetOciSqlType() const
        {
            return m_ociSqlType;
        }

        /// @brief Gets the actual length of the specified value in the parameter array.
        ///
        /// @param in_zeroBasedParamSetNum  The index into the parameter array.
        ///
        /// @return The actual length of the specified value in the parameter array.
        ub2 GetValueLen(simba_unsigned_native in_zeroBasedParamSetNum) const
        {
            return m_valueLens[in_zeroBasedParamSetNum];
        }

        /// @brief Gets the vector of actual lengths of values in the parameter array.
        ///
        /// @return The vector of actual lengths of values in the parameter array.
        std::vector<ub2>& GetValueLens()
        {
            return m_valueLens;
        }

        /// @brief The initialize offsets of value buffers for elements of the parameter array.
        void InitValueBuffOffsets()
        {
            m_valueBuffOffsets[0] = 0;
            for (simba_unsigned_native i = 1; i < m_numParamSets; ++i)
            {
                m_valueBuffOffsets[i] = m_valueBuffOffsets[i - 1] + m_maxValueSize;
            }
        }

        /// @brief Insert a parameter value into the parameter array.
        ///
        /// @param in_data                  The data to insert. (NOT OWN)
        /// @param in_size                  The size of the data to insert.
        /// @param in_zeroBasedParamSetNum  The index specifying which value in the parameter array
        ///                                 to insert for.
        void InsertValue(
            const simba_byte* in_data, 
            simba_size_t in_size, 
            simba_unsigned_native in_zeroBasedParamSetNum,
            simba_unsigned_native in_numParamSets)
        {
            //It is possible that in_size > m_maxValueSize if application set columnsize wrong.
            //The implementation meet the standard, but it could be more flexible, resize buffer according to in_size
            //For now, truncate the data out of buffer.
            if (in_size > m_maxValueSize)
            {
                in_size = m_maxValueSize;
            }

            //Ensure the data buffer has enough memory to insert value
            if (m_dataBuff.size() < m_maxValueSize * in_numParamSets)
            {
                m_dataBuff.resize(in_numParamSets * m_maxValueSize);
                m_isBound = false;
            }

            memcpy(
                GetBufferOf<std::vector<simba_byte>, simba_byte>(m_dataBuff) + 
                    m_valueBuffOffsets[in_zeroBasedParamSetNum], 
                in_data, 
                in_size);

            m_valueLens[in_zeroBasedParamSetNum] = in_size;
        }

        /// @brief Insert a char/binary paramter value into m_charBinaryDataBuffer
        ///
        /// @param in_data                  The data to insert. (NOT OWN)
        /// @param in_size                  The size of the data to insert.
        /// @param in_zeroBasedParamSetNum  The index specifying which value in the parameter array
        ///                                 to insert for.
        void InsertCharBinaryValue(
            const simba_byte* in_data,
            simba_size_t in_size,
            simba_unsigned_native in_zeroBasedParamSetNum)
        {
            // Determine max length of all paramsets
            if (in_size > m_maxValueSize)
            {
                m_maxValueSize = in_size;
                m_isBound = false;
            }
            
            assert(m_charBinaryDataBuffer.size() > in_zeroBasedParamSetNum);
            
            if (m_charBinaryDataBuffer[in_zeroBasedParamSetNum].size() < in_size)
                m_charBinaryDataBuffer[in_zeroBasedParamSetNum].resize(in_size);

            memcpy(
                m_charBinaryDataBuffer[in_zeroBasedParamSetNum].data(),
                in_data,
                in_size
            );
        }

        /// @brief Check to see if the parameter array is bound against OCI.
        ///
        /// @return True if it's bound, false otherwise.
        bool IsBound() const
        {
            return m_isBound;
        }

        /// @brief Check to see if paramter type is char/binary
        ///
        /// @return True if datatype is char/binary, false otherwise.
        bool IsCharBinary() const
        {
            return m_isCharBinary;
        }

        /// @brief Set to indicate the parameter array is bound against OCI.
        void SetBound()
        {
            m_isBound = true;
        }

        /// @brief Set to indicate the parameter array is unbound against OCI.
        void SetUnBound()
        {
            m_isBound = false;
        }

        /// @brief Set the NULL indicator to NOTNULL for the specified value in the parameter array.
        /// 
        /// @param in_zeroBasedParamSetNum  Specify which value in the parameter array to set for.
        void SetNotNull(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            m_nullIndicators[in_zeroBasedParamSetNum] = OCI_IND_NOTNULL;
        }

        /// @brief Sets the OCI SQL type of the parameter.
        ///
        /// @param in_ociSqlType   The OCI SQL type of the parameter.
        void SetOciSqlType(ub2 in_ociSqlType)
        {
            m_ociSqlType = in_ociSqlType;
        }

        /// @brief Set the actual length for the specified value in the parameter array.
        ///
        /// @param in_zeroBasedParamSetNum  Specify which value in the parameter array to set for.
        /// @param in_len                   The actual length to set.
        void SetValueLen(simba_unsigned_native in_zeroBasedParamSetNum, simba_uint32 in_len)
        {
            m_valueLens[in_zeroBasedParamSetNum] = in_len;
        }

        /// @brief Compares the current OCI SQL Type with the bound OCI SQL Type.
        ///
        /// @param in_currentOciSqlType The bound OCI SQL Type
        /// @return True if they are not equal, False if they are.
        bool CheckOciSqlTypeMismatch(ub2 in_currentOciSqlType)
        {
            return m_ociSqlType != in_currentOciSqlType;
        }

    // Private =====================================================================================
    private:
        // @brief Default constructor made private to prevent from being used.
        OCIParamArray();

        // @brief Copy constructor made private to prevent from being used.
        //
        // @param in_rhs                    The OCIParamArray to copy from.
        OCIParamArray(const OCIParamArray& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OCIParamArray to copy from.
        //
        // @return This OCIParamArray.
        const OCIParamArray& operator=(const OCIParamArray& in_rhs);

        // Buffer for NULL value indicator of the parameter array.
        std::vector<sb2> m_nullIndicators;

        // Length of each value in the parameter array.
        std::vector<ub2> m_valueLens;

        // The offsets to the beginning of each parameter array value.
        std::vector<simba_uint32> m_valueBuffOffsets;

        // The buffer to store the parameter array values.
        std::vector<simba_byte> m_dataBuff;

        // The buffer to store char/binary parameter array values.
        std::vector< std::vector<simba_byte> > m_charBinaryDataBuffer;

        // Flag for char/binary data type
        bool m_isCharBinary;

        // The number of parameter sets.
        simba_unsigned_native m_numParamSets;

        // The max size of any of the values in the parameter array.
        simba_uint32 m_maxValueSize;

        // The OCI SQL type of the parameter.
        ub2 m_ociSqlType;

        // Indicate whether the parameter array is bound against OCI.
        bool m_isBound;
    };

    /// @brief Represents a chunk of pushed parameter data being cached until execute.
    struct OCIPushedParamValuePiece
    {
    // Public ======================================================================================
    public:
        /// @brief  Constructor.
        OCIPushedParamValuePiece() :
            m_data(NULL),
            m_length(0)
        {
            ; // Do nothing.
        }

        /// @brief Destructor.
        ~OCIPushedParamValuePiece()
        {
            delete [] m_data;
        }

        /// The byte data. (OWN). Always allocated with new[].
        simba_byte* m_data;

        /// The length of the data.
        simba_uint32 m_length;

    // Private =====================================================================================
    private:
        // @brief Copy constructor made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamValuePiece to copy from.
        OCIPushedParamValuePiece(const OCIPushedParamValuePiece& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamValuePiece to copy from.
        //
        // @return This OCIPushedParamValuePiece.
        const OCIPushedParamValuePiece& operator=(const OCIPushedParamValuePiece& in_rhs);
    };

    /// @brief Represents a pushed parameter value which consists of zero or more 
    /// OCIPushedParamValuePiece.
    struct OCIPushedParamValue
    {
    // Public ======================================================================================
    public:
        /// @brief Parameterized constructor.
        /// 
        /// @param in_isNull                Indicate if whether the parameter value is NULL.
        OCIPushedParamValue(bool in_isNull) : m_totalLen(0), m_isNull(in_isNull)
        {
            ; // Do nothing.
        }

        /// @brief Destructor.
        ~OCIPushedParamValue()
        {
            ; // Do nothing.
        }

        /// The pieces of the pushed parameter value. (OWN)
        AutoVector<OCIPushedParamValuePiece> m_paramValuePieces;

        /// The total length of the pushed parameter value. (sum of length of all the pieces)
        simba_uint64 m_totalLen;

        /// Indicate whether the parameter value is null.
        const bool m_isNull;

    // Private =====================================================================================
    private:
        // @brief Default constructor made private to prevent from being used.
        OCIPushedParamValue();

        // @brief Copy constructor made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamValue to copy from.
        OCIPushedParamValue(const OCIPushedParamValue& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamValue to copy from.
        //
        // @return This OCIPushedParamValue.
        const OCIPushedParamValue& operator=(const OCIPushedParamValue& in_rhs);
    };

    /// @brief Represent a pushed parameter array.
    struct OCIPushedParamArray
    {
    // Public ======================================================================================
    public:
        /// @brief Parameterized constructor.
        ///
        /// @param in_ociSqlType            The OCI SQL type of the pushed parameter.
        /// @param in_sqlType               The standard SQL type of the pushed parameter.
        /// @param in_isUnsigned            Indicate whether the parameter is unsigned.
        OCIPushedParamArray(
            ub2 in_ociSqlType, 
            simba_int16 in_sqlType,
            bool in_isUnsigned) : 
                m_maxLen(0), 
                m_ociSqlType(in_ociSqlType), 
                m_sqlType(in_sqlType),
                m_isUnsigned(in_isUnsigned)
        {
            ; // Do nothing.
        }

        /// @brief Destructor.
        ~OCIPushedParamArray()
        {
            ; // Do nothing.
        }

        /// The vector of pushed parameter values. (OWN)
        AutoVector<OCIPushedParamValue> m_paramValues;

        /// The max size of any value in the pushed parameter array.
        simba_uint64 m_maxLen;

        /// The OCI SQL type of the parameter.
        const ub2 m_ociSqlType;

        /// The standard SQL type of the parameter.
        const simba_int16 m_sqlType;

        /// Indicate whether the parameter is unsigned.
        const bool m_isUnsigned;

    // Private =====================================================================================
    private:
        // @brief Default constructor made private to prevent from being used.
        OCIPushedParamArray();

        // @brief Copy constructor made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamArray to copy from.
        OCIPushedParamArray(const OCIPushedParamArray& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamArray to copy from.
        //
        // @return This OCIPushedParamArray.
        const OCIPushedParamArray& operator=(const OCIPushedParamArray& in_rhs);
    };

    /// @brief Represent pushed parameter sets.
    struct OCIPushedParamSets
    {
    // public ======================================================================================
    public:
        /// @brief Default constructor.
        OCIPushedParamSets() : m_numParamSets(0)
        {
            ; // Do nothing.
        }

        /// @brief Destructor.
        ~OCIPushedParamSets()
        {
            ; // Do nothing.
        }

        /// The pushed parameter arrays. (OWN)
        AutoVector<OCIPushedParamArray> m_paramArrays;

        /// The number of parameter sets.
        simba_unsigned_native m_numParamSets;

    // Private =====================================================================================
    private:
        // @brief Copy constructor made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamSets to copy from.
        OCIPushedParamSets(const OCIPushedParamSets& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OCIPushedParamSets to copy from.
        //
        // @return This OCIPushedParamSets.
        const OCIPushedParamSets& operator=(const OCIPushedParamSets& in_rhs);
    };
}
}
#endif
