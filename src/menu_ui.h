#pragma once
#include <stddef.h>
#include "modloader.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { MENU_MOTION_COUNT=15 };
typedef struct {
    int value[MENU_MOTION_COUNT]; /* angles, Z, Y, up/down, 4 inversions, X gain/limit/deadzone/invert/enabled */
    int active,learning,controllerCount,controllerError,hookReady;
    char binding[2][96];
    char shortcut[48];
} TrackMenuModel;
typedef struct {
    int close,toggle,recenter,learn,clear,refresh,reset,cancel;
    unsigned changed;
    int value[MENU_MOTION_COUNT];
} TrackMenuResult;
int TrackGuiRuntimeInit(const MLApi* api);
int TrackMenuDraw(const MLImGui* context,const TrackMenuModel* model,TrackMenuResult* result);
#ifdef __cplusplus
}
#endif
