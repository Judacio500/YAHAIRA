#include "match.h"
#include <string.h>

bool publishState(SDK_RUNTIME *runtime, YAH_DICT *state)
{
    const YAH_VALUE value = yahValueFromDict(state);
    const bool ok = yahGameLoopQueueWorldValue(runtime->loop, yahHashString("match"), &value) == 0;
    yahFreeDict(state);
    return ok;
}

bool reportWinner(const SDK_RUNTIME *runtime, int winner)
{
    char eventId[37];
    memcpy(eventId, runtime->roomId, sizeof(eventId));
    /* One event of this kind per room. Its room-derived UUID differs from the room ID. */
    eventId[35] = eventId[35] == '0' ? '1' : '0';
    cJSON *data = cJSON_CreateObject();
    if (!data || !cJSON_AddNumberToObject(data, "winner_slot", winner)) {
        cJSON_Delete(data);
        return false;
    }
    return gameEmitEvent(runtime, eventId, "match_finished", data, true);
}

bool reportResult(const SDK_RUNTIME *runtime, const Player *roster, int count)
{
    cJSON *results = cJSON_CreateArray();
    if (!results) return false;
    for (int i = 0; i < count; i++) {
        if (!roster[i].connected) continue;
        cJSON *entry = cJSON_CreateObject();
        if (!entry || !cJSON_AddStringToObject(entry, "player_id", roster[i].id) ||
            !cJSON_AddNumberToObject(entry, "score", roster[i].score) ||
            !cJSON_AddItemToArray(results, entry)) {
            cJSON_Delete(entry);
            cJSON_Delete(results);
            return false;
        }
    }
    return gameEmitOver(runtime, results);
}
