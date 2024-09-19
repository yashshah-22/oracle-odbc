// ==========================================================================================================================
///  @file Rebrandable.h
///
///  Declaration of the rebrandable defines.
///
///  Copyright (C) 2013-2021 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _REBRANDABLE_H_
#define _REBRANDABLE_H_

#include "Simba.h"

// Use a "magic" value to mark the start of the marker to ensure the rebrander finds the correct 
// string. Magic value is bytes 0x09 0x33 0x08
#define REBRAND_MAGIC "\x09\x33\x08"
#define REBRAND_MAGIC_LEN 3

#define REBRAND_MARK_START_VALUE "_MRKSTART"
#define REBRAND_MARK_START_LEN 9
#define REBRAND_MARK_END_VALUE "_MRKEND"
#define REBRAND_MARK_END_LEN 7

// Use a null terminator and then 99 bytes of padding to ensure space for different length strings
#define REBRAND_PADDING \
    "\0" "012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678"
#define REBRAND_PADDING_LEN 100

// name is a variable name (not in a string)
#define REBRAND_START_MARK \
    REBRAND_MAGIC REBRAND_MARK_START_VALUE

// name is a variable name (not in a string)
#define REBRAND_END_MARK(name) \
    REBRAND_MAGIC #name REBRAND_MARK_END_VALUE

// name is a string representation of the variable name
// marker_buffer is a buffer large enough to contain the built marker (64 bytes)
// out_len is an int to be assigned the total rebranded length
// The purpose of this is to build the exact rebrand marks as they are stored in the binaries for 
// the rebrander to search them.
#define BUILD_REBRAND_MARK(name, marker_buffer, marker_buffer_len, out_len, MARK_VALUE, MARK_LEN) \
{ \
    char* tmp(marker_buffer); \
    size_t tmpLen = marker_buffer_len; \
    simba_memcpy(tmp, tmpLen, REBRAND_MAGIC, REBRAND_MAGIC_LEN); \
    tmp += REBRAND_MAGIC_LEN; \
    tmpLen -= REBRAND_MAGIC_LEN; \
    const size_t nameLen(strlen(name)); \
    simba_memcpy(tmp, tmpLen, name, nameLen); \
    tmp += nameLen; \
    tmpLen -= nameLen; \
    simba_memcpy(tmp, tmpLen, MARK_VALUE, MARK_LEN); \
    out_len = REBRAND_MAGIC_LEN + nameLen + MARK_LEN; \
}

#define BUILD_REBRAND_START_MARK(marker_buffer, marker_buffer_len, out_len) \
    BUILD_REBRAND_MARK("", marker_buffer, marker_buffer_len, out_len, REBRAND_MARK_START_VALUE, REBRAND_MARK_START_LEN)
#define BUILD_REBRAND_END_MARK(name, marker_buffer, marker_buffer_len, out_len) \
    BUILD_REBRAND_MARK(name, marker_buffer, marker_buffer_len, out_len, REBRAND_MARK_END_VALUE, REBRAND_MARK_END_LEN)

// Used in a cpp file to define the instance of a rebrandable value.
// name: The desired variable name that code will use when referencing the branded value
// value: The initial value.
#define REBRANDABLE_VALUE_DEFN(name, value) \
    const char name##_rebrandable[] = REBRAND_START_MARK value REBRAND_PADDING REBRAND_END_MARK(name);

// Used in a header file to declare the extern reference to the rebrandable value and a simple 
// pointer to it for easy use name: The desired variable name that code will use when referencing 
// the branded value.
#define REBRANDABLE_VALUE_DECL(name) \
    extern const char name##_rebrandable[];\
    const char* const name(&name##_rebrandable[REBRAND_MAGIC_LEN + REBRAND_MARK_START_LEN]);

#endif

