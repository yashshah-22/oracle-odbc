// =================================================================================================
///  @file SharedFileLogger.h
///
///  Definition of the class SharedFileLogger.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_DSI_SHAREDLOGGER_H_
#define _SIMBA_DSI_SHAREDLOGGER_H_

#include "DSILogger.h"

#include "FileHandler.h"
#include "SharedPtr.h"

namespace Simba 
{
namespace DSI
{
    /// @brief A logger class that shares its backing text file with other SharedFileLogger
    ///        instances.
    class SharedFileLogger : public DSILogger
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_fileName          The file name for the log.
        /// @param in_loggerId          The ID for the log.
        /// @param in_fieldSeparator    The field separator string.
        SharedFileLogger(
            const simba_wstring& in_fileName,
            const simba_string& in_loggerId,
            const simba_string& in_fieldSeparator = " ");

        /// @brief Constructor.
        ///
        /// @param in_fileName          The file name for the log.
        /// @param in_loggerId          The ID for the log.
        /// @param in_logLevel          The log level.
        /// @param in_namespace         The log namespace.
        /// @param in_fieldSeparator    The field separator string.
        SharedFileLogger(
            const simba_wstring& in_fileName,
            const simba_string& in_loggerId,
            LogLevel in_logLevel,
            const simba_string& in_namespace,
            const simba_string& in_fieldSeparator = " ");

        /// @brief Constructor.
        ///
        /// @param in_logger            The SharedFileLogger to share with.
        /// @param in_loggerId          The ID for the log.
        SharedFileLogger(
            const SharedFileLogger& in_logger,
            const simba_string& in_loggerId);

        /// @brief Constructor.
        ///
        /// @param in_logger            The SharedFileLogger to share with.
        /// @param in_loggerId          The ID for the log.
        /// @param in_logLevel          The log level.
        /// @param in_namespace         The log namespace.
        SharedFileLogger(
            const SharedFileLogger& in_logger,
            const simba_string& in_loggerId,
            LogLevel in_logLevel,
            const simba_string& in_namespace);

        /// @brief Destructor.
        virtual ~SharedFileLogger();

        /// @brief Get the Logger ID this object was constructed with.
        ///
        /// @return The Logger ID this object was constructed with.
        const simba_string& GetLoggerID() const
        {
            return m_loggerId;
        }

    // Protected ===================================================================================
    protected:
        /// @brief Formats and writes the given log message.
        ///
        /// @param in_logLevel          The log level to include in the log line.
        /// @param in_namespace         The namespace of the function attempting to log. (NOT OWN)
        /// @param in_className         The name of the class to log. (NOT OWN)
        /// @param in_functionName      The name of the function to log. (NOT OWN)
        /// @param in_messageFormat     The format of the message. (NOT OWN)
        /// @param in_varArgs           The variable argument list for the message.
        virtual void LogLine(
            LogLevel in_logLevel,
            const simba_char* in_namespace,
            const simba_char* in_className,
            const simba_char* in_functionName,
            const simba_char* in_messageFormat,
            va_list& in_varArgs);

    // Private =====================================================================================
    private:
        /// @brief Deleted constructor.
        SharedFileLogger(const SharedFileLogger&); /* = delete; */

        /// @brief Deleted assignment operator.
        SharedFileLogger& operator=(const SharedFileLogger&); /* = delete; */

        /// @brief Creates the format string for the log message.
        ///
        /// @param in_logLevel          The log level to include in the log message.
        /// @param in_namespace         The namespace of the function attempting to log. (NOT OWN)
        /// @param in_className         The name of the class to log. (NOT OWN)
        /// @param in_functionName      The name of the function to log. (NOT OWN)
        /// @param in_messageFormat     The format of the message to log. (NOT OWN)
        /// @param out_logLine          The format string for the log message.
        void CreateFormatString(
            LogLevel in_level,
            const simba_char* in_namespace,
            const simba_char* in_className,
            const simba_char* in_functionName,
            const simba_char* in_messageFormat,
            simba_string& out_logLine);

        // The identifier for the log.
        const simba_string m_loggerId;

        // The field separator string.
        const simba_string m_fieldSeparator;

        // The (shared) file handler.
        const SharedPtr<FileHandler> m_handler;
    };
}
}

#endif
