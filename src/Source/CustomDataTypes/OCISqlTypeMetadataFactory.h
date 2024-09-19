// =================================================================================================
///  @file OCISqlTypeMetadataFactory.h
///
///  Definition of the class OCISqlTypeMetadataFactory.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_TRSQLTYPEMETADATAFACTORY_H_
#define _SIMBA_ORACLEOCI_TRSQLTYPEMETADATAFACTORY_H_

#include "OracleOCI.h"
#include "SqlTypeMetadataFactory.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class derives from SqlTypeMetadataFactory and overrides
    /// MakeNewCustomSqlTypeMetadata and SetCustomTypeDefaults to handle the custom Oracle data
    /// types.
    class OCISqlTypeMetadataFactory : public SqlTypeMetadataFactory
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISqlTypeMetadataFactory();

        /// @brief Destructor.
        virtual ~OCISqlTypeMetadataFactory();

    // Protected ===================================================================================
    protected:
        /// @brief Creates a new custom SqlTypeMetadata*.
        /// 
        /// This virtual protected function is meant to be over-ridden by the DSII subclass of this
        /// class, if custom SqlTypeMetadata*s are to be supported.
        ///
        /// NOTE: in_sqlType does not necessarily have to be a user-defined SQL type.  It could be
        /// a SQL type (e.g. SQL_CHAR) for which the DSII wants to override the SqlTypeMetadata.
        /// 
        /// NOTE: All user-defined SQL types _MUST_ be handled by this function.
        /// 
        /// @param in_sqlType           The SQL type - could be user-defined.
        /// @param in_isUnsigned        Indicates whether the type is unsigned. True if it is
        ///                             unsigned; false if it is signed. False by default.
        /// @param in_bufferOwnership   The TDWBufferOwnership of the buffer.  Defaults to 
        ///                             TDW_BUFFER_OWNED.
        /// 
        /// @return The newly created custom SqlTypeMetadata*, or NULL if the type is not supported.
        virtual SqlTypeMetadata* CreateNewCustomSqlTypeMetadata(
            simba_int16 in_sqlType,
            bool in_isUnsigned = false,
            TDWBufferOwnership in_bufferOwnership = TDW_BUFFER_OWNED);

        /// @brief Sets default values for the given SQL type on the given SqlTypeMetadata.
        /// 
        /// This virtual protected function is meant to be over-ridden by the DSII subclass of this
        /// class, if custom SqlTypeMetadata*s are to be supported.
        /// 
        /// NOTE: in_sqlType does not necessarily have to be a user-defined SQL type.  It could be
        /// a SQL type (e.g. SQL_CHAR) for which the DSII wants to override the SqlTypeMetadata
        /// default values.
        /// 
        /// NOTE: All user-defined SQL types _MUST_ be handled by this function.
        /// 
        /// @param in_sqlType           The SQL type.
        /// @param io_typeMetadata      The SqlTypeMetadata for which to set defaults.
        /// 
        /// @return True if this function will set default values for the given type; false if it
        ///         will not.  This default implementation will always return 'false'.
        virtual bool SetCustomTypeDefaults(
            simba_int16 in_sqlType,
            SqlTypeMetadata& io_typeMetadata);

    // Private =====================================================================================
    private:
        /// @brief Sets up a new custom SqlTypeMetadata*.
        /// 
        /// @param io_typeMetadata      The new custom SqlTypeMetadata* to be set up.
        /// @param in_sqlType           The SQL type - could be user-defined.
        /// @param in_bufferOwnership   The TDWBufferOwnership of the buffer.
        void SetupCustomMetadata(
            SqlTypeMetadata& io_typeMetadata,
            simba_int16 in_sqlType,
            TDWBufferOwnership in_bufferOwnership);
    };
}
}

#endif
