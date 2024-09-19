#===================================================================================================
# Simba Technologies Inc.
# Copyright (C) 2020 Simba Technologies Incorporated
#
# Defines SRCS for the project.
#===================================================================================================

##--------------------------------------------------------------------------------------------------
## Common Sources used to build this project.
##--------------------------------------------------------------------------------------------------
COMMON_SRCS = \
OracleODBCPlugin.cpp\
PluginOCIBinaryType.cpp\
PluginOCIBLOBType.cpp\
PluginOCIClobType.cpp\
PluginOCIIntervalDayToSecondType.cpp\
PluginOCIIntervalYearToMonthType.cpp\
PluginOCINClobType.cpp\
PluginOCINumericType.cpp\
PluginOCIRowID.cpp\
PluginOCISTCNumericToCharCvt.cpp\
PluginOCITimestampType.cpp\
PluginOCIWCharType.cpp\
PluginOCIWLongVarCharType.cpp\
PluginOCIWVarCharType.cpp\


SRCS = $(COMMON_SRCS) 
