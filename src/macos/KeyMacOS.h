#ifndef KEY_MACOS_H_INCLUDED
#define KEY_MACOS_H_INCLUDED

#include "Key.h"

Key keyFromVirtualKey(unsigned short virtualKey);
unsigned short virtualKeyFromKey(Key key);

#endif
