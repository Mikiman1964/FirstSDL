#include <stdio.h>
#include "EmeraldMine.h"
#include "alien.h"
#include "mystd.h"
#include "sound.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlAlien
------------------------------------------------------------------------------
Beschreibung: Steuert einen Alien.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlAlien(uint32_t I) {
    uint32_t uXpos;
    uint32_t uYpos;
    int32_t  nRandom;
    uint32_t uCatchXpos;
    uint32_t uCatchYpos;
    uint32_t uManSelfStatus;

    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) || ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2) ) {
        // Alien kann vom Replikator geboren werden, dann hier nichts machen
        return;
    }
    if ((Playfield.pStatusAnimation[I] == ANIM_ALIEN_MOVED) || Playfield.bManDead || Playfield.bWellDone) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    } else {
        // Aus linearer Koordinate (I) die eigene X- und Y-Koordinate ausrechnen
        uXpos = I % Playfield.uLevel_X_Dimension;
        uYpos = I / Playfield.uLevel_X_Dimension;
        if (Playfield.bWheelRunning) {
            uCatchXpos = Playfield.uWheelRunningXpos;
            uCatchYpos = Playfield.uWheelRunningYpos;
        } else {
            uCatchXpos = Playfield.uManXpos;
            uCatchYpos = Playfield.uManYpos;
        }
        nRandom = randn(1,3);       // Ergibt Zufallszahl zwischen 1-3
        if (nRandom == 1) {         // X testen
            if (uCatchXpos > uXpos) {  // Ist Man-X-Koordinate > als eigene X-Koordinate ?
                // Versuche nach rechts zu laufen
                if (IS_SPACE(I + 1)) {  // Ist nach rechts frei?
                    SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT | ANIM_ALIEN_MOVED,ELEMENT_ALIEN);
                    PreparePlaySound(SOUND_ALIEN,I);
                } else if ((Playfield.pLevel[I + 1] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                    uManSelfStatus = Playfield.pStatusAnimation[I + 1] & 0xFF000000;
                    // Kann (stehender/blockierter) Man erwischt werden?
                    if ((Playfield.pStatusAnimation[I + 1] == ANIM_STAND) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_LEFT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_RIGHT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_UP) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_DOWN)) {
                        // SDL_Log("Alien kills man -> right");
                        Playfield.pLevel[I] = ELEMENT_ALIEN_KILLS_MAN;
                        Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_RIGHT | ANIM_AVOID_DOUBLE_CONTROL;
                        Playfield.pLevel[I + 1] = ELEMENT_MAN_DIES;
                        Playfield.pStatusAnimation[I + 1] = ANIM_MAN_DIES_P1 | ANIM_AVOID_DOUBLE_CONTROL;
                        Playfield.bManDead = true;
                        PreparePlaySound(SOUND_MAN_CRIES,I);
                    }
                } else {                        // rechts ist nicht frei
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                }
            } else if (uCatchXpos < uXpos) {
                // Versuche nach links zu laufen
                if (IS_SPACE(I - 1)) {  // Ist nach links frei?
                    SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT | ANIM_ALIEN_MOVED,ELEMENT_ALIEN);
                    PreparePlaySound(SOUND_ALIEN,I);
                } else if ((Playfield.pLevel[I - 1] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                    uManSelfStatus = Playfield.pStatusAnimation[I - 1] & 0xFF000000;
                    // Kann (stehender/blockierter) Man erwischt werden?
                    if ((Playfield.pStatusAnimation[I - 1] == ANIM_STAND) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_LEFT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_RIGHT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_UP) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_DOWN)) {
                        // SDL_Log("Alien kills man - > left");
                        Playfield.pLevel[I] = ELEMENT_ALIEN_KILLS_MAN;
                        Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_LEFT;
                        Playfield.pLevel[I - 1] = ELEMENT_MAN_DIES;
                        Playfield.pStatusAnimation[I - 1] = ANIM_MAN_DIES_P1;
                        Playfield.bManDead = true;
                        PreparePlaySound(SOUND_MAN_CRIES,I);
                    }
                } else {                        // links ist nicht frei
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                }
            } else {                            // Steht bereits auf richtiger Koordinate
                Playfield.pStatusAnimation[I] = ANIM_STAND;    // gibt es später nicht mehr
            }
        } else if (nRandom == 2) {  // Y testen
            if (uCatchYpos > uYpos) {  // Ist Man-Y-Koordinate > als eigene Y-Koordinate ?
                // Versuche nach unten zu laufen
                if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {  // Ist nach unten frei?
                    SetElementToNextPosition(I,ANIM_DOWN,ANIM_CLEAN_UP | ANIM_ALIEN_MOVED,ELEMENT_ALIEN);
                    PreparePlaySound(SOUND_ALIEN,I);
                } else if ((Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                    uManSelfStatus = Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] & 0xFF000000;
                    // Kann (stehender/blockierter) Man erwischt werden?
                    if ((Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_LEFT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_RIGHT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_UP) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_DOWN)) {
                        // SDL_Log("Alien kills man - > down");
                        Playfield.pLevel[I] = ELEMENT_ALIEN_KILLS_MAN;
                        Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_DOWN | ANIM_AVOID_DOUBLE_CONTROL;
                        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_MAN_DIES;
                        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_MAN_DIES_P1 | ANIM_AVOID_DOUBLE_CONTROL;
                        Playfield.bManDead = true;
                        PreparePlaySound(SOUND_MAN_CRIES,I);
                    }
                } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_ACIDPOOL) {   // Fällt Alien ins Säurebecken?
                        // SDL_Log("Alien falls in pool");
                        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
                        Playfield.pInvalidElement[I] = ELEMENT_ALIEN;
                        PreparePlaySound(SOUND_POOL_BLUB,I);
                        return;
                } else {                        // unten ist nicht frei
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                }
            } else if (uCatchYpos < uYpos) {
                // Versuche nach oben zu laufen
                if (IS_SPACE(I - Playfield.uLevel_X_Dimension)) {  // Ist nach oben frei?
                    SetElementToNextPosition(I,ANIM_UP,ANIM_CLEAN_DOWN | ANIM_ALIEN_MOVED,ELEMENT_ALIEN);
                    PreparePlaySound(SOUND_ALIEN,I);
                } else if ((Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                    uManSelfStatus = Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] & 0xFF000000;
                    // Kann (stehender/blockierter) Man erwischt werden?
                    if ((Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] == ANIM_STAND) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_LEFT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_RIGHT) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_UP) ||
                        (uManSelfStatus == ANIM_MAN_BLOCKED_DOWN)) {
                        // SDL_Log("Alien kills man - > up      man anim: 0x%08X",Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension]);
                        Playfield.pLevel[I] = ELEMENT_ALIEN_KILLS_MAN;
                        Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_UP;
                        Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = ELEMENT_MAN_DIES;
                        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_MAN_DIES_P1;
                        Playfield.bManDead = true;
                        PreparePlaySound(SOUND_MAN_CRIES,I);
                    }
                } else {                        // oben ist nicht frei
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                }
            } else {                            // Steht bereits auf richtiger Koordinate
                Playfield.pStatusAnimation[I] = ANIM_STAND;    // gibt es später nicht mehr
            }
        } else {                    // gar nicht laufen
            Playfield.pStatusAnimation[I] = ANIM_STAND;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlAlienKillsMan
------------------------------------------------------------------------------
Beschreibung: Steuert die Tötung des Mans durch einen Alien.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlAlienKillsMan(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    }
    // Ab hier: Nach Tötung des Mans den Alien auf ursprüngliche Man-Position setzen
    if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_UP) {
        Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = ELEMENT_ALIEN;
        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_LEFT) {
        Playfield.pLevel[I - 1] = ELEMENT_ALIEN;
        Playfield.pStatusAnimation[I - 1] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_RIGHT) {
        Playfield.pLevel[I + 1] = ELEMENT_ALIEN;
        Playfield.pStatusAnimation[I + 1] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_DOWN) {
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_ALIEN;
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
    }
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
}
