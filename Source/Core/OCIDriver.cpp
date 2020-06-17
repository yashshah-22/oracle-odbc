// =================================================================================================
///  @file OCIDriver.cpp
///
///  OCIDriver implementation.
///
///  Copyright (C) 2008-2019 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIDriver.h"

#include "DSProductHelper.h"
#include "EncodingInfo.h"
#include "OCIDataTypes.h"
#include "OCIEnvironment.h"
#include "OCISqlDataFactory.h"
#include "OCIUtilityFactory.h"
#include "OCIConnection.h"
#include "TypeDescriptor.h"
#include "OCICustomTypes.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;

#define OFFSET_OF(obj, member) static_cast<simba_uint32>((size_t)&obj.member - (size_t)&obj)


// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDriver::OCIDriver() :
    DSCommonDriver(),
    m_driverLog(GetDriverLogPrefix() + DSProductHelper::GetStandardizedDriverLogFileName())
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "OCIDriver");

    // Register the OCIMessages.xml error messages file for handling by DSIMessageSource.
    m_msgSrc->RegisterMessages(ERROR_MESSAGES_FILE, ORACLEOCI_ERROR);
    m_msgSrc->RegisterMessages(DS_ERROR_MESSAGES_FILE, DS_ERROR);
    m_msgSrc->SetVendorName(DSProductHelper::GetVendorName());

    SetProperty(DSI_DRIVER_ACTIVE_ENVIRONMENTS, AttributeData::MakeNewUInt16AttributeData(1));
    SetProperty(
        DSI_DRIVER_DRIVER_NAME, 
        AttributeData::MakeNewWStringAttributeData(DSProductHelper::GetDriverName()));
    SetProperty(
        DSI_DRIVER_STANDARD_CLI_CONFORMANCE,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_SCC_XOPEN_CLI_VERSION1 |
            DSI_SCC_ISO92_CLI));
    SetProperty(
        DSI_RETRIEVE_DATA_ORDER_RESTRICTION,
        AttributeData::MakeNewInt16AttributeData(DSI_RETRIEVE_DATA_ANY_ORDER));

    SetProperty(
        DSI_DRIVER_VER, 
        AttributeData::MakeNewWStringAttributeData(DSProductHelper::GetVersionNumber()));

    SetProperty(
        DSI_DRIVER_STRING_DATA_ENCODING,
        AttributeData::MakeNewInt16AttributeData(OCI_CHAR_ENCODING));

    // Optimize for UTF-16. This driver will primarily be used on Windows and unixODBC.
    SetProperty(
        DSI_DRIVER_WIDE_STRING_DATA_ENCODING, 
        AttributeData::MakeNewInt16AttributeData(
#if PLATFORM_IS_LITTLE_ENDIAN
            ENC_UTF16_LE
#else
            ENC_UTF16_BE
#endif
            )); 

    // Turn off DSI metadata source filtering since we pass the queries with the appropriate
    // restrictions to Oracle.
    SetProperty(
        DSI_FILTER_METADATA_SOURCE,
        AttributeData::MakeNewUInt32AttributeData(DSI_FMS_FALSE));

    // Enable conversion to NativeSQL, as OCI doesn't support ODBC stored procedure syntax.
    SetProperty(
        DSI_DRIVER_NATIVE_SQL_BEFORE_PREPARE,
        AttributeData::MakeNewInt32AttributeData(DSI_PROP_TRUE));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDriver::~OCIDriver()
{
    OCIDataTypesSingleton::DestroyInstance();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IEnvironment* OCIDriver::CreateEnvironment()
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "CreateEnvironment");
    return new OCIEnvironment(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<UtilityFactory> OCIDriver::CreateUtilityFactory()
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "CreateUtilityFactory");
    return AutoPtr<UtilityFactory>(new OCIUtilityFactory());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
