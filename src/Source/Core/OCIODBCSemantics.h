//==========================================================================================================================
///  @file OCIODBCSemantics.h
///
///  Definition of the Class OCIODBCSemantics
///
///  Copyright: Copyright (C) 2024 Simba Technologies Incorporated
//==========================================================================================================================

#ifndef _SIMBA_OCIODBCSEMANTICS_H_
#define _SIMBA_OCIODBCSEMANTICS_H_

#include "ODBCSemantics.h"
#include "ILogger.h"
#include "IStatement.h"
#include "SqlTypeMetadata.h"

namespace Simba
{
    namespace OracleOCI
    {
        /// @brief Implementation of ODBCSemantics class
        class OCIODBCSemantics : public Simba::DSI::ODBCSemantics
        {
            // Public ======================================================================================================
        public:
            /// @brief Constructor.
            ///
            /// @param in_log                   The log object. (NOT OWN)
            OCIODBCSemantics(Simba::Support::ILogger* in_logger);

            /// @brief Destructor.
            ~OCIODBCSemantics();

            /// @brief The Oracle OCI DSII implementation to modify the parameters to a SQLBindParameter call the application 
            ///        is making, before the SDK handles the call.
            ///
            /// @brief in_statement         The statement that SQLBindParameter was called on.
            /// @brief io_parameterNumber   The value of the 'ParameterNumber' parameter passed into SQLBindParameter
            /// @brief io_inputOutputType   The value of the "InputOutputType' parameter passed into SQLBindParameter
            /// @brief io_valueType         The value of the 'ValueType' parameter passed into SQLBindParameter            
            /// @brief io_parameterType     The value of the 'ParameterType' parameter passed into SQLBindParameter
            /// @brief io_columnSize        The value of the 'ColumnSize' parameter passed into SQLBindParameter
            /// @brief io_decimalDigits     The value of the 'DecimalDigits' parameter passed into SQLBindParameter
            /// @brief io_parameterValuePtr The value of the 'ParameterValuePtr' parameter passed into SQLBindParameter.(NOT OWN)
            ///                             Note: Changing pointer is at your own risk on memory management
            /// @brief io_bufferLength      The value of the 'BufferLength' parameter passed into SQLBindParameter
            /// @brief io_strLen_or_IndPtr  The value of the 'StrLen_or_IndPtr' parameter passed into SQLBindParameter. (NOT OWN)
            ///                             Note: Changing pointer is at your own risk on memory management
            virtual void SqlBindParameterPreHook(
                Simba::DSI::IStatement& /*in_statement*/,
                SQLUSMALLINT& /*io_parameterNumber*/,
                SQLSMALLINT& /*io_inputOutputType*/,
                SQLSMALLINT& /*io_valueType*/,
                SQLSMALLINT& /*io_parameterType*/,
                SQLULEN& /*io_columnSize*/,
                SQLSMALLINT& /*io_decimalDigits*/,
                SQLPOINTER& /*io_parameterValuePtr*/,
                SQLLEN& /*io_outBufferLength*/,
                SQLLEN*& /*io_strLen_or_IndPtr*/);


            // Private =====================================================================================================
        private:
            // The log. (NOT OWN)
            ILogger* m_log;
        };
    }
}

#endif

