#include "common.h"
#include "shared.h"
#include "main/tu007.h"

extern PadRecord PadData[2];
static unsigned char gPadDmaBuffer[512];
int func_002F51B8(int mode);
void func_002F5610(int port, int slot, unsigned char *dma_buffer);
void xglPadSetDefaults(void);
void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval);

void xglPadInitial(void) {
    unsigned int clearedByteCount;
    unsigned char *portZeroRecordBytes;
    unsigned char *portOneRecordBytes;
    int button;
    int button_index;
    int dead_zone_index;

    func_002F51B8(0);
    func_002F5610(0, 0, gPadDmaBuffer);
    func_002F5610(1, 0, gPadDmaBuffer + 256);

    portZeroRecordBytes = (unsigned char *)&PadData[0];
    portOneRecordBytes = (unsigned char *)&PadData[1];
    for (clearedByteCount = 0; clearedByteCount < sizeof(PadRecord); ++clearedByteCount) {
        *portZeroRecordBytes++ = 0;
        *portOneRecordBytes++ = 0;
    }

    xglPadSetDefaults();

    button = 1;
    for (button_index = 0; button_index < 8; ++button_index) {
        PadData[0].buttonMap[button_index] = button;
        PadData[1].buttonMap[button_index] = button;
        button <<= 1;
    }

    PadData[0].horizontalDeadZone = 64;
    PadData[0].verticalDeadZone = 64;
    PadData[1].horizontalDeadZone = 64;
    PadData[1].verticalDeadZone = 64;
    for (dead_zone_index = 0; dead_zone_index < 4; ++dead_zone_index) {
        PadData[0].axisDeadZone[dead_zone_index] = 32;
        PadData[1].axisDeadZone[dead_zone_index] = 32;
    }
}

void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval) {
    PadRecord *pad;

    if (port == -1) {
        xglPadSetRepeat(0, mask, delay, interval);
        xglPadSetRepeat(1, mask, delay, interval);
        return;
    }
    pad = &PadData[port];
    if (delay > 128) {
        delay = 128;
    }
    if (interval >= 128) {
        interval = 127;
    }
    pad->repeatMask = mask;
    pad->repeatInterval = interval;
    pad->repeatDelay = delay;
    pad->unmodeled_4e = -delay;
}

/* Sets the repeat mask of the button group at +0x68 of a pad, or of both pads for port -1. */
void func_00186358(int port, unsigned short mask)
{
    if (port == -1) {
        func_00186358(0, mask);
        func_00186358(1, mask);
        return;
    }
    PadData[port].groupRepeatMask = mask;
}

typedef int s32;

void func_00186358(int port, unsigned short mask);

void xglPadSetDefaults(void) {
    xglPadSetRepeat(-1, 0xF000U, 5, 1);
    func_00186358(-1, 0xF0F0);
}

/* Controller setup state machine (PadRecord.setupState). */
#define PAD_SETUP_PROBE 0
#define PAD_TYPE_DIGITAL 0x40

#define PAD_SETUP_SET_MAIN_MODE 0x41
#define PAD_SETUP_WAIT_MAIN_MODE 0x42
#define PAD_TYPE_DUALSHOCK 0x70

#define PAD_SETUP_WAIT_ALIGN 0x71
#define PAD_SETUP_PRESSURE_INFO 0x80
#define PAD_SETUP_PRESSURE_ENTER 0x81
#define PAD_SETUP_WAIT_PRESSURE 0x82
#define PAD_SETUP_READY 0xff
/* scePadGetState results. */
#define PAD_STATE_ERROR 7
#define PAD_STATE_STABLE 6
#define PAD_PORT_COUNT 2

#define PAD_STATE_EXECCMD 5
#define PAD_TERM_ID_DIGITAL 4

#define PAD_TYPE_MASK 0xf0
#define PAD_TYPE_MOUSE 0x10
#define PAD_TYPE_NEGCON 0x20