ILogger* OCIDriver::GetDriverLog()
{
    return &m_driverLog;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<Simba::DSI::ServerSemantics> OCIDriver::CreateServerSemantics()
{
    class OCIServerSemantics : public ServerSemantics
    {
    public:
        OCIServerSemantics(OCIDriver& in_driver) :
            ServerSemantics(in_driver),
            m_guid(OCI_PLUGIN_GUID_STR),
            m_config(simba_wstring(L"DBF=") + simba_wstring::CreateFromUTF8(SimbaSettingReader::ReadSetting("DBF")) + L";"), // TODO add hostname?
            m_dsiiVersion(simba_wstring::CreateFromUTF8(SimbaSettingReader::ReadSetting("DSIIVersion")))
        {
            if (m_dsiiVersion.GetLength() == 0)
            {
                m_dsiiVersion = "1";
            }
        }

        virtual const TDWGuid& GetDSIIType() const
        {
            return m_guid;
        }

        virtual const simba_wstring& GetDSIIConfig() const
        {
            return m_config;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        std::vector<simba_wstring>::const_iterator NegotiateDSIIVersionOnConnection(
            IConnection& in_connection,
            const std::vector<simba_wstring>& in_clientSupportedVersions,
            bool in_clientHasPlugins,
            simba_wstring& out_dsiiConfig) const
        {
            return static_cast<OCIConnection&>(in_connection).NegotiateDSIIVersion(m_dsiiVersion, in_clientSupportedVersions, in_clientHasPlugins, out_dsiiConfig);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        TypeDescriptor CreateTypeDescriptor(const SqlTypeMetadata& in_sqlType) const
        {
            switch (in_sqlType.GetTDWType())
            {
            case TDW_SQL_DECIMAL:
            case TDW_SQL_NUMERIC:
            case TDW_SQL_DOUBLE:
            {
                return TypeDescriptor(Field(Field::FIELD_VAR_BYTES, 0, sizeof(TDWExactNumericType)));
            }
            case TDW_SQL_TYPE_DATE:
            case TDW_SQL_TYPE_TIME:
            case TDW_SQL_TYPE_TIMESTAMP:
            {
                TDWTimestamp tempTimestamp;

                std::vector<Field> fields;
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Year)));
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Month)));
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Day)));
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Hour)));
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Minute)));
                fields.push_back(Field(Field::FIELD_U16, OFFSET_OF(tempTimestamp, Second)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempTimestamp, Fraction)));

                return TypeDescriptor(fields, sizeof(TDWTimestamp));
            }
            case TDW_SQL_INTERVAL_YEAR_TO_MONTH:
            {
                TDWYearMonthInterval tempYMInterval;

                std::vector<Field> fields;
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempYMInterval, Year)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempYMInterval, Month)));
                fields.push_back(Field(Field::FIELD_U8, OFFSET_OF(tempYMInterval, IsNegative)));

                return TypeDescriptor(fields, sizeof(TDWYearMonthInterval));
            }
            case TDW_SQL_INTERVAL_DAY_TO_SECOND:
            {
                TDWDaySecondInterval tempDSInterval;

                std::vector<Field> fields;
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempDSInterval, Day)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempDSInterval, Hour)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempDSInterval, Minute)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempDSInterval, Second)));
                fields.push_back(Field(Field::FIELD_U32, OFFSET_OF(tempDSInterval, Fraction)));
                fields.push_back(Field(Field::FIELD_U8, OFFSET_OF(tempDSInterval, IsNegative)));

                return TypeDescriptor(fields, sizeof(TDWDaySecondInterval));
            }
            case TDW_SQL_BINARY:
            case TDW_SQL_VARBINARY:
            case TDW_SQL_LONGVARBINARY:
            {
                simba_uint32 size =
                    EncodingInfo::GetNumBytesInCodeUnit(in_sqlType.GetEncoding()) * in_sqlType.GetLengthOrIntervalPrecision();
                return TypeDescriptor(Field(Field::FIELD_VAR_BYTES, 0, size));
            }
            default:
            {
                return TypeDescriptor::GetDescriptorForStandardType(in_sqlType);
            }
            }
        }


    private:
        const TDWGuid m_guid;
        const simba_wstring m_config;
        simba_wstring m_dsiiVersion;
    };

    return AutoPtr<Simba::DSI::ServerSemantics>(new OCIServerSemantics(*this));
}
