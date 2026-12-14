// ComboShip: Majora's Mask version of Ship of Harkinian's "Better Save Menu". With the option on, B in the pause menu
// opens the save prompt (like "Pause Menu Save"). After answering it, the menu closes and a textbox asks:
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

enum class State { Idle, AskAfterUnpause, Asking, Warp };
State sState = State::Idle;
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

void Tick() {
    if (gPlayState == nullptr) {
        sState = State::Idle;
        return;
    }
    PlayState* play = gPlayState;
    MessageContext* msgCtx = &play->msgCtx;
    switch (sState) {
        case State::Idle:
            break;
        case State::AskAfterUnpause:
            // Wait for the pause menu to close completely.
            if (play->pauseCtx.state != PAUSE_STATE_OFF || msgCtx->msgMode != MSGMODE_NONE ||
                play->transitionTrigger != TRANS_TRIGGER_OFF) {
                break;
            }
            CustomMessage::StartTextbox("Continue?\n%g"
                                        "\xC3"
                                        "Continue\nRestart\nReturn to Spawn");
            sState = State::Asking;
            break;
        case State::Asking:
            if (msgCtx->currentTextId != CUSTOM_MESSAGE_ID && msgCtx->msgMode == MSGMODE_NONE) {
                sState = State::Idle; // closed some other way
                break;
            }
            if (Message_GetState(msgCtx) == TEXT_STATE_CHOICE && Message_ShouldAdvance(play)) {
                const s32 choice = msgCtx->choiceIndex;
                Audio_PlaySfx(NA_SE_SY_DECIDE);
                Message_CloseTextbox(play);
                if (choice == 1) {
                    s32 dungeon = DungeonEntrance(play->sceneId);
                    sWarpEntrance = dungeon >= 0 ? dungeon : gSaveContext.save.entrance;
                    sState = State::Warp;
                } else if (choice == 2) {
                    sWarpEntrance = ENTRANCE(SOUTH_CLOCK_TOWN, 0);
                    sState = State::Warp;
                } else {
                    sState = State::Idle;
                }
            }
            break;
        case State::Warp:
            if (msgCtx->msgMode != MSGMODE_NONE || play->transitionTrigger != TRANS_TRIGGER_OFF) {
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

// Called by the pause menu once the save prompt is answered.
extern "C" void ReturnToSpawn_AskAfterUnpause(void) {
    sState = State::AskAfterUnpause;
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
