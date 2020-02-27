#include "PluginOCISTCNumericToBinaryCvt.h"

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
PluginOCISTCNumericToBinaryCvt::PluginOCISTCNumericToBinaryCvt(int16_t in_sourceCType, int16_t in_targetPrecision) :
    m_sourceCType(in_sourceCType),
    m_targetPrecision(in_targetPrecision)
{
    VTable = &s_vtable;

    //assert(in_sourceCType == XM_C_TIME_WITH_FRACTIONAL_SECOND || in_sourceCType == SQL_C_TIME || in_sourceCType == SQL_C_TYPE_TIME);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
ServerDSIIPluginCToSQLConverterV1_VT PluginOCISTCNumericToBinaryCvt::CreateVTable()
{
    ServerDSIIPluginCToSQLConverterV1_VT result =
    {
        SERVER_DSII_PLUGIN_C_TO_SQL_CONVERTER_VERSION,
        &Convert,
        &Free
    };

    return result;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCISTCNumericToBinaryCvt::Convert(
    struct ServerDSIIPluginCToSQLConverterV1* in_this,
    ServerDSIIPluginConversionDiagListenerV1* in_diagnosticListener,
    const void* in_sourceData,
    intptr_t in_sourceLength,
    ServerDSIIPluginSQLDataV1* in_target)
{
    PluginOCISTCNumericToBinaryCvt* _this = static_cast<PluginOCISTCNumericToBinaryCvt*>(in_this);

    // ass driver logic here

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
void SSDP_CALLBACK PluginOCISTCNumericToBinaryCvt::Free(struct ServerDSIIPluginCToSQLConverterV1* in_this)
{
    delete static_cast<PluginOCISTCNumericToBinaryCvt*>(in_this);
}


ServerDSIIPluginCToSQLConverterV1_VT PluginOCISTCNumericToBinaryCvt::s_vtable = PluginOCISTCNumericToBinaryCvt::CreateVTable();
