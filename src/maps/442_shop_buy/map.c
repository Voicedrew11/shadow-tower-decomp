/*
 * FDAT_442.BIN: the map's handlers. Part of object fdat_442.main, after the
 * shared map_enter_shop.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/countof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <LIBSND.H>
#include <game/menu/menu.h>
#include <game/world/lighting.h>
#include <game/player/player.h>
#include <game/ui/talk.h>

/*
 * Once: picks the shopkeeper's line: item 266 not held makes line 1; flags 31 and
 * the second word's bit 0 clear make 0; then no stock, the viewer's
 * figures and a random draw choose 2, 3, 4 or 5 (no stream).
 */
ADDRESS(0x801ed454, 0x1e8)
void map_pick_shopkeeper_line(void)
{
    Creature *e = vis_table_a.current;
    CreatureType *r = &vis_table_a.types[e->type];
    int sum;
    u32 flag31;
    int i;
    Inventory *items;

    if (fdat_801ed8c4 != 0)
        return;
    fdat_801ed8c4 = 1;
    items = &inventory;
    if (!(*(u16 *)&items->counts[ITEM_CUNES] & 0x7f)) {
        fdat_801ed8c8 = 1;
        creature_start_script(e, 1);
    } else {
        flag31 = game_progress.event_flags.word >> 31;
        if (((game_progress.event_flags2.word & 1) << 1 | flag31) == 0) {
            fdat_801ed8c8 = 0;
            creature_start_script(e, 0);
            game_progress.event_flags.word |= 0x80000000;
            game_progress.event_flags2.word &= ~1;
        } else {
            sum = 0;
            for (i = 0; i < ARRAY_COUNT(inventory.shop_stock); i++)
                sum += inventory.shop_stock[i];
            if (sum == 0) {
                fdat_801ed8c8 = 2;
                creature_start_script(e, 2);
            } else if (viewer.hp < viewer.max_hp >> 3) {
                fdat_801ed8c8 = 3;
                creature_start_script(e, 3);
            } else if (rand() < 8192) {
                fdat_801ed8c8 = 4;
                creature_start_script(e, 1);
            } else {
                fdat_801ed8c8 = 5;
                creature_start_script(e, 1);
                fdat_801ed8c4 = 4;
            }
        }
    }
    if (fdat_801ed8c8 != 5) {
        cd_wait_idle();
        talk_load_image(r->talk_id * 6 + fdat_801ed8c8, 1);
    }
}

/*
 * The shopkeeper entry's handler: steps the visit stages in fdat_801ed8c4
 * (1 waiting for half the animation, 2 streaming, 3 stream done, 4 menu,
 * 5 done) by the XA stream state in the world block.
 */
ADDRESS(0x801ed63c, 0x284)
void map_run_shop_visit(void)
{
    Creature *e = vis_table_a.current;
    CreatureType *r = vis_table_a.current_type;
    MenuScratch *menu = MENU_SCRATCH;

    e->status.bytes[2] &= 0xf2;
    e->fade = -1;
    if (e->anim_slot.slot == NULL)
        return;
    if (fdat_801ed8c4 == 2 && xa_stream_finished()) {
        if (world_state.talk_overlay_state == 3) {
            xa_stop_stream();
            world_state.talk_frame = 0;
            world_state.talk_overlay_state = 4;
        }
    }
    if (world_state.talk_overlay_state == 5) {
        fdat_801ed8c4 = 3;
        world_state.talk_overlay_state = 0;
    }
    e->anim_frame += e->anim_step;
    if ((short)e->anim_frame >= 4096) {
        e->anim_frame = 0;
        if (fdat_801ed8c4 == 2 && fdat_801ed8c8 == 0)
            creature_start_script(e, 1);
    }
    if (fdat_801ed8c4 == 1) {
        int ending = fdat_801ed8c8;
        if (ending != 0 || (short)e->anim_frame >= 1536) {
            viewer.unk1E4 = 0;
            xa_start_stream(r->talk_id, ending);
            SsSetSerialVol(0, 64, 64);
            world_state.talk_overlay_state = 2;
            world_state.talk_overlay_mode = 1;
            world_state.talk_frame = 0;
            fdat_801ed8c4 = 2;
            player_enter_frozen_state();
        }
    } else if (fdat_801ed8c4 == 3) {
        if (fdat_801ed8c8 == 1 || fdat_801ed8c8 == 2)
            fdat_801ed8c4 = 5;
        else
            fdat_801ed8c4 = 4;
    } else if (fdat_801ed8c4 == 4) {
        pad_state.pressed = 0;
        menu->mode = SHOP_MODE_BUY;
        menu->font_mode = MENU_FONT_LOW_RES;
        shop_run();
        fdat_801ed8c4 = 5;
    } else if (fdat_801ed8c4 == 5) {
        if (fdat_801ed8c8 == 2) {
            game_progress.event_flags.word &= 0x7fffffff;
            game_progress.event_flags2.word |= 1;
        }
        game_progress.warp_back_request = 1;
    }
}
