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
        simba_uint16 GetArrayFetchRows();

        /// @brief Set the number of rows to fetch for array fetching
        void SetArrayFetchRows(simba_uint16 in_arrayFetchRows);

    // Private =====================================================================================
    private:
        // The OCIContext.
        OCIContext m_context;

        // Number of rows to fetch at a time from Oracle database when array fetching.
        simba_uint16 m_ociArrayFetchRows;
    };
}
}

#endif
