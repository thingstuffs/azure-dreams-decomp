#include "town/map/object_callback.h"
#include "town/map.h"

/* Invoke the object's callback with the node's position and sprite records. */
void run_map_object_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    TownMapUpdate update = body->update;
    update(body, position, sprite);
}
