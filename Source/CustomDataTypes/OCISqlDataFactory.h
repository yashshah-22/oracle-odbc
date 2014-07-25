// =================================================================================================
///  @file OCISqlDataFactory.h
///
///  Definition of the class OCISqlDataFactory
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISQLDATAFACTORY_H_
#define _SIMBA_ORACLEOCI_OCISQLDATAFACTORY_H_

#include "SqlDataFactory.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class derives from SqlDataFactory and provides custom implementations of SqlData
    /// objects for certain data types.
    class OCISqlDataFactory : public SqlDataFactory
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISqlDataFactory();

        /// @brief Destructor.
        virtual ~OCISqlDataFactory();

    // Protected ===================================================================================
    protected:
        /// @brief Creates a custom SqlData*.
        /// 
        /// This is a virtual protected function, that is meant to be over-ridden in the DSII
        /// subclass of this class.
        /// 
        /// This default implementation simply returns NULL.  Override the implementation if you
        /// wish to support custom SqlData*s.
        /// 
        /// If a custom data type maps to a standard SQL type, you can choose to not implement
        /// a custom SqlData for it, but rather return NULL.  This means SimbaEngine's SqlData
        /// for the standard SQL type, which your custom data type maps to, will be utilized.
        /// An example of this would be the data type CLOB, which maps to a SQL_LONGVARCHAR.
        /// 
        /// @param in_metadata      The metadata to use to create a SqlData. (NOT OWN)
        /// 
        /// @return The SqlData for the given SqlTypeMetadata; NULL if the given type is not
        ///         supported by the DSII. (OWN)
        virtual SqlData* CreateNewCustomSqlData(SqlTypeMetadata* in_metadata);
    };
}
}

#endif
