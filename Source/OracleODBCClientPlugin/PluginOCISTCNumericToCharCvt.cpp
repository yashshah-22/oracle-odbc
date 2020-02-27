#include "PluginOCISTCNumericToCharCvt.h"

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCNumericToCharCvt::PluginOCISTCNumericToCharCvt(int16_t in_targetCType, int16_t in_targetPrecision) :
    m_targetCType(in_targetCType),
    m_targetPrecision(in_targetPrecision)
{
    VTable = &s_vtable;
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
    uintptr_t in_targetDataBufferLength,
    uintptr_t in_dataStride,
    intptr_t* in_targetLengthBuffer,
    uintptr_t in_lengthStride)
{
    PluginOCISTCNumericToCharCvt* _this = static_cast<PluginOCISTCNumericToCharCvt*>(in_this);

    while (in_numValues > 0)
    {
        // add driver specific logic here

        // Prep for next row
        --in_numValues;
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
