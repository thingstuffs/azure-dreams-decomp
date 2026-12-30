#ifndef TOWN_MENU_OBJECT_H
#define TOWN_MENU_OBJECT_H
/* Prototypes of the functions defined in src/town/menu/object/. */

#include "common.h"
#include "town/menu/object_setup.h"
#include "shared/dungeon_effect_views.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "shared/vector.h"

struct DoorProjectionChild;
struct SpriteFrameState;
struct TownObject;
struct DoorDisplayBody;
struct ObjectPosition;
struct LitMeshSprite;
struct TownObjectRecord;

typedef void (*DoorDisplayCallback)(struct DoorDisplayBody *, struct ObjectPosition *, struct LitMeshSprite *);

/* The door creates this child and stores its own body, position and spawn entry, and the number of the part.
 * The initializer replaces callback with the rotation update for this part. */
typedef struct DoorDisplayBody {
    DoorDisplayCallback callback;
    u8 pad_04[0xC];
    struct TownObjectRecord *owner;
    struct ObjectPosition *origin;
    u8 pad_18[8];
    s16 part_index;
    u8 pad_22[0x1E];
    TownSpawnEntry *spawn_entry; /* shared with the owner */
} DoorDisplayBody;

/* mesh_parts.c */
struct ObjectNodeHeader *create_door_display_object(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry,
                                                    ObjectPosition *origin, s32 part_index, DoorDisplayCallback update,
                                                    DoorDisplayCallback initialize);
s32 create_display_object_series(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry, ObjectPosition *origin,
                                 s32 count);
void run_door_part_while_spawn_active(DoorDisplayBody *door, ObjectPosition *position, struct LitMeshSprite *mesh);
void init_mirrored_door_mesh_part(DoorDisplayBody *door, ObjectPosition *position, struct LitMeshSprite *mesh_sprite);
void turn_door_part_by_signed_owner_heading(DoorDisplayBody *door, ObjectPosition *unused_position,
                                            struct LitMeshSprite *mesh);
struct ObjectNodeHeader *create_default_display_object(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry,
                                                       ObjectPosition *origin, s32 part_index);

struct DoorTransitionEffect;

/* create_shaded_primitive_object.c */
ObjectNodeHeader *create_shaded_primitive_object(struct DoorTransitionEffect *parent, s32 index,
                                                 struct ObjectPosition *unused_origin);

/* bouncing_emote_sprites.c */
ObjectNodeHeader *create_emote_sprite_object(ObjectPosition *position, EmoteObjectCallback on_ground,
                                             SpriteSourceEntry *sprite_entries);
void load_emote_launch_velocity(struct TownObjectRecord *object, ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite);
void invoke_emote_object_callback(struct TownObjectRecord *object, ObjectPosition *position,
                                  struct SpriteFrameState *sprite);
void update_emote_motion(struct TownObjectRecord *object, ObjectPosition *position,
                         struct SpriteFrameState *unused_sprite);
void update_position_and_handle_ground_contact(struct TownObjectRecord *object, ObjectPosition *position,
                                               struct SpriteFrameState *sprite);

/* create_preset_sprite_object.c */
ObjectNodeHeader *create_preset_sprite_object(ObjectPosition *position);

/* create_timed_effect_object.c */
void create_timed_effect_object(struct TownObjectRecord *owner, ObjectPosition *position,
                                struct SpriteFrameState *source_sprite);

/* decrement_callback_object_timer.c */
void decrement_callback_object_timer(struct TownObjectRecord *self, ObjectPosition *unused_position);

/* retire_object_on_check_or_timeout.c */
void retire_object_on_check_or_timeout(struct TownObjectRecord *object, ObjectPosition *position);

/* initialize_effect_object.c */
void init_effect_object(struct TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *sprite);

/* initialize_door_transition_parts.c */
s32 create_door_transition_parts(struct DoorTransitionEffect *effect, struct ObjectPosition *origin, s32 item_count);

/* initialize_timed_scale_object.c */
void init_timed_scale_object(struct TownObjectRecord *object, ObjectPosition *position,
                             struct SpriteFrameState *sprite);

/* update_door_projection_sprite.c */
void update_door_projection_sprite(struct DoorProjectionChild *object, ObjectPosition *coords,
                                   struct SpriteFrameState *sprite);

/* fukidasi_set.c */

/* Speech bubble and fading ring creation. */
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

void fukidasi_set(s32 person_id, s32 part_index, s32 callback_index, s32 duration);
struct ObjectNodeHeader *create_fading_ring(ObjectPosition *origin);

#endif
