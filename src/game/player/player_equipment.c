/*
 * Player stats and equipment: resetting and recalculating the stats from
 * the equipment bonuses, HP and MP changes, item durability and its
 * warning, and wear on held items and armour.
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <stdarg.h>
#include <kf/lib/null.h>
#include <RAND.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/effect/effect.h>
#include <game/gfx/gfx.h>
#include <game/ui/hud.h>
#include <game/world/lighting.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/core/scratch.h>
#include <game/sound/sound.h>
#include <game/world/vis.h>
#include <game/gfx/tim.h>
#include <game/save/card.h>
#include <game/item/item.h>
#include <game/menu/menu_main.h>
#include <game/player/stats.h>
#include <game/sound/sound_ids.h>
#include <kf/lib/countof.h>

RODATA(0x80011c7c, 0x29c)
SDATA(0x8008802c, 0x10)
SDATA(0x80088040, 0x10)
SDATA(0x80088054, 0x10)

ADDRESS(0x8003cae4, 0xa4)
void player_reset_stats(void)
{
    int i;

    viewer.sp_total = 0;
    i = 14;
    while (i--) {
        viewer.base_attributes[i] = 50;
        viewer.attributes[i] = 50;
        viewer.attribute_bonuses[i] = 0;
    }
    viewer.unk26 = 0;
    viewer.max_mp = 0;
    viewer.max_hp = 0;
    viewer.equipment[EQUIP_SLOT_QUICK_4] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_QUICK_2] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_QUICK_5] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_GLOVES] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_RIGHT_RING] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_QUICK_3] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_BOOTS] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_ARMOR] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_HELMET] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_AMULET] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_QUICK_1] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_LEFT_HAND] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_LEFT_BRACELET] = EQUIP_NONE;
    viewer.equipment[EQUIP_SLOT_LEFT_RING] = EQUIP_NONE;
}

/*
 * Totals the bonuses of the equipped items (equipment slots other than 4..6,
 * 11, 12 and 15) into the viewer's derived stats.
 */
ADDRESS(0x8003cb88, 0x354)
void player_sum_equipment_bonuses(void)
{
    int kind[4];
    int amount[3];
    int i;
    int j;
    int a1;
    int a2;
    int a3;
    int a4;
    int a5;
    int a6;
    int a7;
    int a8;
    u16 *slot;
    ItemType *item;

    slot = viewer.equipment;
    a1 = 0;
    a2 = 0;
    a3 = 0;
    a4 = 0;
    a5 = 0;
    a6 = 0;
    a7 = 0;
    a8 = 0;
    for (i = 0; i < 17; i++, slot++) {
        if (i >= 4 && i <= 6) {
            continue;
        }
        if (i == 11) {
            continue;
        }
        if (i == 12) {
            continue;
        }
        if (i == 15) {
            continue;
        }
        if (*slot == 0xffff) {
            continue;
        }
        item = &vis_table_c.types[*slot];
        kind[0] = item->kind0;
        kind[1] = item->kind1;
        kind[2] = item->kind2;
        amount[0] = item->amount0;
        amount[1] = item->amount1;
        amount[2] = item->amount2;
        for (j = 0; j < ARRAY_COUNT(amount); j++) {
            switch (kind[j]) {
            case 1:
                a1 += amount[j];
                if (a1 > 100) {
                    a1 = 100;
                }
                break;
            case 2:
                a2 += amount[j];
                if (a2 > 100) {
                    a2 = 100;
                }
                break;
            case 3:
                a3 += amount[j];
                if (a3 > 20) {
                    a3 = 20;
                }
                break;
            case 4:
                if (a4 >= 0) {
                    if (amount[j] == 1) {
                        a4 = 1;
                    } else if (amount[j] == 2) {
                        a4 = -1;
                    }
                }
                break;
            case 5:
                a5 += amount[j];
                if (a5 > 100) {
                    a5 = 100;
                }
                break;
            case 6:
                a6 += amount[j];
                if (a6 > 100) {
                    a6 = 100;
                }
                break;
            case 7:
                a7 += amount[j];
                if (a7 > 100) {
                    a7 = 100;
                }
                break;
            case 8:
                a8 = 1;
                break;
            }
        }
    }
    if (a1) {
        viewer.hp_regen_interval = 100 / a1;
    } else {
        viewer.hp_regen_interval = 0;
    }
    if (a2) {
        viewer.mp_regen_interval = 100 / a2;
    } else {
        viewer.mp_regen_interval = 0;
    }
    viewer.double_damage_chance = a3 * 5;
    if (a4 < 0) {
        viewer.equipment_light = -1;
    } else if (a4 > 0) {
        viewer.equipment_light = 1;
    } else {
        viewer.equipment_light = 0;
    }
    viewer.status_time_scale = 100 - a5 * 80 / 100;
    viewer.hp_drain_percent = a6;
    viewer.mp_drain_percent = a7;
    viewer.blocks_magic = a8;
}

ADDRESS(0x8003cedc, 0x4c)
void player_recalc_stats(void)
{
    player_sum_equipment_bonuses();
    player_compute_derived_stats(0);
    PLAYER_CLAMP_HP();
}

ADDRESS(0x8003cf28, 0x6c)
void player_add_hp(int delta)
{
    int hp;

    hp = viewer.hp + delta;
    if (hp <= 0) {
        hp = 0;
        player_kill(hp);
    } else if (viewer.max_hp < hp) {
        hp = viewer.max_hp;
    }
    viewer.hp = hp;
}

ADDRESS(0x8003cf94, 0x48)
void player_add_mp(int delta)
{
    int mp;

    mp = viewer.mp + delta;
    if (mp <= 0) {
        mp = 0;
    } else if (viewer.max_mp < mp) {
        mp = viewer.max_mp;
    }
    viewer.mp = mp;
}

