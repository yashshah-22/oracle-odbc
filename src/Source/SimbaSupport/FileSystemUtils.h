// ==========================================================================================================================
///  @file FileSystemUtils.h
///
///  FileSystem utilities, assorted.
///
///  Copyright (C) 2014-2022 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_FILESYSTEMUTILS_H_
#define _SIMBA_SUPPORT_FILESYSTEMUTILS_H_

#include "Simba.h"

#include <vector>

namespace Simba
{
namespace Support
{
namespace FileSystemUtils
{
    /// @brief Get the path to this process' current working directory.
    simba_wstring GetCurrentWorkingDirectory();

    /// @brief Returns a platform file separator.
    ///
    /// GetFileSeparator should not be called to check whether a given char is a file separator
    /// because a platform may accept other file separators.
    ///
    /// @return A platform file separator, which is a string of length 1.
    const simba_wstring& GetFileSeparator() noexcept;

    /// @brief Returns whether the given character is a file separator character.
    ///
    /// @param in_ch    The character.
    /// @return Whether the character is a file separator character.
    bool IsFileSeparator(wchar_t in_ch) noexcept;

    /// @brief Removes the given file.
    ///
    /// @param in_fileName  The file to remove.
    ///
    /// @return True if the file existed and was removed, false if the did not exist.
    bool RemoveFile(const simba_wstring& in_fileName);

    /// @brief Renames the given source file to the given destination file.
    ///
    /// @param in_source    The source file.
    /// @param in_dest      The destination file.
    void RenameFile(const simba_wstring& in_source, const simba_wstring& in_dest);

    /// @brief Splits the given filename into a prefix and an extension.
    ///
    /// The extension is either empty, or starts with a dot "." and contains no other dots.  If
    /// in_basename is not empty, then out_prefix is not empty; this means that a leading "." is
    /// always considered to belong to the prefix and not the extension.
    ///
    /// @brief in_basename  The basename, which is assumed to not contain any file separators, and
    ///                     does not alias any other parameter.
    /// @brief out_prefix   The prefix of the basename before the extension.
    /// @brief out_ext      The extension, which is either empty or starts with ".".
    void SplitFilenameExt(
        const simba_wstring& in_basename,
        simba_wstring& out_prefix,
        simba_wstring& out_ext);

    /// @brief Splits the given path into its dirname and basename components.
    ///
    /// The last path component (containing no file separators) is represented by out_basename, and
    /// the rest of the path is represented by out_dirname.
    ///
    /// @param in_filePath  The filepath to split.  Must not alias any other parameter.
    /// @param out_dirname  The dirname component, which may be empty.  Ends with a file separator
    ///                     if and only if in_filePath ends with a file separator.
    /// @param out_basename The basename component, which does not contain any file separators, and
    ///                     may be empty.
    void SplitPath(
        const simba_wstring& in_filePath,
        simba_wstring& out_dirname,
        simba_wstring& out_basename);

    /// @brief Get the directory portion of the given path.
    ///
    /// @param in_filePath  The path in question.
    /// 
    /// @return The directory portion of the given path, which may be empty.  Ends with a file separator
    ///         if and only if in_filePath ends with a file separator.
    inline simba_wstring GetDirectoryFromPath(const simba_wstring& in_filePath)
    {
        simba_wstring result, unused;
        SplitPath(in_filePath, result, unused);

        return result;
    }

    /// @brief Get the file portion of the given path.
    ///
    /// @param in_filePath  The path in question.
    /// 
    /// @return The the file portion of the given path, which does not contain any file separators, and
    ///         may be empty.
    inline simba_wstring GetFileNameFromPath(const simba_wstring& in_filePath)
    {
        simba_wstring unused, result;
        SplitPath(in_filePath, unused, result);

        return result;
    }

    /// @brief Creates the directory for the given path.
    /// 
    /// @param in_path      The path including the directory.
    /// 
    /// @exception ProductException if neither the directory is created nor the directory already
    /// exists.
    /// 
    /// @return true if the directory is created by this call, false if the directory exists already.
    bool CreateDirectory(const simba_wstring& in_path);
    
    /// @brief Creates the directory for the given file path if the directory doesn't exist.
    /// 
    /// It will only create the final directory in the path. The directory won't be created if one
    /// or more intermediate directories do not exist.
    /// 
    /// @param in_filePath      The file path including the directory and the file name.
    /// 
    /// @exception ProductException if neither the directory is created nor the directory already
    /// exists.
    void CreateFileDirectory(const simba_wstring& in_filePath);

    /// @brief Gets the names of all subdirectories directly under the given directory.
    ///
    /// @param in_root              The root directory from which to start the search. May be relative or absolute.
    ///                             (Empty string to start from the current working directory)
    /// @param out_subdirectories   Where to put found subdirectories.
    ///
    /// @return Whether in_root exists and is a directory.
    bool GetSubdirectories(const simba_wstring& in_root, std::vector<simba_wstring>& out_subdirectories);

    /// @brief Joins multiple path parts into a single path.
    ///        Checks for and removes trailing separators from the end of parts because
    ///        some platforms don't like duplicate separators.
    ///
    /// @param in_first Start of container's iterator of simba_wstring path parts
    ///
    /// @param in_end   End of container's iterator of simba_wstring path parts
    /// 
    /// @return Combined path
    template <typename Iter>
    simba_wstring JoinPaths(
        Iter in_first,
        Iter in_end)
    {
        if (in_first == in_end)
        {
            return simba_wstring();
        }

        const simba_wstring sep(GetFileSeparator());
        const simba_int32 sepLen(sep.GetLength());

        simba_wstring result(simba_wstring::Empty());
        bool first = true;
        for (; in_first != in_end; ++in_first)
        {
            if (const simba_int32 strLen = in_first->GetLength())
            {
                if (!first)
                {
                    result += sep;
                }

                if (in_first->FindLast(sep) == strLen-sepLen)
                {
                    result += in_first->Substr(0, strLen-sepLen);
                }
                else
                {
                    result += *in_first;
                }

                first = false;
            }
        }

        return result;
    }
}
}
}

#endif
