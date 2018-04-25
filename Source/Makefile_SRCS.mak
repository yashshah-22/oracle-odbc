#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2012 Simba Technologies Incorporated
#
# Defines SRCS for the OracleOCI project.
#===================================================================================================

##--------------------------------------------------------------------------------------------------
## Common Sources used to build this project.
##--------------------------------------------------------------------------------------------------
COMMON_SRCS = \
OracleODBCUtils.cpp \
Core/OCIConnection.cpp \
Core/OCIDataTypes.cpp \
Core/OCIDriver.cpp \
Core/OCIEnvironment.cpp \
Core/OCIStatement.cpp \
Core/OCIStatementCache.cpp \
CustomDataTypes/OCISqlConverterFactory.cpp \
CustomDataTypes/OCISqlDataFactory.cpp \
CustomDataTypes/OCISqlTypeMetadata.cpp \
CustomDataTypes/OCISqlTypeMetadataFactory.cpp \
CustomDataTypes/OCIUtilityFactory.cpp \
CustomDataTypes/Converters/OCISTCCharToBinaryCvt.cpp \
CustomDataTypes/Converters/OCISTCDaySecondIntervalToBinaryCvt.cpp \
CustomDataTypes/Converters/OCISTCNumericToBinaryCvt.cpp \
CustomDataTypes/Converters/OCISTCNumericToCharCvt.cpp \
CustomDataTypes/Converters/OCISTCRealToBinaryCvt.cpp \
CustomDataTypes/Converters/OCISTCTimestampToBinaryCvt.cpp \
CustomDataTypes/Converters/OCISTCTimestampTZToCharCvt.cpp \
CustomDataTypes/Converters/OCISTCYearMonthIntervalToBinaryCvt.cpp \
CustomDataTypes/DataTypes/OCICustomNumeric.cpp \
CustomDataTypes/DataTypes/OCICustomTimestamp.cpp \
DataEngine/OCIDataEngine.cpp \
DataEngine/OCIFetchThread.cpp \
DataEngine/OCINonArraySimpleResultSet.cpp \
DataEngine/OCIQueryExecutor.cpp \
DataEngine/OCISimpleResultSet.cpp \
DataEngine/Buffers/OCIBLOBBuffer.cpp \
DataEngine/Buffers/OCICLOBBuffer.cpp \
DataEngine/Buffers/OCINumericBuffer.cpp \
DataEngine/Buffers/OCITimestampBuffer.cpp \
DataEngine/Buffers/OCIVarLengthBuffer.cpp \
DataEngine/Metadata/OCIAbstractColumnMetadataSource.cpp \
DataEngine/Metadata/OCIColumnPrivilegesMetadataSource.cpp \
DataEngine/Metadata/OCIColumnsMetadataSource.cpp \
DataEngine/Metadata/OCIForeignKeysMetadataSource.cpp \
DataEngine/Metadata/OCIMetadataSource.cpp \
DataEngine/Metadata/OCIPrimaryKeysMetadataSource.cpp \
DataEngine/Metadata/OCIProcedureColumnsMetadataSource.cpp \
DataEngine/Metadata/OCIProceduresMetadataSource.cpp \
DataEngine/Metadata/OCISchemaOnlyMetadataSource.cpp \
DataEngine/Metadata/OCISpecialColumnsMetadataSource.cpp \
DataEngine/Metadata/OCIStatisticsMetadataSource.cpp \
DataEngine/Metadata/OCIStringColumn.cpp \
DataEngine/Metadata/OCITablePrivilegesMetadataSource.cpp \
DataEngine/Metadata/OCITablesMetadataSource.cpp \
DataEngine/Metadata/OCITypeInfoMetadataSource.cpp \
DataEngine/Metadata/OCIWVarCharColumn.cpp

##--------------------------------------------------------------------------------------------------
## Platform-specific sources.
##--------------------------------------------------------------------------------------------------
SRCS = $(COMMON_SRCS) \
Main_Unix.cpp

