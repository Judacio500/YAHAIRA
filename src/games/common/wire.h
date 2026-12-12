#ifndef GAMES_WIRE_H
#define GAMES_WIRE_H

#include "api/core/yah_types.h"
#include "api/core/yah_hash.h"
#include <stdbool.h>

static inline int number(YAH_DICT *dict, const char *key)
{
    return yahDictInteger(dict, yahHashString(key), 0);
}

static inline const float *vector(YAH_DICT *dict, const char *key)
{
    return yahDictGetVec4(dict, yahHashString(key));
}

static inline bool putInt(YAH_DICT *dict, const char *key, int value)
{
    return yahDictSetInt(dict, yahHashString(key), value) == 0;
}

static inline bool putVec(YAH_DICT *dict, const char *key, float x, float y, float z, float w)
{
    const float values[] = {x, y, z, w};
    return yahDictSetVec4(dict, yahHashString(key), values) == 0;
}

#endif
