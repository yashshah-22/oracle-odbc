#include "NCAViews.h"

#include "../SENPlugin/Helpers.h"
#include "AutoVector.h"
#include "ILogger.h"
#include "Platform.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include "RowStore.h"
#include "simba_string.h"
#include "transview.h"
#include "TypedDataWrapperDefns.h"
#include "Variant.h"

#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <string>
#include <cstddef>
#include <cstring>
#include <functional>
#include <map>
#include <stdexcept>

#ifdef _MSC_VER

#undef BITNESS_SUFFIX
#ifdef _WIN64
#define BITNESS_SUFFIX "64"
#else
#define BITNESS_SUFFIX "32"
#endif

#undef DO_STRINGIFY
#define DO_STRINGIFY(macro) #macro

#undef STRINGIFY
#define STRINGIFY(macro) DO_STRINGIFY(macro)

#undef DECLARE_MANIFEST_DLL_DEPENDENCY
#define DECLARE_MANIFEST_DLL_DEPENDENCY(NameRoot, Version) "/manifestDependency:\"name='" NameRoot BITNESS_SUFFIX ".DllA' processorArchitecture='*' version='" Version "' type='win32' \""

#pragma comment(linker, DECLARE_MANIFEST_DLL_DEPENDENCY("OpenSSL", STRINGIFY(OPENSSL_DLL_VERSION)))
#pragma comment(linker, DECLARE_MANIFEST_DLL_DEPENDENCY("LibCurl", STRINGIFY(CURL_DLL_VERSION)))

#if 0 // Don't have manifest files for zlib yet.
#pragma comment(linker, DECLARE_MANIFEST_DLL_DEPENDENCY("ZLib", STRINGIFY(ZLIB_DLL_VERSION))
#endif

#undef DECLARE_MANIFEST_DLL_DEPENDENCY
#undef BITNESS_SUFFIX
#undef DO_STRINGIFY
#undef STRINGIFY

#endif

using namespace Simba;

#define LONG_NAME "Angles for Oracle"
#define KEY_PREFIX "AOServer"
#define PASS_KEY KEY_PREFIX "Pass"

namespace
{
    static const simba_string KeyPrefix(KEY_PREFIX);
    static const simba_wstring ViewTableTypeString(L"VIEW");

    enum ConnStringSettingRequired
    {
        SETTING_OPTIONAL,
        SETTING_REQUIRED
    };

    enum ConnStringSettingSensitivity
    {
        INSENSITIVE_SETTING,
        SENSITIVE_SETTING
    };

    static const struct ConnectionSettingDescriptor
    {
        ConnectionSettingDescriptor(
            ConnStringSettingRequired isRequired,
            ConnStringSettingSensitivity isSensitive,
            const char* key,
            const char* Label = NULL) :
                IsRequired(isRequired),
                IsSensitive(isSensitive),
                Key(key),
                Label(Label)
        {
            // Do nothing.
        }

        const SENPluginErrorV1* ReportMissing(
            ::SimbaServerQueryTranslationConnectionSettingCallback* in_callback,
            void* in_callbackContext,
            bool in_hasDefault = false) const
        {
            return (*in_callback)(
                in_callbackContext,
                Key,
                !in_hasDefault && (SETTING_REQUIRED == IsRequired),
                Label,
                NULL);
        }

        bool IsFoundIn(const char* const* in_connectionStringList) const
        {
            return !!FindAssociatedValueIn(in_connectionStringList);
        }

        const char* FindAssociatedValueIn(const char* const* in_connectionStringList) const
        {
            for (const char* const* keyIter = in_connectionStringList; *keyIter; keyIter += 2)
            {
                const char* const key(*keyIter);
                if (!simba_stricmp(key, Key))
                {
                    return keyIter[1];
                }
            }

            return NULL;
        }

        ConnStringSettingRequired IsRequired;
        ConnStringSettingSensitivity IsSensitive;
        const char* Key;
        const char* Label;

    } g_supportedConnectionSettings[] =
    {
#undef DEFINE_SETTING
#define DEFINE_SETTING(required, sensitive, key, description) ConnectionSettingDescriptor(SETTING_ ## required, sensitive ## _SETTING, (key), (description))
        DEFINE_SETTING(REQUIRED, INSENSITIVE, KEY_PREFIX "URL", LONG_NAME " rest server URL"),
        DEFINE_SETTING(REQUIRED, INSENSITIVE, KEY_PREFIX "User", LONG_NAME " user ID"),
        DEFINE_SETTING(REQUIRED, SENSITIVE, PASS_KEY, LONG_NAME " password"),
        DEFINE_SETTING(OPTIONAL, INSENSITIVE, KEY_PREFIX "Store", LONG_NAME " local cache directory"),
        DEFINE_SETTING(OPTIONAL, INSENSITIVE, KEY_PREFIX "Schema", LONG_NAME "virtual schema"),
        DEFINE_SETTING(OPTIONAL, INSENSITIVE, KEY_PREFIX "LifeSecs", LONG_NAME " local cache lifetime, in seconds (0 for no caching)")
#undef DEFINE_SETTING
    };

    static const size_t g_numSupportedCoonnectionSettings(
        sizeof(g_supportedConnectionSettings) / sizeof(g_supportedConnectionSettings[0]));

    const ConnectionSettingDescriptor* FindConnectionSetting(const char* in_name)
    {
        for (size_t i = 0; i < g_numSupportedCoonnectionSettings; ++i)
        {
            if (!simba_stricmp(in_name, g_supportedConnectionSettings[i].Key))
            {
                return &g_supportedConnectionSettings[i];
            }
        }

        return NULL;
    }

    static const ConnectionSettingDescriptor& g_passwordProp(*FindConnectionSetting(PASS_KEY));

    struct CObjectDeleter
    {
        template <typename T>
        static void Free(T* t)
        {
            if (t)
            {
                t->VTable->Free(t);
            }
        }
    };

    typedef AutoPtr<const ::SimbaServerCatalogFilterV1, CObjectDeleter> FilterPtr;
    typedef AutoVector<const ::SimbaServerCatalogFilterV1, CObjectDeleter> FilterVec;
    typedef AutoVector<const ::SENPluginCollatorV1, CObjectDeleter> ColVec;
    typedef AutoPtr< ::SENPluginRowSetV1, CObjectDeleter> RowSetPtr;

    bool Matches(const simba_wstring& in_toCheck, const ::SimbaServerCatalogFilterV1* in_filter)
    {
        if (!in_filter)
        {
            return true;
        }

        const char* stringData(in_toCheck.IsNull() ? NULL : (const char*)in_toCheck.GetConstBuffer());

        int ret;
        CHECK_SEN_PLUGIN_CALL(
            in_filter->VTable->IsMatch(
                in_filter,
                stringData,
                stringData ? in_toCheck.GetLengthInBytes() : SIMBAENGINE_PLUGIN_LENGTH_NULL,
                &ret));

        return !!ret;
    }

    std::vector<simba_wstring> ReverseAndConvertFromUTF8(const std::vector<std::string>& in_toConvert)
    {
        std::vector<simba_wstring> result;
        result.reserve(in_toConvert.size());

        std::vector<simba_string>::const_reverse_iterator it(in_toConvert.rbegin());
        const std::vector<simba_string>::const_reverse_iterator end(in_toConvert.rend());
        for (; it != end; ++it)
        {
            result.push_back(simba_wstring::CreateFromUTF8(*it));
        }

        return result;
    }

    class SchemaIterator
    {
        SIMBA_SAFE_CLASS(SchemaIterator);

    public:
        SchemaIterator(TRANSVIEW& in_transview, FilterPtr in_schemaFilter = FilterPtr()) :
            m_schemaFilter(in_schemaFilter),
            m_schemas(GetSchemas(in_transview))
        {
            // Do nothing.
        }

        bool Next(simba_wstring& out_schema)
        {
            while (!m_schemas.empty())
            {
                out_schema = SIMBA_MOVE(m_schemas.back());
                m_schemas.pop_back();

                // Do some early filtering to avoid extra calls to transview_views
                if (Matches(out_schema, m_schemaFilter.Get()))
                {
                    return true;
                }
            }

            return false;
        }

    private:
        // Get the schemas (in reverse order, so we can pop them off the vector)
        static std::vector<simba_wstring> GetSchemas(TRANSVIEW& in_transview)
        {
            std::vector<simba_string> utf8Schemas;
            if (const int error = transview_schemas(&in_transview, utf8Schemas))
            {
                SIMBATHROW(
                    std::runtime_error(
                        FormatString(
                            "transview_schemas(%p) failed: (%d) %s",
                            &in_transview,
                            error,
                            tvsname(error))));
            }

            return ReverseAndConvertFromUTF8(utf8Schemas);
        }

        const FilterPtr m_schemaFilter;
        std::vector<simba_wstring> m_schemas;
    };

    class ViewIterator
    {
        SIMBA_SAFE_CLASS(ViewIterator);

    public:
        ViewIterator(
            TRANSVIEW& in_transview,
            FilterPtr in_viewFilter = FilterPtr(),
            FilterPtr in_schemaFilter = FilterPtr()) :
                m_transview(in_transview),
                m_schemaIter(m_transview, in_schemaFilter),
                m_viewFilter(in_viewFilter)
        {
            // Do nothing.
        }

