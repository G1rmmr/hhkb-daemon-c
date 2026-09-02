#ifndef INI_H_INCLUDED
#define INI_H_INCLUDED

#include <stdbool.h>
#include <stddef.h>

typedef void (*IniHandler)(void *user, size_t sectionIndex,
                           const char *section, const char *key,
                                  const char *value);

bool iniParseFile(const char *path, IniHandler handler, void *user);

#endif
