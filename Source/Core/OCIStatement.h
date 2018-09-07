// =================================================================================================
///  @file OCIStatement.h
///
///  OracleOCI Driver DSIStatement implementation.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTATEMENT_H_
#define _SIMBA_ORACLEOCI_OCISTATEMENT_H_

#include "DSIStatement.h"

#include "OCIContext.h"

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    class OCIConnection;
}
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief OCIStatement implementation class.
    class OCIStatement : public Simba::DSI::DSIStatement
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_connection        The parent OCIConnection. (NOT OWN)
        OCIStatement(OCIConnection* in_connection);

        /// @brief Destructor.
        ~OCIStatement();

        /// @brief Constructs a new data engine instance.
        ///
        /// @return A new IDataEngine instance. (OWN)
        virtual Simba::DSI::IDataEngine* CreateDataEngine();

        /// @brief Get the OCIContext.
        /// 
        /// @return The OCIContext.
        const OCIContext& GetContext() const
        {
            return m_context;
        }

        /// @brief Get the number of rows to fetch for array fetching
        ///
        /// @return The number of rows for array fetching
        simba_uint32 GetArrayFetchRows();

        /// @brief Set the number of rows to fetch for array fetching
        void SetArrayFetchRows(simba_uint32 in_arrayFetchRows);

        /// @brief Notify that a cancel of the current operation was requested by the application.
        /// 
        /// The SEN calls this function when the SQLCancelHandle or SQLCancel ODBC function is 
        /// called on a statement handle corresponding to this statement object. The objective for
        /// the DSII is then to set flags or any other mean to notify the operation that it was 
        /// canceled.
        /// 
        /// A DSII can override it if it is able to handle a cancel.
        virtual void OnCancel();
    
    // Private =====================================================================================
    private:
        // The OCIContext.
        OCIContext m_context;

        // Number of rows to fetch at a time from Oracle database when array fetching.
        simba_uint32 m_ociArrayFetchRows;
    };
}
}

#endif