        bool Next(simba_wstring& out_schema, simba_wstring& out_view)
        {
            do
            {
                if (out_schema != m_currentSchema)
                {
                    out_schema = m_currentSchema;
                }

                while (!m_viewsInCurrentSchema.empty())
                {
                    out_view = SIMBA_MOVE(m_viewsInCurrentSchema.back());
                    m_viewsInCurrentSchema.pop_back();

                    // Do some early filtering to avoid extra calls to transview_query() & preparing them.
                    if (Matches(out_view, m_viewFilter.Get()))
                    {
                        return true;
                    }
                }
            } while (LoadNextSchema());

            return false;
        }

    private:
        bool LoadNextSchema()
        {
            if (!m_schemaIter.Next(m_currentSchema))
            {
                return false;
            }

            m_viewsInCurrentSchema = GetViews();
            return true;
        }

        std::vector<simba_wstring> GetViews()
        {
            const std::string utf8Schema(m_currentSchema.GetAsUTF8());
            const char* const schemaToPassIn(m_currentSchema.IsNull() ? NULL : utf8Schema.c_str());

            std::vector<simba_string> utf8Views;
            if (const int error = transview_views(&m_transview, schemaToPassIn, utf8Views))
            {
                SIMBATHROW(
                    std::runtime_error(
                        FormatString(
                            "transview_views(%p, \"%s\") failed: (%d) %s",
                            &m_transview,
                            schemaToPassIn,
                            error,
                            tvsname(error))));
            }

            return ReverseAndConvertFromUTF8(utf8Views);
        }

        TRANSVIEW& m_transview;
        SchemaIterator m_schemaIter;
        const FilterPtr m_viewFilter;
        simba_wstring m_currentSchema;
        std::vector<simba_wstring> m_viewsInCurrentSchema;
    };

    class RowComparator
    {
        SIMBA_SAFE_CLASS(RowComparator);

        class Row
        {
            SIMBA_SAFE_CLASS(Row);

        public:
            SIMBA_DEFAULT_CONSTRUCTOR(Row);
            SIMBA_DEFAULT_VIRTUAL_DESTRUCTOR(Row);

            virtual Simba::Val Get(uint16_t in_column) const = 0;
        };

        class RowFromRowStore : public Row
        {
        public:
            RowFromRowStore(const RowStore& in_store, uint in_row) : m_store(in_store), m_row(in_row)
            {
                // Do nothing.
            }

            Simba::Val Get(uint16_t in_column) const SIMBA_OVERRIDE
            {
                return m_store.Get(m_row, in_column);
            }

        private:
            const RowStore& m_store;
            uint m_row;
        };

        class RowFromFetchedBlock : public Row
        {
        public:
            RowFromFetchedBlock(
                const void* const* const* in_data,
                const int* const* in_lengths,
                uint in_row) :
                    m_data(in_data),
                    m_lengths(in_lengths),
                    m_row(in_row)
            {
                // Do nothing.
            }

            Simba::Val Get(uint16_t in_column) const SIMBA_OVERRIDE
            {
                return Simba::Val((byte*)m_data[in_column][m_row], m_lengths[in_column][m_row]);
            }

        private:
            const void* const* const* m_data;
            const int* const* m_lengths;
            uint m_row;
        };

    public:
        RowComparator(
            std::vector<simba_uint16> in_sortColumns,
            ColVec& in_collators,
            bool in_nullComesFirst) :
                m_sortColumns(SIMBA_MOVE(in_sortColumns)),
                m_nullComesFirst(in_nullComesFirst)
        {
            SIMBASSERT(m_sortColumns.size() == in_collators.size());
            m_collators.swap(in_collators);
        }

        const SENPluginErrorV1* Compare(
            const Simba::RowStore& in_rowStore,
            size_t in_firstRow,
            size_t in_secondRow,
            simba_int32& out_result) const
        {
            return Compare(
                RowFromRowStore(in_rowStore, static_cast<uint>(in_firstRow)),
                RowFromRowStore(in_rowStore, static_cast<uint>(in_secondRow)),
                out_result);
        }

        const SENPluginErrorV1* Compare(
            const void* const* const* in_firstRowDataMatrix,
            const int* const* in_firstLengthDataMatrix,
            size_t in_firstRow,
            const void* const* const* in_secondRowDataMatrix,
            const int* const* in_secondLengthDataMatrix,
            size_t in_secondRow,
            simba_int32& out_result) const
        {
            return Compare(
                RowFromFetchedBlock(in_firstRowDataMatrix, in_firstLengthDataMatrix, (uint)in_firstRow),
                RowFromFetchedBlock(in_secondRowDataMatrix, in_secondLengthDataMatrix, (uint)in_secondRow),
                out_result);
        }

        struct Functor
        {
            Functor(const RowComparator& in_comparator, const Simba::RowStore& in_rowStore) :
                m_comparator(&in_comparator),
                m_rowStore(&in_rowStore)
            {
                // Do nothing.
            }

            bool operator()(size_t in_firstRow, size_t in_secondRow) const
            {
                simba_int32 result;
                CHECK_SEN_PLUGIN_CALL(m_comparator->Compare(*m_rowStore, in_firstRow, in_secondRow, result));

                return result < 0;
            }

            const RowComparator* m_comparator;
            const Simba::RowStore* m_rowStore;
        };

        Functor Bind(const Simba::RowStore& in_rowStore) const
        {
            return Functor(*this, in_rowStore);
        }

    private:
        const SENPluginErrorV1* Compare(
            const Row& in_firstRow,
            const Row& in_secondRow,
            simba_int32& out_result) const
        {
            out_result = 0;

            for (size_t i = 0; i < m_sortColumns.size(); ++i)
            {
                const simba_uint16 column(m_sortColumns[i]);
                const Simba::Val firstValue(in_firstRow.Get(column));
                const Simba::Val secondValue(in_secondRow.Get(column));

                const bool firstIsNull(firstValue.leng < 0);
                const bool secondIsNull(secondValue.leng < 0);
                if (firstIsNull || secondIsNull)
                {
                    if (firstIsNull && secondIsNull)
                    {
                        continue;
                    }
                    else if (firstIsNull)
                    {
                        out_result = m_nullComesFirst;

                        break;
                    }
                    else // secondIsNull
                    {
                        out_result = !m_nullComesFirst;

                        break;
                    }
                }
                else
                {
                    int ret;
                    const SENPluginErrorV1* const error(m_collators[i]->VTable->Compare(
                        m_collators[i],
                        reinterpret_cast<char*>(firstValue.data),
                        firstValue.leng,
                        reinterpret_cast<char*>(secondValue.data),
                        secondValue.leng,
                        &ret));

                    if (error)
                    {
                        return error;
                    }
                    else if (ret)
                    {
                        out_result = ret;

                        break;
                    }
                }
            }

            // Success.
            return NULL;
        }

        const std::vector<simba_uint16> m_sortColumns;
        ColVec m_collators;
        const bool m_nullComesFirst;
    };

    class FilteredRowset : public ::SENPluginRowSetV1
    {
        SIMBA_SAFE_CLASS(FilteredRowset);

    public:
        FilteredRowset(FilterVec& in_filters, RowSetPtr in_toFilter) :
            m_wrapped(in_toFilter),
            m_vTable(CreateVTable(*m_wrapped)),
            m_numPreviouslyFetchedLeftToReturn(0),
            m_numPreviouslyReturned(0)
        {
            m_filters.swap(in_filters);
            m_ptrBuff.reserve(GetWrapped().VTable->NumColumns);
            m_lengthPtrBuff.reserve(m_ptrBuff.size());

            VTable = &m_vTable;
        }

    protected:
        ::SENPluginRowSetV1& GetWrapped()
        {
            return *m_wrapped;
        }

        uintptr_t DoFetch(uintptr_t in_numRows, const void* const* const*& out_dataPtrs, const int* const*& out_lengths)
        {
            // Skip past last returned chunk if needed.
            if (m_numPreviouslyReturned)
            {
                for (simba_uint16 column = 0; column < VTable->NumColumns; ++column)
                {
                    m_ptrBuff[column] += m_numPreviouslyReturned;
                    m_lengthPtrBuff[column] += m_numPreviouslyReturned;
                }

                m_numPreviouslyReturned = 0;
            }

            while (in_numRows)
            {
                if (m_numPreviouslyFetchedLeftToReturn)
                {
                    // Check if we need to filter out any of the next toReturn rows.
                    bool rowFilteredOut;
                    const uintptr_t toReturn(
                        ComputeChunkSize(simba_min(m_numPreviouslyFetchedLeftToReturn, in_numRows), rowFilteredOut));
                    const uintptr_t rowsProcessed(toReturn + rowFilteredOut);

                    m_numPreviouslyFetchedLeftToReturn -= rowsProcessed;

                    // Keep looping until we have something to return or we run out of rows.
                    if ((m_numPreviouslyReturned = toReturn))
                    {
                        out_dataPtrs = &m_ptrBuff[0];
                        out_lengths = &m_lengthPtrBuff[0];

                        return toReturn;
                    }
                }
                else
                {
                    const void* const* const* dataPtrs;
                    const int* const* lengths;
                    CHECK_SEN_PLUGIN_CALL(
                        GetWrapped().VTable->Fetch(
                            &GetWrapped(),
                            &in_numRows,
                            &dataPtrs,
                            &lengths));

                    if (in_numRows)
                    {
                        m_numPreviouslyFetchedLeftToReturn = in_numRows;
                        m_ptrBuff.assign(dataPtrs, dataPtrs + VTable->NumColumns);
                        m_lengthPtrBuff.assign(lengths, lengths + VTable->NumColumns);
                    }
                }
            }

            return 0;
        }

