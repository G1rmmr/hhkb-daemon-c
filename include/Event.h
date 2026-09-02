#ifndef EVENT_H_INCLUDED
#define EVENT_H_INCLUDED

#include <stdbool.h>
#include <stddef.h>

#include "Key.h"

#define MAX_SYNTH 8

typedef enum {
    VERDICT_PASS,
    VERDICT_SWALLOW
} Verdict;

typedef enum {
    SYNTH_DOWN,
    SYNTH_UP,
    SYNTH_TAP
} SynthKind;

typedef struct {
    Key Key;
    SynthKind Kind;
} Synth;

typedef struct {
    Key Key;
    bool IsDown;
    bool IsSelfInjected;
} KeyEvent;

typedef struct {
    Verdict Verdict;
    Synth Synths[MAX_SYNTH];
    size_t SynthCount;
} Decision;

#endif
