#include "PluginOCISTCCharToBinaryCvt.h"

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
PluginOCISTCCharToBinaryCvt::PluginOCISTCCharToBinaryCvt(
    int16_t in_sourcePrecision,
    ServerDSIIPluginEncodingConverterV1* in_encConverter) :
    m_sourcePrecision(in_sourcePrecision),
    m_encConverter(in_encConverter)
{
    VTable = &s_vtable;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCCharToBinaryCvt::~PluginOCISTCCharToBinaryCvt()
{
    if (m_encConverter)
    {
        m_encConverter->VTable->Free(m_encConverter);
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCCharToBinaryCvt::CreateVTable()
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
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCISTCCharToBinaryCvt::Convert(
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
    PluginOCISTCCharToBinaryCvt* _this = static_cast<PluginOCISTCCharToBinaryCvt*>(in_this);
    int row = 0;
    while (row < in_numValues)
    {
        // add your driver logic here
		
        // Prep for next row
        row++;
        ++in_sourceValues;
        in_targetDataBuffer = reinterpret_cast<char*>(in_targetDataBuffer) + in_dataStride;
        in_targetLengthBuffer = reinterpret_cast<intptr_t*>(reinterpret_cast<char*>(in_targetLengthBuffer) + in_lengthStride);
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
void SSDP_CALLBACK PluginOCISTCCharToBinaryCvt::Free(struct ServerDSIIPluginSQLToCConverterV1* in_this)
{
    delete static_cast<PluginOCISTCCharToBinaryCvt*>(in_this);
}

ServerDSIIPluginSQLToCConverterV1_VT PluginOCISTCCharToBinaryCvt::s_vtable = PluginOCISTCCharToBinaryCvt::CreateVTable();