    private:
        uintptr_t ComputeChunkSize(uintptr_t in_toReturn, bool& out_rowFilteredOut) const
        {
            out_rowFilteredOut = false;

            for (uintptr_t i = 0; i < in_toReturn; ++i)
            {
                FilterVec::const_iterator it(m_filters.begin());
                const FilterVec::const_iterator end(m_filters.end());
                for (; it != end; ++it)
                {
                    if (const ::SimbaServerCatalogFilterV1* const filter = *it)
                    {
                        int ret;
                        CHECK_SEN_PLUGIN_CALL(
                            filter->VTable->IsMatch(
                                filter,
                                static_cast<const char*>(m_ptrBuff[filter->VTable->Column][i]),
                                m_lengthPtrBuff[filter->VTable->Column][i],
                                &ret));

                        if (!ret)
                        {
                            // Truncate the chunk.
                            out_rowFilteredOut = true;
                            return i;
                        }
                    }
                }
            }

            out_rowFilteredOut = false;
            return in_toReturn;
        }

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK Fetch(
            struct SENPluginRowSetV1* in_this,
            uintptr_t* io_numRows,
            const void* const* const** out_dataPtrs,
            const int* const** out_lengths)
        {
            try
            {
                *io_numRows = static_cast<FilteredRowset*>(in_this)->DoFetch(*io_numRows, *out_dataPtrs, *out_lengths);

                // Success.
                return NULL;
            }
            catch (...)
            {
                return PluginErrorConverter::ToErrorStruct();
            }
        }

        static void SEN_PLUGIN_CALLBACK Free(struct SENPluginRowSetV1* in_toFree)
        {
            SIMBASSERT(in_toFree && (&Free == in_toFree->VTable->Free));
            delete static_cast<FilteredRowset*>(in_toFree);
        }

        static ::SENPluginRowSetV1_VT CreateVTable(const ::SENPluginRowSetV1& in_wrapped)
        {
            const ::SENPluginRowSetV1_VT result =
            {
                SIMBAENGINE_PLUGIN_ROWSET_V1,
                in_wrapped.VTable->NumColumns,
                in_wrapped.VTable->Columns,
                &Fetch,
                &Free
            };

            return result;
        }

        const RowSetPtr m_wrapped;
        FilterVec m_filters;
        const ::SENPluginRowSetV1_VT m_vTable;

        std::vector<const void* const*> m_ptrBuff;
        std::vector<const int*> m_lengthPtrBuff;
        uintptr_t m_numPreviouslyFetchedLeftToReturn;
        uintptr_t m_numPreviouslyReturned;
    };

#undef MAX_ALIGNMENT
#define MAX_ALIGNMENT static_cast<int>(sizeof(double))

    class RowStoreRowSet : public ::SENPluginRowSetV1
    {
        SIMBA_SAFE_CLASS(RowStoreRowSet);

    public:
        class Initializer
        {
            SIMBA_SAFE_CLASS(Initializer);

        public:

            SIMBA_DEFAULT_CONSTRUCTOR(Initializer);
            SIMBA_DEFAULT_VIRTUAL_DESTRUCTOR(Initializer);

            virtual uint Initialize(RowStore& in_toInitialize) const = 0;

            static simba_wstring CreateFromPossiblyNullUTF8(const char* in_utf8OrNull)
            {
                return in_utf8OrNull ? simba_wstring::CreateFromUTF8(in_utf8OrNull) : simba_wstring();
            }

            template <typename T>
            static void StoreFixedLengthValue(
                const T& in_toStore,
                Simba::RowStore& in_toStoreIn,
                uint in_row,
                uint16_t in_column)
            {
                in_toStoreIn.Put((const byte*)&in_toStore, sizeof(in_toStore), in_column, in_row);
            }

            static void StoreNullValue(
                Simba::RowStore& in_toStoreIn,
                uint in_row,
                uint16_t in_column)
            {
                in_toStoreIn.Put(NULL, -1, in_column, in_row);
            }

            static void StoreUTF16Value(
                const simba_wstring& in_toStore,
                Simba::RowStore& in_toStoreIn,
                uint in_row,
                uint16_t in_column)
            {
                in_toStore.IsNull() ?
                    StoreNullValue(in_toStoreIn, in_row, in_column) :
                    in_toStoreIn.Put(in_toStore.GetConstBuffer(), in_toStore.GetLengthInBytes(), in_column, in_row);
            }

            static FilterPtr GetFilterForColumn(FilterVec& in_filters, int in_column)
            {
                FilterVec::iterator it(in_filters.begin());
                const FilterVec::iterator end(in_filters.end());
                for (; it != end; ++it)
                {
                    if ((*it) && (in_column == (*it)->VTable->Column))
                    {
                        return in_filters.ReleaseOwnership(it);
                    }
                }

                return FilterPtr();
            }
        };

        RowStoreRowSet(
            const SENPluginColumnMetadataV1* const* in_columns,
            uint16_t in_numColumns,
            const Initializer& in_initializer) :
                m_rowStore(in_numColumns, std::vector<char>(in_numColumns, MAX_ALIGNMENT)),
                m_numRows(in_initializer.Initialize(m_rowStore)),
                m_nextRowToReturn(0),
                m_vTable(CreateVTable(in_columns, in_numColumns))
        {
            m_dataPtrs.resize(in_numColumns);
            m_lengths.resize(in_numColumns);

            VTable = &m_vTable;
        }

        uint GetRowCount() const
        {
            return m_numRows;
        }

    protected:
        RowStore m_rowStore;

        virtual uint MapRow(uint in_toMap) const
        {
            return in_toMap;
        }

    private:
        uintptr_t DoFetch(
            uintptr_t in_numRows,
            const void* const* const*& out_dataPtrs,
            const int* const*& out_lengths)
        {
            if (m_nextRowToReturn >= m_numRows)
            {
                return 0;
            }

            const uint rowsReturned(static_cast<uint>(simba_min(in_numRows, (m_numRows - m_nextRowToReturn))));
            m_dataPtrBuff.resize(rowsReturned * VTable->NumColumns);
            m_lengthBuff.resize(rowsReturned * VTable->NumColumns);

            for (uint16_t column = 0; column < VTable->NumColumns; ++column)
            {
                const void** dataOut(&m_dataPtrBuff[column * rowsReturned]);
                m_dataPtrs[column] = dataOut;

                int* lengthOut(&m_lengthBuff[column * rowsReturned]);
                m_lengths[column] = lengthOut;

                for (uint row = 0; row < rowsReturned; ++row)
                {
                    const Simba::Val value(m_rowStore.Get(MapRow(m_nextRowToReturn + row), column));
                    *dataOut++ = value.data;
                    *lengthOut++ = value.leng;
                }
            }

            out_dataPtrs = &m_dataPtrs[0];
            out_lengths = &m_lengths[0];

            m_nextRowToReturn += rowsReturned;
            return rowsReturned;
        }

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK Fetch(
            struct ::SENPluginRowSetV1* in_this,
            uintptr_t* io_numRows,
            const void* const* const** out_dataPtrs,
            const int* const** out_lengths)
        {
            try
            {
                *io_numRows = static_cast<RowStoreRowSet*>(in_this)->DoFetch(*io_numRows, *out_dataPtrs, *out_lengths);

                // Success.
                return NULL;
            }
            catch (...)
            {
                return PluginErrorConverter::ToErrorStruct();
            }
        }

        static void SEN_PLUGIN_CALLBACK Free(struct ::SENPluginRowSetV1* in_toFree)
        {
            SIMBASSERT(in_toFree && (&Free == in_toFree->VTable->Free));
            delete static_cast<RowStoreRowSet*>(in_toFree);
        }

        static ::SENPluginRowSetV1_VT CreateVTable(
            const SENPluginColumnMetadataV1* const* in_columns,
            uint16_t in_numColumns)
        {
            const ::SENPluginRowSetV1_VT result =
            {
                SIMBAENGINE_PLUGIN_ROWSET_V1,
                in_numColumns,
                in_columns,
                &Fetch,
                &Free
            };

            return result;
        }

        const ::SENPluginRowSetV1_VT m_vTable;
        std::vector<const void*> m_dataPtrBuff;
        std::vector<const void* const*> m_dataPtrs;
        std::vector<int> m_lengthBuff;
        std::vector<const int*> m_lengths;

        const uint m_numRows;
        uint m_nextRowToReturn;
    };

    static const bool NullComesFirst(false); // False for ORACLE.

    class SortedRowset : public RowStoreRowSet
    {
        SIMBA_SAFE_CLASS(SortedRowset);

        class InitializerFromRowSet : public Initializer
        {
        public:
            InitializerFromRowSet(::SENPluginRowSetV1& in_toInitializeFrom) : m_toInitializeFrom(in_toInitializeFrom)
            {
                // Do nothing.
            }

