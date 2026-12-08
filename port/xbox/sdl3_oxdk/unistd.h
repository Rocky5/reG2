/* Minimal <unistd.h> shim for RXDK-SDL3 under MS XDK (libcmt.lib). */
#ifndef _OXDK_UNISTD_H
#define _OXDK_UNISTD_H

#include <stdlib.h>
#include <stdio.h>
#include <io.h>
#include <sys/stat.h>

#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef long ssize_t;
#endif

#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif

#endif
