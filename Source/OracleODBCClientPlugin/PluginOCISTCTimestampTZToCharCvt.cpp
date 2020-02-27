#include "PluginOCISTCTimestampTZToCharCvt.h"

#include <string.h>
namespace
{
	ServerDSIISqlState MakeState(const char stateStr[6])
	{
		ServerDSIISqlState state;
		memcpy(state.Value,stateStr,6);
		return state;
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCTimestampTZToCharCvt::PluginOCISTCTimestampTZToCharCvt(
    int16_t in_sourcePrecision,
    ServerDSIIPluginEncodingConverterV1* in_encConverter) :
    m_sourcePrecision(in_sourcePrecision),
    m_encConverter(in_encConverter)
{
    VTable = &s_vtable;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCTimestampTZToCharCvt::~PluginOCISTCTimestampTZToCharCvt()
{
    if (m_encConverter)
    {
        m_encConverter->VTable->Free(m_encConverter);
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCTimestampTZToCharCvt::CreateVTable()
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
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCISTCTimestampTZToCharCvt::Convert(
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
    const ServerDSIIPluginErrorV1* err;
    PluginOCISTCTimestampTZToCharCvt* _this = static_cast<PluginOCISTCTimestampTZToCharCvt*>(in_this);
    int row = 0;
    while (row < in_numValues)
    {
		// add driver specific logic here
		
        // Prep for next row
        row++;
        ++in_sourceValues;
        in_targetDataBuffer = reinterpret_cast<char*>(in_targetDataBuffer) + in_dataStride;
        in_targetLengthBuffer = reinterpret_cast<intptr_t*>(reinterpret_cast<char*>(in_targetLengthBuffer) + in_lengthStride);
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
void SSDP_CALLBACK PluginOCISTCTimestampTZToCharCvt::Free(struct ServerDSIIPluginSQLToCConverterV1* in_this)
{
    delete static_cast<PluginOCISTCTimestampTZToCharCvt*>(in_this);
}

ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCTimestampTZToCharCvt::s_vtable = PluginOCISTCTimestampTZToCharCvt::CreateVTable();
