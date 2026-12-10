#include "EmeraldMine.h"
#include "emerald.h"
#include "explosion.h"
#include "magicwall.h"
#include "man.h"
#include "mystd.h"
#include "sound.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlEmerald
------------------------------------------------------------------------------
Beschreibung: Steuert einen Emerald.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlEmerald(uint32_t I) {
    uint8_t uFree;              // Richtung, in die Emerald rollen könnte: 0 = kann nicht rollen, 1 = kann links rollen, 2 = kann rechts rollen, 3 = kann links und rechts rollen
    uint16_t uHitElement;       // Element, welches getroffen wird
    uint32_t uHitCoordinate;    // Lineare Koordinate des getroffenen Elements

    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    }
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_SINK_IN_MAGIC_WALL) {
        Playfield.pLevel[I] = ELEMENT_SPACE;    // Emerald ist in Magic Wall eingetaucht und wird zu Space
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        return;
    }
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BLITZ) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }
    if (    ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) ||
            ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2) ||
            ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_EMERALD_SHRINK) ) {
        // Emerald kann vom Replikator geboren werden, dann hier nichts machen
        // Emerald kann durch Man "geshrinkt" werden, dann hier auch nichts machen
        return;
    } else if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {   // Ist nach unten frei?
        SetElementToNextPosition(I,ANIM_DOWN,ANIM_DOWN_SELF | ANIM_CLEAN_UP,ELEMENT_EMERALD);
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_ACIDPOOL) {   // Fällt Emerald ins Säurebecken?
        // SDL_Log("Emerald falls in pool");
        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
        Playfield.pInvalidElement[I] = ELEMENT_EMERALD;
        PreparePlaySound(SOUND_POOL_BLUB,I);
        return;
    } else {                            // Unten ist nicht frei
        // Emerald bleibt zunächst auf Platz liegen
        uHitCoordinate = I + Playfield.uLevel_X_Dimension;
        uHitElement = Playfield.pLevel[uHitCoordinate];
        if ( (Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_DOWN_SELF) {
            Playfield.pStatusAnimation[I] &= 0x00FFFFFF;
            if ((uHitElement == ELEMENT_MAGIC_WALL) || (uHitElement == ELEMENT_MAGIC_WALL_STEEL)) { // Emerald trifft auf Magic wall
                if (Playfield.bMagicWallRunning) {
                    // SDL_Log("Emerald hit running magic wall");
                    Playfield.pStatusAnimation[I] = ANIM_SINK_IN_MAGIC_WALL;
                    ElementGoesMagicWall(I,ELEMENT_SAPPHIRE);
                    PreparePlaySound(SOUND_SQUEAK,I);
                } else if ((!Playfield.bMagicWallWasOn) && (Playfield.uTimeMagicWall > 0)) {
                    Playfield.pStatusAnimation[I] = ANIM_SINK_IN_MAGIC_WALL;
                    // SDL_Log("Emerald start magic wall");
                    Playfield.bMagicWallWasOn = true;
                    Playfield.uTimeMagicWallLeft = Playfield.uTimeMagicWall;
                    Playfield.bMagicWallRunning = true;
                    ElementGoesMagicWall(I,ELEMENT_SAPPHIRE);
                    PreparePlaySound(SOUND_SQUEAK,I);
                } else {
                    // SDL_Log("Emerald hit used magic wall");
                    PreparePlaySound(SOUND_PING,I);
                }
            } else if ((uHitElement == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                // SDL_Log("Emerald kills man");
                Playfield.pLevel[uHitCoordinate] = ELEMENT_MAN_DIES;
                Playfield.pStatusAnimation[uHitCoordinate] = ANIM_AVOID_DOUBLE_CONTROL | ANIM_MAN_DIES_P1;
                PreparePlaySound(SOUND_MAN_CRIES,I);
                Playfield.bManDead = true;
            } else if (uHitElement == ELEMENT_MINE_CONTACT) {
                // SDL_Log("Emerald hit contact mine");
                ControlCentralExplosion(uHitCoordinate,ELEMENT_SPACE);
                PreparePlaySound(SOUND_EXPLOSION,I);
            } else {
                PreparePlaySound(SOUND_PING,I);
            }
        }
        if (((Playfield.uRollUnderground[uHitElement] & CHECKROLL_EMERALD) != 0) || (Playfield.pPipeLevel[uHitCoordinate] != ELEMENT_SPACE)) {
            uFree = GetFreeRollDirections(I);
            if (uFree == 1) {   // Emerald kann links rollen
                SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_EMERALD);
            } else if (uFree == 2) {    // Emerald kann rechts rollen
                SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_EMERALD);
            } else if (uFree == 3) {    // Emerald kann in beide Richtungen rollen
                // Hier entscheiden, ob links oder rechts gerollt wird
                if (randn(0,1) == 0) {  // links
                    SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_EMERALD);
                } else {                // rechts
                    SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_EMERALD);
                }
            }
        // Ab hier prüfen, ob Emerald durch Laufband bewegt werden kann
        } else if ((IS_SPACE(I - 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_LEFT)))) {
            SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_EMERALD);
        } else if ((IS_SPACE(I + 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_RIGHT)))) {
            SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_EMERALD);
        } else {
            // SDL_Log("Emerald sleeps, Hitelement = %x",uHitElement);
        }
    }
}
