/*
 * ST.EXE: controller setup, state polling, the per-frame button words and
 * vibration (WIP module, 0x8005738c..; the vibration helpers after
 * pad_update_vibration open the next band and may share its file).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBETC.H>
#include <LIBPAD.H>
#include <game/core/data.h>
#include <game/input/pad.h>

RODATA(0x80012854, 0x1c)

ADDRESS(0x8005738c, 0x30)
void pad_update_action_mask(void) {
    pad_state.action_mask =
            pad_state.buttons[PAD_ACTION_RIGHT_HAND] | pad_state.buttons[PAD_ACTION_LEFT_HAND] |
            pad_state.buttons[PAD_ACTION_EVENT] | pad_state.buttons[PAD_ACTION_MAGIC_MENU];
}

ADDRESS(0x800573bc, 0x6c)
void pad_set_default_buttons(void) {
    pad_state.buttons[PAD_ACTION_FORWARD] = PAD_BUTTON_UP;
    pad_state.buttons[PAD_ACTION_BACK] = PAD_BUTTON_DOWN;
    pad_state.buttons[PAD_ACTION_TURN_LEFT] = PAD_BUTTON_LEFT;
    pad_state.buttons[PAD_ACTION_TURN_RIGHT] = PAD_BUTTON_RIGHT;
    pad_state.buttons[PAD_ACTION_MOVE_LEFT] = PAD_BUTTON_L1;
    pad_state.buttons[PAD_ACTION_MOVE_RIGHT] = PAD_BUTTON_R1;
    pad_state.buttons[PAD_ACTION_LOOK_UP] = PAD_BUTTON_L2;
    pad_state.buttons[PAD_ACTION_LOOK_DOWN] = PAD_BUTTON_R2;
    pad_state.buttons[PAD_ACTION_RIGHT_HAND] = PAD_BUTTON_TRIANGLE;
    pad_state.buttons[PAD_ACTION_LEFT_HAND] = PAD_BUTTON_SQUARE;
    pad_state.buttons[PAD_ACTION_EVENT] = PAD_BUTTON_CROSS;
    pad_state.buttons[PAD_ACTION_MAGIC_MENU] = PAD_BUTTON_CIRCLE;
}

/* Waits (up to 60 vsyncs) for the controller in port 1 to settle. */
ADDRESS(0x80057428, 0x98)
void pad_wait_stable(void) {
    int start = VSync(-1);

    for (;;) {
        pad_state.port_state = PadGetState(0);
        if (pad_state.port_state == PadStateStable) {
            break;
        }

        if (pad_state.port_state == PadStateFindCTP1) {
            break;
        }

        if (VSync(-1) - start >= 60) {
            break;
        }
    }
}

ADDRESS(0x800574c0, 0x9c)
void pad_setup_actuators(void) {
    pad_state.actuator_count = PadInfoAct(0, -1, 0);
    pad_wait_stable();
    if (pad_state.actuator_count) {
        pad_state.act_align[0] = 0;
        pad_state.act_align[1] = 0;
        if (pad_state.actuator_count == 2) {
            pad_state.act_align[2] = 1;
            pad_state.act_align[3] = 1;
        } else {
            pad_state.act_align[2] = 0xff;
            pad_state.act_align[3] = 0xff;
        }

        pad_state.act_align[4] = pad_state.act_align[5] = 0xff;
        while (PadSetActAlign(0, pad_state.act_align) == 0)
            ;
    }
}

ADDRESS(0x8005755c, 0x44)
void pad_setup_actuators_if_stable(void) {
    if (pad_state.port_state == PadStateStable) {
        pad_setup_actuators();
    } else {
        pad_state.actuator_count = 0;
    }
}