            uint Initialize(RowStore& in_toInitialize) const SIMBA_OVERRIDE
            {
                uintptr_t rowsFetchedTotal(0);

                WHILE_TRUE
                {
                    const void* const* const* dataPtrs;
                    const int* const* lengths;
                    uintptr_t rowsFetched(999);
                    CHECK_SEN_PLUGIN_CALL(
                        m_toInitializeFrom.VTable->Fetch(&m_toInitializeFrom, &rowsFetched, &dataPtrs, &lengths));
                    SIMBASSERT(rowsFetched <= 999);

                    if (!rowsFetched)
                    {
                        break;
                    }

                    for (uint16_t column = 0; column < m_toInitializeFrom.VTable->NumColumns; ++column)
                    {
                        for (simba_uint32 row = 0; row < rowsFetched; ++row)
                        {
                            in_toInitialize.Put(
                                (const byte*)dataPtrs[column][row],
                                lengths[column][row],
                                column,
                                (uint)(rowsFetchedTotal + row));
                        }
                    }

                    rowsFetchedTotal += rowsFetched;
                };

                return (uint)rowsFetchedTotal;
            }

        private:
            ::SENPluginRowSetV1& m_toInitializeFrom;
        };

    public:
        SortedRowset(
            const std::vector<simba_uint16>& in_sortColumns,
            RowSetPtr in_toSort,
            ColVec& hiddenColVec = ColVec()) :
                RowStoreRowSet(in_toSort->VTable->Columns, in_toSort->VTable->NumColumns, InitializerFromRowSet(*in_toSort)),
                m_source(in_toSort),
                m_comparator(
                    in_sortColumns,
                    CreateCollators(in_sortColumns, *m_source, hiddenColVec),
                    NullComesFirst),
                m_rowIndices(Sort())
        {
            // Do nothing.
        }

        const RowComparator& GetComparator() const
        {
            return m_comparator;
        }

    protected:
        uint MapRow(uint in_toMap) const SIMBA_OVERRIDE
        {
            return static_cast<uint>(m_rowIndices[in_toMap]);
        }

    private:
        static ColVec& CreateCollators(
            const std::vector<simba_uint16>& in_sortColumns,
            const ::SENPluginRowSetV1& in_wrapped,
            ColVec& out_collators)
        {
            out_collators.reserve(in_sortColumns.size());

            std::vector<simba_uint16>::const_iterator it(in_sortColumns.begin());
            const std::vector<simba_uint16>::const_iterator end(in_sortColumns.end());
            for (; it != end; ++it)
            {
                const SENPluginColumnMetadataV1& column(*in_wrapped.VTable->Columns[*it]);
                const SENPluginSqlTypeParamsV1& typeFields(*column.VTable->Type->VTable->Fields);
                SIMBASSERT(typeFields.IsChar || typeFields.IsWideChar);

                ::SENPluginCollatorV1* created(NULL);
                CHECK_SEN_PLUGIN_CALL(column.VTable->CreateCollator(&column, &created));
                SIMBASSERT(created);

                out_collators.TakeOwnership(created);
            }

            return out_collators;
        }

        std::vector<size_t> Sort()
        {
            std::vector<size_t> result;
            result.reserve(GetRowCount());
            for (size_t i = 0; i < GetRowCount(); ++i) // Use iota() when we upgrade to C++11.
            {
                result.push_back(i);
            }

            // Use stable sort so we can avoid sorting on column index (otherwise we'd need to implement our own 'collator')
            std::stable_sort(result.begin(), result.end(), m_comparator.Bind(m_rowStore));

            return result;
        }

        const RowSetPtr m_source;
        const RowComparator m_comparator;
        const std::vector<size_t> m_rowIndices;
    };

    class MergedSortedRowsets : public ::SENPluginRowSetV1
    {
        SIMBA_SAFE_CLASS(MergedSortedRowsets);

    public:
        MergedSortedRowsets(
            int in_functionID,
            FilterVec& in_filters,
            const std::vector<simba_uint16>& in_sortColumns,
            RowSetPtr in_alreadySorted,
            RowSetPtr in_toFilterAndSortAndMergeIn) :
                m_alreadySorted(in_alreadySorted),
                m_vTable(CreateVTable(*m_alreadySorted)),
                m_toMergeIn(
                    in_sortColumns,
                    RowSetPtr(new FilteredRowset(in_filters, in_toFilterAndSortAndMergeIn))),
                m_alreadySortedChunk(m_vTable.NumColumns),
                m_toMergeInChunk(m_vTable.NumColumns)
        {
            VTable = &m_vTable;
        }

    private:
        class ReturnedChunk
        {
            SIMBA_SAFE_CLASS(ReturnedChunk);
        public:

            ReturnedChunk(simba_uint16 in_numColumns) : m_count(0), m_lastReturned(0)
            {
                // Do nothing.
            }

            bool Empty() const
            {
                return m_lastReturned == m_count;
            }

            uintptr_t Fetch(uintptr_t in_numRows, const void* const* const*& out_dataPtrs, const int* const*& out_lengths)
            {
                Advance(m_lastReturned);
                if ((m_lastReturned = simba_min(in_numRows, m_count)))
                {
                    Peek(out_dataPtrs, out_lengths);
                }

                return m_lastReturned;
            }

            bool FetchFromSource(::SENPluginRowSetV1& in_toFetchFrom, uintptr_t in_maxRowsToFetch)
            {
                SIMBASSERT(Empty());

                const void* const* const* dataPtrs;
                const int* const* lengths;
                CHECK_SEN_PLUGIN_CALL(in_toFetchFrom.VTable->Fetch(&in_toFetchFrom, &in_maxRowsToFetch, &dataPtrs, &lengths));

                m_count = in_maxRowsToFetch;
                m_lastReturned = 0;

                if (m_count)
                {
                    m_ptrBuff.assign(dataPtrs, dataPtrs + in_toFetchFrom.VTable->NumColumns);
                    m_lengthPtrBuff.assign(lengths, lengths + in_toFetchFrom.VTable->NumColumns);
                }

                return !!m_count;
            }

            void Peek(const void* const* const*& out_dataPtrs, const int* const*& out_lengths) const
            {
                SIMBASSERT(!!m_count);
                out_dataPtrs = &m_ptrBuff[0];
                out_lengths = &m_lengthPtrBuff[0];
            }

        private:
            void Advance(uintptr_t in_numRows)
            {
                SIMBASSERT(in_numRows <= m_count);

                if (in_numRows)
                {
                    for (simba_uint16 column = 0; column < m_ptrBuff.size(); ++column)
                    {
                        m_ptrBuff[column] += in_numRows;
                        m_lengthPtrBuff[column] += in_numRows;
                    }

                    m_count -= in_numRows;
                }
            }

            std::vector<const void* const*> m_ptrBuff;
            std::vector<const int*> m_lengthPtrBuff;
            uintptr_t m_count;
            uintptr_t m_lastReturned;
        };

        uintptr_t DoFetch(uintptr_t in_numRows, const void* const* const*& out_dataPtrs, const int* const*& out_lengths)
        {
            if (ReturnedChunk* const toReturnFrom = GetChunkToReturnFrom(in_numRows))
            {
                return toReturnFrom->Fetch(in_numRows, out_dataPtrs, out_lengths);
            }

            return 0;
        }

        ReturnedChunk* GetChunkToReturnFrom(uintptr_t& io_numRows)
        {
            if (!io_numRows)
            {
                return NULL;
            }

            ReturnedChunk& firstSource(FillAndGetChunk(ALREADY_SORTED_ROWSET, io_numRows));
            ReturnedChunk& secondSource(FillAndGetChunk(ROWSET_TO_MERGE_IN, io_numRows));

            if (firstSource.Empty() || secondSource.Empty())
            {
                if (firstSource.Empty() && secondSource.Empty())
                {
                    // Ran out of rows to return.
                    return NULL;
                }

                // Just return data from the only source which has it.
                return !firstSource.Empty() ? &firstSource : &secondSource;
            }

            // Both sources have at least one row to return, so we need to figure out which one to return first.
            const void* const* const* firstDataPtrs;
            const int* const* firstLengths;
            firstSource.Peek(firstDataPtrs, firstLengths);

            const void* const* const* secondDataPtrs;
            const int* const* secondLengths;
            secondSource.Peek(secondDataPtrs, secondLengths);

            simba_int32 result;
            CHECK_SEN_PLUGIN_CALL(
                m_toMergeIn.GetComparator().Compare(
                    firstDataPtrs,
                    firstLengths,
                    0,
                    secondDataPtrs,
                    secondLengths,
                    0,
                    result));

            // Just return one row at a time when merging, for simplicity (might be somewhat inefficient though).
            io_numRows = 1;
            return  (result < 0) ? &firstSource : &secondSource;
        }

        enum Source
        {
            ALREADY_SORTED_ROWSET,
            ROWSET_TO_MERGE_IN
        };

        ReturnedChunk& FillAndGetChunk(Source in_source, uintptr_t in_numRows)
        {
            ReturnedChunk& result((ALREADY_SORTED_ROWSET == in_source) ? m_alreadySortedChunk : m_toMergeInChunk);
            if (result.Empty())
            {
                ::SENPluginRowSetV1& toFetchFrom((ALREADY_SORTED_ROWSET == in_source) ? *m_alreadySorted : m_toMergeIn);
                result.FetchFromSource(toFetchFrom, in_numRows);
            }

            return result;
        }

        const RowSetPtr m_alreadySorted;
        const ::SENPluginRowSetV1_VT m_vTable;
        SortedRowset m_toMergeIn;
        ReturnedChunk m_alreadySortedChunk;
        ReturnedChunk m_toMergeInChunk;

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK Fetch(
            struct ::SENPluginRowSetV1* in_this,
            uintptr_t* io_numRows,
            const void* const* const** out_dataPtrs,
            const int* const** out_lengths)
        {
            try
            {
                *io_numRows = static_cast<MergedSortedRowsets*>(in_this)->DoFetch(*io_numRows, *out_dataPtrs, *out_lengths);

                // Success.
                return NULL;
            }
            catch (...)
            {
                return PluginErrorConverter::ToErrorStruct();
            }
        }

