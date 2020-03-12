// =================================================================================================
///  @file PluginOCISTCNumericToCharCvt.h
///
///  Definition of the class PluginOCISTCNumericToCharCvt
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _PLUGINOCISTCNUMERICTOCHARCVT_H_
#define _PLUGINOCISTCNUMERICTOCHARCVT_H_

#include "ServerDSIIPlugin/Conversions.h"
#include "ServerDSIIPlugin/Factory.h"

#include <vector>

#include "OracleOCI.h"

class PluginOCISTCNumericToCharCvt : public ServerDSIIPluginSQLToCConverterV1
{
public:
    PluginOCISTCNumericToCharCvt(ServerDSIIPluginEncodingConverterV1* in_encConverter, const ServerDSIIPluginCMetadataV1* in_cType);

    ~PluginOCISTCNumericToCharCvt();

    static ServerDSIIPluginSQLToCConverterV1_VT CreateVTable();

    /// @brief Convert an array of values from SQL -> C.
    ///
    /// @param in_diagnosticListener        Any warnings or errors encountered during conversion should be posted here. (NOT OWN)
    ///                                     Note: An error _must_ be posted for every value which fails conversion if this method returns NULL.
    /// @param in_numValues                 The number of values to convert in this call.
    /// @param in_sourceValues              The source data to convert. Must not be NULL. (Has in_numValues elements) (NOT OWN)
    /// @param in_targetDataBuffer          The buffer into which to store the converted data. Must not be NULL. (NOT OWN)
    ///                                     The result of converting in_sourceValues[i] should be stored in the in_targetDataBufferLength
    ///                                     bytes starting at &((char*)in_sourceValues)[i * in_dataStride] 
    /// @param in_targetDataBufferLength    The number of bytes available in the target data buffer for a single converted value.
    ///                                 
    /// @param in_dataStride                The offset to move the output data pointer per-row. Should be at least in_targetDataBufferLength.
    /// @param in_targetLengthBuffer        The buffer into which to store the converted data lengths. Must not be NULL. (NOT OWN)
    ///                                     If the result of the conversion was NULL, SERVER_DSII_PLUGIN_LENGTH_NULL should be stored. Otherwise, the length of
    ///                                     the converted value (as if truncation did not occur) should be stored, in bytes.
    ///                                     The result for in_sourceValues[i] should be stored in (intptr_t*)&((char*)in_targetLengthBuffer)[i * in_lengthStride]
    /// @param in_lengthStride              The offset to move the output length pointer per-row. Should be at least sizeof(intptr_t).
    ///
    /// @return NULL if the conversion succeeded (as a whole; individual values [perhaps even all of them] may have failed to convert), or a ServerDSIIPluginErrorV1 describing the error otherwise.
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK Convert(
        struct ServerDSIIPluginSQLToCConverterV1* in_this,
        ServerDSIIPluginConversionDiagListenerV1* in_diagnosticListener,
        uintptr_t in_numValues,
        const ServerDSIIPluginSqlCell* in_sourceValues,
        void* in_targetDataBuffer,
        uintptr_t in_targetDataBufferLength,
        uintptr_t in_dataStride,
        intptr_t* in_targetLengthBuffer,
        uintptr_t in_lengthStride);

    /// @brief Free this converter instance.
    static void SSDP_CALLBACK Free(struct ServerDSIIPluginSQLToCConverterV1* in_this);

private:

    //const int16_t m_sourcePrecision;
    ServerDSIIPluginEncodingConverterV1* m_encConverter;

    static ServerDSIIPluginSQLToCConverterV1_VT s_vtable;

    // The cached pointer to the target metadata, used for determining when to change the code
    // unit size. (NOT OWN)
    const ServerDSIIPluginCMetadataV1* m_cType;

    // The cached code unit size.
    simba_int32 m_codeUnitSize;

public:
    // Buffer for temporary char data. Only used for SQL_C_WCHAR conversion.
    std::vector<simba_char> m_asciiBuffer;
};


#endif
