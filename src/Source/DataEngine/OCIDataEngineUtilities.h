// =================================================================================================
///  @file OCIDataEngineUtilities.h
///
///  Definitions for Oracle SQL Engine queries.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIDATAENGINEUTILITIES_H_
#define _SIMBA_ORACLEOCI_OCIDATAENGINEUTILITIES_H_

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    // Defines the oracle table type.
    const simba_wstring TABLE_TYPE_TABLE("TABLE");
    const simba_wstring TABLE_TYPE_VIEW("VIEW");
    const simba_wstring TABLE_TYPE_SYNONYM("SYNONYM");
    const simba_wstring TABLE_TYPE_SYSTEM("SYSTEM TABLE");
    const simba_wstring TABLE_TYPE_TEMP("GLOBAL TEMPORARY");

    // Defines the valid values for NULLABLE columns.
    simba_char* const NULLABLE_YES = "YES";
    simba_char* const NULLABLE_NO = "NO";

    // Defines the valid values for Statistics Index Name column.
    const simba_string STATISTICS_INDEXNAME(" ");

    // Column Metadata Information Query:
    // Part 1: (Before WHERE clause)
    const simba_wstring SQLCOLUMNS_QUERY1(
        L"SELECT * from (\
        SELECT NVL(OWNER,' ') as OWNER,NVL(TABLE_NAME,' ') as TABLE_NAME, NVL(COLUMN_NAME,' ') as COLUMN_NAME,NVL(DATA_TYPE,' '),CASE WHEN \
        DATA_TYPE = 'ROWID' THEN 18 ELSE NVL(CHAR_LENGTH,-100) END, NVL(DATA_LENGTH,-100),NVL(DATA_PRECISION,-100),NVL(DATA_SCALE,-100),\
        CASE WHEN NULLABLE = 'Y' THEN 1 WHEN NULLABLE = 'N' THEN 0 ELSE 2 END as NULLABLE,CASE WHEN NULLABLE = 'Y' THEN 'YES' WHEN \
        NULLABLE = 'N' THEN 'NO' ELSE NULL END as IS_NULLABLE, NVL(COLUMN_ID,-100) as COLUMN_ID FROM ALL_TAB_COLUMNS\
        UNION\
        SELECT NVL(b.OWNER,' ') as OWNER, NVL(b.SYNONYM_NAME,' ') as TABLE_NAME, NVL(a.COLUMN_NAME,' ') as COLUMN_NAME,NVL(a.DATA_TYPE,' '),CASE WHEN \
        DATA_TYPE = 'ROWID' THEN 18 ELSE NVL(a.CHAR_LENGTH,-100) END, NVL(a.DATA_LENGTH,-100), NVL(a.DATA_PRECISION,-100),NVL(a.DATA_SCALE,-100),\
        CASE WHEN NULLABLE = 'Y' THEN 1 WHEN NULLABLE = 'N' THEN 0 ELSE 2 END as NULLABLE,CASE WHEN NULLABLE = 'Y' THEN 'YES' WHEN NULLABLE = 'N'\
        THEN 'NO' ELSE NULL END as IS_NULLABLE, NVL(a.COLUMN_ID,-100) as COLUMN_ID FROM ALL_TAB_COLUMNS a, ALL_SYNONYMS b where (a.table_name = b.table_name \
        and (a.owner = b.table_owner or b.table_owner is null))) where 1 = 1 ");

    // Part 2: After WHERE clause.
    const simba_wstring SQLCOLUMNS_QUERY2(L" ORDER BY 1, 2, COLUMN_ID");

    // Column Privileges Information Query:
    // Part 1: Before WHERE clause.
    const simba_wstring SQLCOLUMNPRIVILEGES_QUERY1(L"SELECT * FROM (SELECT '' AS TABLE_CAT,b.owner ,a.table_name AS TABLE_NAME ,a.column_name AS COLUMN_NAME,\
        a.grantor AS GRANTOR,a.grantee AS GRANTEE,a.privilege AS PRIVILEGE,a.grantable AS IS_GRANTABLE \
        FROM ALL_COL_PRIVS a, ALL_TABLES b \
        WHERE 1 = 1 \
        AND a.table_schema = b.owner \
        AND a.table_name = b.table_name \
        UNION \
        SELECT '', a.owner, a.table_name, a.column_name, b.grantor, b.grantee, b.privilege, b.grantable \
        FROM ALL_TAB_COLUMNS a, ALL_TAB_PRIVS b \
        WHERE 1 = 1 \
        AND b.table_schema = a.owner \
        AND a.table_name = b.table_name \
        UNION \
        SELECT '', owner_, table_, column_, grantor_, grantee_, privilege_, grantable_ \
        FROM(SELECT b.owner owner_, b.table_name table_, a.column_name column_, b.owner grantor_, b.owner grantee_ \
            FROM ALL_TAB_COLUMNS a, ALL_TABLES b \
            WHERE a.owner = user \
            AND b.owner = user \
            AND a.owner = b.owner \
            AND a.table_name = b.table_name), \
            (select 'SELECT' privilege_, 'YES' grantable_ FROM DUAL \
                UNION ALL \
                select 'INSERT' privilege_, 'YES' grantable_ FROM DUAL \
                UNION ALL \
                select 'UPDATE' privilege_, 'YES' grantable_ FROM DUAL \
                UNION ALL \
                select 'REFERENCES' privilege_, 'YES' grantable_ FROM DUAL) ORDER BY 2, 3, 4, 7) where 1 = 1"); 
    
    // Part 2: After WHERE clause.
    const simba_wstring SQLCOLUMNPRIVILEGES_QUERY2(
        L" ORDER BY OWNER,TABLE_NAME,COLUMN_NAME,PRIVILEGE");

    // Table Privileges Query:
    // Part 1: Before WHERE clause.
    const simba_wstring SQLTABLEPRIVILEGES_QUERY1(L"SELECT * FROM (SELECT GRANTOR,GRANTEE,TABLE_SCHEMA AS OWNER,TABLE_NAME,PRIVILEGE,GRANTABLE,HIERARCHY FROM ALL_TAB_PRIVS) WHERE 1 = 1");
    
    // Part 2: After WHERE clause.
    const simba_wstring SQLTABLEPRIVILEGES_QUERY2(L" ORDER BY OWNER,TABLE_NAME,PRIVILEGE,GRANTEE");

    // Procedures Query.
    // Part 1: Before WHERE clause.
    const simba_wstring SQLPROCEDURES_QUERY1(
        L"SELECT NVL(OWNER,''),CASE WHEN OBJECT_NAME = '' THEN PROCEDURE_NAME ELSE \
        CONCAT(CONCAT(OBJECT_NAME,'.'),PROCEDURE_NAME) END AS NAME,CASE WHEN OBJECT_TYPE = \
        'PROCEDURE' THEN 1 WHEN OBJECT_TYPE = 'FUNCTION' THEN 2 ELSE 0 END AS OBJECT_TYPE \
        FROM ALL_PROCEDURES WHERE 1 = 1 ");
    
    // Part 2: After WHERE clause.
    const simba_wstring SQLPROCEDURES_QUERY2(L" ORDER BY OWNER,NAME");

    // Procedure Columns Query.
    // Part 1: Before WHERE clause.
    const simba_wstring SQLPROCEDURECOLUMNS_QUERY1(
        L"SELECT NVL(OWNER,' ') AS OWNER,OBJECT_NAME AS NAME,NVL(POSITION,-100), \
        NVL(DATA_TYPE,' ') AS TYPE,CASE WHEN IN_OUT = 'IN' THEN 1 WHEN IN_OUT = 'OUT' THEN 4 WHEN \
        IN_OUT = 'IN/OUT' THEN 2 ELSE 0 END AS IN_OUT,NVL(ARGUMENT_NAME,' '),NVL(DATA_LENGTH,-100), \
        NVL(DATA_PRECISION,-100),NVL(DATA_SCALE,-100) FROM ALL_ARGUMENTS WHERE DATA_LEVEL=0");
    
    // Part 2: After WHERE clause.
    const simba_wstring SQLPROCEDURECOLUMNS_QUERY2(L" ORDER BY OWNER,NAME,TYPE");

    // Foreign Keys Query.
    // Part 1: 
    const simba_wstring SQLFOREIGNKEYS_QUERY1(
        L"SELECT * FROM (SELECT C.*,D.COLUMN_NAME AS PKCOLNAME,E.COLUMN_NAME AS FKCOLNAME,E.POSITION \
        FROM (SELECT B.OWNER AS PKOWNER,B.TABLE_NAME AS PKTABLE, A.OWNER AS FKOWNER,\
        A.TABLE_NAME AS FKTABLE, CASE WHEN A.DELETE_RULE = 'CASCADE' THEN 0 WHEN A.DELETE_RULE = \
        'NO ACTION' THEN 3 WHEN A.DELETE_RULE = 'SET NULL' THEN 2 ELSE NULL END AS DELETE_RULE, \
        A.CONSTRAINT_NAME AS FKNAME,A.R_CONSTRAINT_NAME AS PKNAME,CASE WHEN A.DEFERRABLE = \
        'NOT DEFERRABLE' THEN 7 ELSE NULL END AS DEFERRABLE FROM ALL_CONSTRAINTS A, \
        (SELECT * FROM ALL_CONSTRAINTS WHERE CONSTRAINT_TYPE='P' AND STATUS='ENABLED' ");
    
    // Part 2:
    const simba_wstring SQLFOREIGNKEYS_QUERY2(
        L") B WHERE A.R_CONSTRAINT_NAME=B.CONSTRAINT_NAME AND A.R_OWNER=B.OWNER AND A.STATUS='ENABLED' ");
    
    // Part 3: 
    const simba_wstring SQLFOREIGNKEYS_QUERY3(
        L") C, ALL_CONS_COLUMNS D,ALL_CONS_COLUMNS E WHERE C.PKNAME=D.CONSTRAINT_NAME AND \
        C.PKOWNER=D.OWNER AND E.CONSTRAINT_NAME=C.FKNAME AND E.OWNER=C.FKOWNER ORDER BY C.FKOWNER,\
        C.FKTABLE,E.POSITION) WHERE 1 = 1");

    // Primary Keys Query.
    // Part 1:
    const simba_wstring SQLPRIMARYKEYS_QUERY1(
        L"SELECT * FROM (SELECT A.OWNER AS OWNER,A.CONSTRAINT_NAME,A.TABLE_NAME AS TABLE_NAME,B.COLUMN_NAME,B.POSITION \
        AS POSITION FROM ALL_CONSTRAINTS A,ALL_CONS_COLUMNS B WHERE STATUS='ENABLED' AND CONSTRAINT_TYPE='P' \
        AND A.CONSTRAINT_NAME=B.CONSTRAINT_NAME) WHERE 1 = 1 ");
    
    // Part 2:
    const simba_wstring SQLPRIMARYKEYS_QUERY2(L" ORDER BY OWNER,TABLE_NAME,POSITION");

    // Schemas Only Query.
    const simba_wstring SQLSCHEMASONLY_QUERY(L"SELECT USERNAME FROM ALL_USERS ORDER BY USERNAME");

    // Statistics Query.
    const simba_wstring SQLSTATISTICS_QUERY1(
        L" SELECT * FROM (SELECT TABLE_OWNER as OWNER,TABLE_NAME,UNIQUENESS,INDEX_NAME,NVL(LEAF_BLOCKS,-100),\
        COLUMN_NAME,COLUMN_POSITION,DESCEND,NVL(DISTINCT_KEYS,-100) \
        FROM ((SELECT OWNER AS TABLE_OWNER,TABLE_NAME,NULL AS UNIQUENESS,' ' AS INDEX_NAME,BLOCKS AS LEAF_BLOCKS,\
        NULL AS COLUMN_NAME,NULL AS COLUMN_POSITION,NULL AS DESCEND,NUM_ROWS AS DISTINCT_KEYS FROM ALL_TAB_STATISTICS \
        ) UNION (SELECT A.TABLE_OWNER,\
        A.TABLE_NAME,CASE WHEN A.UNIQUENESS='UNIQUE' THEN 0 ELSE 1 END AS UNIQUENESS,\
        A.INDEX_NAME,A.LEAF_BLOCKS,B.COLUMN_NAME,B.COLUMN_POSITION, \
        CASE WHEN B.DESCEND = 'ASC' THEN 'A' WHEN B.DESCEND = 'DESC' THEN 'D' ELSE NULL END AS DESCEND, \
        A.DISTINCT_KEYS FROM ALL_INDEXES A,ALL_IND_COLUMNS B WHERE A.OWNER=B.INDEX_OWNER \
        AND A.INDEX_NAME=B.INDEX_NAME AND A.TABLE_OWNER=B.TABLE_OWNER AND A.TABLE_NAME=B.TABLE_NAME \
        AND A.INDEX_TYPE='NORMAL' AND A.STATUS='VALID' AND A.DROPPED='NO' ");

    // Part 2:
    const simba_wstring SQLSTATISTICS_QUERY2(
        L" ))) WHERE 1=1 ");
    
    // Part 3:
    const simba_wstring SQLSTATISTICS_QUERY3(
        L" ORDER BY UNIQUENESS,INDEX_NAME,COLUMN_POSITION ");

    // Special Columns Query.
    // Part 1:
    const simba_wstring SQLSPECIALCOLUMNS_QUERY1(
        L"SELECT * FROM (SELECT DISTINCT NVL(C.OWNER,' ') as OWNER,NVL(C.TABLE_NAME,' '),NVL(C.COLUMN_NAME,' '),\
        NVL(D.DATA_TYPE,' '),NVL(D.DATA_LENGTH,-100),NVL(D.DATA_PRECISION,-100),NVL(D.DATA_SCALE,-100) \
        FROM (SELECT A.OWNER,A.CONSTRAINT_NAME,A.TABLE_NAME,B.COLUMN_NAME FROM \
        (SELECT * FROM ALL_CONSTRAINTS WHERE CONSTRAINT_TYPE='U' ");
    
    // Part 2:
    const simba_wstring SQLSPECIALCOLUMNS_QUERY2(L") A,ALL_CONS_COLUMNS B \
        WHERE A.CONSTRAINT_NAME=B.CONSTRAINT_NAME AND A.TABLE_NAME=B.TABLE_NAME) C,\
        ALL_TAB_COLUMNS D WHERE C.TABLE_NAME=D.TABLE_NAME AND C.COLUMN_NAME=D.COLUMN_NAME) WHERE 1 = 1");
        
    // Tables Query
    // Add "WHERE 1 = 1" at the end of every query to avoid checking if "WHERE" should be added when adding where clause.
    const simba_wstring SQLTABLES_BEGINQUERY(
        L"SELECT * FROM (");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLES(
        L"SELECT OWNER,TABLE_NAME,0 AS TABLE_TYPE FROM ALL_TABLES WHERE 1 = 1 ");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLES_TABLE_TYPE(
        L"SELECT OWNER,TABLE_NAME,0 AS TABLE_TYPE FROM ALL_TABLES WHERE OWNER != 'SYS' and OWNER != 'SYSTEM' and TEMPORARY != 'Y' ");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLES_SYSTEM_TYPE(
        L"SELECT OWNER,TABLE_NAME,3 AS TABLE_TYPE FROM ALL_TABLES WHERE (OWNER = 'SYS' OR OWNER = 'SYSTEM') and TEMPORARY != 'Y' ");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLES_TEMPORARY_TYPE(
        L"SELECT OWNER,TABLE_NAME,4 AS TABLE_TYPE FROM ALL_TABLES WHERE TEMPORARY = 'Y' ");

    const simba_wstring SQLTABLES_QUERY_ALL_VIEWS(
        L"SELECT OWNER,VIEW_NAME AS TABLE_NAME,1 AS TABLE_TYPE FROM ALL_VIEWS WHERE 1 = 1 ");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLE_SYNONYMS1(
        L"SELECT ALL_SYNONYMS.OWNER, ALL_SYNONYMS.SYNONYM_NAME AS TABLE_NAME, 2 AS TABLE_TYPE FROM ALL_SYNONYMS \
        INNER JOIN(SELECT OWNER as OWNER1, TABLE_NAME as TABLE_NAME1 FROM ALL_TABLES WHERE 1 = 1 ");

    const simba_wstring SQLTABLES_QUERY_ALL_TABLE_SYNONYMS2(
        L")ON TABLE_NAME = TABLE_NAME1 AND TABLE_OWNER = OWNER1 WHERE 1 = 1");

    const simba_wstring SQLTABLES_QUERY_ALL_VIEW_SYNONYMS1(
        L"SELECT ALL_SYNONYMS.OWNER, ALL_SYNONYMS.SYNONYM_NAME AS VIEW_NAME, 2 AS TABLE_TYPE FROM ALL_SYNONYMS \
        INNER JOIN(SELECT OWNER as OWNER1, VIEW_NAME as VIEW_NAME1 FROM ALL_VIEWS WHERE 1 = 1");

    const simba_wstring SQLTABLES_QUERY_ALL_VIEW_SYNONYMS2(
        L")ON TABLE_NAME = VIEW_NAME1 AND TABLE_OWNER = OWNER1 WHERE 1 = 1 ");

    const simba_wstring SQLTABLES_QUERY_USER_OBJECTS(
        L" and OWNER IN (SELECT distinct owner FROM all_tables where owner IN (SELECT username FROM all_users) and tablespace_name not in ('SYSTEM','SYSAUX'))");

    const simba_wstring SQLTABLES_QUERY_UNKNOWN_TYPE(
        L"SELECT OWNER,TABLE_NAME,0 AS TABLE_TYPE FROM ALL_TABLES WHERE 0 = 1");

    const simba_wstring SQLTABLES_ENDQUERY(
        L") ORDER BY TABLE_TYPE,OWNER,TABLE_NAME");

    const simba_wstring SQLTABLES_USERFILTERED_ENDQUERY(
        L") WHERE 1=1 " + SQLTABLES_QUERY_USER_OBJECTS + L" ORDER BY TABLE_TYPE,OWNER,TABLE_NAME");
}
}

#endif