        static void SEN_PLUGIN_CALLBACK Free(struct ::SENPluginRowSetV1* in_toFree)
        {
            SIMBASSERT(in_toFree && (&Free == in_toFree->VTable->Free));
            delete static_cast<MergedSortedRowsets*>(in_toFree);
        }

        static ::SENPluginRowSetV1_VT CreateVTable(const ::SENPluginRowSetV1& in_toCopyMetadataFrom)
        {
            const ::SENPluginRowSetV1_VT result =
            {
                SIMBAENGINE_PLUGIN_ROWSET_V1,
                in_toCopyMetadataFrom.VTable->NumColumns,
                in_toCopyMetadataFrom.VTable->Columns,
                &Fetch,
                &Free
            };

            return result;
        }
    };

    class Plugin : public ::SimbaServerQueryTranslationV1
    {
        SIMBA_SAFE_CLASS(Plugin);

    public:
        Plugin(const ::SimbaServerQueryTranslationConfigV1& in_config) : 
            m_log(*in_config.Logger, in_config.Locale),
            m_defaultTransviewConfig(ParsePluginParams(in_config.PluginParams))
        {
            Platform::InitializePlatform(false);

            DEBUG_LOG_SWALLOW_EXCEPTIONS(
                m_log,
                "<ANONYMOUS NAMESPACE>",
                "Plugin",
                "Plugin",
                "Creating virtual view plugin instance %p with parameters PluginDirectory=\"%s\", PluginParams=\"%s\", Locale=\"%s\"",
                this,
                in_config.PluginDirectory,
                CensorPluginParams(in_config.PluginParams).c_str(),
                in_config.Locale);

            VTable = &s_vTable.VTable_V1;
        }

        ~Plugin()
        {
            DEBUG_LOG_SWALLOW_EXCEPTIONS(
                m_log,
                "<ANONYMOUS NAMESPACE>",
                "~Plugin",
                "~Plugin",
                "Destroying plugin instance %p",
                this);

            Platform::UninitializePlatform();
        }

    private:
        static std::string CensorPluginParams(const char* in_pluginParams)
        {
            if (!(in_pluginParams && *in_pluginParams))
            {
                return "<NULL>";
            }

            using namespace rapidjson;

            Document doc;
            doc.Parse(in_pluginParams);

            for (Value::ConstMemberIterator itr = doc.MemberBegin(); itr != doc.MemberEnd(); ++itr)
            {
                if (IsSensitiveConfigProp(itr->name.GetString()))
                {
                    doc[itr->name.GetString()].SetString("***", doc.GetAllocator());
                }
            }

            StringBuffer strbuf;
            strbuf.Clear();

            Writer<StringBuffer> writer(strbuf);
            doc.Accept(writer);

            return strbuf.GetString();
        }

        static bool IsSensitiveConfigProp(const char* in_name)
        {
            if (const ConnectionSettingDescriptor* const setting = FindConnectionSetting(in_name))
            {
                return setting->IsSensitive;
            }

            return false;
        }

        class Context : public ::SimbaServerQueryTranslationContextV1
        {
            SIMBA_SAFE_CLASS(Context);

        public:
            Context(
                const ::SimbaServerQueryTranslationContextConfigV1& in_config,
                const std::map<const ConnectionSettingDescriptor*, std::string>& in_defaultTransviewConfig) :
                    m_log(*in_config.Logger, in_config.Locale),
                    m_preparer(*in_config.Preparer),
                    m_transview(Create(in_config.ConnectionSettings, in_defaultTransviewConfig, m_log)),
                    m_isODBC2(
                        (SIMBASERVER_QUERY_TRANSLATION_API_ODBC == in_config.APIType) &&
                        (SQL_OV_ODBC2 == in_config.APIVersion))
            {
                DEBUG_LOG_SWALLOW_EXCEPTIONS(
                    m_log,
                    "<ANONYMOUS NAMESPACE>",
                    "Plugin::Context",
                    "Context",
                    "Created Context instance %p for APIType=%d & APIVersion=%d",
                    this,
                    in_config.APIType,
                    in_config.APIVersion);

                VTable = &s_vTable.VTable_V1;
            }

            ~Context()
            {
                DEBUG_LOG_SWALLOW_EXCEPTIONS(
                    m_log,
                    "<ANONYMOUS NAMESPACE>",
                    "Plugin::Context",
                    "~Context",
                    "Destroying Context instance %p",
                    this);

                transview_destroy(m_transview);
            }

        private:
            typedef RowSetPtr (Context::* FactoryMethodT)(
                FilterVec& /* in_filters */,
                RowSetPtr /* in_rawResult */);

            RowSetPtr DoTranslateCatalogFunctionResult(
                int in_functionID,
                const SimbaServerCatalogFilterV1* const* in_filters,
                size_t in_numFilters,
                RowSetPtr in_rawResult)
            {
                FilterVec filters;
                try
                {
                    filters.reserve(in_numFilters);
                }
                catch (...)
                {
                    for (size_t i = 0; i < in_numFilters; ++i)
                    {
                        in_filters[i]->VTable->Free(in_filters[i]);
                    }

                    SIMBARETHROW();
                }

                filters.assign(in_filters, in_filters + in_numFilters);

                return (this->*GetFactoryMethod(in_functionID))(filters, in_rawResult);
            }

            static FactoryMethodT GetFactoryMethod(int in_functionID)
            {
                switch (in_functionID)
                {
                    case SIMBASERVER_TABLES_METADATA: return &AddVirtualViews;
                    case SIMBASERVER_SCHEMAONLY_METADATA: return &AddVirtualViewSchemas;
                    case SIMBASERVER_COLUMNS_METADATA: return &AddVirtualViewColumns;
                    case SIMBASERVER_CATALOGSCHEMAONLY_METADATA: return &AddVirtualViewCatalogsAndSchemas;
                    default: return &AddNothing;
                }
            }

            RowSetPtr AddNothing(FilterVec& in_filters, RowSetPtr in_rawResult)
            {
                // Not doing any translation, just return the input rowset directly.
                return in_rawResult;
            }

#define SQLTABLES_CATALOG_COLUMN 0
#define SQLTABLES_SCHEMA_COLUMN 1
#define SQLTABLES_TABLE_COLUMN 2
#define SQLTABLES_TABLETYTPE_COLUMN 3

            RowSetPtr FinishTablesBasedCatalogFunction(FilterVec& in_filters, RowSetPtr in_rawResult, RowSetPtr in_extraData)
            {
                std::vector<simba_uint16> sortColumns;
                sortColumns.push_back(SQLTABLES_CATALOG_COLUMN);
                sortColumns.push_back(SQLTABLES_SCHEMA_COLUMN);
                sortColumns.push_back(SQLTABLES_TABLE_COLUMN);
                sortColumns.push_back(SQLTABLES_TABLETYTPE_COLUMN);

                return RowSetPtr(
                    new MergedSortedRowsets(
                        SIMBASERVER_TABLES_METADATA,
                        in_filters,
                        sortColumns,
                        in_rawResult,
                        in_extraData));
            }

            static bool FailsCatalogFilter(FilterVec& in_filters)
            {
                return !Matches(
                    simba_wstring(),
                    RowStoreRowSet::Initializer::GetFilterForColumn(in_filters, SQLTABLES_CATALOG_COLUMN).Get());
            }

            RowSetPtr AddVirtualViews(FilterVec& in_filters, RowSetPtr in_rawResult)
            {
                if (FailsCatalogFilter(in_filters))
                {
                    // All rows returned from the plugin fail the catalog filter, so we can just return the raw result.
                    return in_rawResult;
                }

                struct Initializer : public RowStoreRowSet::Initializer
                {
                    Initializer(TRANSVIEW& in_tv, FilterVec& in_filters, uint16_t in_numColumns) :
                        m_iterator(
                            in_tv,
                            GetFilterForColumn(in_filters, SQLTABLES_TABLE_COLUMN),
                            GetFilterForColumn(in_filters, SQLTABLES_SCHEMA_COLUMN)),
                        m_numColumns(in_numColumns)
                    {
                        SIMBASSERT(m_numColumns > SQLTABLES_TABLE_COLUMN);
                    }

                    uint Initialize(RowStore& in_toInitialize) const SIMBA_OVERRIDE
                    {
                        uint rowsAdded(0);

                        simba_wstring schema, view;
                        while (m_iterator.Next(schema, view))
                        {
                            AddRow(in_toInitialize, rowsAdded++, m_numColumns, schema, view);
                        }

                        return rowsAdded;
                    }

                private:
                    static void AddRow(
                        RowStore& in_toInitialize,
                        uint in_row,
                        uint16_t in_numColumns,
                        const simba_wstring& in_schema,
                        const simba_wstring& in_view)
                    {
                        StoreNullValue(in_toInitialize, in_row, SQLTABLES_CATALOG_COLUMN);
                        StoreUTF16Value(in_schema, in_toInitialize, in_row, SQLTABLES_SCHEMA_COLUMN);
                        StoreUTF16Value(in_view, in_toInitialize, in_row, SQLTABLES_TABLE_COLUMN);
                        StoreUTF16Value(ViewTableTypeString, in_toInitialize, in_row, SQLTABLES_TABLETYTPE_COLUMN);

                        // Insert a NULL cell for all other columns.
                        for (uint16_t i = SQLTABLES_TABLETYTPE_COLUMN + 1; i < in_numColumns; ++i)
                        {
                            StoreNullValue(in_toInitialize, in_row, i);
                        }
                    }

                    mutable ViewIterator m_iterator;
                    const uint16_t m_numColumns;
                };

                return FinishTablesBasedCatalogFunction(
                    in_filters,
                    in_rawResult,
                    RowSetPtr(
                        new RowStoreRowSet(
                            in_rawResult->VTable->Columns,
                            in_rawResult->VTable->NumColumns,
                            Initializer(*m_transview, in_filters, in_rawResult->VTable->NumColumns))));
            }

