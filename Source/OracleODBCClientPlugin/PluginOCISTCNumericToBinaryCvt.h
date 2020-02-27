#ifndef _PLUGINOCISTCNUMERICTOBINARYCVT_H_
#define _PLUGINOCISTCNUMERICTOBINARYCVT_H_

#include "ServerDSIIPlugin/Conversions.h"
#include "ServerDSIIPlugin/Factory.h"

class PluginOCISTCNumericToBinaryCvt : public ServerDSIIPluginCToSQLConverterV1
{
public:

    PluginOCISTCNumericToBinaryCvt(int16_t in_sourceCType, int16_t in_targetPrecision);

    static ServerDSIIPluginCToSQLConverterV1_VT CreateVTable();

    /// @brief Convert a value from C -> SQL
    ///
    /// @param in_diagnosticListener        Any warnings or errors encountered during conversion should be posted here. (NOT OWN)
    ///                                     Must pass 0 for in_row when calling PostDiagnostic or PostTruncationWarning.
    ///                                     If a conversion fails, this method _must_ either post an error to this listener, or return non-NULL (or both).
    /// @param in_sourceData                The source data to convert. (NOT OWN)
    /// @param in_sourceLength              Either SERVER_DSII_PLUGIN_LENGTH_NULL if the source value is NULL, or the length of the source data in bytes.
    /// @param in_target                    The target buffer to store the value of the conversion. (NOT OWN)
    ///
    /// @return NULL if the conversion succeeded (or it failed and the error was posted to in_diagnosticListener), or a ServerDSIIPluginErrorV1 describing the error otherwise.
    static const ServerDSIIPluginErrorV1* SSDP_CALLBACK Convert(
        struct ServerDSIIPluginCToSQLConverterV1* in_this,
        ServerDSIIPluginConversionDiagListenerV1* in_diagnosticListener,
        const void* in_sourceData,
        intptr_t in_sourceLength,
        ServerDSIIPluginSQLDataV1* in_target);

    /// @brief Free this converter instance.
    static void SSDP_CALLBACK Free(struct ServerDSIIPluginCToSQLConverterV1* in_this);

private:

    const int16_t m_sourceCType;
    const int16_t m_targetPrecision;

    static ServerDSIIPluginCToSQLConverterV1_VT s_vtable;
};



#endif
