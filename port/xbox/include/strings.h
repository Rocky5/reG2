/* Minimal <strings.h> shim for MS XDK. */
#ifndef _OXDK_STRINGS_H
#define _OXDK_STRINGS_H
#include <string.h>
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#endif
