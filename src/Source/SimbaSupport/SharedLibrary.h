// ==========================================================================================================================
///  @file SharedLibrary.h
///
///  Definition of the SharedLibrary class
///
///  Copyright (C) 2020-2023 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_SHAREDLIBRARY_H_
#define _SIMBA_SUPPORT_SHAREDLIBRARY_H_

#include "Simba.h"

#include "ILogger.h"

#include <vector>
#include <type_traits>

namespace Simba
{
namespace Support
{
    /// @brief A class used to load shared libraries & resolve symbols from them.
    ///
    /// Note: Passing a NULL simba_wstring as a shared library path causes this class to pass NULL to 
    ///       dlopen()/GetModuleHandleExW() which causes the main process to be loaded.
    class SharedLibrary
    {
        SIMBA_SAFE_CLASS(SharedLibrary);
    // Public ===============================================================================================================
    public:
        /// @brief Used with SharedLibrary::SharedLibrary(const std::vector<simba_wstring>&, ILogger*) to allow the caller
        ///        to decide if the library which was loaded is acceptable (for example by resolving & calling a function
        ///        which returns the library version.)
        class Predicate
        {
            SIMBA_SAFE_CLASS(Predicate);
        public:
            Predicate() = default;

            virtual ~Predicate() = default;

            /// @brief Whether the library which was loaded is acceptable for the caller.
            virtual bool IsAcceptable(const SharedLibrary& in_currentlyLoaded) const
            {
                UNUSED(in_currentlyLoaded);
                return true;
            }
        };

        /// @brief Constructor.
        ///
        /// @param in_sharedLibraryPath     The path to the shared library to load.
        /// @param in_logger                An optional logger to log to. (NOT OWN)
        SharedLibrary(const simba_wstring& in_sharedLibraryPath, ILogger* in_logger = nullptr);

        /// @brief Constructor.
        ///
        /// @param in_sharedLibraryPaths    A (non-empty) list of paths to try an load.
        ///                                 The first path which works is used, an exception if none could be loaded.
        /// @param in_predicate             Allows the caller to reject a library, even if it was loaded, for example, if
        ///                                 it's not the correct version.
        /// @param in_logger                An optional logger to log to. (NOT OWN)
        SharedLibrary(
            const std::vector<simba_wstring>& in_sharedLibraryPaths,
            const Predicate& in_predicate = Predicate(),
            ILogger* in_logger = nullptr);

        /// @brief Destructor.
        ~SharedLibrary();

        /// @brief Resolve a symbol from this shared library.
        ///
        /// Note: Returned addresses are valid only until this object is destroyed.
        ///
        /// @param in_symbol        The symbol to resolve. Must not be NULL. (NOT OWN)
        /// @param in_throwOnError  Whether to throw an exception if there was an error resolving the symbol.
        ///
        /// @return the address of the resolved symbol,
        ///         or NULL if the symbol failed to be resolved, and in_throwOnError was false. (NOT OWN)
        /// @throw ErrorException if the symbol failed to be resolved, and in_throwOnError was true.
        void* GetSymbol(const char* in_symbol, bool in_throwOnError = true) const;

        /// @brief Resolve a symbol from the process.
        ///
        /// @param in_symbol        The symbol to resolve. Must not be NULL. (NOT OWN)
        /// @param in_throwOnError  Whether to throw an exception if there was an error resolving the symbol.
        /// @param in_logger        An optional logger to log to. (NOT OWN)
        ///
        /// @return the address of the resolved symbol,
        ///         or NULL if the symbol failed to be resolved, and in_throwOnError was false. (NOT OWN)
        /// @throw ErrorException if the symbol failed to be resolved, and in_throwOnError was true.
        static void* GetSymbolFromProcess(const char* in_symbol, bool in_throwOnError = true, ILogger* in_logger = nullptr);

        /// @brief Resolve a symbol from this shared library.
        ///
        /// Note: Returned addresses are valid only until this object is destroyed.
        ///
        /// @param in_symbol            The symbol to resolve. Must not be NULL. (NOT OWN)
        /// @param out_resolvedAddress  Will be set to the resolved address (or NULL if it could not be resolved)
        /// @param in_throwOnError      Whether to throw an exception if there was an error resolving the symbol.
        ///
        /// @return Whether the symbol was successfully resolved.
        /// @throw ErrorException if the symbol failed to be resolved, and in_throwOnError was true.
        template <typename SymbolT>
        bool GetSymbol(const char* in_symbol, SymbolT*& out_resolvedAddress, bool in_throwOnError = true) const
        {
            out_resolvedAddress = nullptr;
            out_resolvedAddress = (SymbolT*)GetSymbol(in_symbol, in_throwOnError);
            return !!out_resolvedAddress;
        }

        /// @brief Get the path that was used to load this library.
        const simba_wstring& GetPath() const
        {
            return m_sharedLibraryPath;
        }

        /// @brief Thin wrapper around a pointer, mostly to avoid C's function pointer type syntax.
        template <typename SymbolT>
        class Symbol
        {
            template <class F>
            struct return_type;

            template <class R, class... A>
            struct return_type<R(*)(A...)>
            {
                typedef R type;
            };

        // Public ===========================================================================================================
        public:
            Symbol() noexcept : m_address(nullptr)
            {
                // Do nothing.
            }

            Symbol(SymbolT* in_address) noexcept : m_address(in_address)
            {
                // Do nothing.
            }

            Symbol(const SharedLibrary& in_library, const char* in_symbol, bool in_throwOnError = true)
            {
                Assign(in_library, in_symbol, in_throwOnError);
            }

            SymbolT* Get() const noexcept
            {
                return m_address;
            }

            bool Assign(const SharedLibrary& in_sharedLibrary, const char* in_symbol, bool in_throwOnError = true)
            {
                return in_sharedLibrary.GetSymbol(in_symbol, m_address, in_throwOnError);
            }

            operator SymbolT*() const noexcept
            {
                return m_address;
            }

            explicit operator bool() const noexcept
            {
                return !!m_address;
            }

            template <typename T = Symbol>
            auto operator->() const noexcept ->
                typename std::enable_if<!std::is_function<T>::value, SymbolT*>::type
            {
                SIMBASSERT(m_address);
                return m_address;
            }

            template <typename T = Symbol>
            auto operator*() const noexcept ->
                typename std::enable_if<!std::is_function<T>::value, SymbolT&>::type
            {
                SIMBASSERT(m_address);
                return *m_address;
            }

            template <typename T = Symbol, typename... Args>
            auto operator()(Args&&... args) const ->
                typename std::enable_if<std::is_function<T>::value, typename return_type<T>::type>::type
            {
                SIMBASSERT(m_address);
                return (*m_address)(std::forward<Args>(args)...);
            }

        private:
            SymbolT* m_address;
        };

    // Protected ============================================================================================================
    protected:
        // Optional logger
        ILogger* m_logger; 

    // Private ==============================================================================================================
    private:
        // Path the shared libary was loaded from.
        simba_wstring m_sharedLibraryPath;

        // The shared library handle. (OWN)
        void* m_sharedLibraryHandle;
    };
}
}

#endif
