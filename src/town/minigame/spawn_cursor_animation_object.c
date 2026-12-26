#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/object_links.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "town/minigame.h"
#include "town/scene.h"
#include "town/minigame/state.h"





/* Creates and initializes an object, then sets the caller and global flags. */
#include "town/minigame/object_setup.h"

void spawn_cursor_animation_object(TownObjectRecord *caller_data, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    FixedInteractionEffectBody *transform;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *render_state;
    const u8 *interaction_script;
    u32 color;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        register_node(object, draw_linked_lit_meshes);
        color = COLOR_NEUTRAL;

        object->update_callback = advance_interaction_state_animating_cursor;
        render_state = object->sprite;
        render_state->scale_x = ONE;
        render_state->scale_y = ONE;
        render_state->offset_x = 0x1000;
        render_state->color.word = color;
        transform = NODE_BODY(object);
        render_state->angle_z = 0;
        render_state->source = 0x4A;
        position = object->position;
        position->x.v = WORLD_UNITS(0x2C0);
        position->y.v = WORLD_UNITS(0x230);
        interaction_script = cursor_animation_interaction_script_pointer[0];
        position->z.v = WORLD_UNITS(-64);
        transform->interaction_script = interaction_script;
        init_scene_node_mode_1(&transform->scene, position, cursor_animation_object_bounds);
    }
    NODE_MARK_REMOVE(caller_data);
}
