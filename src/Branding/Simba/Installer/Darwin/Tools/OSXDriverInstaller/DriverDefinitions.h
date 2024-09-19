#ifndef DRIVER_DEFINITIONS_H_

// The format of the def string is
// <description>\0Driver=<PathToDriver>\0Setup=<PathToSetupFile>\0<driver properties, separated by \0>\0\0
// The Setup key is optional. Note that \0 characters delimit keys, and \0\0 is used to terminate the "string".

#define DRIVER_PATH_STRING  "/opt/simba/oracleodbc/lib/universal/libsimbaoracleodbc.dylib"
#define DRIVER_DEF_STRING   "Simba Oracle ODBC Driver\0Driver=/opt/simba/oracleodbc/lib/universal/libsimbaoracleodbc.dylib\0\0"

#endif

