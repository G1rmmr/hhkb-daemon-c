#ifndef CONFIG_H_INCLUDED
#define CONFIG_H_INCLUDED

#include <stdbool.h>

#include "Rule.h"

/* Falls back to ruleSetDefaults and returns false when the file is
   absent or unreadable. Malformed rules are dropped individually. */
bool configLoad(const char *path, RuleSet *out);
bool configWriteDefaults(const char *path);

#endif
