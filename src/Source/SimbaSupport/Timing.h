// =================================================================================================
///  @file Timing.h
///
///  Definition of macros for timing instrumentation
///
///  Copyright (C) 2010 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_TIMING_H_
#define _SIMBA_SUPPORT_TIMING_H_

#include "Simba.h"

//Uncomment this to enable logging of timestamps
//#define SIMBA_TIMESTAMP_LOGGING_ENABLED

// To disable logging of timestamp by individual sections, change the defines
// used for the enabled parameter of the LOG_SCOPE_TIMESTAMPS macro.
// Current control files for enabling timestamps
// ODBC:
//  CInterface.cpp
//  ForwardOnlyCursor.h
// Client:
//  SimbaClient.h


#ifdef SIMBA_TIMESTAMP_LOGGING_ENABLED

#include <sys/timeb.h>

#if defined(WIN32) || defined(_WIN64)

#define timeb _timeb
#define ftime _ftime

#else

#define ctime_s(buf, len, tmstruct) ctime_r(tmstruct,buf)

#endif

class AutoTimestampLogger
{
public:
    AutoTimestampLogger(bool in_isEnabled, simba_char* in_scopeName) :
        m_hasLast(false),
        m_scopeName(in_scopeName),
        m_isEnabled(in_isEnabled)
    {
        LogTimestamp("Enter");
    };

    ~AutoTimestampLogger()
    {
        LogTimestamp("Exit");
    };

    void LogTimestamp(simba_char* in_enterexit)
    {
        if (m_isEnabled)
        {
            struct timeb timebuffer;
            char timeline[26];
            ftime(&timebuffer);
            ctime_s(timeline, 26, &timebuffer.time);
            
            if (!m_hasLast)
            {
                simba_fprintf(
                    stderr, 
                    "TIMESTAMP: %.19s.%03hu\t%s - %s\n",
                    timeline, 
                    timebuffer.millitm, 
                    m_scopeName.c_str(),
                    in_enterexit);
            }
            else
            {
                simba_uint32 diffMsTotal = ((timebuffer.time - m_last.time) * 1000) 
                    + timebuffer.millitm - m_last.millitm;
                simba_uint32 diffSec = diffMsTotal / 1000;
                simba_uint32 diffMs = diffMsTotal % 1000;
                simba_fprintf(
                    stderr, 
                    "TIMESTAMP: %.19s.%03hu\t%s - %s (elapsed: %u.%03u)\n",
                    timeline, 
                    timebuffer.millitm, 
                    m_scopeName.c_str(),
                    in_enterexit,
                    diffSec,
                    diffMs);
            }

            m_hasLast = true;
            m_last = timebuffer;
        }
    };

private:
    bool m_hasLast;
    struct timeb m_last;
    simba_string m_scopeName;
    bool m_isEnabled;
};

#define LOG_SCOPE_TIMESTAMPS(enabled, scopemessage) AutoTimestampLogger __autoTSLogger(enabled, scopemessage);
#define LOG_TIMESTAMP(message) __autoTSLogger.LogTimestamp(message);

#else // timestamp logging disabled

#define LOG_SCOPE_TIMESTAMPS(enabled, scopemessage)    {}
#define LOG_TIMESTAMP(message)    {}

#endif

#endif
