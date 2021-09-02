/******************************************************************************
    OracleODBCProductVersion.h - Simba version info
    Copyright (C) 2012-2016 Simba Technologies Incorporated
******************************************************************************/
#define VER_FILEVERSION         1,0,0,1000
#define VER_FILEVERSION_STR     "1.0.0.1000\0"

#define VER_PRODUCTVERSION      1,0,0,1000
#define VER_PRODUCTVERSION_STR  "1.0.0.1000\0"
#define VER_PRODUCTVERSION_WSTR L"1.0.0.1000\0"

#define VER_COMPANYNAME_STR     "Simba Technologies Incorporated\0"
#define VER_LEGALCOPYRIGHT_STR  "Copyright (c) 2012-2019 Simba Technologies Incorporated\0"
#define VER_LEGALTRADEMARKS_STR "Simba® is a registered trademark of Simba Technologies Incorporated\0"
#define VER_VERSION_STR         "1.0.0.1000"

#ifdef SIMBA_ORCL
#define VER_FILEDESC_STR        "Simba Oracle ODBC Driver"
#define VER_PRODUCTNAME_STR     "Simba Oracle ODBC Driver"
#elif defined SIMBA_AORC
#define VER_FILEDESC_STR        "Simba Angles For Oracle ODBC Driver"
#define VER_PRODUCTNAME_STR     "Simba Angles For Oracle ODBC Driver"
#else
#define VER_FILEDESC_STR        "Simba Oracle ODBC Driver"
#define VER_PRODUCTNAME_STR     "Simba Oracle ODBC Driver"
#endif

#define USENGLISH_UNICODE       "100904b0"
