// =================================================================================================
///  @file AutoThreadEventHandler.h
///
///  Definition of the Class AutoThreadEventHandler
///
///  Copyright (C) 2010-2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_AUTOTHREADEVENTHANDLER_H_
#define _SIMBA_SUPPORT_AUTOTHREADEVENTHANDLER_H_

#include "Simba.h"

#include "EventHandler.h"

namespace Simba
{
namespace Support
{
    /// @brief It automatically handles EVENT_THREAD_START and EVENT_THREAD_FINISH events if there
    /// is an event handler available.
    ///
    /// It calls DsiContextDriverSingleton::GetDsiContextDriver()->GetEventHandler() to obtain
    /// the thread event handler.
    class AutoThreadEventHandler
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// Making a DsiContextDriverSingleton::GetDsiContextDriver()->GetEventHandler() call to 
        /// get the event handler. 
        /// 
        /// Automatically calls m_threadEventHandler with EVENT_THREAD_START if it is not NULL.
        AutoThreadEventHandler();

        /// @brief Destructor.
        ///
        /// Automatically calls m_threadEventHandler with EVENT_THREAD_FINISH if it is not NULL.
        ~AutoThreadEventHandler();

    // Private =====================================================================================
    private:
        /// @brief The thread event handler.
        Simba::Support::EventHandler m_threadEventHandler;
    };
}
}

#endif