            RowSetPtr AddVirtualViewCatalogsAndSchemas(FilterVec& in_filters, RowSetPtr in_rawResult)
            {
                if (FailsCatalogFilter(in_filters))
                {
                    // All rows returned from the plugin fail the catalog filter, so we can just return the raw result.
                    return in_rawResult;
                }

                struct Initializer : public RowStoreRowSet::Initializer
                {
                    Initializer(TRANSVIEW& in_tv, FilterVec& in_filters, uint16_t in_numColumns) :
                        m_iterator(
                            in_tv,
                            GetFilterForColumn(in_filters, SQLTABLES_SCHEMA_COLUMN)),
                        m_numColumns(in_numColumns)
                    {
                        SIMBASSERT(m_numColumns > SQLTABLES_TABLE_COLUMN);
                    }

                    uint Initialize(RowStore& in_toInitialize) const SIMBA_OVERRIDE
                    {
                        uint rowsAdded(0);

                        simba_wstring schema;
                        while (m_iterator.Next(schema))
                        {
                            AddRow(in_toInitialize, rowsAdded++, m_numColumns, schema);
                        }

                        return rowsAdded;
                    }

                private:
                    static void AddRow(
                        RowStore& in_toInitialize,
                        uint in_row,
                        uint16_t in_numColumns,
                        const simba_wstring& in_schema)
                    {
                        StoreNullValue(in_toInitialize, in_row, SQLTABLES_CATALOG_COLUMN);
                        StoreUTF16Value(in_schema, in_toInitialize, in_row, SQLTABLES_SCHEMA_COLUMN);

                        // Insert a NULL cell for all other columns.
                        for (uint16_t i = SQLTABLES_SCHEMA_COLUMN + 1; i < in_numColumns; ++i)
                        {
                            StoreNullValue(in_toInitialize, in_row, i);
                        }
                    }

                    mutable SchemaIterator m_iterator;
                    const uint16_t m_numColumns;
                };

                return FinishTablesBasedCatalogFunction(
                    in_filters,
                    in_rawResult,
                    RowSetPtr(
                        new RowStoreRowSet(
                            in_rawResult->VTable->Columns,
                            in_rawResult->VTable->NumColumns,
                            Initializer(*m_transview, in_filters, in_rawResult->VTable->NumColumns))));
            }

            RowSetPtr AddVirtualViewSchemas(FilterVec& in_filters, RowSetPtr in_rawResult)
            {
                return AddVirtualViewCatalogsAndSchemas(in_filters, in_rawResult); // I think the logic might be the same...
            }

            RowSetPtr AddVirtualViewColumns(FilterVec& in_filters, RowSetPtr in_rawResult)
            {
                if (FailsCatalogFilter(in_filters))
                {
                    // All rows returned from the plugin fail the catalog filter, so we can just return the raw result.
                    return in_rawResult;
                }

                struct Initializer : public RowStoreRowSet::Initializer
                {
                    Initializer(
                        TRANSVIEW& in_tv,
                        ::SimbaServerQueryPreparerV1& in_preparer,
                        FilterVec& in_filters,
                        uint16_t in_numColumns) :
                            m_transview(in_tv),
                            m_preparer(in_preparer),
                            m_iterator(
                                m_transview,
                                GetFilterForColumn(in_filters, SQLTABLES_TABLE_COLUMN),
                                GetFilterForColumn(in_filters, SQLTABLES_SCHEMA_COLUMN)),
                            m_numColumns(in_numColumns)
                    {
                        SIMBASSERT(m_numColumns > SQLTABLES_TABLE_COLUMN);
                    }

                    uint Initialize(RowStore& in_toInitialize) const SIMBA_OVERRIDE
                    {
                        uint rowsAdded(0);

                        simba_wstring schema, view;
                        while (m_iterator.Next(schema, view))
                        {
                            AddRowsForView(in_toInitialize, rowsAdded, m_numColumns, schema, view);
                        }

                        return rowsAdded;
                    }

                private:
                    void AddRowsForView(
                        RowStore& in_toInitialize,
                        uint& io_row,
                        uint16_t in_numColumnsInResult,
                        const simba_wstring& in_schema,
                        const simba_wstring& in_view) const
                    {
                        const RowSetPtr prepared(Prepare(in_schema, in_view));
                        for (uint16_t column = 0; column < prepared->VTable->NumColumns; ++column)
                        {
                            AddRowForColumn(
                                in_toInitialize,
                                io_row++,
                                in_numColumnsInResult,
                                in_schema,
                                in_view,
                                *prepared->VTable->Columns[column]);
                        }
                    }

#define SQLCOLUMNS_CATALOG_COLUMN 0
#define SQLCOLUMNS_SCHEMA_COLUMN 1
#define SQLCOLUMNS_TABLE_COLUMN 2
#define SQLCOLUMNS_COLUMNNAME_COLUMN 3
#define SQLCOLUMNS_DATATYPE_COLUMN 4
#define SQLCOLUMNS_TYPENAME_COLUMN 5
#define SQLCOLUMNS_COLUMNSIZE_COLUMN 6
#define SQLCOLUMNS_BUFFERLENGTH_COLUMN 7
#define SQLCOLUMNS_DECIMALDIGITS_COLUMN 8
#define SQLCOLUMNS_NUMPRECRADIX_COLUMN 9
#define SQLCOLUMNS_NULLABLE_COLUMN 10
#define SQLCOLUMNS_REMARKS_COLUMN 11 
#define SQLCOLUMNS_COLUMNDEF_COLUMN 12
#define SQLCOLUMNS_SQLDATATYPE_COLUMN 13
#define SQLCOLUMNS_SQLDATETIMESUB_COLUMN 14
#define SQLCOLUMNS_CHAROCTETLENGTH_COLUMN 15
#define SQLCOLUMNS_ORDINALPOSITION_COLUMN 16
#define SQLCOLUMNS_ISNULLABLE_COLUMN 17

                    void AddRowForColumn(
                        RowStore& in_toInitialize,
                        uint in_row,
                        uint16_t in_numColumnsInResult,
                        const simba_wstring& in_schema,
                        const simba_wstring& in_view,
                        const ::SENPluginColumnMetadataV1& in_column) const
                    {
                        for (uint16_t column = 0; column < in_numColumnsInResult; ++column)
                        {
#undef STORE_INTEGER
#undef STORE_NULL
#undef STORE_STRING

#define STORE_INTEGER(integer) StoreFixedLengthValue((integer), in_toInitialize, in_row, column)
#define STORE_NULL() StoreNullValue(in_toInitialize, in_row, column)
#define STORE_STRING(str) StoreUTF16Value((str), in_toInitialize, in_row, column)
                            switch (column)
                            {
                                case SQLCOLUMNS_SCHEMA_COLUMN: STORE_STRING(in_schema); break;
                                case SQLCOLUMNS_TABLE_COLUMN: STORE_STRING(in_view); break;
                                case SQLCOLUMNS_COLUMNNAME_COLUMN: STORE_STRING(CreateFromPossiblyNullUTF8(in_column.VTable->Name)); break;
                                case SQLCOLUMNS_DATATYPE_COLUMN: STORE_INTEGER(in_column.VTable->Type->VTable->Fields->SQLType); break;
                                case SQLCOLUMNS_TYPENAME_COLUMN: STORE_STRING(CreateFromPossiblyNullUTF8(in_column.VTable->Type->VTable->Fields->TypeName)); break;
                                case SQLCOLUMNS_COLUMNSIZE_COLUMN: case SQLCOLUMNS_BUFFERLENGTH_COLUMN: STORE_INTEGER(in_column.VTable->Type->VTable->Fields->ColumnSize); break;
                                case SQLCOLUMNS_DECIMALDIGITS_COLUMN: STORE_INTEGER(in_column.VTable->Type->VTable->Fields->Scale); break;

                                case SQLCOLUMNS_NUMPRECRADIX_COLUMN:
                                {
                                    switch (in_column.VTable->Type->VTable->Fields->NumPrecRadix)
                                    {
                                        case NUMPREC_BITS: STORE_INTEGER(static_cast<int16_t>(2)); break;
                                        case NUMPREC_EXACT: STORE_INTEGER(static_cast<int16_t>(10)); break;
                                        case NUMPREC_NOTAPPLICABLE: STORE_NULL(); break;
                                        default: SIMBA_ABORT_ON_INVALID_ENUM(in_column.VTable->Type->VTable->Fields->NumPrecRadix);
                                    }
                                    break;
                                }

                                case SQLCOLUMNS_NULLABLE_COLUMN: STORE_INTEGER(ConvertPluginNullabilityToODBCNullability(in_column)); break;
                                case SQLCOLUMNS_SQLDATATYPE_COLUMN: STORE_INTEGER(in_column.VTable->Type->VTable->Fields->VerboseType); break;
                                case SQLCOLUMNS_SQLDATETIMESUB_COLUMN: STORE_INTEGER(in_column.VTable->Type->VTable->Fields->IntervalCode); break;

                                case SQLCOLUMNS_CHAROCTETLENGTH_COLUMN:
                                {
                                    const ::SENPluginSqlTypeParamsV1& typeParams(*in_column.VTable->Type->VTable->Fields);
                                    if (typeParams.IsBinary || typeParams.IsChar || typeParams.IsWideChar)
                                    {
                                        STORE_INTEGER(ClampToInt32(in_column.VTable->Type->VTable->Fields->OctetLength));
                                    }
                                    else
                                    {
                                        STORE_NULL();
                                    }

                                    break;
                                }

                                case SQLCOLUMNS_ORDINALPOSITION_COLUMN: STORE_INTEGER(static_cast<int32_t>(column + 1)); break;
                                case SQLCOLUMNS_ISNULLABLE_COLUMN: STORE_STRING(simba_wstring::CreateFromUTF8(GetNullabilityString(in_column))); break;

                                default:
                                {
                                    // Insert a NULL cell for all other columns.
                                    STORE_NULL();
                                    break;
                                }
#undef STORE_INTEGER
#undef STORE_NULL
#undef STORE_STRING
                            }
                        }
                    }

                    static int16_t ConvertPluginNullabilityToODBCNullability(const ::SENPluginColumnMetadataV1& in_column)
                    {
                        switch (in_column.VTable->Nullability)
                        {
                            case SIMBAENGINE_PLUGIN_NULLABLE: return SQL_NULLABLE;
                            case SIMBAENGINE_PLUGIN_NO_NULLS: return SQL_NO_NULLS;
                            case SIMBAENGINE_PLUGIN_NULLABLE_UNKNOWN: return SQL_NULLABLE_UNKNOWN;
                            default: SIMBA_ABORT_ON_INVALID_ENUM(in_column.VTable->Nullability);
                        }
                    }

                    static int32_t ClampToInt32(intptr_t in_toClamp)
                    {
                        if (in_toClamp < SIMBA_INT32_MIN)
                        {
                            return SIMBA_INT32_MIN;
                        }
                        else if (in_toClamp > SIMBA_INT32_MAX)
                        {
                            return SIMBA_INT32_MAX;
                        }

                        return static_cast<int32_t>(in_toClamp);
                    }

                    const char* GetNullabilityString(const ::SENPluginColumnMetadataV1& in_column) const
                    {
                        switch (in_column.VTable->Nullability)
                        {
                            case SIMBAENGINE_PLUGIN_NULLABLE: return "YES";
                            case SIMBAENGINE_PLUGIN_NO_NULLS: return "NO";
                            case SIMBAENGINE_PLUGIN_NULLABLE_UNKNOWN: return "";
                            default: SIMBA_ABORT_ON_INVALID_ENUM(in_column.VTable->Nullability);
                        }
                    }

                    RowSetPtr Prepare(const simba_wstring& in_schema, const simba_wstring& in_view) const
                    {
                        ::SENPluginRowSetV1* result(NULL);
                        CHECK_SEN_PLUGIN_CALL(
                            m_preparer.VTable->Prepare(
                                &m_preparer,
                                GetSelectFromViewQuery(in_schema, in_view).c_str(),
                                &result));
                        SIMBASSERT(result);

                        return RowSetPtr(result);
                    }

                    simba_string GetSelectFromViewQuery(const simba_wstring& in_schema, const simba_wstring& in_view) const
                    {
                        const simba_string qualifiedView(
                            FormatString("%s.%s", in_schema.GetAsUTF8().c_str(), in_view.GetAsUTF8().c_str()));

                        std::string result;
                        if (const int error = transview_query(&m_transview, qualifiedView.c_str(), result))
                        {
                            SIMBATHROW(
                                std::runtime_error(
                                    FormatString(
                                        "transview_query(%p, \"%s\") failed: (%d) %s",
                                        &m_transview,
                                        qualifiedView.c_str(),
                                        error,
                                        tvsname(error))));
                        }

                        return result;
                    }

                    TRANSVIEW& m_transview;
                    ::SimbaServerQueryPreparerV1& m_preparer;
                    mutable ViewIterator m_iterator;
                    const uint16_t m_numColumns;
                };

                std::vector<simba_uint16> sortColumns;
                sortColumns.push_back(SQLCOLUMNS_CATALOG_COLUMN);
                sortColumns.push_back(SQLCOLUMNS_SCHEMA_COLUMN);
                sortColumns.push_back(SQLCOLUMNS_TABLE_COLUMN);
                // Not adding this, since we're doing a stable sort, the columns are already ordered by ordinal within a table,
                // and I don't want to implement a collator for SQL_INTEGER or w/e
                // sortColumns.push_back(SQLCOLUMNS_ORDINALPOSITION_COLUMN);

                return RowSetPtr(
                    new MergedSortedRowsets(
                        SIMBASERVER_COLUMNS_METADATA,
                        in_filters,
                        sortColumns,
                        in_rawResult,
                        RowSetPtr(
                            new RowStoreRowSet(
                                in_rawResult->VTable->Columns,
                                in_rawResult->VTable->NumColumns,
                                Initializer(*m_transview, m_preparer, in_filters, in_rawResult->VTable->NumColumns)))));
            }

