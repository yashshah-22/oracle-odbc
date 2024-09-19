// =================================================================================================
///  @file IAutoCommitChangedListener.h
///
///  Definition of the Interface IAutoCommitChangedListener
///
///  Copyright (C) 2006-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_IAUTOCOMMITCHANGEDLISTENER_H_
#define _SIMBA_ORACLEOCI_IAUTOCOMMITCHANGEDLISTENER_H_

namespace Simba
{
namespace OracleOCI
{
    /// @brief An interface to allow the DSII to know if the SDK has changed whether auto-commit
    ///        is enabled.
    class IAutoCommitChangedListener
    {
    // Public ======================================================================================
    public:
        /// @brief Destructor.
        // [ORCL-850] : using keyword default to resolve Sonar code smell
        virtual ~IAutoCommitChangedListener() = default;

        /// @brief Notify the object that the auto-commit mode has been changed.
        ///
        /// @param in_isAutoCommitEnabled   True if the auto-commit mode is enabled. 
        ///                                 False otherwise.
        virtual void NotifyAutoCommitChanged(bool in_isAutoCommitEnabled) = 0;

    // Protected ===================================================================================
    protected:
        /// @brief Constructor.
        // [ORCL-850] : using keyword default to resolve Sonar code smell
        IAutoCommitChangedListener() = default;
    };
}
}

#endif
