#include "EmeraldMine.h"
#include "explosion.h"
#include "megabomb.h"
#include "mystd.h"
#include "sound.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlMegaBomb
------------------------------------------------------------------------------
Beschreibung: Steuert eine Mega-Bombe.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlMegaBomb(uint32_t I) {
    uint8_t uFree;  // Richtung, in die Mega-Bombe rollen könnte: 0 = kann nicht rollen, 1 = kann links rollen, 2 = kann rechts rollen, 3 = kann links und rechts rollen
    uint16_t uHitElement;       // Element, welches getroffen wird
    uint32_t uHitCoordinate;    // Lineare Koordinate des getroffenen Elements

    uHitCoordinate = I + Playfield.uLevel_X_Dimension;
    uHitElement = Playfield.pLevel[uHitCoordinate];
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
    if (    ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) ||
            ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2)  ) {
        // Mega-Bombe kann vom Replikator geboren werden, dann hier nichts machen
        return;
    } else if (IS_SPACE(uHitCoordinate)) {   // Ist nach unten frei?
        SetElementToNextPosition(I,ANIM_DOWN,ANIM_DOWN_SELF | ANIM_CLEAN_UP,ELEMENT_MEGABOMB);
    } else if (uHitElement == ELEMENT_ACIDPOOL) {   // Fällt Mega-Bombe ins Säurebecken?
        // SDL_Log("Mega-Bomb falls in pool");
        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
        Playfield.pInvalidElement[I] = ELEMENT_MEGABOMB;
        PreparePlaySound(SOUND_POOL_BLUB,I);
        return;
    } else {                            // Unten ist nicht frei
        // Mega-Bombe bleibt zunächst auf Platz liegen
        if ( (Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_DOWN_SELF) {
            // Mega-Bombe fällt auf Etwas
            ControlCentralMegaExplosion(I);
            PreparePlaySound(SOUND_EXPLOSION,I);
            return;
        }
        if ((Playfield.uRollUnderground[uHitElement] & CHECKROLL_MEGABOMB) != 0) {
            uFree = GetFreeRollDirections(I);
            if (uFree == 1) {   // Mega-Bombe kann links rollen
                SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_MEGABOMB);
            } else if (uFree == 2) {    // Mega-Bombe kann rechts rollen
                SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_MEGABOMB);
            } else if (uFree == 3) {    // Mega-Bombe kann in beide Richtungen rollen
                // Hier entscheiden, ob links oder rechts gerollt wird
                if (randn(0,1) == 0) {  // links
                    SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_MEGABOMB);
                } else {                // rechts
                    SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_MEGABOMB);
                }
            }
        // Ab hier prüfen, ob Megabombe durch Laufband bewegt werden kann
        } else if ((IS_SPACE(I - 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_LEFT)))) {
            SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_MEGABOMB);
        } else if ((IS_SPACE(I + 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_RIGHT)))) {
            SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_MEGABOMB);
        } else {
            // SDL_Log("Megabomb sleeps, Hitelement = %x",uHitElement);
        }
    }
}