ADDRESS(0x8003cfdc, 0x54)
void player_check_item_durability(int id)
{
    int v;

    v = vis_table_c.types[id].durability;
    if (v != 0) {
        if (v < 4) {
            viewer.status_flags |= STATUS_DURABILITY_WARNING;
        }
    }
}

/* Clears the durability-warning flag, then sets it again if any worn item
 * (weapons and armour slots) is nearly broken. */
ADDRESS(0x8003d030, 0xd4)
void player_update_durability_warning(void)
{
    u16 *slots[10] = {
        &viewer.equipment[EQUIP_SLOT_RIGHT_RING], &viewer.equipment[EQUIP_SLOT_GLOVES],
            &viewer.equipment[EQUIP_SLOT_RIGHT_HAND],  &viewer.equipment[EQUIP_SLOT_HELMET],
        &viewer.equipment[EQUIP_SLOT_ARMOR], &viewer.equipment[EQUIP_SLOT_BOOTS],
            &viewer.equipment[EQUIP_SLOT_LEFT_RING], &viewer.equipment[EQUIP_SLOT_LEFT_HAND],
    };
    u16 **p;

    p = slots;
    viewer.status_flags &= ~STATUS_DURABILITY_WARNING;
    for (; *p; p++) {
        if (**p != 0xffff) {
            player_check_item_durability(**p);
        }
    }
}

/* Takes `amount` durability from the item in equipment slot `slot`; a
 * broken item is unequipped (except in slots 0 and 13) and its model
 * dropped. */
ADDRESS(0x8003d104, 0x184)
void player_wear_item(int amount, u16 *slot)
{
    int left;

    if (*slot == 0xffff) {
        return;
    }
    left = vis_table_c.types[*slot].durability;
    if (left == 0) {
        return;
    }
    left -= amount;
    if (left <= 0) {
        sound_play(SOUND_ITEM_BROKEN, 128);
        vis_table_c.types[*slot].durability = 0;
        if (slot != &viewer.equipment[EQUIP_SLOT_RIGHT_RING]
            && slot != &viewer.equipment[EQUIP_SLOT_LEFT_RING]) {
            *slot = 0xffff;
        }
        if (slot == &viewer.equipment[EQUIP_SLOT_RIGHT_HAND]) {
            if (viewer.slot_model_ids[0] >= 31 && viewer.slot_model_ids[0] <= 34) {
                player_load_equipment_model(0xffff, 1, 0);
            }
            player_load_equipment_model(0xffff, 0, 0);
        } else if (slot == &viewer.equipment[EQUIP_SLOT_LEFT_HAND]) {
            player_load_equipment_model(0xffff, 1, 0);
        } else if (slot == &viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]) {
            player_load_equipment_model(0xffff, 2, 0);
        } else if (slot == &viewer.equipment[EQUIP_SLOT_LEFT_RESERVE]) {
            player_load_equipment_model(0xffff, 3, 0);
        }
        player_sum_equipment_bonuses();
        player_compute_derived_stats(0);
        PLAYER_CLAMP_HP();
    } else {
        vis_table_c.types[*slot].durability = left;
    }
    player_update_durability_warning();
}

/* Wears the shield (slot 16) while it is raised, and the armour. */
ADDRESS(0x8003d288, 0x30c)
void player_wear_armour(int damage, u16 flags)
{
    u16 *armour[4] = {&viewer.equipment[EQUIP_SLOT_HELMET], &viewer.equipment[EQUIP_SLOT_ARMOR],
        &viewer.equipment[EQUIP_SLOT_BOOTS], &viewer.equipment[EQUIP_SLOT_GLOVES]};
    int wear;
    int n;
    int shield;
    int pick;
    int i;
    u8 a;
    u8 b;

    if (viewer.shield_raised != 0 && viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE) {
        if (damage * 20 < viewer.max_hp) {
            viewer.shield_wear++;
        } else {
            n = damage * 10 / viewer.max_hp + 1;
            if (n <= 0) {
                return;
            }
            viewer.shield_wear += n * 2;
            viewer.armour_wear += n;
        }
        a = viewer.shield_wear;
        b = viewer.armour_wear;
        shield = a / 5;
        wear = b / 5;
        viewer.shield_wear = a - shield * 5;
        viewer.armour_wear = b - wear * 5;
        if ((flags & 0x400) && !(viewer.status_flags & STATUS_ACID_WARD)) {
            shield <<= 1;
            wear <<= 1;
        }
        if (flags & 0x1000) {
            shield *= 5;
            wear *= 5;
        }
        player_wear_item(shield, &viewer.equipment[EQUIP_SLOT_LEFT_HAND]);
        pick = -1;
    } else {
        if (damage * 20 < viewer.max_hp) {
            return;
        }
        n = damage * 10 / viewer.max_hp + 1;
        if (n <= 0) {
            return;
        }
        viewer.armour_wear += n * 2;
        wear = viewer.armour_wear / 5;
        viewer.armour_wear -= wear * 5;
        if ((flags & 0x400) && !(viewer.status_flags & STATUS_ACID_WARD)) {
            wear <<= 1;
        }
        if (flags & 0x1000) {
            wear *= 5;
        }
        pick = rand() * 5 >> 15;
        if (pick >= 5) {
            pick = 4;
        }
    }
    i = 3;
    do {
        if (*armour[i] != 0xffff) {
            if (i == pick)
                player_wear_item(wear * 2, armour[i]);
            else
                player_wear_item(wear, armour[i]);
        }
    } while (--i != -1);
}
