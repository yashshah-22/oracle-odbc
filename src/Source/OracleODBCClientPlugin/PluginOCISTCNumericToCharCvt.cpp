// =================================================================================================
///  @file PluginOCISTCNumericToCharCvt.cpp
///
///  Implementation of the class PluginOCISTCNumericToCharCvt
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCISTCNumericToCharCvt.h"
#include "EncodingInfo.h"
#include "IWStringConverter.h"
#include "Platform.h"
#include "SingleRowConversionListener.h"
#include "NumericTypesConversion.h"

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCNumericToCharCvt::PluginOCISTCNumericToCharCvt(int32_t in_cTypeEnc) :
                                    m_cTypeEnc(in_cTypeEnc)
{
    VTable = &s_vtable;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCISTCNumericToCharCvt::~PluginOCISTCNumericToCharCvt()
{
    // No pointers to destroy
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
    uintptr_t in_targetDataBufferLength, // GetCapacity() 
    uintptr_t in_dataStride,
    intptr_t* in_targetLengthBuffer,
    uintptr_t in_lengthStride)
{
    const ServerDSIIPluginErrorV1* err;
    PluginOCISTCNumericToCharCvt* _this = static_cast<PluginOCISTCNumericToCharCvt*>(in_this);
    int row = 0;
    while (row < in_numValues)
    {
        const TDWExactNumericType* buffer = reinterpret_cast<const TDWExactNumericType*> (in_sourceValues->Data);
        if (!buffer)
        {
            *in_targetLengthBuffer = SERVER_DSII_PLUGIN_LENGTH_NULL;
        }
        else 
        {
        // Prep for next row
            _this->m_codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(static_cast<EncodingType>(_this->m_cTypeEnc));

            // Just a zero
            if (buffer->GetByteCount() == 0)
            {
                simba_char* targetBuffer = reinterpret_cast<simba_char*>(in_targetDataBuffer);
                *targetBuffer++ = '0';
                *targetBuffer = '\0';
                *in_targetLengthBuffer = _this->m_codeUnitSize;
            }
            else
            {
                SingleRowConversionListener listener;
                simba_signed_native capacity = in_dataStride;
                if (_this->m_codeUnitSize == 1)
                {
                    NumericTypesConversion::ConvertExactNumericToChar(
                        buffer,
                        in_sourceValues->Length,
                        static_cast<simba_char*>(in_targetDataBuffer),
                        capacity,
                        listener,
                        false,
                        true);

                    // Trim off the trailing 0, if it exists
                    if (buffer->GetScale() > 0)
                    {
                        simba_char* targetBuffer = reinterpret_cast<simba_char*>(in_targetDataBuffer);
                        while (targetBuffer[capacity - 1] == '0')
                        {
                            capacity--;
                        }
                        targetBuffer[capacity] = '\0';
                    }
                    *in_targetLengthBuffer = capacity;
                }
                else
                {
                    // Note: This is a workaround. 
                    // ToDo: Find out why and where platform is being unnitialized or set to NULL.       
                    Platform::InitializePlatform(false, Platform::DriverType::ODBC);

                    NumericTypesConversion::ConvertExactNumericToWChar(
                        buffer,
                        in_sourceValues->Length,
                        static_cast<simba_char*>(in_targetDataBuffer),
                        capacity,
                        static_cast<EncodingType>(_this->m_cTypeEnc),
                        listener,
                        false,
                        true);

                    Platform::UninitializePlatform();

                    if (buffer->GetScale() > 0)
                    {
                        wchar_t* targetBuffer = reinterpret_cast<wchar_t*>(in_targetDataBuffer);
                        
                        // Get the last digit index
                        int lastDigitIndex = capacity / _this->m_codeUnitSize - 1;
                        while (targetBuffer[lastDigitIndex + 1] != L'\0')
                        {
                            lastDigitIndex++;
                        }

                        // Trim off the trailing 0, if it exists
                        while (targetBuffer[lastDigitIndex] == L'0')
                        {
                            capacity -= _this->m_codeUnitSize;
                            lastDigitIndex--;
                        }
                        targetBuffer[lastDigitIndex + 1] = L'\0';
                    }
                    *in_targetLengthBuffer = capacity;
                }
                    
            }
        }
        // Prep for next row
        row++;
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
