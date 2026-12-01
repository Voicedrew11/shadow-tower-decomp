/*
 * The loading screen: finds \LOAD02.TIM;1, shows it under a dark translucent
 * quad, ends it and steps it once a frame.
 * Part of ST.EXE object st.render (src/units/st/render.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/scratch.h>
#include <game/core/funcs.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <RAND.H>
#include <kf/lib/null.h>
#include <LIBCD.H>
#include <game/gfx/tim.h>
#include <GTEMAC.H>
#include <LIBSND.H>
#include <game/model/model_load.h>
#include <LIBSPU.H>
#include <game/menu/menu.h>
#include <game/world/world_objects.h>
#include <game/effect/effect.h>
#include <game/ui/hud.h>
#include <game/ui/text.h>

ADDRESS(0x800210f4, 0x64)
void loading_screen_find_file(void)
{
    char name[64];

    strcpy(name, "\\LOAD02.TIM;1");
    while (CdSearchFile(&cd_state.loading_file, name) == NULL)
        ;
}

/*
 * Shows the loading screen: reads \LOAD02.TIM;1 (up to 50 attempts) while a
 * dark translucent quad covers the display, then hands the image to
 * tim_load_images and copies the lower half of VRAM to the upper.
 */
ADDRESS(0x80021158, 0x34c)
void loading_screen_show(void)
{
    u_char result[8];
    POLY_F4 poly;
    DR_MODE mode;
    int status;
    int i;

    world_state.draw[0].isbg = 0;
    world_state.draw[1].isbg = 0;
    world_state.loading_screen_active = 1;
    world_state.draw[1].dfe = 1;
    world_state.draw[0].dfe = 1;
    world_state.draw[1].isbg = 0;
    world_state.draw[0].isbg = 0;
    /* A block: retail forms the display flags' address before it copies the
     * rectangle, so the rectangle is declared after the flag stores. */
    {
        RECT clear = {0, 0, 320, 480};
        u_long ot[1];

        PutDrawEnv(&world_state.draw[world_state.frame]);
        PutDrawEnv(&world_state.draw[1 - world_state.frame]);
        ClearOTagR(ot, 1);
        setcode(&poly, 0x28);
        setSemiTrans(&poly, 1);
        poly.tag = (ot[0] & 0xffffff) | (5 << 24);
        poly.x0 = 0;
        poly.y0 = 0;
        poly.x1 = world_state.draw[1 - world_state.frame].clip.w;
        poly.y1 = 0;
        poly.x2 = 0;
        poly.y2 = world_state.draw[1 - world_state.frame].clip.h;
        poly.x3 = world_state.draw[1 - world_state.frame].clip.w;
        mesh_set_ot(ot, &poly);
        poly.y3 = world_state.draw[1 - world_state.frame].clip.h;
        poly.r0 = poly.g0 = poly.b0 = 8;
        SetDrawMode(&mode, 0, 0, GetTPage(0, 2, 640, 0), NULL);
        addPrim(ot, &mode);
        for (i = 0; i < 50; i++) {
            CdControl(CdlSetloc, (u_char *)&cd_state.loading_file.pos, NULL);
            CdRead((cd_state.loading_file.size + 2047) >> 11, world_state.packet_base, CdlModeSpeed);
            while ((status = CdReadSync(1, result)) > 0) {
                VSync(0);
                DrawOTag(ot);
            }
            if (status == 0)
                break;
        }
        ClearImage(&clear, 0, 0, 0);
        DrawSync(0);
        gfx_setup_320x240();
        tim_load_images(world_state.packet_base, cd_state.loading_file.size);
        {
            RECT lower = {0, 240, 320, 240};

            VSync(0);
            MoveImage(&lower, 0, 0);
        }
        DrawSync(0);
        SetDispMask(1);
    }
}

ADDRESS(0x800214a4, 0x28)
void loading_screen_end(void)
{
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
    world_state.loading_screen_active = 0;
}

ADDRESS(0x800214cc, 0x4c)
void loading_screen_step(void)
{
    if (world_state.loading_screen_active) {
        gfx_begin_frame();
        gfx_end_frame();
    }
}
