#pragma once
#include "control.h"
static const Zone defaults[] = {
#if __has_include("zones.local.h")
#include "zones.local.h"
#else
#include "zones.example.h"
#endif
};
static_assert(sizeof(defaults) / sizeof(defaults[0]) == 5, "Expected five zones");
