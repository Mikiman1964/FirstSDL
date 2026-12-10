#include "EmeraldMine.h"
#include "emerald.h"
#include "explosion.h"
#include "mystd.h"
#include "nut.h"
#include "sound.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlNut
------------------------------------------------------------------------------
Beschreibung: Steuert eine Nuss.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlNut(uint32_t I) {
    uint8_t uFree;  // Richtung, in die Nut rollen könnte: 0 = kann nicht rollen, 1 = kann links rollen, 2 = kann rechts rollen, 3 = kann links und rechts rollen
    uint16_t uHitElement;       // Element, welches getroffen wird
    uint32_t uHitCoordinate;    // Lineare Koordinate des getroffenen Elements

    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_RIGHT) {
        Playfield.pStatusAnimation[I] = ANIM_MAN_PUSH_RIGHT2 | ANIM_RIGHT;
        return;
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_LEFT) {
        Playfield.pStatusAnimation[I] = ANIM_MAN_PUSH_LEFT2 | ANIM_LEFT;
        return;
    }

    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_RIGHT2) || ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_LEFT2) ) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }

    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) || ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2) ) {
        // Nut kann vom Replikator geboren werden, dann hier nichts machen
        return;
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_NUT_CRACK1) {
        // bei Knack-Phase 1 nur auf Phase 2 umschalten
        Playfield.pStatusAnimation[I] = ANIM_NUT_CRACK2;
    } else if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {   // Ist nach unten frei?
        SetElementToNextPosition(I,ANIM_DOWN,ANIM_DOWN_SELF | ANIM_CLEAN_UP,ELEMENT_NUT);
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_ACIDPOOL) {   // Fällt Nut ins Säurebecken?
        // SDL_Log("Nut falls in pool");
        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
        Playfield.pInvalidElement[I] = ELEMENT_NUT;
        PreparePlaySound(SOUND_POOL_BLUB,I);
        return;
    } else {                            // Unten ist nicht frei
        // Nut bleibt zunächst auf Platz liegen
        uHitCoordinate = I + Playfield.uLevel_X_Dimension;
        uHitElement = Playfield.pLevel[uHitCoordinate];
        if ( (Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_DOWN_SELF) {
            Playfield.pStatusAnimation[I] &= 0x00FFFFFF;
            PreparePlaySound(SOUND_NUT_FALL,I);
            if ( (uHitElement == ELEMENT_WALL_ROUND_PIKE) || (uHitElement == ELEMENT_STEEL_ROUND_PIKE) ) {
                // SDL_Log("Nut hits wall with pike");
                PreparePlaySound(SOUND_NUT_CRACK,I);
                Playfield.pStatusAnimation[I] = ANIM_NUT_CRACK2;
                Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreNutCracking;
                return;
            } else if ((uHitElement == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                // SDL_Log("Nut kills man");
                Playfield.pLevel[uHitCoordinate] = ELEMENT_MAN_DIES;
                Playfield.pStatusAnimation[uHitCoordinate] = ANIM_AVOID_DOUBLE_CONTROL | ANIM_MAN_DIES_P1;
                PreparePlaySound(SOUND_MAN_CRIES,I);
                Playfield.bManDead = true;
                return;
            } else if (uHitElement == ELEMENT_MINE_CONTACT) {
                // SDL_Log("Nut hit contact mine");
                ControlCentralExplosion(uHitCoordinate,ELEMENT_SPACE);
                PreparePlaySound(SOUND_EXPLOSION,I);
                return;
            }
        }
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        if (((Playfield.uRollUnderground[uHitElement] & CHECKROLL_NUT) != 0) || (Playfield.pPipeLevel[uHitCoordinate] != ELEMENT_SPACE)) {
            uFree = GetFreeRollDirections(I);
            if (uFree == 1) {   // Nut kann links rollen
                SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_NUT);
            } else if (uFree == 2) {    // Nut kann rechts rollen
                SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_NUT);
            } else if (uFree == 3) {    // Nut kann in beide Richtungen rollen
                // Hier entscheiden, ob links oder rechts gerollt wird
                if (randn(0,1) == 0) {  // links
                    SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_NUT);
                } else {                // rechts
                    SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_NUT);
                }
            }
        // Ab hier prüfen, ob Nut durch Laufband bewegt werden kann
        } else if ((IS_SPACE(I - 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_LEFT)))) {
            SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_NUT);
        } else if ((IS_SPACE(I + 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_RIGHT)))) {
            SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_NUT);
        } else {
            // SDL_Log("Nut sleeps, Hitelement = %x",uHitElement);
        }
    }
}
