#ifndef DUNGEON_NATIVE_ABI_H
#define DUNGEON_NATIVE_ABI_H
#include "common.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite/directional_entries.h"
/* The overlays copy their eight-direction step tables whole, with unaligned word transfers. */
typedef SpriteDirectionSteps UnalignedDirectionSteps __attribute__((aligned(1)));
/* Links through *head and returns the allocated 0x20-byte node header.
 * Retail 8004491C: stores/compares a callback address key and returns 0 or 1.
 * Retail 800478B8: updates the supplied render entry in place; callers discard no value.
 * The registration key may carry a callback's address (project_sprite_chain).
 */
ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **head);
ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **head);
/* The original declared func_800BCB04 differently in different files: some used s32 and one used s16. Both
 * declarations are kept on purpose. */
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
/* Some callers pass one more argument, a context word that is ignored. */
s32 register_node(void *entry, s32 (*draw_callback)(), ...);
#include "engine/graphics/sprite_animation.h"
#include "dungeon/system.h"
#endif
