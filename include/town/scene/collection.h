#ifndef TOWN_SCENE_COLLECTION_H
#define TOWN_SCENE_COLLECTION_H

#include "shared/sprite_frame_state.h"
#include "engine/text/glyph_body.h"
#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"
#include "town/player/record.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte_matrix.h"

struct ObjectNodeHeader;
struct SpriteFrameState;
extern struct ObjectNodeHeader *scene_object_factory_data;

/* The two score sprites follow the actor's position until their timer expires. */
typedef struct CollectionScoreFollower {
    u8 pad_00[2];
    u16 remaining;
    ObjectPosition *motion;
} CollectionScoreFollower;

void old_snowball_update_follower(CollectionScoreFollower *follower, ObjectPosition *position,
                                       struct SpriteFrameState *sprite);

/* Collection-round setup initializes the three velocity words. The betting scene
 * integrates them into the 16.16 positions before running its bounce callback. */
extern ObjectPosition town_motion_state;
/* The player record of the older build (0x801328E8), scene_object_payload_alias in the released one. Both round
 * controllers install its two callbacks, turn its facing and set it up again when the round ends. */
extern TownPlayerRecord devkit_player_record;
/* The reference tile object of the older build (0x80095AA0), third argument of its scene action record setup. */
extern struct SpriteFrameState devkit_reference_tile_object;

/* Interior Y coordinate imported independently at 0x80132AEC. */
extern volatile s32 collection_target_y;

/* TownCollectionSequence.state: the snowball game, seen from the player. */
enum SnowballState {
    SNOWBALL_BEGIN = 0,
    SNOWBALL_TWIRL = 1,        /* the player spins, flies to the start of the lane and lands */
    SNOWBALL_TWIRL_ACROSS = 2,
    SNOWBALL_TWIRL_LAND = 3,
    SNOWBALL_PICK_UP = 4,      /* a round begins: until the actor that is thrown has been lifted */
    SNOWBALL_STAND = 5,        /* three presses: where the player stands, */
    SNOWBALL_AIM = 6,          /* the direction, */
    SNOWBALL_CURVE = 7,        /* the curve */
    SNOWBALL_ROLL = 8,         /* targets that are touched count */
    SNOWBALL_ROLLED = 9,
    SNOWBALL_NEXT_ROUND = 10,  /* waits for TOWN_COLLECTION_THROW_DONE */
    SNOWBALL_END = 0xFF,       /* after the eighth round */
    SNOWBALL_REMOVE = 0x100
};

/* TownCollectionActor.state: the same from the actor that is thrown. */
enum SnowballActorState {
    SNOWBALL_ACTOR_PLACE = 0,
    SNOWBALL_ACTOR_WALK_DOWN = 1, /* comes beside the lane to the player */
    SNOWBALL_ACTOR_TURN = 2,
    SNOWBALL_ACTOR_WALK_ACROSS = 3,
    SNOWBALL_ACTOR_JUMP = 4,
    SNOWBALL_ACTOR_WAIT = 5,
    SNOWBALL_ACTOR_LIFTED = 6,
    SNOWBALL_ACTOR_CARRY_STAND = 7, /* carried during SNOWBALL_STAND, SNOWBALL_AIM and SNOWBALL_CURVE */
    SNOWBALL_ACTOR_CARRY_AIM = 8,
    SNOWBALL_ACTOR_CARRY_CURVE = 9,
    SNOWBALL_ACTOR_ROLL = 10,
    SNOWBALL_ACTOR_RETURN = 11,
    SNOWBALL_ACTOR_END = 0xFF,    /* adds up the score, hops twice, turns round and fades away */
    SNOWBALL_ACTOR_HOP_1 = 0x100, /* 30 ticks, then it leaves the ground */
    SNOWBALL_ACTOR_IN_AIR_1 = 0x101,
    SNOWBALL_ACTOR_HOP_2 = 0x102,
    SNOWBALL_ACTOR_IN_AIR_2 = 0x103,
    SNOWBALL_ACTOR_TURN_1 = 0x104,
    SNOWBALL_ACTOR_TURN_2 = 0x105,
    SNOWBALL_ACTOR_TURN_3 = 0x106,
    SNOWBALL_ACTOR_FADE_BEGIN = 0x107,
    SNOWBALL_ACTOR_FADE = 0x108,
    SNOWBALL_ACTOR_REMOVE = 0x109
};

/* Collection controllers and their actor callbacks share this body. The snowball
 * initializer stores the actor node at controller +4 and stores the controller
 * body back at actor +0xAC. The paired callbacks exchange flags, angle and state
 * through that link. The collection-round callbacks use the same handshake.
 * The field at +0x28 changes from a countdown to an angular phase.
 * This is an observed extent, not an allocation. */