ADDRESS(0x800575a0, 0xe4)
void pad_update_state(void) {
    pad_state.port_state = PadGetState(0);
    switch (pad_state.port_state) {
    case PadStateDiscon:
        pad_state.disconnected = 1;
        pad_state.no_input = 1;
        break;
    case PadStateFindPad:
        pad_state.align_pending = 1;
        break;
    case PadStateStable:
        if (pad_state.align_pending && !pad_state.disconnected) {
            pad_state.align_pending = 0;
            pad_setup_actuators();
        }

    /* fall through */
    case PadStateFindCTP1:
        if (pad_state.disconnected) {
            pad_state.disconnected = 0;
            pad_state.no_input = 0;
        }

        break;
    case PadStateFindCTP2:
    case PadStateReqInfo:
    case PadStateExecCmd:
        break;
    }
}

ADDRESS(0x80057684, 0xc0)
void pad_init(void) {
    pad_buffers.actuators[0] = 64;
    pad_buffers.actuators_port2[0] = 64;
    pad_buffers.actuators[1] = 0;
    pad_buffers.actuators_port2[1] = 0;
    pad_buffers.actuators[2] = 64;
    pad_buffers.actuators_port2[2] = 64;
    pad_buffers.actuators[3] = 0;
    pad_buffers.actuators_port2[3] = 0;
    PadInitDirect((u8 *)&pad_buffers.status, (u8 *)pad_buffers.port2);
    PadSetAct(0, (u8 *)pad_buffers.actuators, 4);
    PadStartCom();
    pad_wait_stable();
    pad_setup_actuators_if_stable();
    pad_state.disabled = 1;
    pad_state.no_input = 1;
    pad_state.held_changed = 0;
    pad_state.repeat_timer = 0;
    pad_state.combo_timer = 0;
    pad_state.combo = PAD_COMBO_NONE;
    pad_state.actuator_count = 0;
    /* One word store clears each halfword pair. */
    *(u32 *)&pad_state.prev_held = 0;
    *(u32 *)&pad_state.pressed = 0;
    *(u32 *)&pad_state.combo_first = 0;
    pad_set_default_buttons();
    pad_update_action_mask();
}

/* Per-frame button words: held, newly pressed, auto-repeat and the two-button
 * combinations of the event and magic/menu buttons (buttons[10]/[11]) with
 * the hand buttons (buttons[8]/[9]) (combo = 1..5). */
