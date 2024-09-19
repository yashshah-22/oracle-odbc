// =================================================================================================
///  @file OracleOCIDefinitions.h
///
///  OracleDSII constants and definitions.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_ORACLEOCIDEFINITIONS_H_
#define _SIMBA_ORACLEOCI_ORACLEOCIDEFINITIONS_H_


namespace Simba
{
    namespace OracleOCI
    {

        // The error messages file to use.
#define ERROR_MESSAGES_FILE "OCIMessages"

        // The logging namespace.
#define LOG_NAMESPACE "Simba::OracleOCI"

        // Create a define for UTF8 as Oracle doesn't.
#define OCI_UTF8ID 871

        // Create a define for the Oracle version of UTF8 as Oracle doesn't.
#define OCI_AL32UTF8 873

        // The encoding of character data going into and coming out of the OCI layer.
#define OCI_CHAR_ENCODING ENC_UTF8

        // The encoding of wide character data going into and coming out of the OCI layer.
#define OCI_WCHAR_ENCODING ENC_UTF16_LE

        // The maximum number of bytes needed to encode a Unicode code point.
#define OCI_MAX_NUM_BYTES_PER_CHAR 4

        // The error code when an OCI function call is interrupted with OCIBreak().
#define OCI_OPERATION_CANCELLED_ERROR 01013

        // The error code when column data is truncated.
#define OCI_COLUMN_DATA_TRUNCATION 1406

        // The warning code when a NULL column was used in an aggregate function. This warning gets
        // ignored in the InstantClient so we ignore it here.
#define OCI_NULL_IN_AGGREGATE 24347

        // Checks to see if the SQL type is a timestamp type.
#define OCI_IS_TIMESTAMP(in_sqlType) ((SQL_TYPE_TIMESTAMP == in_sqlType) || \
                                          (SQL_TIMESTAMP == in_sqlType))

        // Maximum precision allowed for Oracle INTERVAL_YEAR_MONTH and INTERVAL_DAY_SECOND
#define OCI_MAX_INTERVAL_PRECISION 9

        // Default statement cache size
#define DEFAULT_STATEMENT_CACHE_SIZE 20

        // Minimum lower bound for statement cache size
#define MIN_STATMENT_CACHE_SIZE 1

        // Maximum upper bound for statement cache size i.e range of uint16
#define MAX_STATEMENT_CACHE_SIZE 65535

        // Maximum ub2 size
#define MAX_UB2 65535

        // Minimum lower bound for fetch buffer size
#define MIN_FETCH_BUFFER_SIZE 32000

        // Maximum upper bound for fetch buffer size 4GB
#define MAX_FETCH_BUFFER_SIZE 4294967295

        // Minimum lower bound for query timeout
#define MIN_QUERY_TIMEOUT -1

        // Minimum lower bound for query timeout
#define DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT 0

        // Maximum upper bound for query timeout
        // Since we multiply the value with THOUSAND_MULTIPLYER, Max value is 
        // Maximum positive value for a 32-bit signed binary integer / THOUSAND_MULTIPLYER
#define MAX_QUERY_TIMEOUT 2147483

        // Conversion for milisecond to second
#define THOUSAND_MULTIPLYER 1000

        // Default the memory limit to 100MB.
#define DEFAULT_MEM_LIMIT 104857600

        // Default the stable buffer limit for 32bit windows. 
#define MAX_WIN32_MEM_LIMIT 500000000

        // Determine offset for members in an obj
#define OFFSET_OF(obj, member) static_cast<uint32_t>((size_t)&obj.member - (size_t)&obj)



        /* DEFINES for OCI types that have been shifted to comply with ODBC spec  for user types
        * and not overlap any SQL type definitions (user types should be >4000).
        *
        * These types correspond to OCI's SQLT_* defined inside ocidfn.h, but shifted by 4000.
        */
#define OCI_T_SHIFT_FACTOR 4000

        /* input data types */
#define OCI_T_CHR  4001                        /* (ORANET TYPE) character string */
#define OCI_T_NUM  4002                          /* (ORANET TYPE) oracle numeric */
#define OCI_T_INT  4003                                 /* (ORANET TYPE) integer */
#define OCI_T_FLT  4004                   /* (ORANET TYPE) Floating point number */
#define OCI_T_STR  4005                                /* zero terminated string */
#define OCI_T_VNU  4006                        /* NUM with preceding length byte */
#define OCI_T_PDN  4007                  /* (ORANET TYPE) Packed Decimal Numeric */
#define OCI_T_LNG  4008                                                  /* long */
#define OCI_T_VCS  4009                             /* Variable character string */
#define OCI_T_NON  4010                      /* Null/empty PCC Descriptor entry */
#define OCI_T_RID  4011                                                /* rowid */
#define OCI_T_DAT  4012                                /* date in oracle format */
#define OCI_T_VBI  4015                                 /* binary in VCS format */
#define OCI_T_BFLOAT 4021                                /* Native Binary float*/
#define OCI_T_BDOUBLE 4022                             /* NAtive binary double */
#define OCI_T_BIN  4023                                  /* binary data(DTYBIN) */
#define OCI_T_LBI  4024                                          /* long binary */
#define OCI_T_UIN  4068                                     /* unsigned integer */
#define OCI_T_SLS  4091                        /* Display sign leading separate */
#define OCI_T_LVC  4094                                  /* Longer longs (char) */
#define OCI_T_LVB  4095                                   /* Longer long binary */
#define OCI_T_AFC  4096                                      /* Ansi fixed char */
#define OCI_T_AVC  4097                                        /* Ansi Var char */
#define OCI_T_IBFLOAT  4100                          /* binary float canonical */
#define OCI_T_IBDOUBLE 4101                         /* binary double canonical */
#define OCI_T_CUR  4102                                        /* cursor  type */
#define OCI_T_RDD  4104                                    /* rowid descriptor */
#define OCI_T_LAB  4105                                          /* label type */
#define OCI_T_OSL  4106                                        /* oslabel type */

#define OCI_T_NTY  4108                                   /* named object type */
#define OCI_T_REF  4110                                            /* ref type */
#define OCI_T_CLOB 4112                                       /* character lob */
#define OCI_T_BLOB 4113                                          /* binary lob */
#define OCI_T_BFILEE 4114                                   /* binary file lob */
#define OCI_T_CFILEE 4115                                /* character file lob */
#define OCI_T_RSET 4116                                     /* result set type */
#define OCI_T_NCO  4122      /* named collection type (varray or nested table) */
#define OCI_T_VST  4155                                      /* OCIString type */
#define OCI_T_ODT  4156                                        /* OCIDate type */

        /* datetimes and intervals */
#define OCI_T_DATE                      4184                      /* ANSI Date */
#define OCI_T_TIME                      4185                           /* TIME */
#define OCI_T_TIME_TZ                   4186            /* TIME WITH TIME ZONE */
#define OCI_T_TIMESTAMP                 4187                      /* TIMESTAMP */
#define OCI_T_TIMESTAMP_TZ              4188       /* TIMESTAMP WITH TIME ZONE */
#define OCI_T_INTERVAL_YM               4189         /* INTERVAL YEAR TO MONTH */
#define OCI_T_INTERVAL_DS               4190         /* INTERVAL DAY TO SECOND */
#define OCI_T_TIMESTAMP_LTZ             4232        /* TIMESTAMP WITH LOCAL TZ */

#define OCI_T_PNTY   4241              /* pl/sql representation of named types */

#define OCI_T_LBI_LLENGTH               4   /*The length of leading length data retrieved from Oracle*/

    }
}

#endif