#define PAD_TYPE_ANALOG_JOYSTICK 0x50

#define PAD_PACKET_ID_PRESSURE 0x79

#define PAD_ANALOG_CENTER 128
#define PAD_FULL_PRESSURE 255

int func_002F5AD8(int port, int slot);
int func_002F5F00(int port, int slot, int term, int offset);
int func_002F6038(int port, int slot, int mode, int lock);
int func_002F5C40(int port, int slot);
int func_002F5CD0(int port, int slot, int actuator, int term);
int func_002F61B8(int port, int slot, unsigned char *alignment);
int func_002F63F0(int port, int slot);
int func_002F6470(int port, int slot);
int func_002F5A60(int port, int slot, unsigned char *packet);
void func_002F60F0(int port, int slot, unsigned char *actuator);
extern unsigned char D_004B3460[];

/* Reads both controller ports once per frame: runs the port setup state machine (probe, digital or analog mode,
 * pressure, actuator alignment), decodes the raw packet into PadData, and updates the pressed, released, held and
 * repeat words of each port. */
void xglPadRead(void) {
    int port;
    unsigned char button_bits;
    int button_index;

    for (port = 0; port < PAD_PORT_COUNT; ++port) {
        PadRecord *pad;
        int buttons;
        int directions;
        unsigned short stick;
        unsigned short axisZeroDeadZone;
        int connection;

        pad = &PadData[port];
        buttons = 0;
        connection = func_002F5AD8(port, 0);
        pad->connectionState = connection;
        if (pad->connectionState == 0 || pad->connectionState == PAD_STATE_ERROR ||
            (pad->setupState == PAD_SETUP_READY && pad->connectionState != PAD_STATE_STABLE &&
             pad->connectionState != PAD_STATE_EXECCMD && pad->connectionState != PAD_PORT_COUNT)) {
            pad->setupState = PAD_SETUP_PROBE;
        }

        switch (pad->setupState) {
        case PAD_SETUP_PROBE:
        probe:
            pad->modeState = 0;
            pad->analogState = 0;
            pad->heldAndPressed = 0;
            pad->pressureState = 0;
            pad->actuatorLow = 0;
            pad->actuatorHigh = 0;
            pad->axisState = 0;
            if (pad->connectionState == PAD_STATE_STABLE || pad->connectionState == PAD_PORT_COUNT) {
                int modeReply = func_002F5F00(port, 0, 1, 0);

                if (modeReply) {
                    pad->modeId = func_002F5F00(port, 0, 2, 0);
                    if (modeReply == PAD_TERM_ID_DIGITAL) {
                        pad->setupState = PAD_TYPE_DIGITAL;
                    } else if (modeReply == PAD_STATE_ERROR) {
                        pad->setupState = PAD_TYPE_DUALSHOCK;
                        goto actuator_align;
                    } else {
                        pad->setupState = PAD_SETUP_READY;
                        break;
                    }
                } else {
                    break;
                }
            } else {
                break;
            }
        case PAD_TYPE_DIGITAL:
            if (func_002F5F00(port, 0, PAD_TERM_ID_DIGITAL, -1)) {
                pad->setupState = PAD_SETUP_SET_MAIN_MODE;
            } else {
                pad->setupState = PAD_SETUP_READY;
                break;
            }
        case PAD_SETUP_SET_MAIN_MODE:
            if (func_002F6038(port, 0, 1, 3) != 1) {
                break;
            }
            pad->setupState = PAD_SETUP_WAIT_MAIN_MODE;
        case PAD_SETUP_WAIT_MAIN_MODE:
            switch (func_002F5C40(port, 0)) {
            case 1:
                pad->setupState = PAD_SETUP_SET_MAIN_MODE;
                break;
            case 0:
                pad->setupState = PAD_SETUP_PROBE;
                goto probe;
            }
            break;
        case PAD_TYPE_DUALSHOCK:
        actuator_align:
            pad->actuatorCount = func_002F5CD0(port, 0, -1, 0);
            if (pad->actuatorCount) {
                if (!func_002F61B8(port, 0, D_004B3460)) {
                    break;
                }
                pad->setupState = PAD_SETUP_WAIT_ALIGN;
            } else {
                pad->setupState = PAD_SETUP_READY;
            }
        case PAD_SETUP_WAIT_ALIGN:
            if (pad->connectionState == PAD_STATE_EXECCMD) {
                break;
            }
            pad->setupState = PAD_SETUP_PRESSURE_INFO;
        case PAD_SETUP_PRESSURE_INFO:
            if (func_002F63F0(port, 0) != 1) {
                pad->setupState = PAD_SETUP_READY;
                break;
            }
            pad->setupState = PAD_SETUP_PRESSURE_ENTER;
        case PAD_SETUP_PRESSURE_ENTER:
            if (func_002F6470(port, 0) != 1) {
                break;
            }
            pad->setupState = PAD_SETUP_WAIT_PRESSURE;
        case PAD_SETUP_WAIT_PRESSURE:
            switch (func_002F5C40(port, 0)) {
            case 1:
                pad->setupState = PAD_SETUP_PRESSURE_ENTER;
                break;
            case 0:
                pad->setupState = PAD_SETUP_READY;
                break;
            }
            if (pad->setupState != PAD_SETUP_READY) {
                break;
            }
        case PAD_SETUP_READY:
            func_002F5A60(port, 0, pad->packet);
            pad->mode = pad->packet[1];
            if (pad->actuatorCount) {
                if (pad->actuatorMode) {
                    pad->actuator[0] = 0;
                    pad->actuator[1] = 0;
                    pad->actuator[2] = 0;
                    pad->actuator[3] = 0;
                    pad->actuator[4] = 0;
                    pad->actuator[5] = 0;
                }
                func_002F60F0(port, 0, pad->actuator);
                pad->actuator[0] = 0;
                pad->actuator[1] = 0;
                pad->actuator[2] = 0;
                pad->actuator[3] = 0;
                pad->actuator[4] = 0;
                pad->actuator[5] = 0;
            }
            if (pad->packet[0] == 0) {
                switch (pad->packet[1] & PAD_TYPE_MASK) {
                case PAD_TYPE_MOUSE:
                    pad->position[2] = pad->packet[4];
                    pad->position[3] = pad->packet[5];
                    pad->position[0] = pad->position[0] + pad->packet[4];
                    pad->position[1] = pad->position[1] + pad->packet[5];
                    buttons = ((pad->packet[3] & 0x0c) ^ 0x0c) << 3;
                    break;
                case PAD_TYPE_NEGCON:
                    buttons = ~(pad->packet[3] + (pad->packet[2] << 8)) & 0xffff;
                    pad->position[0] = pad->packet[4];
                    pad->position[1] = pad->packet[5];
                    pad->position[2] = pad->packet[6];
                    pad->position[3] = pad->packet[7];
                    break;
                case 0x60:
                    buttons = (unsigned short) ~(pad->packet[3] + (pad->packet[2] << 8));
                    pad->position[0] = pad->packet[4] + pad->position[2];
                    pad->position[1] = pad->packet[6] + pad->position[3];
                    if ((buttons & 0x6008) == 0x6008) {
                        pad->position[2] = -96 - pad->position[0];
                        pad->position[3] = 120 - pad->position[1];
                    }
                    break;
                case 0xe0:
                    pad->position[0] = pad->packet[4];
                    pad->position[1] = pad->packet[6];
                    buttons = ~(pad->packet[3] + (pad->packet[2] << 8)) & 0xffff;
                    break;
                case 0x30:
                case PAD_TYPE_DIGITAL:
                    buttons = ~(pad->packet[3] + (pad->packet[2] << 8)) & 0xffff;
                    break;
                case PAD_TYPE_ANALOG_JOYSTICK:
                case PAD_TYPE_DUALSHOCK: {
                    int axis;

                    axisZeroDeadZone = pad->axisDeadZone[0];
                    axis = pad->packet[4] + PAD_ANALOG_CENTER;
                    pad->position[1] = pad->packet[5] + PAD_ANALOG_CENTER;
                    pad->position[2] = pad->packet[6] + PAD_ANALOG_CENTER;
                    pad->position[3] = pad->packet[7] + PAD_ANALOG_CENTER;
                    pad->horizontalPressure = pad->packet[8] - pad->packet[9];
                    pad->verticalPressure = pad->packet[11] - pad->packet[10];
                    pad->pressure[0] = pad->packet[12];
                    pad->pressure[1] = pad->packet[13];
                    pad->pressure[2] = pad->packet[14];
                    pad->pressure[3] = pad->packet[15];
                    pad->pressure[4] = pad->packet[16];
                    pad->pressure[5] = pad->packet[17];
                    pad->pressure[6] = pad->packet[18];
                    pad->pressure[7] = pad->packet[19];
                    pad->position[0] = axis;
                    pad->axis[0] = axis;
                    if (-axisZeroDeadZone < (signed char) axis && (signed char) axis < axisZeroDeadZone) {
                        pad->axis[0] = 0;
                    }
                    pad->axis[1] = pad->position[1];
                    if (-(int) pad->axisDeadZone[1] < pad->position[1] &&
                        pad->position[1] < pad->axisDeadZone[1]) {
                        pad->axis[1] = 0;
                    }
                    pad->axis[2] = pad->position[2];
                    if (-(int) pad->axisDeadZone[2] < pad->position[2] &&
                        pad->position[2] < pad->axisDeadZone[2]) {
                        pad->axis[2] = 0;
                    }
                    pad->axis[3] = pad->position[3];
                    if (-(int) pad->axisDeadZone[3] < pad->position[3] &&
                        pad->position[3] < pad->axisDeadZone[3]) {
                        pad->axis[3] = 0;
                    }
                    buttons = ~(pad->packet[3] + (pad->packet[2] << 8)) & 0xffff;
                    break;
                }
                case 0x80:
                    continue;
                }
            }
            break;
        }
        if (pad->packet[1] != PAD_PACKET_ID_PRESSURE) {
            int digital_horizontal;
            int digital_vertical;
            int triangle_released;
            int circle_released;
            int cross_released;
            int square_released;
            int l1_released;
            int r1_released;
            int l2_released;
            int r2_released;
            int first_buttons;
            int up_released;
            int right_released;
            int down_released;
            int left_released;
            int second_buttons;

            first_buttons = pad->packet[2];
            second_buttons = pad->packet[3];
            right_released = first_buttons & 0x20;
            down_released = first_buttons & 0x40;
            left_released = first_buttons & 0x80;
            up_released = first_buttons & 0x10;
            digital_horizontal = right_released ? 0 : PAD_FULL_PRESSURE;
            digital_vertical = down_released ? 0 : PAD_FULL_PRESSURE;
            if (!left_released) {
                digital_horizontal -= PAD_FULL_PRESSURE;
            }
            r2_released = second_buttons & 2;
            triangle_released = second_buttons & 0x10;
            circle_released = second_buttons & 0x20;
            cross_released = second_buttons & 0x40;
            square_released = second_buttons & 0x80;
            l1_released = second_buttons & 4;
            r1_released = second_buttons & 8;
            l2_released = second_buttons & 1;
            triangle_released = triangle_released != 0;
            circle_released = circle_released != 0;
            cross_released = cross_released != 0;
            square_released = square_released != 0;
            l1_released = l1_released != 0;
            r1_released = r1_released != 0;
            r2_released = r2_released != 0;
            if (!up_released) {
                digital_vertical -= PAD_FULL_PRESSURE;
            }
            pad->horizontalPressure = digital_horizontal;
            pad->verticalPressure = digital_vertical;
            pad->pressure[0] = triangle_released - 1;
            pad->pressure[1] = circle_released - 1;
            pad->pressure[2] = cross_released - 1;
            pad->pressure[3] = square_released - 1;
            pad->pressure[4] = l1_released - 1;
            pad->pressure[5] = r1_released - 1;
            pad->pressure[6] = l2_released - 1;
            pad->pressure[7] = r2_released - 1;
        }

        stick = (pad->position[2] < -pad->horizontalDeadZone) ? PAD_LEFT : 0;
        if (pad->position[2] > pad->horizontalDeadZone) {
            stick |= PAD_RIGHT;
        }
        if (pad->position[3] < -pad->verticalDeadZone) {
            stick |= PAD_UP;
        }
        if (pad->position[3] > pad->verticalDeadZone) {
            stick |= PAD_DOWN;
        }
        if (pad->position[0] < -pad->horizontalDeadZone) {
            stick |= 0x80;
        }
        if (pad->horizontalDeadZone < pad->position[0]) {
            stick |= 0x20;
        }
        if (pad->position[1] < -pad->verticalDeadZone) {
            stick |= 0x10;
        }
        if (pad->verticalDeadZone < pad->position[1]) {
            stick |= 0x40;
        }

        directions = buttons | (stick & 0xf000);
        button_bits = buttons & 0xff;
        buttons &= 0xff00;
        directions &= 0xff00;
        {
            unsigned char mapped = 0;

            for (button_index = 0; button_index < (int) sizeof(pad->buttonMap); ++button_index) {
                if (button_bits & 1) {
                    mapped |= pad->buttonMap[button_index];
                }
                button_bits >>= 1;
            }
            buttons |= mapped;
            directions |= mapped;
        }
        {
            int changed = buttons ^ pad->held;
            int direction_changed = directions ^ pad->directionHeld;
            unsigned short group_held = pad->groupHeld;
            int group_changed = stick ^ group_held;
            int pressed = buttons & changed;
            int direction_pressed = directions & direction_changed;
            int group_pressed = stick & group_changed;

            pad->released = changed & ~buttons;
            pad->repeated = pad->pressed = pressed;
            pad->held = buttons;
            pad->directionReleased = direction_changed & ~directions;
            pad->directionRepeated = pad->directionPressed = direction_pressed;
            pad->directionHeld = directions;
            pad->groupReleased = group_changed & ~stick;
            pad->groupRepeated = pad->groupPressed = group_pressed;
            pad->groupHeld = stick;
        }
        {
            int repeat_mask = pad->repeatMask;
            int repeat = directions & repeat_mask;

            if (repeat != 0 || (pad->groupRepeatMask & stick) != 0) {
                unsigned char repeat_count = pad->unmodeled_4e;

                if (pad->unmodeled_4e >= 0 && pad->repeatInterval < pad->unmodeled_4e) {
                    pad->repeated = buttons & repeat_mask;
                    pad->directionRepeated = repeat;
                    pad->groupRepeated = stick & pad->groupRepeatMask;
                    repeat_count = 0;
                    pad->unmodeled_4e = 0;
                }
                pad->unmodeled_4e = repeat_count + 1;
            } else {
                pad->unmodeled_4e = -pad->repeatDelay;
            }
        }
    }
}

/* .data, autolit: the port probe command bytes read by xglPadRead (func_002F61B8). */
unsigned char D_004B3460[16] = {
    0x00, 0x01, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* .data: the two pad records (port 0 and 1), zero until xglPadInitial fills them. */
PadRecord PadData[2] = { 0 };

/* .bss, autobss: the uninitialized data of this file, in address order. */
static unsigned char gPadDmaBuffer[512];
