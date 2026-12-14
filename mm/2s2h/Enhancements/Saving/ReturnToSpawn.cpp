// ComboShip: Majora's Mask version of Ship of Harkinian's "Better Save Menu" choices. With the option on, pressing B in
// the pause menu opens the save prompt, and on that prompt:
//   Z = Restart: back to the entrance of the dungeon you are in, or to the last entrance you went through.
//   R = Return to Spawn: back to South Clock Town.
// It gets Link out of a spot he is stuck in without resetting the game.
#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"
#include "2s2h/BenGui/Notification.h"
#include "SavingEnhancements.h"

extern "C" {
#include <variables.h>
#include <functions.h>
}

#define CVAR_NAME "gEnhancements.Saving.ReturnToSpawn"
#define CVAR CVarGetInteger(CVAR_NAME, 0)

namespace {

s32 sPendingEntrance = -1;
bool sHintShown = false;

s32 DungeonEntrance(s16 sceneId) {
    switch (sceneId) {
        case SCENE_MITURIN:
        case SCENE_MITURIN_BS:
            return ENTRANCE(WOODFALL_TEMPLE, 0);
        case SCENE_HAKUGIN:
        case SCENE_HAKUGIN_BS:
            return ENTRANCE(SNOWHEAD_TEMPLE, 0);
        case SCENE_SEA:
        case SCENE_SEA_BS:
            return ENTRANCE(GREAT_BAY_TEMPLE, 0);
        case SCENE_INISIE_N:
            return ENTRANCE(STONE_TOWER_TEMPLE, 0);
        case SCENE_INISIE_R:
        case SCENE_INISIE_BS:
            return ENTRANCE(STONE_TOWER_TEMPLE_INVERTED, 0);
        default:
            return -1;
    }
}

} // namespace

// Called from the pause menu's save prompt. toSpawn: true = South Clock Town, false = restart the area.
extern "C" void ReturnToSpawn_Request(int toSpawn) {
    if (gPlayState == nullptr) {
        return;
    }
    if (toSpawn) {
        sPendingEntrance = ENTRANCE(SOUTH_CLOCK_TOWN, 0);
    } else {
        s32 dungeon = DungeonEntrance(gPlayState->sceneId);
        sPendingEntrance = dungeon >= 0 ? dungeon : gSaveContext.save.entrance;
    }
}

extern "C" int ReturnToSpawn_Enabled(void) {
    return CVAR ? 1 : 0;
}

static void RegisterReturnToSpawn() {
    // Opens the save prompt with B, like "Pause Menu Save" does.
    COND_VB_SHOULD(VB_SAVE_ON_B_BUTTON_IN_PAUSE_MENU, CVAR, {
        Input* input = CONTROLLER1(&gPlayState->state);
        if (SavingEnhancements_CanSave() && CHECK_BTN_ALL(input->press.button, BTN_B)) {
            *should = true;
        }
    });

    COND_HOOK(OnGameStateUpdate, CVAR, []() {
        if (gPlayState == nullptr) {
            sPendingEntrance = -1;
            return;
        }
        PauseContext* pauseCtx = &gPlayState->pauseCtx;
        if (pauseCtx->state == PAUSE_STATE_SAVEPROMPT) {
            if (!sHintShown) {
                sHintShown = true;
                Notification::Emit({
                    .message = "Z: reiniciar la zona  |  R: volver a Ciudad Reloj",
                    .remainingTime = 6.0f,
                    .mute = true,
                });
            }
        } else {
            sHintShown = false;
        }
        // Waits until the pause menu has fully closed, then sends Link there.
        if (sPendingEntrance < 0 || pauseCtx->state != PAUSE_STATE_OFF ||
            gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
            return;
        }
        gPlayState->nextEntrance = (u16)sPendingEntrance;
        gSaveContext.nextCutsceneIndex = 0;
        gSaveContext.respawnFlag = 0;
        gPlayState->transitionTrigger = TRANS_TRIGGER_START;
        gPlayState->transitionType = TRANS_TYPE_FADE_BLACK;
        sPendingEntrance = -1;
    });
}

static RegisterShipInitFunc initFunc(RegisterReturnToSpawn, { CVAR_NAME });
