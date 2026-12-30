#ifndef TOWN_SCENE_FLAGS_INDEXED_FLAG_DATA_H
#define TOWN_SCENE_FLAGS_INDEXED_FLAG_DATA_H

#include "common.h"
#include "engine/message/controller.h"
#include "engine/scene/command_words.h"
#include "shared/town_scene_image.h"

struct SceneFlagTestCall;
struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* A draft scene program: its first word is the address of its routine that takes the packet. Five of the 25 disc
 * records in draft_scene_records begin like this; the other 20 do not. The programs are linked at
 * 0x80700000, above the memory of the console, but the CD queue reads each record to LOADED_IMAGE_BASE and nowhere
 * else. init_town_resource_context then stores the town state over the first word. So the call cannot work in
 * the released game, and no shipped script makes it. This is read from the code and the disc, not seen in a run.
 * At least three of the five programs, those that print a trace of the packet, were built for another form of it:
 * they take 13 words and print through a table at +0x18, where flgtst puts draft_records (OvWork, town/devkit.h). */
typedef struct FlagTestProgram {
    void (*run)(struct SceneFlagTestCall *call);
} FlagTestProgram;

/* The draft scene program that the CD queue read last. flgtst takes the first word there as the address of its
 * routine; a released town program has its resource context at that place. */
#define FLAG_TEST_PROGRAM ((FlagTestProgram *)LOADED_IMAGE_BASE)

typedef struct SceneFlagTestCall {
    FlagTestProgram *program;
    u32 *event_flags;
    s32 kind; /* the programs print it as "p->kind"; flgtst does not set it */
    s32 padC;
    s32 mode;
    s32 pad14;
    CdReadCommand *draft_records; /* 25, one for each draft scene */
    void (**object_callbacks)(struct TownObjectRecord *object, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite); /* town_object_callbacks */
    ScriptNative *service_handlers;
    void **variable_addresses;
    s32 *variables;
    s32 handler_arg0;
    s32 handler_arg1;
    s32 handler_arg2;
    s32 handler_arg3;
} SceneFlagTestCall;

/* The packet a draft scene program was started with; the routines of the program read it here. */
extern SceneFlagTestCall devkit_flag_test_call;

#endif
