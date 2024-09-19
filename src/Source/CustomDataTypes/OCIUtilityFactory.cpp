// =================================================================================================
///  @file OCIUtilityFactory.cpp
///
///  Implementation of the class OCIUtilityFactory.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIUtilityFactory.h"

#include "OCISqlConverterFactory.h"
#include "OCISqlDataFactory.h"
#include "OCISqlTypeMetadataFactory.h"
#include "SimbaSettingReader.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIUtilityFactory::OCIUtilityFactory()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIUtilityFactory::~OCIUtilityFactory()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<SqlConverterFactory> OCIUtilityFactory::CreateSqlConverterFactory()
{
    simba_string value = SimbaSettingReader::ReadSetting("UseAlternateBinaryConversions");
    return AutoPtr<SqlConverterFactory>(new OCISqlConverterFactory("1" == value));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<SqlDataFactory> OCIUtilityFactory::CreateSqlDataFactory()
{
    return AutoPtr<SqlDataFactory>(new OCISqlDataFactory());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<SqlTypeMetadataFactory> OCIUtilityFactory::CreateSqlTypeMetadataFactory()
{
    return AutoPtr<SqlTypeMetadataFactory>(new OCISqlTypeMetadataFactory());
}
