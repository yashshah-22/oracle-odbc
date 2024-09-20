// ==========================================================================================================================
///  @file AttributeTypeCheck.h
///
///  Definition of the helper AttributeTypeCheck.
///
///  Copyright (C) 2012-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_DSI_ATTRIBUTETYPECHECK_H_
#define _SIMBA_DSI_ATTRIBUTETYPECHECK_H_

#include "Simba.h"

#include "AttributeData.h"
#include "DSIConnProperties.h"
#include "DSIException.h"
#include "DSIStmtProperties.h"
#include "NumberConverter.h"

namespace Simba
{
namespace DSI
{
    namespace Impl
    {
        template <typename KeyT>
        simba_wstring GetPropKeyName(KeyT in_key)
        {
            return NumberConverter::ConvertToWString(static_cast<simba_int32>(in_key));
        }

        inline simba_wstring GetPropKeyName(DSIConnPropertyKey in_key)
        {
            return DSIConnProperties::GetPropertyName(in_key);
        }

        inline simba_wstring GetPropKeyName(DSIStmtPropertyKey in_key)
        {
            return DSIStmtProperties::GetPropertyName(in_key);
        }

        // TODO Add implementation for Driver & Environment properties (and perhaps some mechanism to ask DSII about
        //      custom property names)
    }

    /// @brief Helper function to check that the specified attribute matches the expected type
    /// for the set key.
    ///
    /// @param in_key           The key to set the value for.
    /// @param in_value         The value for the key. (NOT OWN)
    /// @param in_propertyMap   The map that contains the existing values.
    ///
    /// @exception DSIException if the type does not match the expected type.
    template <typename KeyT, typename MapT>
    inline void CheckAttributeType(KeyT in_key, AttributeData* in_value, const MapT& in_propertyMap)
    {
        typename MapT::const_iterator itr = in_propertyMap.find(in_key);
        if (in_propertyMap.end() != itr)
        {
            // The value was found, check that the type is what is expected. The check works by assuming
            // that the set values are already correct.
            if (itr->second->GetType() != in_value->GetType())
            {
                // The type is not what is expected.
                DSITHROWGEN3(
                    L"IncorrectPropertyAttributeType",
                    Impl::GetPropKeyName(in_key),
                    NumberConverter::ConvertToWString(static_cast<simba_int32>(itr->second->GetType())),
                    NumberConverter::ConvertToWString(static_cast<simba_int32>(in_value->GetType())));
            }
        }
    }
}
}

#endif
