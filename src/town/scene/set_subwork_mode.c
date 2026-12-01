#include "common.h"
#include "town/scene.h"
#include "shared/town_pointees.h"

typedef struct { u8 pad[0x40]; TownProgressState *subwork; } Work;
extern Work *town_scene_root;
void set_subwork_mode_3(void) { town_scene_root->subwork->eventCursor.counter = 3; }
