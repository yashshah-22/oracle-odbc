// ==========================================================================================================================
///  @file Simba_ntstatus.h
///
///  Include for ntstatus.h removes warnings on some platforms.
///
///  Copyright (C) 2018-2024 Simba Technologies Incorporated.
// ==========================================================================================================================
#ifndef _SIMBA_SUPPORT_SIMBA_NTSTATUS_H_
#define _SIMBA_SUPPORT_SIMBA_NTSTATUS_H_

SIMBA_DISABLE_MSVC_WARNING_BEGIN(4005); // suppress macro redefinition warnings. MACROs are redefined in winnt.h
#include <ntstatus.h>
SIMBA_DISABLE_MSVC_WARNING_END(); // 4005

#endif
