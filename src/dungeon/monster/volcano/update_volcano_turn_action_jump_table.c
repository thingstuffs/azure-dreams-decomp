#include "common.h"
#include "dungeon/monster/volcano.h"

/* The jump table of the switch in update_volcano_turn_action, listed on its own. This array is not in the
 * file that holds the switch; the real table comes from the switch itself. */
const void *const D_80170808[12]={
 ((u8 *)update_volcano_turn_action+0x444),
 ((u8 *)update_volcano_turn_action+0x444),
 ((u8 *)update_volcano_turn_action+0x444),
 ((u8 *)update_volcano_turn_action+0x470),
 ((u8 *)update_volcano_turn_action+0x3F0),
 ((u8 *)update_volcano_turn_action+0x3F0),
 ((u8 *)update_volcano_turn_action+0x3F0),
 ((u8 *)update_volcano_turn_action+0x33C),
 ((u8 *)update_volcano_turn_action+0x374),
 ((u8 *)update_volcano_turn_action+0x470),
 ((u8 *)update_volcano_turn_action+0x470),
 ((u8 *)update_volcano_turn_action+0x434),
};
