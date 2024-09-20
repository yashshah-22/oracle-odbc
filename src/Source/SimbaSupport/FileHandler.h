// ==========================================================================================================================
///  @file FileHandler.h
///
///  Definition of the class FileHandler.
///
///  Copyright (C) 2014-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_FILEHANDLER_H_
#define _SIMBA_SUPPORT_FILEHANDLER_H_

#include "AutoPtr.h"
#include "CriticalSection.h"
#include "FileOpenMode.h"
#include "ThreadSafeSharedObject.h"

namespace Simba
{
namespace Support
{
    template<typename T> class SharedPtr;
    class TextFile;
}
}

namespace Simba
{
namespace Support
{
    /// @brief Wrapper around a text file.
    class FileHandler : public ThreadSafeSharedObject
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_filePath      The full path of the file to write to.
        /// @param in_maxFileSize   The maximum size of a log file.
        /// @param in_maxFileCount  The maximum number of files to log to.
        ///
        /// @throw InvalidArgumentException If in_maxFileCount < 1.
        FileHandler(
            const simba_wstring& in_filePath,
            simba_size_t in_maxFileSize,
            simba_uint32 in_maxFileCount);

        /// @brief Destructor.
        ~FileHandler();

        /// @brief Returns whether the underlying text file is open and can be written to.  If
        ///        OpenFile() has not been attempted, then first attempts to call OpenFile().
        ///
        /// @return Whether the underlying text file is open and can be written to.
        bool CanWrite();

        /// @brief Sets the path of the file to write to.  If the text file cannot be opened,
        ///        then every subsequent call to IsOpen() will return false until a successful
        ///        invocation of SetFilepath.
        ///
        /// @param in_filePath      The full path of the file to write to.
        void SetFilepath(const simba_wstring& in_filePath);

        /// @brief Writes a formatted line to the file.  If log rotation is enabled (equivalently,
        ///        if maxFileSize != 0), then this call may change the value of IsOpen().
        ///
        /// @param in_format        The format string (NOT OWN).
        /// @param in_varArgs       The format parameters.
        /// @param in_throwOnError  Whether to throw if the file is not open.
        ///
        /// @throw ProductException If the text file is not open and in_throwOnError == true
        /// @return Whether the write succeeded.
        bool WriteFormattedLine(const simba_char* in_format, va_list& in_varArgs, bool in_throwOnError = true);

        /// @brief Converts a string to a valid file count.
        ///
        /// @param in_string    The given string.
        /// @param in_default   The default file count.
        /// @return The File count, or the default file count if the string is invalid.
        static simba_uint32 ConvertStringToMaxFileCount(
            const simba_string& in_string,
            simba_uint32 in_default);

        /// @brief Converts a string to a valid max file size.
        ///
        /// @param in_string    The string to convert.  A valid format is empty, or a non-negative
        ///                     number optionally followed by a suffix matching (\s*[GgMmKk][Bb]?)
        /// @param in_default   The default file size.
        /// @return The converted file size, or the default maximum if the string is invalid.
        static simba_size_t ConvertStringToMaxFileSize(
            const simba_string& in_string,
            simba_size_t in_default);

    // Private ==============================================================================================================
    private:
        /// @brief Deleted copy constructor.
        FileHandler(const FileHandler&); /* = delete; */;

        /// @brief Deleted assignment operator.
        FileHandler& operator=(const FileHandler&); /* = delete; */

        /// @brief Closes the file.
        void CloseFile();

        /// @brief Returns whether the text file is open.
        ///
        /// Since the text file is opened lazily, this method may not reflect whether the file can
        /// be written to (CanWrite() should be called instead.)
        ///
        /// @return Whether the text file is open.
        bool IsOpen();

        /// @brief Opens the file.
        ///
        /// @param in_mode          The file open mode.  Cannot be OPENMODE_READ_ONLY.
        /// @param in_throwOnError  Whether to throw if the file could not be open.
        ///
        /// @throw ProductException If the text file could not be opened.
        bool OpenFile(FileOpenMode in_mode = OPENMODE_APPEND, bool in_throwOnError = true);

        ///@brief Finds the maximum number in log filename
        ///
        ///@param in_pathPrefix             Filename with path without number and extension(Used for Windows Implementation)
        ///@param in_directoryPathName    Directory Path(Used for Unix Implementation)
        ///@return Returns the max number in a filename 
        simba_uint32 FindOldestExistingFile(const simba_wstring& in_pathPrefix, const simba_wstring& in_directoryPathName);

        /// @brief Initialize the file names and Performs log rotation.
        ///
        /// This method should be called from within m_criticalSection.
        void RotateLogFiles();

        // Whether OpenFile() has succeded for this FileHandler. OpenFile() will be called from
        // CanWrite or WriteFormattedLine when OpenFile() has not yet succeeded.
        bool m_openCalled;

        // The maximum file size for a log file.
        simba_size_t m_maxFileSize;

        // The number of files to log to.
        simba_uint32 m_maxFileCount;

        // The number of log files to rename
        simba_int64 m_numLogFilestoRename;

        // The critical section that protects access to the log.
        CriticalSection m_criticalSection;

        // The full path of the file to write to.
        simba_wstring m_filePath;

        // The text file.
        AutoPtr<TextFile> m_textFile;
    };
}
}

#endif
