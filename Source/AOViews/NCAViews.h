#ifndef _NCAVIEWS_NCAVIEWS_
#define _NCAVIEWS_NCAVIEWS_

#include "../SENPlugin/ServerQueryTranslation/ServerQueryTranslation.h"

#define LOG_NAMESPACE "Simba::NCAViews"

// Entry point function.
extern "C" const ::SENPluginErrorV1* SEN_PLUGIN_CALLBACK SIMBA_SERVER_QUERY_TRANSLATION_FACTORY_FUNCTION_SYMBOL(
    const ::SimbaServerQueryTranslationConfigV1* in_config,
    const ::SimbaServerQueryTranslationV1** out_createdPlugin);

#endif //_NCAVIEWS_NCAVIEWS_
