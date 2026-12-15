// ComboShip: Majora's Mask version of Ship of Harkinian's "Better Save Menu". With the option on, B in the pause menu
// opens the save prompt (like "Pause Menu Save"). After answering it, still paused, a textbox asks:
//   Continue         - keep playing
//   Restart          - back to the entrance of the dungeon you are in, or to the last entrance you went through
//   Return to Spawn  - back to South Clock Town
// It gets Link out of a spot he is stuck in without resetting the game.
#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"
#include "2s2h/CustomMessage/CustomMessage.h"
#include "SavingEnhancements.h"

extern "C" {
#include <variables.h>
#include <functions.h>
}

#define CVAR_NAME "gEnhancements.Saving.ReturnToSpawn"
#define CVAR CVarGetInteger(CVAR_NAME, 0)

namespace {

enum class State { Idle, Asking, Answered, Warp };
State sState = State::Idle;
s32 sChoice = -1;
s32 sWarpEntrance = -1;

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

// Runs every frame, also while paused (the textbox is shown on top of the pause menu).
void Tick() {
    if (gPlayState == nullptr) {
        sState = State::Idle;
        return;
    }
    PlayState* play = gPlayState;
    MessageContext* msgCtx = &play->msgCtx;
    switch (sState) {
        case State::Idle:
        case State::Answered:
            break;
        case State::Asking:
            if (Message_GetState(msgCtx) == TEXT_STATE_CHOICE && Message_ShouldAdvance(play)) {
                sChoice = msgCtx->choiceIndex;
                Audio_PlaySfx(NA_SE_SY_DECIDE);
                Message_CloseTextbox(play);
                if (sChoice == 1) {
                    s32 dungeon = DungeonEntrance(play->sceneId);
                    sWarpEntrance = dungeon >= 0 ? dungeon : gSaveContext.save.entrance;
                } else if (sChoice == 2) {
                    sWarpEntrance = ENTRANCE(SOUTH_CLOCK_TOWN, 0);
                } else {
                    sWarpEntrance = -1;
                }
                sState = State::Answered; // the pause menu reads the choice and closes
            }
            break;
        case State::Warp:
            // After the pause menu has fully closed.
            if (play->pauseCtx.state != PAUSE_STATE_OFF || msgCtx->msgMode != MSGMODE_NONE ||
                play->transitionTrigger != TRANS_TRIGGER_OFF) {
                break;
            }
            play->nextEntrance = (u16)sWarpEntrance;
            gSaveContext.nextCutsceneIndex = 0;
            gSaveContext.respawnFlag = 0;
            play->transitionTrigger = TRANS_TRIGGER_START;
            play->transitionType = TRANS_TYPE_FADE_BLACK;
            sState = State::Idle;
            break;
    }
}

} // namespace

extern "C" int ReturnToSpawn_Enabled(void) {
    return CVAR ? 1 : 0;
}

// Called by the pause menu once the save prompt is answered: shows the textbox on top of it.
extern "C" void ReturnToSpawn_ShowMenu(void) {
    CustomMessage::StartTextbox("Continue?\n%g"
                                "\xC3"
                                "Continue\nRestart\nReturn to Spawn");
    sChoice = -1;
    sState = State::Asking;
}

// -1 while the textbox waits for an answer; then 0 Continue, 1 Restart, 2 Return to Spawn (once).
extern "C" int ReturnToSpawn_PollChoice(void) {
    if (sState != State::Answered) {
        return -1;
    }
    s32 choice = sChoice;
    sState = sWarpEntrance >= 0 ? State::Warp : State::Idle;
    return choice;
}

static void RegisterReturnToSpawn() {
    // Opens the save prompt with B, like "Pause Menu Save" does.
    COND_VB_SHOULD(VB_SAVE_ON_B_BUTTON_IN_PAUSE_MENU, CVAR, {
        Input* input = CONTROLLER1(&gPlayState->state);
        if (SavingEnhancements_CanSave() && CHECK_BTN_ALL(input->press.button, BTN_B)) {
            *should = true;
        }
    });
    COND_HOOK(OnGameStateUpdate, CVAR, Tick);
}

static RegisterShipInitFunc initFunc(RegisterReturnToSpawn, { CVAR_NAME });
