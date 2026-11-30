#include "common.h"
#include "town.h"
#include "town/scene/primary_price_data.h"

typedef struct { u8 pad[0x2D5C]; u32 value; } Counter;
typedef struct { u8 pad[0x38]; Counter *counter; } Work;
extern Work *town_scene_root;
#include "town/scene/record_queries.h"

s32 test_town_counter_threshold(void) { return town_scene_root->counter->value >= town_primary_price; }
