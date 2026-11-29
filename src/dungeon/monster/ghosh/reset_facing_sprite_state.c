#include "common.h"
#include "dungeon/monster/ghosh.h"

typedef struct { u8 pad[0x96]; s16 timer; u8 pad98[3]; u8 next; } Work;
/* Clears the next pointer and timer in the work data following ghosh_pulunpa_node. */
void reset_facing_sprite_state(void) { Work *work = NODE_BODY(ghosh_pulunpa_node); work->next = 0; work->timer = 0; }
