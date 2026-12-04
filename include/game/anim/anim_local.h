/*
 * Private to the animation sources (game/anim/, versus/anim/): an animation
 * file's mesh model, its part headers and a part's vertex array.
 */
#ifndef GAME_ANIM_ANIM_LOCAL_H
#define GAME_ANIM_ANIM_LOCAL_H

#include <game/model/mesh.h>

#define ANIM_MODEL(file) ((u8 *)(file) + (file)->model)
#define MODEL_PARTS(model) ((MeshHeader *)((model) + 12))
#define PART_VERTICES(model, part) ((SVECTOR *)((model) + (MODEL_PARTS(model)[part].vertices + 12)))

#endif