typedef struct TownCollectionSequence {
    /* 0x00 */ s32 speed;
    /* 0x04 */ struct ObjectNodeHeader *owner;
    /* 0x08 */ struct ObjectNodeHeader *targets[8]; /* populated by create_eight_linked_scene_sprites */
    /* 0x28 */ s16 timer_or_angle;
    /* 0x2A */ u16 flags; /* Bit zero is set when the terminal countdown expires. */
    /* 0x2C */ s16 angle;
    /* 0x2E */ s16 angle_step;
    /* 0x30 */ s16 saved_x;
    /* 0x32 */ s16 saved_y;
    /* 0x34 */ s16 round_index;
    /* 0x36 */ s16 state;
} TownCollectionSequence;

/* The line factory copies both endpoints and colors into the body. Its
 * renderer projects the endpoints and follows chain_next in the header. */
typedef struct TownCollectionLine {
    /* 0x00 */ s16 state;
    u8 pad_02[2];
    /* 0x04 */ TownCollectionSequence *sequence;
    /* 0x08 */ SVECTOR points[2];
    /* 0x18 */ SpriteColor colors[2];
} TownCollectionLine;

typedef void (*TownCollectionLineUpdate)(TownCollectionLine *);
void old_snowball_retire_last_line(TownCollectionLine *line);
void old_snowball_retire_transient_line(TownCollectionLine *line);
s32 old_snowball_draw_gradient_lines(TownCollectionLine *line);

/* TownCollectionSequence.flags. */
enum TownCollectionFlags {
    TOWN_COLLECTION_FINISHED = 0x1,
    TOWN_COLLECTION_THROW_DONE = 0x2,   /* set by the actor when a throw is over; the sequence clears it and goes on to the next round */
    TOWN_COLLECTION_IN_GUTTER = 0x4,    /* the thrown actor left the lane for the gutter beside it and made its sound */
    TOWN_COLLECTION_SWING_BACK = 0x8000 /* the markers of direction and curve swing to and fro: this is the way back */
};

/* Actor body linked back to the collection controller at +0xAC. The callback
 * switches on +0x68, decrements +0x6C, and sets/clears flag bit 0 at +0xA8 on
 * contact. This callback layout is distinct from the stat-bearing ActorRecord. */
typedef struct TownCollectionActor {
    /* PAD: Bytes 0x18-0x67, 0x6A-0x6B, 0x6E-0xA7 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    /* 0x00 */ SceneCollider scene;
    /* 0x18 */ u8 pad_18[0x50];
    /* 0x68 */ s16 state;
    /* 0x6A */ u8 pad_6A[2];
    /* 0x6C */ s16 timer;
    /* 0x6E */ u8 pad_6E[0x3A];
    /* 0xA8 */ s32 flags;
    /* 0xAC */ TownCollectionSequence *sequence;
} TownCollectionActor;

struct MenuLineBody;

typedef void (*TownCollectionPanelUpdate)(struct MenuLineBody *);
void old_snowball_create_panel_tile(TownCollectionPanelUpdate callback, const struct MenuLineBody *payload);

void old_snowball_update_controller(TownCollectionSequence *sequence);

typedef void (*TownCollectionTextUpdate)(TextGlyphBody *);
void old_minigame_create_text(TownCollectionTextUpdate callback, const TextGlyphBody *data_blocks);
struct SnowballTargetBody;
void old_snowball_update_target(struct SnowballTargetBody *obj, ObjectPosition *motion, struct SpriteFrameState *part);
void old_snowball_create_targets(TownCollectionSequence *owner);
void old_snowball_create_line(TownCollectionLineUpdate callback, const SVECTOR *points,
                                        const SpriteColor *colors, TownCollectionSequence *owner);

extern char collection_round_score_texts[][2];
extern u32 scene_value_total_base_alias[4];
/* Tables of two pointers to rows of eight direction frames, as in the released build. */
extern u8 *devkit_standing_direction_frames[2];
extern u8 *devkit_button_transition_direction_frames[2];
extern u8 *devkit_expiring_movement_direction_frames[2];
extern u8 *devkit_target_move_direction_frames[2];
extern u8 *devkit_action_object_direction_frames[2];
extern u8 *devkit_movement_interaction_direction_frames[2];
extern s32 D_802BC5C8[3];
extern void *betting_game_score_sprite_sources_end[];
extern s16 slot_machine_payout_multipliers[];
extern s16 slot_machine_payout_digits[];
extern RECT collection_center_vram_rect_template;

struct BettingScoreSprite;
void old_wheel_update_hovering_sprite(struct BettingScoreSprite *, ObjectPosition *);
struct SlotPayoutBody;
struct ObjectPosition;
void old_slots_update_payout_object(struct SlotPayoutBody *obj, struct ObjectPosition *motion, struct SpriteFrameState *part);
struct MinigameImageAnimationObject;

#endif
