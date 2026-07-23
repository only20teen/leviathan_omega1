/*
 * LEVIATHAN — GLOBAL STATE DEFINITIONS (Linux build)
 *
 * leviathan.h declares g_state and g_crypto as extern. On Windows these are
 * defined in core/main.c. For the native build we define them here so the
 * link step succeeds without pulling in the Windows-only main.c.
 */
#ifndef _WIN32

#include "leviathan.h"

GlobalState g_state;
LVCrypto    g_crypto;

#endif /* _WIN32 */