            char* Translate(const std::string& in_toTranslate)
            {
                std::string resultStr;
                if (const int error = transview_subs(m_transview, in_toTranslate, resultStr))
                {
                    SIMBATHROW(
                        std::runtime_error(
                            FormatString(
                                "transview_subs(%p, \"%s\") failed: (%d) %s",
                                m_transview,
                                in_toTranslate.c_str(),
                                error,
                                tvsname(error))));
                }

                return strdup(resultStr.c_str());
            }

            PluginLoggerAdapter m_log;
            ::SimbaServerQueryPreparerV1& m_preparer;
            TRANSVIEW* const m_transview;
            const bool m_isODBC2;

            static simba_wstring CFilterToWString(const char* in_filter)
            {
                return in_filter ? simba_wstring::CreateFromUTF8(in_filter) : simba_wstring();
            }

            static void GetValueForTransviewOptionIfSpecified(
                const ConnectionSettingDescriptor& in_connSetting,
                const char* const* in_connectionSettings,
                const std::map<const ConnectionSettingDescriptor*, std::string>& in_defaultTransviewConfig,
                std::vector<simba_string>& out_transviewOptions)
            {
                const char* value(in_connSetting.FindAssociatedValueIn(in_connectionSettings));
                if (!value)
                {
                    const std::map<const ConnectionSettingDescriptor*, std::string>::const_iterator it(
                        in_defaultTransviewConfig.find(&in_connSetting));
                    if (in_defaultTransviewConfig.end() != it)
                    {
                        value = it->second.c_str();
                    }
                }

                if (value)
                {
                    SIMBASSERT(DoesStringBeginWithCI(in_connSetting.Key, strlen(in_connSetting.Key), KeyPrefix));
                    const char* const keyWithoutPrefix(in_connSetting.Key + KeyPrefix.size());
                    out_transviewOptions.push_back(FormatString("%s=%s", keyWithoutPrefix, value));
                }
            }

            static TRANSVIEW* Create(
                const char* const* in_connectionSettings,
                const std::map<const ConnectionSettingDescriptor*, std::string>& in_defaultTransviewConfig,
                ILogger& in_log)
            {
                std::vector<simba_string> options;
                options.reserve(g_numSupportedCoonnectionSettings);
                in_log.LogInfo("mischa", "NCAViews", "Create", "connsettings: %s", in_connectionSettings);
                ssize_t passwordIndex(-1);
                for (size_t i = 0; i < g_numSupportedCoonnectionSettings; ++i)
                {
                    GetValueForTransviewOptionIfSpecified(
                        g_supportedConnectionSettings[i],
                        in_connectionSettings,
                        in_defaultTransviewConfig,
                        options);

                    if (&g_passwordProp == &g_supportedConnectionSettings[i])
                    {
                        SIMBASSERT(passwordIndex < 0);
                        passwordIndex = options.size() - 1;
                    }
                }

                std::vector<const char*> cStrings(options.size() + 1);
                std::transform(options.begin(), options.end(), cStrings.begin(), std::mem_fun_ref(&std::string::c_str));
                for (int s = 0; cStrings[s] != NULL; s++)
                    if (s != passwordIndex)
                        in_log.LogInfo("mischa", "NCAViews", "Create", "cStrings[%d]: %s", s, cStrings[s]);
            
                TRANSVIEW* result;
                if (const int error = transview_create(&cStrings[0], &result))
                {
                    // Make sure to censor out the password from the returned error message.
                    if (passwordIndex >= 0)
                    {
                        cStrings[passwordIndex] = "Pass=***";
                    }

                    SIMBATHROW(
                        std::runtime_error(
                            FormatString(
                                "transview_create(%s) failed: (%d) %s",
                                formatCreateParams(&cStrings[0]).c_str(),
                                error,
                                tvsname(error))));
                }

                SIMBASSERT(result);
                return result;
            }