ADDRESS(0x80057744, 0x2e4)
void pad_read(void) {
    if (pad_state.disabled) {
        return;
    }

    pad_update_state();
    if (pad_state.no_input) {
        return;
    }

    if (pad_buffers.status) {
        return;
    }

    pad_state.prev_held = pad_state.held;
    pad_state.held = ~pad_buffers.buttons;
    if (pad_state.held != pad_state.prev_held) {
        pad_state.held_changed = 1;
        pad_state.repeat_timer = 0;
        pad_state.pressed_repeat = 0;
        if ((pad_state.held | pad_state.prev_held) != pad_state.prev_held) {
            pad_state.pressed_repeat = pad_state.held & ~pad_state.prev_held;
            pad_state.pressed |= pad_state.pressed_repeat;
        }
    } else {
        if (pad_state.repeat_timer && --pad_state.repeat_timer == 0) {
            pad_state.pressed_repeat = pad_state.repeat_held;
        }

        if (pad_state.held != pad_state.repeat_held) {
            pad_state.repeat_held = pad_state.held;
            if (pad_state.repeat_timer == 0) {
                pad_state.repeat_timer = game_settings.repeat_delay;
            }
        } else if (pad_state.repeat_timer == 0) {
            pad_state.repeat_timer = game_settings.repeat_interval;
        }
    }

    if ((pad_state.action_mask & (pad_state.held | pad_state.prev_held)) !=
            (pad_state.prev_held & pad_state.action_mask)) {
        if (pad_state.combo_timer == 0) {
            pad_state.combo_first = pad_state.held & ~pad_state.prev_held;
            pad_state.combo_timer = game_settings.combo_window;
        } else if (pad_state.combo_second == 0) {
            pad_state.combo_second = pad_state.held & ~pad_state.prev_held;
            if ((pad_state.combo_first & pad_state.buttons[PAD_ACTION_MAGIC_MENU]) &&
                    (pad_state.buttons[PAD_ACTION_MAGIC_MENU] & pad_state.combo_second)) {
                pad_state.combo = PAD_COMBO_MENU;
                pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_MAGIC_MENU];
            } else if ((pad_state.combo_first & pad_state.buttons[PAD_ACTION_EVENT]) &&
                       (pad_state.combo_second & pad_state.buttons[PAD_ACTION_RIGHT_HAND])) {
                pad_state.combo = PAD_COMBO_SWAP_RIGHT;
                pad_state.pressed = pad_state.pressed & ~pad_state.buttons[PAD_ACTION_RIGHT_HAND] &
                                    ~pad_state.buttons[PAD_ACTION_EVENT];
            } else if ((pad_state.combo_first & pad_state.buttons[PAD_ACTION_EVENT]) &&
                       (pad_state.combo_second & pad_state.buttons[PAD_ACTION_LEFT_HAND])) {
                pad_state.combo = PAD_COMBO_SWAP_LEFT;
                pad_state.pressed = pad_state.pressed & ~pad_state.buttons[PAD_ACTION_LEFT_HAND] &
                                    ~pad_state.buttons[PAD_ACTION_EVENT];
            } else if ((pad_state.combo_first & pad_state.buttons[PAD_ACTION_MAGIC_MENU]) &&
                       (pad_state.combo_second & pad_state.buttons[PAD_ACTION_RIGHT_HAND])) {
                pad_state.combo = PAD_COMBO_CAST_RIGHT;
                pad_state.pressed = pad_state.pressed & ~pad_state.buttons[PAD_ACTION_RIGHT_HAND] &
                                    ~pad_state.buttons[PAD_ACTION_MAGIC_MENU];
            } else if ((pad_state.combo_first & pad_state.buttons[PAD_ACTION_MAGIC_MENU]) &&
                       (pad_state.combo_second & pad_state.buttons[PAD_ACTION_LEFT_HAND])) {
                pad_state.combo = PAD_COMBO_CAST_LEFT;
                pad_state.pressed = pad_state.pressed & ~pad_state.buttons[PAD_ACTION_LEFT_HAND] &
                                    ~pad_state.buttons[PAD_ACTION_MAGIC_MENU];
            }

            pad_state.combo_second = 0;
            pad_state.combo_first = 0;
            pad_state.combo_timer = 0;
        }
    } else if (pad_state.combo_timer && pad_state.combo_second == 0 &&
               --pad_state.combo_timer == 0) {
        pad_state.combo_first = 0;
    }
}

ADDRESS(0x80057a28, 0x14)
void pad_enable(void) {
    pad_state.disabled = 0;
    pad_state.no_input = 0;
}

ADDRESS(0x80057a3c, 0x2c)
void pad_clear_input(void) {
    pad_state.disabled = 1;
    pad_state.held_changed = 0;
    pad_state.combo_timer = 0;
    pad_state.combo = PAD_COMBO_NONE;
    *(u32 *)&pad_state.pressed = 0;
    pad_state.pressed_repeat = 0;
    pad_state.disabled = 0;
}

/* Starts the large motor at `strength` + 64 (and the small one on a two-motor
 * controller) for (strength + 64) / 16 + 5 frames; 0 or less stops both. */
ADDRESS(0x80057a68, 0xa8)
void pad_vibrate(int strength) {
    if (game_settings.vibration) {
        if (strength > 0) {
            strength += 64;
            if (strength > 255) {
                strength = 255;
            }

            pad_state.vibration_frames = strength / 16 + 5;
            if (pad_state.actuator_count == 1) {
                pad_buffers.actuators[1] = 1;
            }

            pad_buffers.actuators[3] = strength;
        } else {
            if (pad_state.actuator_count == 1) {
                pad_buffers.actuators[1] = 0;
            }

            pad_buffers.actuators[3] = 0;
        }
    }
}

ADDRESS(0x80057b10, 0x38)
void pad_update_vibration(void) {
    if (pad_state.vibration_frames) {
        pad_state.vibration_frames--;
    } else {
        pad_buffers.actuators[1] = 0;
        pad_buffers.actuators[3] = 0;
    }
}
