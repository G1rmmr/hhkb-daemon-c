#ifndef KEY_WIN32_H_INCLUDED
#define KEY_WIN32_H_INCLUDED

#include <windows.h>

#include "Key.h"

Key keyFromVirtualKey(DWORD virtualKey);
UINT virtualKeyFromKey(Key key);
bool virtualKeyIsExtended(UINT virtualKey);

#endif
