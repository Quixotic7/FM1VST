/* SPDX-License-Identifier: GPL-3.0-only */
/* strings.h on Windows (the tests' strcasecmp / strncasecmp): the C runtime's _stricmp / _strnicmp */
#pragma once
#include <string.h>
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
