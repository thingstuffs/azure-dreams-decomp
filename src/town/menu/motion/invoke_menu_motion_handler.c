#include "town/menu/motion.h"
/* Call the object's first virtual method. */
void invoke_menu_motion_handler(void *obj, struct ObjectPosition *position, struct SpriteFrameState *sprite)
{
    s32 (*handler)(void *, struct ObjectPosition *, struct SpriteFrameState *);
    handler = *((s32 (**)(void *, struct ObjectPosition *, struct SpriteFrameState *)) obj);
    handler(obj, position, sprite);
}