            static simba_string formatCreateParams(const char* const* in_params)
            {
                simba_string result("{");
                simba_string temp;
                for (size_t i = 0; in_params[i]; ++i)
                {
                    const char* str(in_params[i]);
                    if (strpbrk(str, "\"\\"))
                    {
                        Escape(str, temp);
                        str = temp.c_str();
                    }

                    result += FormatString(" \"%s\",", str);
                }

                result += " 0 }";

                return result;
            }

            static void Escape(const char* in_toEscape, simba_string& out_escaped)
            {
                out_escaped.clear();

                const size_t length(strlen(in_toEscape));
                out_escaped.reserve(length * 2);

                for (size_t j = 0; j < length; j++)
                {
                    switch (in_toEscape[j])
                    {
                        case '"':
                        case '\\':
                        {
                            out_escaped.push_back('\\');

                            // Intentional fall-through.
                        }

                        default:
                        {
                            out_escaped.push_back(in_toEscape[j]);
                        }
                    }
                }
            }

            static const ::SENPluginErrorV1* SEN_PLUGIN_CALLBACK TranslateCatalogFunctionResult(
                struct ::SimbaServerQueryTranslationContextV1* in_this,
                int in_functionID,
                const ::SimbaServerCatalogFilterV1* const* in_filters,
                size_t in_numFilters,
                ::SENPluginRowSetV1* in_rawResult,
                ::SENPluginRowSetV1** out_created)
            {
                *out_created = NULL;

                try
                {
                    *out_created = static_cast<Context*>(in_this)->DoTranslateCatalogFunctionResult(
                        in_functionID,
                        in_filters,
                        in_numFilters,
                        RowSetPtr(in_rawResult)).Detach();

                    // Success.
                    return NULL;
                }
                catch (...)
                {
                    return PluginErrorConverter::ToErrorStruct();
                }
            }

            static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK Translate(
                struct SimbaServerQueryTranslationContextV1* in_this,
                const char* in_toTranslate,
                const char** out_translated)
            {
                *out_translated = NULL;

                try
                {
                    if ((*out_translated = static_cast<Context*>(in_this)->Translate(in_toTranslate)))
                    {
                        // Success.
                        return NULL;
                    }

                    return PluginErrorConverter::CreateOutOfMemoryError();

                }
                catch (...)
                {
                    return PluginErrorConverter::ToErrorStruct();
                }
            }

            static void SEN_PLUGIN_CALLBACK Free(const struct SimbaServerQueryTranslationContextV1* in_this)
            {
                delete static_cast<const Context*>(in_this);
            }

            static void SEN_PLUGIN_CALLBACK FreeTranslatedQuery(
                const struct SimbaServerQueryTranslationContextV1*,
                const char* in_toFree)
            {
                free((void*)in_toFree);
            }

            static int SEN_PLUGIN_CALLBACK CatalogFunctionNeedsTranslation(
                struct ::SimbaServerQueryTranslationContextV1*,
                int in_functionID)
            {
                switch (in_functionID)
                {
                    case SIMBASERVER_TABLES_METADATA:
                    case SIMBASERVER_SCHEMAONLY_METADATA:
                    case SIMBASERVER_COLUMNS_METADATA:
                    case SIMBASERVER_CATALOGSCHEMAONLY_METADATA:
                    {
                        return true;
                    }

                    default:
                    {
                        return false;
                    }
                }
            }

            static SimbaServerQueryTranslationContextV2_VT CreateVTable()
            {
                const SimbaServerQueryTranslationContextV2_VT result =
                {
                    {
                        SIMBASERVER_QUERY_TRANSLATION_CONTEXT_V2,
                        &Free,
                        &FreeTranslatedQuery,
                        &Translate,
                        &TranslateCatalogFunctionResult
                    },
                    &CatalogFunctionNeedsTranslation
                };

                return result;
            }

            static const ::SimbaServerQueryTranslationContextV2_VT s_vTable;
        };

        static std::map<const ConnectionSettingDescriptor*, std::string> ParsePluginParams(const char* in_pluginParams)
        {
            std::map<const ConnectionSettingDescriptor*, std::string> result;
            if (in_pluginParams && *in_pluginParams)
            {
                using namespace rapidjson;

                Document doc;
                doc.Parse(in_pluginParams);
                if (!doc.IsObject())
                {
                    SIMBATHROW("Virtual view plugin parameters didn't denote a JSON object!");
                }

                for (Value::ConstMemberIterator itr = doc.MemberBegin(); itr != doc.MemberEnd(); ++itr)
                {
                    if (kStringType != itr->value.GetType())
                    {
                        static const char* kTypeNames[] = { "Null", "False", "True", "Object", "Array", "String", "Number" };
                        SIMBATHROW(
                            std::runtime_error(
                                FormatString(
                                    "Unexpected type (%s) provided for key \"%s\" in virtual plugin params.",
                                    kTypeNames[itr->value.GetType()],
                                    itr->name.GetString())));
                    }

                    const char* const key(itr->name.GetString());
                    const ConnectionSettingDescriptor* const setting(FindConnectionSetting(key));
                    if (!setting)
                    {
                        SIMBATHROW(
                            std::runtime_error(
                                FormatString("Unexpected key \"%s\" specified in virtual plugin params.", key)));
                    }
                    else if (!!result.count(setting))
                    {
                        SIMBATHROW(
                            std::runtime_error(
                                FormatString(
                                    "Key \"%s\" specified multiple times in virtual plugin params (Possibly with different cases).",
                                    key)));
                    }

                    result[setting].assign(itr->value.GetString(), itr->value.GetStringLength());
                }
            }

            return result;
        }

        PluginLoggerAdapter m_log;
        const std::map<const ConnectionSettingDescriptor*, std::string> m_defaultTransviewConfig;

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK CheckConnectionSettings(
            const struct SimbaServerQueryTranslationV1* in_this,
            const char* const* in_connectionSettings,
            SimbaServerQueryTranslationConnectionSettingCallback* in_callback,
            void* in_callbackContext)
        {
            assert(in_this && in_connectionSettings && in_callback);
            const std::map<const ConnectionSettingDescriptor*, std::string>& defaults(
                static_cast<const Plugin*>(in_this)->m_defaultTransviewConfig);

            for (size_t i = 0; i < g_numSupportedCoonnectionSettings; ++i)
            {
                const ConnectionSettingDescriptor& desc(g_supportedConnectionSettings[i]);
                if (!desc.IsFoundIn(in_connectionSettings))
                {
                    if (const SENPluginErrorV1* const error = desc.ReportMissing(in_callback, in_callbackContext, !!defaults.count(&desc)))
                    {
                        return error;
                    }
                }
            }

            return NULL;
        }

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK CreateContext(
            const struct SimbaServerQueryTranslationV1* in_this,
            const SimbaServerQueryTranslationContextConfigV1* in_config,
            SimbaServerQueryTranslationContextV1** out_created)
        {
            *out_created = NULL;

            try
            {
                *out_created = new Context(*in_config, static_cast<const Plugin*>(in_this)->m_defaultTransviewConfig);
            }
            catch (...)
            {
                return PluginErrorConverter::ToErrorStruct();
            }

            return NULL;
        }

        static void SEN_PLUGIN_CALLBACK Free(const struct SimbaServerQueryTranslationV1* in_this)
        {
            delete static_cast<const Plugin*>(in_this);
        }

        static const SENPluginErrorV1* SEN_PLUGIN_CALLBACK ClassifyConnectionStringKey(
            const struct SimbaServerQueryTranslationV1*,
            const char* in_connectionStringKey,
            int* out_result)
        {
            if (const ConnectionSettingDescriptor* desc = FindConnectionSetting(in_connectionStringKey))
            {
                *out_result = (SENSITIVE_SETTING == desc->IsSensitive) ?
                    SIMBASERVER_QUERY_TRANSLATION_KNOWN_SENSITIVE_CONNSTRING_PROP :
                    SIMBASERVER_QUERY_TRANSLATION_KNOWN_CONNSTRING_PROP;
            }
            else
            {
                *out_result = SIMBASERVER_QUERY_TRANSLATION_UNKNOWN_CONNSTRING_PROP;
            }

            return NULL;
        }

        static SimbaServerQueryTranslationV2_VT CreateVTable()
        {
            const SimbaServerQueryTranslationV2_VT result =
            {
                {
                    SIMBASERVER_QUERY_TRANSLATION_V2,
                    &CheckConnectionSettings,
                    &CreateContext,
                    &Free
                },

                &ClassifyConnectionStringKey
            };

            return result;
        }

        static const SimbaServerQueryTranslationV2_VT s_vTable;
    };

    const ::SimbaServerQueryTranslationV2_VT Plugin::s_vTable(Plugin::CreateVTable());
    const ::SimbaServerQueryTranslationContextV2_VT Plugin::Context::s_vTable(Plugin::Context::CreateVTable());
} // namespace

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" const ::SENPluginErrorV1* SEN_PLUGIN_CALLBACK SIMBA_SERVER_QUERY_TRANSLATION_FACTORY_FUNCTION_SYMBOL(
    const ::SimbaServerQueryTranslationConfigV1* in_config,
    const ::SimbaServerQueryTranslationV1** out_createdPlugin)
{
    assert(out_createdPlugin);
    *out_createdPlugin = NULL;

    assert(in_config);
    assert(in_config->Version >= SIMBASERVER_QUERY_TRANSLATION_CONFIG_V1);

    try
    {
        *out_createdPlugin = new Plugin(*in_config);
    }
    catch (...)
    {
        return PluginErrorConverter::ToErrorStruct();
    }

    // Success.
    return NULL;
}
