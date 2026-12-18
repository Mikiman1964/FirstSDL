#include "config.h"
#include "EmeraldMine.h"
#include "emerald.h"
#include "explosion.h"
#include "gamecontroller.h"
#include "KeyboardMouse.h"
#include "loadlevel.h"
#include "man.h"
#include "mySDL.h"
#include "sapphire.h"
#include "sound.h"
#include "stone.h"
#include "teleporter.h"

MANKEY ManKey;
extern PLAYFIELD Playfield;
extern INPUTSTATES InputStates;
extern char ge_szElementNames[][64];
extern VIDEO Video;
extern CONFIG Config;
uint16_t g_uLastTouchElement = ELEMENT_NONE;


/*----------------------------------------------------------------------------
Name:           UpdateManKey
------------------------------------------------------------------------------
Beschreibung: Frischt die Tastaturabfrage für den Man auf.
              Ergebnisse werden in der Struktur ManKey.x abgelegt.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: ManKey.x, InputStates.x, PLayfield.x, Config.x, g_uLastTouchElement
------------------------------------------------------------------------------*/
void UpdateManKey(void) {
    MAN_DIRECTIONS ManDirections;

    UpdateInputStates();
    if (GetJoystickOrGameControllerStatus(&ManDirections) == 0) {     // Falls Device nicht abgefragt werden kann/soll, dann Keyboard nehmen
        if (ManDirections.bLeft) {
            ManKey.uDirection = MANKEY_LEFT;
        } else if (ManDirections.bRight) {
            ManKey.uDirection = MANKEY_RIGHT;
        } else if (ManDirections.bUp) {
            ManKey.uDirection = MANKEY_UP;
        } else if (ManDirections.bDown) {
            ManKey.uDirection = MANKEY_DOWN;
        } else {
            g_uLastTouchElement = ELEMENT_NONE;
            ManKey.uDirection = MANKEY_NONE;
        }
        ManKey.bFire = ManDirections.bFire;
        if (ManDirections.bExit) {
            ManKey.bExit = true;    // wird in RunGame() bestätigt
        }
        if (((ManDirections.bDynamite) || (InputStates.pKeyboardArray[SDL_SCANCODE_SPACE])) && (!Playfield.bManProtected)) {
            ManKey.uFireCount++;
            //SDL_Log("FireCount: %u",ManKey.uFireCount);
        } else {
            ManKey.uFireCount = 0;
        }
    } else {
        // Keyboard
        if (InputStates.pKeyboardArray[Config.uKeyboardScancodeLeft]) {
            ManKey.uDirection = MANKEY_LEFT;
        } else if (InputStates.pKeyboardArray[Config.uKeyboardScancodeRight]) {
            ManKey.uDirection = MANKEY_RIGHT;
        } else if (InputStates.pKeyboardArray[Config.uKeyboardScancodeUp]) {
            ManKey.uDirection = MANKEY_UP;
        } else if (InputStates.pKeyboardArray[Config.uKeyboardScancodeDown]) {
            ManKey.uDirection = MANKEY_DOWN;
        } else {
            g_uLastTouchElement = ELEMENT_NONE;
            ManKey.uDirection = MANKEY_NONE;
        }
        ManKey.bFire = (InputStates.pKeyboardArray[Config.uKeyboardScancodeFire]);
        // Zündung des Dynamits mit Feuertaste oder Space
        if ( (((ManKey.bFire) && (!Config.bStartDynamiteWithSpace)) || ((InputStates.pKeyboardArray [SDL_SCANCODE_SPACE]) && (Config.bStartDynamiteWithSpace)))  && (Playfield.uDynamitePos == 0xFFFFFFFF) && (ManKey.uDirection == MANKEY_NONE) && (!Playfield.bManProtected) ) {
            ManKey.uFireCount++;
            //SDL_Log("FireCount: %u",ManKey.uFireCount);
        } else {
            ManKey.uFireCount = 0;
        }
    }
    if (ManKey.uLastDirection != ManKey.uDirection) {
        if (ManKey.uDirection != MANKEY_NONE) {
            ManKey.uLastDirectionFrameCount = Playfield.uFrameCounter;
            ManKey.uLastActiveDirection = ManKey.uDirection;
        }
    }
    ManKey.uLastDirection = ManKey.uDirection;
}


/*----------------------------------------------------------------------------
Name:           ControlManDies
------------------------------------------------------------------------------
Beschreibung: Steuert den sterbenden Man.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
      Ausgang: -
Rückgabewert:  Richtung, in die Man gelaufen ist als Animation
Seiteneffekte: Playfield.x, Mankey.x
------------------------------------------------------------------------------*/
void ControlManDies(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
    } else if (Playfield.pStatusAnimation[I] == ANIM_MAN_DIES_P1) {
        Playfield.pStatusAnimation[I] = ANIM_MAN_DIES_P2;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MAN_DIES_P2) {
        Playfield.pLevel[I] = ELEMENT_SPACE;
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlManWithDynamiteOn
------------------------------------------------------------------------------
Beschreibung: Steuert das Kombi-Element Man/gezündetes Dynamit.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlManWithDynamiteOn(uint32_t I) {
    switch (Playfield.uDynamiteStatusAnim) {
        case (ANIM_DYNAMITE_START):
            Playfield.uDynamiteStatusAnim = ANIM_DYNAMITE_ON_P1;    // Von Start auf Phase 1 schalten
            PreparePlaySound(SOUND_DYNAMITE,I);
            // SDL_Log("%s: Start to P1",__FUNCTION__);
            break;
        case (ANIM_DYNAMITE_ON_P1):
            Playfield.uDynamiteStatusAnim = ANIM_DYNAMITE_ON_P2;    // Von Phase 1 auf 2 schalten
            PreparePlaySound(SOUND_DYNAMITE,I);
            // SDL_Log("%s: to P2",__FUNCTION__);
            break;
        case (ANIM_DYNAMITE_ON_P2):
            Playfield.uDynamiteStatusAnim = ANIM_DYNAMITE_ON_P3;    // Von Phase 2 auf 3 schalten
            PreparePlaySound(SOUND_DYNAMITE,I);
            // SDL_Log("%s: to P3",__FUNCTION__);
            break;
        case (ANIM_DYNAMITE_ON_P3):
            Playfield.uDynamiteStatusAnim = ANIM_DYNAMITE_ON_P4;    // Von Phase 3 auf 4 schalten
            PreparePlaySound(SOUND_DYNAMITE,I);
            // SDL_Log("%s: to P4",__FUNCTION__);
            break;
        case (ANIM_DYNAMITE_ON_P4):
            Playfield.uDynamiteStatusAnim = ANIM_STAND;
            Playfield.uDynamitePos = 0xFFFFFFFF;
            if ((Playfield.uManXpos + Playfield.uManYpos * Playfield.uLevel_X_Dimension) == I) {   // Ist Man auf selbst gezündeten Dynamit stehen geblieben?
                if (Playfield.uShieldCoinTimeLeft == 0) {
                    if (!Playfield.bManDead) { // Doppeltes Sterben/Schreien verhindern
                      Playfield.bManDead = true;
                      Playfield.pLevel[I] = ELEMENT_CENTRAL_EXPLOSION;
                      PreparePlaySound(SOUND_MAN_CRIES,I);
                    }
                } else { // Man bleibt am Leben und sprengt einen Kreis um sich herum.
                    ControlCircleExplosion(I);
                }
            }
            if (!Playfield.bManDead) {
                PreparePlaySound(SOUND_EXPLOSION,I);
            }
            break;
        default:
            SDL_Log("%s: Warning, unhandled status: 0x%x",__FUNCTION__,Playfield.pStatusAnimation[I] & 0xFF000000);
            break;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlMan
------------------------------------------------------------------------------
Beschreibung: Steuert den Man.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
               uDirection, uint8_t, Richtung, in die Man laufen möchte
      Ausgang: -
Rückgabewert:  Richtung, in die Man gelaufen ist als Animation
Seiteneffekte: Playfield.x, ManKey.x, Config.x, g_uLastTouchElement
------------------------------------------------------------------------------*/
uint32_t ControlMan(uint32_t I, uint8_t uDirection) {
    uint32_t uRetDirection;
    uint32_t uDangerousPosition[4];
    uint16_t uDangerousElement[4];
    uint32_t K;

    uRetDirection = ANIM_STAND;
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_GOES_ENDDOOR) {
        Playfield.pLevel[I] = ELEMENT_SPACE;
    }
    if ((Playfield.bManDead) || (Playfield.bWellDone))  {
        g_uLastTouchElement = ELEMENT_NONE;
        return uRetDirection;
    }
    if ((!Playfield.bManProtected) && (IsDangerousEnemyAround(I,uDangerousPosition,uDangerousElement))) {
        if (Playfield.uShieldCoinTimeLeft == 0) {
            if (!Playfield.bManDead) {  // Doppeltes Sterben/Schreien verhindern
                Playfield.pLevel[I] = ELEMENT_CENTRAL_EXPLOSION;
                Playfield.bManDead = true;
                PreparePlaySound(SOUND_MAN_CRIES,I);
            }
            g_uLastTouchElement = ELEMENT_NONE;
            return uRetDirection;
        } else {    // Man hat noch Schutzschild aktiv
            for (K = 0; K < 4; K++) {
                if (uDangerousPosition[K] != 0xFFFFFFFF) {
                    if (uDangerousElement[K] == ELEMENT_MINE_LEFT) {   // Mine oder Standmine
                        Playfield.pLevel[uDangerousPosition[K]] = ELEMENT_CENTRAL_EXPLOSION;
                    } else {
                        Playfield.pLevel[uDangerousPosition[K]] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                    }
                }
            }
        }
    }
    if ((ManKey.uFireCount > (4 * 16)) && (Playfield.uDynamiteCount > 0)) { // Bei 6 zündet das Dynamit
        Playfield.uDynamiteCount--;
        ManKey.uFireCount = 0;
        Playfield.uDynamitePos = I;
        Playfield.uDynamiteStatusAnim = ANIM_DYNAMITE_START;
        PreparePlaySound(SOUND_DYNAMITE_START,I);
        g_uLastTouchElement = ELEMENT_NONE;
        return uRetDirection;
    }

    if ((Playfield.uTimeToPlay > 0) || (Playfield.bUnlimtedTime) || (Playfield.uShieldCoinTimeLeft > 0)) {
        Playfield.bPushStone = !Playfield.bPushStone;
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        switch (uDirection) {
            case (MANKEY_NONE):
                g_uLastTouchElement = ELEMENT_NONE;
                break;
            case (MANKEY_UP):
                if (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_SPACE) {  // Ist nach oben frei?
                    g_uLastTouchElement = ELEMENT_NONE;
                    if (!ManKey.bFire) {
                        if ((Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] & 0xFF000000) == ANIM_BLOCK_MAN) {
                            // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                            return uRetDirection;
                        }
                        // Befindet sich Man in einer Röhre?
                        if (Playfield.pPipeLevel[I] != ELEMENT_SPACE) {
                            // Kann er diese in die gewünschte Richtung verlassen?
                            if (!IsPipeWalkable(I,PIPE_FREE_UP)) {
                                // SDL_Log("%s: Man is blocked in pipe!",__FUNCTION__);
                                return uRetDirection;
                            }
                        }
                        // Versucht Man eine Röhre zu betreten?
                        if (Playfield.pPipeLevel[I - Playfield.uLevel_X_Dimension] != ELEMENT_SPACE) {
                            if (IsPipeWalkable(I - Playfield.uLevel_X_Dimension,PIPE_FREE_DOWN)) {
                                ManGoUp(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                                PreparePlaySound(SOUND_PIPE,I);
                                Playfield.bManProtected = true;
                                uRetDirection = ANIM_UP;
                            } else {
                                // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                                return uRetDirection;
                            }
                        } else {
                            ManGoUp(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                            PreparePlaySound(SOUND_MAN,I);
                            Playfield.bManProtected = false;
                            uRetDirection = ANIM_UP;
                        }
                    }
                } else {
                    uRetDirection = ManTouchElement(I,I - Playfield.uLevel_X_Dimension,ANIM_UP);
                }
                break;
            case (MANKEY_RIGHT):
                if (Playfield.pLevel[I + 1] == ELEMENT_SPACE) {  // Ist nach rechts frei?
                    g_uLastTouchElement = ELEMENT_NONE;
                    if (!ManKey.bFire) {
                        if ((Playfield.pStatusAnimation[I + 1] & 0xFF000000) == ANIM_BLOCK_MAN) {
                            // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                            return uRetDirection;
                        }
                        // Befindet sich Man in einer Röhre?
                        if (Playfield.pPipeLevel[I] != ELEMENT_SPACE) {
                            // Kann er diese in die gewünschte Richtung verlassen?
                            if (!IsPipeWalkable(I,PIPE_FREE_RIGHT)) {
                                // SDL_Log("%s: Man is blocked in pipe!",__FUNCTION__);
                                return uRetDirection;
                            }
                        }
                        // Versucht Man eine Röhre zu betreten?
                        if (Playfield.pPipeLevel[I + 1] != ELEMENT_SPACE) {
                            if (IsPipeWalkable(I + 1,PIPE_FREE_LEFT)) {
                                ManGoRight(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                                PreparePlaySound(SOUND_PIPE,I);
                                Playfield.bManProtected = true;
                                uRetDirection = ANIM_RIGHT;
                            } else {
                                // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                                return uRetDirection;
                            }
                        } else {
                            ManGoRight(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                            PreparePlaySound(SOUND_MAN,I);
                            Playfield.bManProtected = false;
                            uRetDirection = ANIM_RIGHT;
                        }
                    }
                } else {
                    uRetDirection = ManTouchElement(I,I + 1,ANIM_RIGHT);
                }
                break;
            case (MANKEY_DOWN):
                if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_SPACE) {  // Ist nach unten frei?
                    g_uLastTouchElement = ELEMENT_NONE;
                    if (!ManKey.bFire) {
                        if ((Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] & 0xFF000000) == ANIM_BLOCK_MAN) {
                            // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                            return uRetDirection;
                        }
                        // Befindet sich Man in einer Röhre?
                        if (Playfield.pPipeLevel[I] != ELEMENT_SPACE) {
                            // Kann er diese in die gewünschte Richtung verlassen?
                            if (!IsPipeWalkable(I,PIPE_FREE_DOWN)) {
                                // SDL_Log("%s: Man is blocked in pipe!",__FUNCTION__);
                                return uRetDirection;
                            }
                        }
                        // Versucht Man eine Röhre zu betreten?
                        if (Playfield.pPipeLevel[I + Playfield.uLevel_X_Dimension] != ELEMENT_SPACE) {
                            if (IsPipeWalkable(I + Playfield.uLevel_X_Dimension,PIPE_FREE_UP)) {
                                ManGoDown(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                                PreparePlaySound(SOUND_PIPE,I);
                                Playfield.bManProtected = true;
                                uRetDirection = ANIM_DOWN;
                            } else {
                                // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                                return uRetDirection;
                            }
                        } else {
                            ManGoDown(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                            PreparePlaySound(SOUND_MAN,I);
                            Playfield.bManProtected = false;
                            uRetDirection = ANIM_DOWN;
                        }
                    }
                } else {
                    uRetDirection = ManTouchElement(I,I + Playfield.uLevel_X_Dimension,ANIM_DOWN);
                }
                break;
            case (MANKEY_LEFT):
                if (Playfield.pLevel[I - 1] == ELEMENT_SPACE) {  // Ist nach links frei?
                    g_uLastTouchElement = ELEMENT_NONE;
                    if (!ManKey.bFire) {
                        if ((Playfield.pStatusAnimation[I - 1] & 0xFF000000) == ANIM_BLOCK_MAN) {
                            // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                            return uRetDirection;
                        }
                        // Befindet sich Man in einer Röhre?
                        if (Playfield.pPipeLevel[I] != ELEMENT_SPACE) {
                            // Kann er diese in die gewünschte Richtung verlassen?
                            if (!IsPipeWalkable(I,PIPE_FREE_LEFT)) {
                                // SDL_Log("%s: Man is blocked in pipe!",__FUNCTION__);
                                return uRetDirection;
                            }
                        }
                        // Versucht Man eine Röhre zu betreten?
                        if (Playfield.pPipeLevel[I - 1] != ELEMENT_SPACE) {
                            if (IsPipeWalkable(I - 1,PIPE_FREE_RIGHT)) {
                                ManGoLeft(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                                PreparePlaySound(SOUND_PIPE,I);
                                Playfield.bManProtected = true;
                                uRetDirection = ANIM_LEFT;
                            } else {
                                // SDL_Log("%s: Man is blocked!",__FUNCTION__);
                                return uRetDirection;
                            }
                        } else {
                            ManGoLeft(I,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                            PreparePlaySound(SOUND_MAN,I);
                            Playfield.bManProtected = false;
                            uRetDirection = ANIM_LEFT;
                        }
                    }
                } else {
                    uRetDirection = ManTouchElement(I,I - 1,ANIM_LEFT);
                }
                break;
        }
    } else {
        if (!Playfield.bWellDone) { // Nur Tötung einleiten, wenn Spiel noch nicht gewonnen
            Playfield.bManDead = true;
            PreparePlaySound(SOUND_MAN_CRIES,I);
            Playfield.pLevel[I] = ELEMENT_MAN_DIES;
            Playfield.pStatusAnimation[I] = ANIM_AVOID_DOUBLE_CONTROL | ANIM_MAN_DIES_P1;
        }
    }
    if ((Playfield.uDynamitePos != 0xFFFFFFFF) && ((Playfield.uManXpos + Playfield.uManYpos * Playfield.uLevel_X_Dimension) != Playfield.uDynamitePos)) {   // Steht Man nicht mehr selbst gezündeten Dynamit?
        // Da wo der man vorher mit Dynamit stand jetzt ein gezündetes Dynamit setzen
        Playfield.pLevel[Playfield.uDynamitePos] = ELEMENT_DYNAMITE_ON;
        Playfield.pStatusAnimation[Playfield.uDynamitePos] = Playfield.uDynamiteStatusAnim;
    }
    return uRetDirection;
}


/*----------------------------------------------------------------------------
Name:           ManTouchElement
------------------------------------------------------------------------------
Beschreibung: Man berührt bzw. will auf ein Element zulaufen.
Parameter
      Eingang: uActPos, uint32_t, aktuelle Position des Man
               uTouchPos, uint32_t, Position die berührt bzw. angelaufen wird
               uAnimation, uint32_t, gewünschte Animation des Man
      Ausgang: -
Rückgabewert:  uint32_t, tatsächlich ausgeführte Animation des Man
Seiteneffekte: Playfield.x, ge_szElementNames[], Video.DesktopDisplayMode.refresh_rate,
               ManKey.x, g_uLastTouchElement
------------------------------------------------------------------------------*/
uint32_t ManTouchElement(uint32_t uActPos, uint32_t uTouchPos, uint32_t uAnimation) {
    uint16_t uElement;      // Element, dass Man berührt bzw. anläuft
    uint32_t uRetAnimation;
    uint32_t uTouchStatus;
    uint32_t uTeleporterCoordinate;
    uint8_t  uChestIndex;

    uRetAnimation = ANIM_STAND;
    uElement = Playfield.pLevel[uTouchPos];
    uTouchStatus = Playfield.pStatusAnimation[uTouchPos] & 0xFF000000;
    if ((uTouchStatus == ANIM_BORN1) || (uTouchStatus == ANIM_BORN2)) {
        // SDL_Log("%s: element '%s' is born!",__FUNCTION__,ge_szElementNames[uElement]);
        g_uLastTouchElement = uElement;
        return uRetAnimation;
    }
    // Befindet sich Man in einer Röhre?
    if (Playfield.pPipeLevel[uActPos] != ELEMENT_SPACE) {
        // Kann er diese in die gewünschte Richtung verlassen bzw. agieren?
        switch (uAnimation) {
            case (ANIM_LEFT):
                if (!IsPipeWalkable(uActPos,PIPE_FREE_LEFT)) {
                    g_uLastTouchElement = uElement;
                    return uRetAnimation;
                }
                break;
            case (ANIM_RIGHT):
                if (!IsPipeWalkable(uActPos,PIPE_FREE_RIGHT)) {
                    g_uLastTouchElement = uElement;
                    return uRetAnimation;
                }
                break;
            case (ANIM_UP):
                if (!IsPipeWalkable(uActPos,PIPE_FREE_UP)) {
                    g_uLastTouchElement = uElement;
                    return uRetAnimation;
                }
                break;
            case (ANIM_DOWN):
                if (!IsPipeWalkable(uActPos,PIPE_FREE_DOWN)) {
                    g_uLastTouchElement = uElement;
                    return uRetAnimation;
                }
                break;
        }
    }
    switch (uElement) {
        case (ELEMENT_STONE):
        case (ELEMENT_NUT):
        case (ELEMENT_BOMB):
        case (ELEMENT_MEGABOMB):
            if (!ManKey.bFire) {
                if (uAnimation == ANIM_RIGHT) {
                    Playfield.pStatusAnimation[uActPos] = ANIM_MAN_PUSH_RIGHT;  // Falls Man gegen einen blockierten Gegenstand schiebt (durchdrehende Beine)
                    if ((IS_SPACE(uTouchPos + 1)) && Playfield.bPushStone && (uTouchStatus != ANIM_DOWN_SELF)) {
                        // ursprüngliche Man-Position mit Space besetzen
                        Playfield.pLevel[uActPos] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uActPos] = ANIM_STAND;
                        // Man auf neue Position setzen
                        Playfield.pLevel[uActPos + 1] = ELEMENT_MAN;
                        Playfield.pStatusAnimation[uActPos + 1]  = ANIM_RIGHT | ANIM_MAN_PUSH_RIGHT;
                        // Stein auf neue Position setzen
                        Playfield.pLevel[uActPos + 2] = uElement;
                        Playfield.pStatusAnimation[uActPos + 2]  = ANIM_RIGHT | ANIM_MAN_PUSH_RIGHT;
                        // Neue Man-Kooridiante setzen
                        Playfield.uManXpos++;
                        PreparePlaySound(SOUND_MAN_PUSH,uActPos + 1);
                        uRetAnimation = ANIM_RIGHT;
                    }
                } else if (uAnimation == ANIM_LEFT) {
                    Playfield.pStatusAnimation[uActPos] = ANIM_MAN_PUSH_LEFT; // Falls Man gegen einen blockierten Gegenstand schiebt (durchdrehende Beine)
                    if ((IS_SPACE(uTouchPos - 1)) && Playfield.bPushStone) {
                        // ursprüngliche Man-Position mit Space besetzen
                        Playfield.pLevel[uActPos] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uActPos] = ANIM_STAND;
                        // Man auf neue Position setzen
                        Playfield.pLevel[uActPos - 1] = ELEMENT_MAN;
                        Playfield.pStatusAnimation[uActPos - 1]  = ANIM_LEFT | ANIM_MAN_PUSH_LEFT;
                        // Stein auf neue Position setzen
                        Playfield.pLevel[uActPos - 2] = uElement;
                        Playfield.pStatusAnimation[uActPos - 2]  = ANIM_LEFT | ANIM_MAN_PUSH_LEFT;
                        // Neue Man-Kooridiante setzen
                        Playfield.uManXpos--;
                        PreparePlaySound(SOUND_MAN_PUSH,uActPos - 1);
                        uRetAnimation = ANIM_LEFT;
                    }
                }
            }
            break;
        /*
        case (ELEMENT_STONE_SINK):
        case (ELEMENT_STONE_SINK_SLOW):
            // Versinkender Stein (Treibsand) in Phase 1 kann noch geschoben werden
            // Wurde erstmal wieder auskommentiert, da bereits in Phase 1 bis zu 16 Pixel animiert wurden und dann quasi ein halb versunkener Stein aus dem Treibsand heraus gerollt werden kann.
            if ( ((uElement == ELEMENT_STONE_SINK) && (uTouchStatus == ANIM_STONE_QUICKSAND1)) || ((uElement == ELEMENT_STONE_SINK_SLOW) && (uTouchStatus == ANIM_STONE_SLOW_QUICKSAND1)) ) {
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        Playfield.pStatusAnimation[uActPos] = ANIM_MAN_PUSH_RIGHT;  // Falls Man gegen einen blockierten Gegenstand schiebt (durchdrehende Beine)
                        if ((IS_SPACE(uTouchPos + 1)) && Playfield.bPushStone && (uTouchStatus != ANIM_DOWN_SELF)) {
                            Playfield.pLevel[uTouchPos] = ELEMENT_STONE;
                            Playfield.pStatusAnimation[uTouchPos] = ANIM_STAND;
                            // ursprüngliche Man-Position mit Space besetzen
                            Playfield.pLevel[uActPos] = ELEMENT_SPACE;
                            Playfield.pStatusAnimation[uActPos] = ANIM_STAND;
                            // Man auf neue Position setzen
                            Playfield.pLevel[uActPos + 1] = ELEMENT_MAN;
                            Playfield.pStatusAnimation[uActPos + 1]  = ANIM_RIGHT | ANIM_MAN_PUSH_RIGHT;
                            // Stein auf neue Position setzen
                            Playfield.pLevel[uActPos + 2] = ELEMENT_STONE;
                            Playfield.pStatusAnimation[uActPos + 2]  = ANIM_RIGHT | ANIM_MAN_PUSH_RIGHT;
                            // Neue Man-Kooridiante setzen
                            Playfield.uManXpos++;
                            PreparePlaySound(SOUND_MAN_PUSH,uActPos + 1);
                            uRetAnimation = ANIM_RIGHT;
                        }
                    } else if (uAnimation == ANIM_LEFT) {
                        Playfield.pStatusAnimation[uActPos] = ANIM_MAN_PUSH_LEFT; // Falls Man gegen einen blockierten Gegenstand schiebt (durchdrehende Beine)
                        if ((IS_SPACE(uTouchPos - 1)) && Playfield.bPushStone) {
                            Playfield.pLevel[uTouchPos] = ELEMENT_STONE;
                            Playfield.pStatusAnimation[uTouchPos] = ANIM_STAND;
                            // ursprüngliche Man-Position mit Space besetzen
                            Playfield.pLevel[uActPos] = ELEMENT_SPACE;
                            Playfield.pStatusAnimation[uActPos] = ANIM_STAND;
                            // Man auf neue Position setzen
                            Playfield.pLevel[uActPos - 1] = ELEMENT_MAN;
                            Playfield.pStatusAnimation[uActPos - 1]  = ANIM_LEFT | ANIM_MAN_PUSH_LEFT;
                            // Stein auf neue Position setzen
                            Playfield.pLevel[uActPos - 2] = ELEMENT_STONE;
                            Playfield.pStatusAnimation[uActPos - 2]  = ANIM_LEFT | ANIM_MAN_PUSH_LEFT;
                            // Neue Man-Kooridiante setzen
                            Playfield.uManXpos--;
                            PreparePlaySound(SOUND_MAN_PUSH,uActPos - 1);
                            uRetAnimation = ANIM_LEFT;
                        }
                    }
                }
            }
            break;
        */
        case (ELEMENT_WHEEL):
            ControlWheels(uTouchPos);
            SetManArm(uActPos,uAnimation);
            break;
        case (ELEMENT_WHEEL_TIMEDOOR):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.uTimeDoorTimeLeft =  Playfield.uTimeDoorTime + 1;
                if (Playfield.uTimeDoorTime > 0) {
                    Playfield.bTimeDoorOpen = true;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_CONVEYORBELT_SWITCH_RED):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                switch (Playfield.uConveyorbeltRedState) {
                    case (ELEMENT_CONVEYORBELT_LEFT):
                    case (ELEMENT_CONVEYORBELT_RIGHT):
                        Playfield.uConveyorbeltRedState = ELEMENT_CONVEYORBELT_OFF;
                        break;
                    case (ELEMENT_CONVEYORBELT_OFF):
                        if (Playfield.uConveyorbeltRedDirection == ELEMENT_CONVEYORBELT_TO_LEFT) {
                            Playfield.uConveyorbeltRedState = ELEMENT_CONVEYORBELT_LEFT;
                            Playfield.uConveyorbeltRedDirection = ELEMENT_CONVEYORBELT_TO_RIGHT;
                        } else {
                            Playfield.uConveyorbeltRedState = ELEMENT_CONVEYORBELT_RIGHT;
                            Playfield.uConveyorbeltRedDirection = ELEMENT_CONVEYORBELT_TO_LEFT;
                        }
                        break;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_CONVEYORBELT_SWITCH_GREEN):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                switch (Playfield.uConveyorbeltGreenState) {
                    case (ELEMENT_CONVEYORBELT_LEFT):
                    case (ELEMENT_CONVEYORBELT_RIGHT):
                        Playfield.uConveyorbeltGreenState = ELEMENT_CONVEYORBELT_OFF;
                        break;
                    case (ELEMENT_CONVEYORBELT_OFF):
                        if (Playfield.uConveyorbeltGreenDirection == ELEMENT_CONVEYORBELT_TO_LEFT) {
                            Playfield.uConveyorbeltGreenState = ELEMENT_CONVEYORBELT_LEFT;
                            Playfield.uConveyorbeltGreenDirection = ELEMENT_CONVEYORBELT_TO_RIGHT;
                        } else {
                            Playfield.uConveyorbeltGreenState = ELEMENT_CONVEYORBELT_RIGHT;
                            Playfield.uConveyorbeltGreenDirection = ELEMENT_CONVEYORBELT_TO_LEFT;
                        }
                        break;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_CONVEYORBELT_SWITCH_BLUE):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                switch (Playfield.uConveyorbeltBlueState) {
                    case (ELEMENT_CONVEYORBELT_LEFT):
                    case (ELEMENT_CONVEYORBELT_RIGHT):
                        Playfield.uConveyorbeltBlueState = ELEMENT_CONVEYORBELT_OFF;
                        break;
                    case (ELEMENT_CONVEYORBELT_OFF):
                        if (Playfield.uConveyorbeltBlueDirection == ELEMENT_CONVEYORBELT_TO_LEFT) {
                            Playfield.uConveyorbeltBlueState = ELEMENT_CONVEYORBELT_LEFT;
                            Playfield.uConveyorbeltBlueDirection = ELEMENT_CONVEYORBELT_TO_RIGHT;
                        } else {
                            Playfield.uConveyorbeltBlueState = ELEMENT_CONVEYORBELT_RIGHT;
                            Playfield.uConveyorbeltBlueDirection = ELEMENT_CONVEYORBELT_TO_LEFT;
                        }
                        break;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_CONVEYORBELT_SWITCH_YELLOW):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                switch (Playfield.uConveyorbeltYellowState) {
                    case (ELEMENT_CONVEYORBELT_LEFT):
                    case (ELEMENT_CONVEYORBELT_RIGHT):
                        Playfield.uConveyorbeltYellowState = ELEMENT_CONVEYORBELT_OFF;
                        break;
                    case (ELEMENT_CONVEYORBELT_OFF):
                        if (Playfield.uConveyorbeltYellowDirection == ELEMENT_CONVEYORBELT_TO_LEFT) {
                            Playfield.uConveyorbeltYellowState = ELEMENT_CONVEYORBELT_LEFT;
                            Playfield.uConveyorbeltYellowDirection = ELEMENT_CONVEYORBELT_TO_RIGHT;
                        } else {
                            Playfield.uConveyorbeltYellowState = ELEMENT_CONVEYORBELT_RIGHT;
                            Playfield.uConveyorbeltYellowDirection = ELEMENT_CONVEYORBELT_TO_LEFT;
                        }
                        break;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_LIGHT_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.uTimeLightLeft = Playfield.uTimeLight;
                if (Playfield.uTimeLight > 0) {
                    Playfield.bLightOn = true;
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_SWITCH_REMOTEBOMB_UP):
            Playfield.bSwitchRemoteBombUp = true;
            SetManArm(uActPos,uAnimation);
            break;
        case (ELEMENT_SWITCH_REMOTEBOMB_DOWN):
            Playfield.bSwitchRemoteBombDown = true;
            SetManArm(uActPos,uAnimation);
            break;
        case (ELEMENT_SWITCH_REMOTEBOMB_LEFT):
            Playfield.bSwitchRemoteBombLeft = true;
            SetManArm(uActPos,uAnimation);
            break;
        case (ELEMENT_SWITCH_REMOTEBOMB_RIGHT):
            Playfield.bSwitchRemoteBombRight = true;
            SetManArm(uActPos,uAnimation);
            break;
        case (ELEMENT_SWITCH_REMOTEBOMB_IGNITION):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bSwitchRemoteBombIgnition = true;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_SWITCH_SWITCHDOOR):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bSwitchDoorImpluse = true;
                Playfield.bSwitchDoorState = !Playfield.bSwitchDoorState;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_MAGIC_WALL_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                if (!Playfield.bMagicWallRunning) {
                    Playfield.bMagicWallWasOn = false;  // Magic Wall zurücksetzen
                }
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_LIGHTBARRIER_RED_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bLightBarrierRedOn = !Playfield.bLightBarrierRedOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_LIGHTBARRIER_YELLOW_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bLightBarrierYellowOn = !Playfield.bLightBarrierYellowOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_LIGHTBARRIER_GREEN_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bLightBarrierGreenOn = !Playfield.bLightBarrierGreenOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_LIGHTBARRIER_BLUE_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bLightBarrierBlueOn = !Playfield.bLightBarrierBlueOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_REPLICATOR_RED_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bReplicatorRedOn = !Playfield.bReplicatorRedOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_REPLICATOR_YELLOW_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bReplicatorYellowOn = !Playfield.bReplicatorYellowOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_REPLICATOR_GREEN_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bReplicatorGreenOn = !Playfield.bReplicatorGreenOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_REPLICATOR_BLUE_SWITCH):
            if (g_uLastTouchElement != uElement) {  // Verhindert doppeltes Umschalten, wenn Schalter länger durchgehend gedrückt wird
                Playfield.bReplicatorBlueOn = !Playfield.bReplicatorBlueOn;
                SetManArm(uActPos,uAnimation);
                PreparePlaySound(SOUND_SWITCH,uTouchPos);
            }
            break;
        case (ELEMENT_DOOR_ONLY_UP_STEEL):
            if ((uAnimation == ANIM_UP) && (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                uRetAnimation = ANIM_UP_DOUBLESPEED;
                ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
            }
            break;
        case (ELEMENT_DOOR_ONLY_DOWN_STEEL):
            if ((uAnimation == ANIM_DOWN) && (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
            }
            break;
        case (ELEMENT_DOOR_ONLY_LEFT_STEEL):
            if ((uAnimation == ANIM_LEFT) && (IS_SPACE(uActPos - 2)) && (!ManKey.bFire)) {
                uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
            }
            break;
        case (ELEMENT_DOOR_ONLY_RIGHT_STEEL):
            if ((uAnimation == ANIM_RIGHT) && (IS_SPACE(uActPos + 2)) && (!ManKey.bFire)) {
                uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
            }
            break;
        case (ELEMENT_DOOR_MULTICOLOR):
            if (((Playfield.bHasRedKey) || (Playfield.bHasYellowKey) || (Playfield.bHasGreenKey) || (Playfield.bHasBlueKey)) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_EMERALD):
            switch (uAnimation) {
                case (ANIM_UP):
                    if ((IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                        uRetAnimation = ANIM_UP_DOUBLESPEED;
                        ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        if (Playfield.uEmeraldsToCollect > 0) {
                            Playfield.uEmeraldsToCollect++;
                        }
                    }
                    break;
                case (ANIM_DOWN):
                    if ((IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                        uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                        ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        if (Playfield.uEmeraldsToCollect > 0) {
                            Playfield.uEmeraldsToCollect++;
                        }
                    }
                    break;
                case (ANIM_LEFT):
                    if ((IS_SPACE(uActPos - 2)) && (!ManKey.bFire)) {
                        uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        if (Playfield.uEmeraldsToCollect > 0) {
                            Playfield.uEmeraldsToCollect++;
                        }
                    }
                    break;
                case (ANIM_RIGHT):
                    if ((IS_SPACE(uActPos + 2)) && (!ManKey.bFire)) {
                        uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        if (Playfield.uEmeraldsToCollect > 0) {
                            Playfield.uEmeraldsToCollect++;
                        }
                    }
                    break;
            }
            break;
        case (ELEMENT_DOOR_TIME):
            if ((Playfield.bTimeDoorOpen) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_SWITCHDOOR_OPEN):
            if (!ManKey.bFire) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_WHITE):
        case (ELEMENT_DOOR_WHITE_WOOD):
        case (ELEMENT_DOOR_GREY_WHITE):
            if (((Playfield.bHasGeneralKey) || (Playfield.uWhiteKeyCount > 0)) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                            if (!Playfield.bHasGeneralKey) {
                                Playfield.uWhiteKeyCount--;
                            }
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                            if (!Playfield.bHasGeneralKey) {
                                Playfield.uWhiteKeyCount--;
                            }
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                            if (!Playfield.bHasGeneralKey) {
                                Playfield.uWhiteKeyCount--;
                            }
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                            if (!Playfield.bHasGeneralKey) {
                                Playfield.uWhiteKeyCount--;
                            }
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_RED):
        case (ELEMENT_DOOR_RED_WOOD):
        case (ELEMENT_DOOR_GREY_RED):
            if ((Playfield.bHasRedKey) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_GREEN):
        case (ELEMENT_DOOR_GREEN_WOOD):
        case (ELEMENT_DOOR_GREY_GREEN):
            if ((Playfield.bHasGreenKey) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_BLUE):
        case (ELEMENT_DOOR_BLUE_WOOD):
        case (ELEMENT_DOOR_GREY_BLUE):
            if ((Playfield.bHasBlueKey) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_DOOR_YELLOW):
        case (ELEMENT_DOOR_YELLOW_WOOD):
        case (ELEMENT_DOOR_GREY_YELLOW):
            if ((Playfield.bHasYellowKey) && (!ManKey.bFire)) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        if (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_DOWN):
                        if (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_LEFT):
                        if (IS_SPACE(uActPos - 2)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ANIM_RIGHT):
                        if (IS_SPACE(uActPos + 2)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_TELEPORTER_RED):
        case (ELEMENT_TELEPORTER_YELLOW):
        case (ELEMENT_TELEPORTER_GREEN):
        case (ELEMENT_TELEPORTER_BLUE):
            if (!ManKey.bFire) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        uTeleporterCoordinate = GetDestinationTeleporterCoordinate(uActPos - Playfield.uLevel_X_Dimension,uAnimation);
                        if (uTeleporterCoordinate != INVALID_TELEPORTER_COORDINATE) {
                            ManGoTeleporter(uActPos,uTeleporterCoordinate,uAnimation);
                        } else {
                            Playfield.pStatusAnimation[uActPos] = ANIM_UP | ANIM_MAN_BLOCKED_UP;
                        }
                        break;
                    case (ANIM_DOWN):
                        uTeleporterCoordinate = GetDestinationTeleporterCoordinate(uActPos + Playfield.uLevel_X_Dimension,uAnimation);
                        if (uTeleporterCoordinate != INVALID_TELEPORTER_COORDINATE) {
                            ManGoTeleporter(uActPos,uTeleporterCoordinate,uAnimation);
                        } else {
                            Playfield.pStatusAnimation[uActPos] = ANIM_DOWN | ANIM_MAN_BLOCKED_DOWN;
                        }
                        break;
                    case (ANIM_LEFT):
                        uTeleporterCoordinate = GetDestinationTeleporterCoordinate(uActPos - 1,uAnimation);
                        if (uTeleporterCoordinate != INVALID_TELEPORTER_COORDINATE) {
                            ManGoTeleporter(uActPos,uTeleporterCoordinate,uAnimation);
                        } else {
                            Playfield.pStatusAnimation[uActPos] = ANIM_LEFT | ANIM_MAN_BLOCKED_LEFT;
                        }
                        break;
                    case (ANIM_RIGHT):
                        uTeleporterCoordinate = GetDestinationTeleporterCoordinate(uActPos + 1,uAnimation);
                        if (uTeleporterCoordinate != INVALID_TELEPORTER_COORDINATE) {
                            ManGoTeleporter(uActPos,uTeleporterCoordinate,uAnimation);
                        } else {
                            Playfield.pStatusAnimation[uActPos] = ANIM_RIGHT | ANIM_MAN_BLOCKED_RIGHT;
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_KEY_GREEN):
            Playfield.bHasGreenKey = true;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_GREEN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else{
                        ManGoUp(uActPos,ANIM_KEY_GREEN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_GREEN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_GREEN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_GREEN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_GREEN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_GREEN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_GREEN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_TIME_COIN):
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreTimeCoin;
            ManKey.uFireCount = 0;
            if (!Playfield.bUnlimtedTime) {
                Playfield.uTimeToPlay = Playfield.uTimeToPlay + Playfield.uAdditonalTimeCoinTime;
            }
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_TIME_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_TIME_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_TIME_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_TIME_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_TIME_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_TIME_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_TIME_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_TIME_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_SHIELD_COIN):
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreShieldCoin;
            ManKey.uFireCount = 0;
            Playfield.uShieldCoinTimeLeft = Playfield.uShieldCoinTime + 1;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_SHIELD_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_SHIELD_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_SHIELD_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_SHIELD_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_SHIELD_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_SHIELD_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_SHIELD_COIN_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_SHIELD_COIN_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_HAMMER):
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreHammer;
            ManKey.uFireCount = 0;
            Playfield.uHammerCount++;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_HAMMER_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_HAMMER_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_HAMMER_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_HAMMER_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_HAMMER_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_HAMMER_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_HAMMER_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_HAMMER_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_DYNAMITE_OFF):
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreDynamite;
            ManKey.uFireCount = 0;
            Playfield.uDynamiteCount++;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_DYNAMITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_DYNAMITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_DYNAMITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_DYNAMITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_DYNAMITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_DYNAMITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_DYNAMITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_DYNAMITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_KEY_BLUE):
            Playfield.bHasBlueKey = true;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_BLUE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_KEY_BLUE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_BLUE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_BLUE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_BLUE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_BLUE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_BLUE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_BLUE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_KEY_YELLOW):
            Playfield.bHasYellowKey = true;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_YELLOW_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_KEY_YELLOW_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_YELLOW_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_YELLOW_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_YELLOW_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_YELLOW_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_KEY_YELLOW_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_YELLOW_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_KEY_RED):
            Playfield.bHasRedKey = true;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_RED_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_KEY_RED_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_RED_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_RED_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_RED_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_RED_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_RED_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_RED_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_KEY_WHITE):
            Playfield.uWhiteKeyCount++;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_WHITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_KEY_WHITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_WHITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_WHITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_WHITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_WHITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_WHITE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_WHITE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_KEY_GENERAL):
            Playfield.bHasGeneralKey = true;
            Playfield.bHasRedKey = true;
            Playfield.bHasGreenKey = true;
            Playfield.bHasBlueKey = true;
            Playfield.bHasYellowKey = true;
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreKey;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_GENERAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_KEY_GENERAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_GENERAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_KEY_GENERAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_GENERAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_KEY_GENERAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_KEY_GENERAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_KEY_GENERAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_EARTH):
            Playfield.pStatusAnimation[uTouchPos] = 0x00;       // Entsprechender Erde-Rand-Status muss gelöscht werden
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_DIG_EARTH,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_EARTH_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_EARTH_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_EARTH_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_EARTH_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_EARTH_INVISIBLE):
            Playfield.pStatusAnimation[uTouchPos] = 0x00;       // Entsprechender Erde-Rand-Status muss gelöscht werden
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_DIG_EARTH,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_INVISIBLE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_EARTH_INVISIBLE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_INVISIBLE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_EARTH_INVISIBLE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_INVISIBLE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_EARTH_INVISIBLE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EARTH_INVISIBLE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_EARTH_INVISIBLE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_MINE_EARTH):
            if ((uAnimation != ANIM_STAND) && (ManKey.bFire)) { // Man "schnippt" Sandmine weg
                ManKey.uFireCount = 0;
                SetManArm(uActPos,uAnimation);
                Playfield.pLevel[uTouchPos] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                Playfield.pStatusAnimation[uTouchPos] = ELEMENT_SPACE;
            } else {                                                    // Man läuft auf Sandmine und löst Explosion aus
                ControlCentralExplosion(uTouchPos,ELEMENT_SPACE);
            }
            PreparePlaySound(SOUND_EXPLOSION,uTouchPos);
            break;
        case (ELEMENT_GRASS):
        case (ELEMENT_GRASS_COMES):
            Playfield.pStatusAnimation[uTouchPos] = 0x00;       // Entsprechender Gras-Rand-Status muss gelöscht werden
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_DIG_EARTH,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_GRASS_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_GRASS_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_GRASS_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_GRASS_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_GRASS_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_GRASS_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_GRASS_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_GRASS_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_EMERALD):
            if (uTouchStatus == ANIM_SINK_IN_MAGIC_WALL) {
                // SDL_Log("%s: emerald sinks already !",__FUNCTION__);
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    } else if (uAnimation == ANIM_LEFT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                }
                g_uLastTouchElement = uElement;
                return uRetAnimation;
            }
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreEmerald;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            if (Playfield.uEmeraldsToCollect > 0) {
                Playfield.uEmeraldsToCollect--;
            }
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EMERALD_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_EMERALD_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EMERALD_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_EMERALD_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EMERALD_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_EMERALD_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_EMERALD_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_EMERALD_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_PERL):
            if ( (uTouchStatus == ANIM_SINK_IN_MAGIC_WALL) || (uTouchStatus == ANIM_PERL_BREAK) ) {
                // SDL_Log("%s: perl sinks or breaks already !",__FUNCTION__);
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    } else if (uAnimation == ANIM_LEFT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                }
                g_uLastTouchElement = uElement;
                return uRetAnimation;
            }
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScorePerl;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            if (Playfield.uEmeraldsToCollect < 5) {
                Playfield.uEmeraldsToCollect = 0;
            } else {
                Playfield.uEmeraldsToCollect = Playfield.uEmeraldsToCollect - 5;
            }
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_PERL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_PERL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_PERL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_PERL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_PERL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_PERL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_PERL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_PERL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_RUBY):
            if (uTouchStatus == ANIM_SINK_IN_MAGIC_WALL) {
                // SDL_Log("%s: ruby sinks already !",__FUNCTION__);
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    } else if (uAnimation == ANIM_LEFT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                }
                g_uLastTouchElement = uElement;
                return uRetAnimation;
            }
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreRuby;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            if (Playfield.uEmeraldsToCollect < 2) {
                Playfield.uEmeraldsToCollect = 0;
            } else {
                Playfield.uEmeraldsToCollect = Playfield.uEmeraldsToCollect - 2;
            }
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_RUBY_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_RUBY_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_RUBY_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_RUBY_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_RUBY_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_RUBY_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_RUBY_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_RUBY_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_CRYSTAL):
            if (uTouchStatus == ANIM_SINK_IN_MAGIC_WALL) {
                // SDL_Log("%s: crystal sinks already !",__FUNCTION__);
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    } else if (uAnimation == ANIM_LEFT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                }
                g_uLastTouchElement = uElement;
                return uRetAnimation;
            }
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreCrystal;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            if (Playfield.uEmeraldsToCollect < 8) {
                Playfield.uEmeraldsToCollect = 0;
            } else {
                Playfield.uEmeraldsToCollect = Playfield.uEmeraldsToCollect - 8;
            }
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_CRYSTAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_CRYSTAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_CRYSTAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_CRYSTAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_CRYSTAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_CRYSTAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_CRYSTAL_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_CRYSTAL_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_SAPPHIRE):
            if (uTouchStatus == ANIM_SINK_IN_MAGIC_WALL) {
                // SDL_Log("%s: sapphire sinks already !",__FUNCTION__);
                if (!ManKey.bFire) {
                    if (uAnimation == ANIM_RIGHT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    } else if (uAnimation == ANIM_LEFT) {
                        PreparePlaySound(SOUND_MAN,uActPos);
                        ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                }
                g_uLastTouchElement = uElement;
                return uRetAnimation;
            }
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreSaphir;
            ManKey.uFireCount = 0;
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            if (Playfield.uEmeraldsToCollect < 3) {
                Playfield.uEmeraldsToCollect = 0;
            } else {
                Playfield.uEmeraldsToCollect = Playfield.uEmeraldsToCollect - 3;
            }
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_SAPPHIRE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_SAPPHIRE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_SAPPHIRE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_SAPPHIRE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_SAPPHIRE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_SAPPHIRE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] = ANIM_SAPPHIRE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_SAPPHIRE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_MESSAGE_1): // 0x41
        case (ELEMENT_MESSAGE_2):
        case (ELEMENT_MESSAGE_3):
        case (ELEMENT_MESSAGE_4):
        case (ELEMENT_MESSAGE_5):
        case (ELEMENT_MESSAGE_6):
        case (ELEMENT_MESSAGE_7):
        case (ELEMENT_MESSAGE_8): // 0x48
            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreMessage;
            ManKey.uFireCount = 0;
            Playfield.uShowMessageNo = uElement - ELEMENT_MESSAGE_1 + 1;    // Ergibt 1-8
            PreparePlaySound(SOUND_MAN_TAKE,uTouchPos);
            switch (uAnimation) {
                case (ANIM_UP):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_MESSAGE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoUp(uActPos,ANIM_MESSAGE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_DOWN):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_MESSAGE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoDown(uActPos,ANIM_MESSAGE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_LEFT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_MESSAGE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoLeft(uActPos,ANIM_MESSAGE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
                case (ANIM_RIGHT):
                    if (ManKey.bFire) {
                        Playfield.pStatusAnimation[uTouchPos] |= ANIM_MESSAGE_SHRINK;
                        SetManArm(uActPos,uAnimation);
                    } else {
                        ManGoRight(uActPos,ANIM_MESSAGE_SHRINK,GAMESPEED_STANDARD);
                        uRetAnimation = uAnimation;
                    }
                    break;
            }
            break;
        case (ELEMENT_WALL_CORNERED):
        case (ELEMENT_WALL_GROW_LEFT):
        case (ELEMENT_WALL_GROW_RIGHT):
        case (ELEMENT_WALL_GROW_UP):
        case (ELEMENT_WALL_GROW_DOWN):
        case (ELEMENT_WALL_GROW_LEFT_RIGHT):
        case (ELEMENT_WALL_GROW_UP_DOWN):
        case (ELEMENT_WALL_GROW_ALL):
        case (ELEMENT_WALL_ROUND):
        case (ELEMENT_WALL_ROUND_PIKE):
        case (ELEMENT_WALL_NOT_ROUND):
        case (ELEMENT_MAGIC_WALL):
        case (ELEMENT_WALL_INVISIBLE):
        case (ELEMENT_WALL_WITH_KEY_RED):
        case (ELEMENT_WALL_WITH_KEY_GREEN):
        case (ELEMENT_WALL_WITH_KEY_BLUE):
        case (ELEMENT_WALL_WITH_KEY_YELLOW):
        case (ELEMENT_WALL_WITH_KEY_WHITE):
        case (ELEMENT_WALL_WITH_KEY_GENERAL):
        case (ELEMENT_WALL_WITH_EMERALD):
        case (ELEMENT_WALL_WITH_RUBY):
        case (ELEMENT_WALL_WITH_SAPPHIRE):
        case (ELEMENT_WALL_WITH_PERL):
        case (ELEMENT_WALL_WITH_CRYSTAL):
        case (ELEMENT_WALL_WITH_BOMB):
        case (ELEMENT_WALL_WITH_MEGABOMB):
        case (ELEMENT_WALL_WITH_STONE):
        case (ELEMENT_WALL_WITH_NUT):
        case (ELEMENT_WALL_WITH_WHEEL):
        case (ELEMENT_WALL_WITH_DYNAMITE):
        case (ELEMENT_WALL_WITH_ENDDOOR):
        case (ELEMENT_WALL_WITH_ENDDOOR_READY):
        case (ELEMENT_WALL_WITH_MINE_UP):
        case (ELEMENT_WALL_WITH_MOLE_UP):
        case (ELEMENT_WALL_WITH_GREEN_CHEESE):
        case (ELEMENT_WALL_WITH_YELLOW_CHEESE):
        case (ELEMENT_WALL_WITH_BEETLE_UP):
        case (ELEMENT_WALL_WITH_YAM):
        case (ELEMENT_WALL_WITH_SLIME):
        case (ELEMENT_WALL_WITH_ALIEN):
        case (ELEMENT_WALL_WITH_TIME_COIN):
        case (ELEMENT_WALL_WITH_SHIELD_COIN):
        case (ELEMENT_DOOR_ONLY_UP_WALL):
        case (ELEMENT_DOOR_ONLY_DOWN_WALL):
        case (ELEMENT_DOOR_ONLY_LEFT_WALL):
        case (ELEMENT_DOOR_ONLY_RIGHT_WALL):
        case (ELEMENT_TREASURECHEST_1):
        case (ELEMENT_TREASURECHEST_2):
        case (ELEMENT_TREASURECHEST_3):
        case (ELEMENT_TREASURECHEST_4):
        case (ELEMENT_TREASURECHEST_5):
        case (ELEMENT_TREASURECHEST_6):
        case (ELEMENT_TREASURECHEST_7):
        case (ELEMENT_TREASURECHEST_8):
            if ((uAnimation != ANIM_STAND) && (ManKey.bFire) && (Playfield.uHammerCount > 0)) {
                Playfield.uHammerCount--;
                ManKey.uFireCount = 0;
                SetManArm(uActPos,uAnimation);
                Playfield.pLevel[uTouchPos] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                switch (uElement) {
                    case (ELEMENT_WALL_WITH_TIME_COIN):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_TIME_COIN;
                        break;
                    case (ELEMENT_WALL_WITH_SHIELD_COIN):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_SHIELD_COIN;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_RED):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_RED;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_GREEN):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_GREEN;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_BLUE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_BLUE;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_YELLOW):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_YELLOW;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_WHITE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_WHITE;
                        break;
                    case (ELEMENT_WALL_WITH_KEY_GENERAL):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_KEY_GENERAL;
                        break;
                    case (ELEMENT_WALL_WITH_EMERALD):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_EMERALD;
                        break;
                    case (ELEMENT_WALL_WITH_RUBY):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_RUBY;
                        break;
                    case (ELEMENT_WALL_WITH_SAPPHIRE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_SAPPHIRE;
                        break;
                    case (ELEMENT_WALL_WITH_PERL):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_PERL;
                        break;
                    case (ELEMENT_WALL_WITH_CRYSTAL):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_CRYSTAL;
                        break;
                    case (ELEMENT_WALL_WITH_BOMB):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_BOMB;
                        break;
                    case (ELEMENT_WALL_WITH_MEGABOMB):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_MEGABOMB;
                        break;
                    case (ELEMENT_WALL_WITH_STONE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_STONE;
                        break;
                    case (ELEMENT_WALL_WITH_NUT):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_NUT;
                        break;
                    case (ELEMENT_WALL_WITH_WHEEL):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_WHEEL;
                        break;
                    case (ELEMENT_WALL_WITH_DYNAMITE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_DYNAMITE_OFF;
                        break;
                    case (ELEMENT_WALL_WITH_ENDDOOR):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_DOOR_END_NOT_READY;
                        break;
                    case (ELEMENT_WALL_WITH_ENDDOOR_READY):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_DOOR_END_READY;
                        break;
                    case (ELEMENT_WALL_WITH_MINE_UP):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_MINE_UP;
                        break;
                    case (ELEMENT_WALL_WITH_MOLE_UP):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_MOLE_UP;
                        break;
                    case (ELEMENT_WALL_WITH_GREEN_CHEESE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_GREEN_DROP;
                        break;
                    case (ELEMENT_WALL_WITH_YELLOW_CHEESE):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_YELLOW_DROP;
                        break;
                    case (ELEMENT_WALL_WITH_BEETLE_UP):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_BEETLE_UP;
                        break;
                    case (ELEMENT_WALL_WITH_YAM):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_YAM;
                        break;
                    case (ELEMENT_WALL_WITH_SLIME):
                       Playfield.pStatusAnimation[uTouchPos] = ELEMENT_SLIME;
                        break;
                    case (ELEMENT_WALL_WITH_ALIEN):
                        Playfield.pStatusAnimation[uTouchPos] = ELEMENT_ALIEN;
                        break;
                    default:
                        // Ab hier Schatztruhen aufmachen und unbekannte Situation bearbeiten
                        if ((uElement >= ELEMENT_TREASURECHEST_1) && (uElement < (ELEMENT_TREASURECHEST_1 + MAX_TREASURECHESTS))) {
                            uChestIndex = uElement - ELEMENT_TREASURECHEST_1;
                            Playfield.pStatusAnimation[uTouchPos] = Playfield.uTreasureChestElement[uChestIndex];
                            Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreTreasureChest;
                        } else {
                            Playfield.pStatusAnimation[uTouchPos] = ELEMENT_SPACE;
                        }
                }
                PreparePlaySound(SOUND_EXPLOSION,uTouchPos);
            } else {
                // Einbahnstraßentüren (soft) können durchlaufen und mit Hammer gesprengt werden, daher dieser Extrazweig
                switch (uElement) {
                    case (ELEMENT_DOOR_ONLY_UP_WALL):
                        if ((uAnimation == ANIM_UP) && (IS_SPACE(uActPos - 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                            uRetAnimation = ANIM_UP_DOUBLESPEED;
                            ManGoUp(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ELEMENT_DOOR_ONLY_DOWN_WALL):
                        if ((uAnimation == ANIM_DOWN) && (IS_SPACE(uActPos + 2 * Playfield.uLevel_X_Dimension)) && (!ManKey.bFire)) {
                            uRetAnimation = ANIM_DOWN_DOUBLESPEED;
                            ManGoDown(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ELEMENT_DOOR_ONLY_LEFT_WALL):
                        if ((uAnimation == ANIM_LEFT) && (IS_SPACE(uActPos - 2)) && (!ManKey.bFire)) {
                            uRetAnimation = ANIM_LEFT_DOUBLESPEED;
                            ManGoLeft(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                    case (ELEMENT_DOOR_ONLY_RIGHT_WALL):
                        if ((uAnimation == ANIM_RIGHT) && (IS_SPACE(uActPos + 2)) && (!ManKey.bFire)) {
                            uRetAnimation = ANIM_RIGHT_DOUBLESPEED;
                            ManGoRight(uActPos,NO_ADDITIONAL_ANIMSTATUS,GAMESPEED_DOUBLE);
                        }
                        break;
                }
            }
            break;
        case (ELEMENT_ACIDPOOL):
            // SDL_Log("Man falls in pool, I:%d    E:%d",uActPos,Playfield.pLevel[uActPos]);
            Playfield.pLevel[uActPos] = ELEMENT_ACIDPOOL_DESTROY;
            Playfield.pStatusAnimation[uActPos] = ANIM_AVOID_DOUBLE_CONTROL;
            Playfield.pInvalidElement[uActPos] = ELEMENT_MAN;
            PreparePlaySound(SOUND_POOL_BLUB,uActPos);
            Playfield.bManDead = true;
            PreparePlaySound(SOUND_MAN_CRIES,uActPos);
            break;
        case (ELEMENT_DOOR_END_READY):
        case (ELEMENT_DOOR_END_READY_STEEL):
            if (!ManKey.bFire) {
                switch (uAnimation) {
                    case (ANIM_UP):
                        // SDL_Log("Man reach enddoor -> go up");
                        Playfield.pStatusAnimation[uActPos - Playfield.uLevel_X_Dimension] = ANIM_UP | ANIM_MAN_GOES_ENDDOOR | ANIM_AVOID_DOUBLE_CONTROL;
                        break;
                    case (ANIM_DOWN):
                        // SDL_Log("Man reach enddoor -> go down");
                        Playfield.pStatusAnimation[uActPos + Playfield.uLevel_X_Dimension] = ANIM_DOWN | ANIM_MAN_GOES_ENDDOOR | ANIM_AVOID_DOUBLE_CONTROL;
                        break;
                    case (ANIM_LEFT):
                        // SDL_Log("Man reach enddoor -> go left");
                        Playfield.pStatusAnimation[uActPos - 1] = ANIM_LEFT | ANIM_MAN_GOES_ENDDOOR | ANIM_AVOID_DOUBLE_CONTROL;
                        break;
                    case (ANIM_RIGHT):
                        // SDL_Log("Man reach enddoor -> go right");
                        Playfield.pStatusAnimation[uActPos + 1] = ANIM_RIGHT | ANIM_MAN_GOES_ENDDOOR | ANIM_AVOID_DOUBLE_CONTROL;
                        break;
                }
                Playfield.pLevel[uActPos] = ELEMENT_SPACE;  // Man in Space wandeln
                PreparePlaySound(SOUND_ENDDOOR,uActPos);
                Playfield.bWellDone = true;
                // Zusätzlicher Score: (Restzeit * Timefaktor) / 10: siehe DC3
                Playfield.uTotalScore = Playfield.uTotalScore + (Playfield.uTimeToPlay * Playfield.uTimeScoreFactor) / (Video.DesktopDisplayMode.refresh_rate * 10);
                // Falls Score > 99999, wird das in ShowPanel() korrigiert
            }
            break;
        default:
            // SDL_Log("%s:  unhandled element %04X",__FUNCTION__,uElement);
            break;
    }
    if (uRetAnimation != ANIM_STAND) {
        Playfield.bManProtected = false;
    }
    g_uLastTouchElement = uElement;
    return uRetAnimation;
}


/*----------------------------------------------------------------------------
Name:           ManGoDown
------------------------------------------------------------------------------
Beschreibung: Man geht nach unten.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
               uAdditionalAnimStatus, uint32_t, zusätzlicher Animations-Status
               bDoubleSpeed, bool, true = Man läuft doppelte Geschwindigkeit
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ManGoDown(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed) {
    // ursprüngliche Man-Position mit Space besetzen
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
    if (bDoubleSpeed) {
        // Man auf neue Position setzen
        Playfield.pLevel[I + 2 * Playfield.uLevel_X_Dimension] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I + 2 * Playfield.uLevel_X_Dimension] = ANIM_DOWN_DOUBLESPEED;
        Playfield.uManYpos = Playfield.uManYpos + 2;
        PreparePlaySound(SOUND_DOOR,I);
    } else {
        // Man auf neue Position setzen
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_DOWN | uAdditionalAnimStatus;
        // Man-Koordinate neu setzen
        Playfield.uManYpos++;
    }
}


/*----------------------------------------------------------------------------
Name:           ManGoUp
------------------------------------------------------------------------------
Beschreibung: Man geht nach oben.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
               uAdditionalAnimStatus, uint32_t, zusätzlicher Animations-Status
               bDoubleSpeed, bool, true = Man läuft doppelte Geschwindigkeit
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ManGoUp(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed) {
    // ursprüngliche Man-Position mit Space besetzen
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
    if (bDoubleSpeed) {
        // Man auf neue Position setzen
        Playfield.pLevel[I - 2 * Playfield.uLevel_X_Dimension] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I - 2 * Playfield.uLevel_X_Dimension] = ANIM_UP_DOUBLESPEED;
        Playfield.uManYpos = Playfield.uManYpos - 2;
        PreparePlaySound(SOUND_DOOR,I);
    } else {
        // Man auf neue Position setzen
        Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_UP | uAdditionalAnimStatus;
        // Man-Koordinate neu setzen
        Playfield.uManYpos--;
    }
}


/*----------------------------------------------------------------------------
Name:           ManGoRight
------------------------------------------------------------------------------
Beschreibung: Man geht nach rechts.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
               uAdditionalAnimStatus, uint32_t, zusätzlicher Animations-Status
               bDoubleSpeed, bool, true = Man läuft doppelte Geschwindigkeit
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ManGoRight(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed) {
    // ursprüngliche Man-Position mit Space besetzen
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
    if (bDoubleSpeed) {
        // Man auf neue Position setzen
        Playfield.pLevel[I + 2] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I + 2] = ANIM_RIGHT_DOUBLESPEED;
        Playfield.uManXpos = Playfield.uManXpos + 2;
        PreparePlaySound(SOUND_DOOR,I);
    } else {
        // Man auf neue Position setzen
        Playfield.pLevel[I + 1] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I + 1] = ANIM_RIGHT | uAdditionalAnimStatus;
        // Man-Koordinate neu setzen
        Playfield.uManXpos++;
    }
}


/*----------------------------------------------------------------------------
Name:           ManGoLeft
------------------------------------------------------------------------------
Beschreibung: Man geht nach links.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Man-Koordinate)
               uAdditionalAnimStatus, uint32_t, zusätzlicher Animations-Status
               bDoubleSpeed, bool, true = Man läuft doppelte Geschwindigkeit
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ManGoLeft(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed) {
    // ursprüngliche Man-Position mit Space besetzen
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
    if (bDoubleSpeed) {
        // Man auf neue Position setzen
        Playfield.pLevel[I - 2] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I - 2] = ANIM_LEFT_DOUBLESPEED;
        Playfield.uManXpos = Playfield.uManXpos - 2;
        PreparePlaySound(SOUND_DOOR,I);
    } else {
        // Man auf neue Position setzen
        Playfield.pLevel[I - 1] = ELEMENT_MAN;
        Playfield.pStatusAnimation[I - 1] = ANIM_LEFT | uAdditionalAnimStatus;
        // Man-Koordinate neu setzen
        Playfield.uManXpos--;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlWheels
------------------------------------------------------------------------------
Beschreibung: Steuert die Räder.
Parameter
      Eingang: I, uint32_t, Rad, das vom Man gedrückt wurde
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlWheels(uint32_t I) {
    uint32_t uWheelposRunning;              // lineare Kooridnate des laufenden Rades

    if (Playfield.bWheelRunning) {          // Läuft bereits ein Rad ?
        uWheelposRunning = Playfield.uWheelRunningYpos * Playfield.uLevel_X_Dimension + Playfield.uWheelRunningXpos;
        Playfield.pStatusAnimation[uWheelposRunning] = ANIM_STAND;    // Voriges Rad stoppen
    }
    if (Playfield.uTimeWheelRotation > 0) {
        Playfield.bWheelRunning = true;
        Playfield.pStatusAnimation[I] = ANIM_WHEEL_RUN;             // Rad animieren
        Playfield.uWheelRunningXpos = I % Playfield.uLevel_X_Dimension;     // X- und
        Playfield.uWheelRunningYpos = I / Playfield.uLevel_X_Dimension;     // Y-Koordinate des (neuen) laufenden Rades eintragen
        Playfield.uTimeWheelRotationLeft = Playfield.uTimeWheelRotation;    // Zeit neu setzen
    }
}


/*----------------------------------------------------------------------------
Name:           CheckRunningWheel
------------------------------------------------------------------------------
Beschreibung: Steuert laufendes Rad.
              Wird aus EmeraldMine.c/RunGame() aufgerufen.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckRunningWheel(void) {
    uint32_t uWheelposRunning;              // lineare Kooridnate des laufenden Rades

    if (Playfield.bWheelRunning) {          // Läuft bereits ein Rad ?
        if (Playfield.uTimeWheelRotationLeft > 0) {
            Playfield.uTimeWheelRotationLeft--;
        }
        if (Playfield.uTimeWheelRotationLeft == 0) {
            // laufendes Rad anhalten, da Zeit abgelaufen ist
            Playfield.bWheelRunning = false;
            uWheelposRunning = Playfield.uWheelRunningYpos * Playfield.uLevel_X_Dimension + Playfield.uWheelRunningXpos;
            Playfield.pStatusAnimation[uWheelposRunning] = ANIM_STAND;    // Voriges Rad stoppen
            Playfield.uWheelRunningXpos = 0;
            Playfield.uWheelRunningYpos = 0;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           SetManArm
------------------------------------------------------------------------------
Beschreibung: Falls der Man etwas mit der Firetaste aufnimmt oder einen Schalter/ein Rad
              betätigt, wird hier die "richtige" Armbewegung gesetzt.
Parameter
      Eingang: I, uint32_t, aktuelle Position des Man
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void SetManArm(uint32_t I, uint32_t uAnimation) {
    switch (uAnimation) {
        case (ANIM_UP):
            Playfield.pStatusAnimation[I] = ANIM_MAN_UP_ARM;
            break;
        case (ANIM_RIGHT):
            Playfield.pStatusAnimation[I] = ANIM_MAN_RIGHT_ARM;
            break;
        case (ANIM_DOWN):
            Playfield.pStatusAnimation[I] = ANIM_MAN_DOWN_ARM;
            break;
        case (ANIM_LEFT):
            Playfield.pStatusAnimation[I] = ANIM_MAN_LEFT_ARM;
            break;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlEnddoorReady
------------------------------------------------------------------------------
Beschreibung: Steuert die blinkende Endtür, wenn der Man hineinläuft
Parameter
      Eingang: I, uint32_t, aktuelle Position der Tür.
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlEnddoorReady(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    } else if (Playfield.pStatusAnimation[I] == ANIM_DOOR_READY_SHRINK) {
        Playfield.pLevel[I] = ELEMENT_SPACE;
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }

    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_GOES_ENDDOOR) {
        Playfield.pStatusAnimation[I] = ANIM_DOOR_READY_SHRINK;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlEnddoorReadySteel
------------------------------------------------------------------------------
Beschreibung: Steuert die blinkende Stahl-Endtür, wenn der Man hineinläuft
Parameter
      Eingang: I, uint32_t, aktuelle Position der Tür.
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlEnddoorReadySteel(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    } else if (Playfield.pStatusAnimation[I] == ANIM_DOOR_READY_SHRINK) {
        Playfield.pLevel[I] = ELEMENT_STEEL_PLAYERHEAD;
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }

    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_GOES_ENDDOOR) {
        Playfield.pStatusAnimation[I] = ANIM_DOOR_READY_SHRINK;
    }
}


/*----------------------------------------------------------------------------
Name:           ManGoTeleporter
------------------------------------------------------------------------------
Beschreibung: Man geht durch einen Teleporter
Parameter
      Eingang: uActCoordinate, uint32_t, aktuelle lineare Koordinate des Mans
               uDestTeleporterCoordinate, uint32_t, lineare Koordinate des Ziel-Teleporters
               uAnimation, uint32_t, Richtung des Mans durch den Teleporter
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ManGoTeleporter(uint32_t uActCoordinate, uint32_t uDestTeleporterCoordinate, uint32_t uAnimation) {
    bool bMoved = false;
    uint32_t uDestManCoordinate;

    switch (uAnimation) {
        case (ANIM_UP):
            // ursprüngliche Man-Position mit Space besetzen
            Playfield.pLevel[uActCoordinate] = ELEMENT_SPACE;
            Playfield.pStatusAnimation[uActCoordinate] = ANIM_STAND;
            uDestManCoordinate = uDestTeleporterCoordinate - Playfield.uLevel_X_Dimension;
            bMoved = true;
            break;
        case (ANIM_DOWN):
            // ursprüngliche Man-Position mit Space besetzen
            Playfield.pLevel[uActCoordinate] = ELEMENT_SPACE;
            Playfield.pStatusAnimation[uActCoordinate] = ANIM_STAND;
            uDestManCoordinate = uDestTeleporterCoordinate + Playfield.uLevel_X_Dimension;
            bMoved = true;
            break;
        case (ANIM_LEFT):
            // ursprüngliche Man-Position mit Space besetzen
            Playfield.pLevel[uActCoordinate] = ELEMENT_SPACE;
            Playfield.pStatusAnimation[uActCoordinate] = ANIM_STAND;
            uDestManCoordinate = uDestTeleporterCoordinate - 1;
            bMoved = true;
            break;
        case (ANIM_RIGHT):
            // ursprüngliche Man-Position mit Space besetzen
            Playfield.pLevel[uActCoordinate] = ELEMENT_SPACE;
            Playfield.pStatusAnimation[uActCoordinate] = ANIM_STAND;
            uDestManCoordinate = uDestTeleporterCoordinate + 1;
            bMoved = true;
            break;
    }
    if (bMoved) {
        Playfield.uManXpos = uDestManCoordinate % Playfield.uLevel_X_Dimension;
        Playfield.uManYpos = uDestManCoordinate / Playfield.uLevel_X_Dimension;
        // Man auf neue Position setzen
        Playfield.pLevel[uActCoordinate] = ELEMENT_SPACE;
        Playfield.pLevel[uDestManCoordinate] = ELEMENT_MAN;
        Playfield.pStatusAnimation[uDestManCoordinate] = uAnimation;
        // Neue Position im Level berechnen
        if (Playfield.uManXpos >= Playfield.uVisibleCenterX) {
            Playfield.nTopLeftXpos = (Playfield.uManXpos - Playfield.uVisibleCenterX) * FONT_W;
        } else {
            Playfield.nTopLeftXpos = 0;
        }
        if (Playfield.uManYpos >= Playfield.uVisibleCenterY) {
            Playfield.nTopLeftYpos = (Playfield.uManYpos - Playfield.uVisibleCenterY) * FONT_H;
        } else {
            Playfield.nTopLeftYpos = 0;
        }
        PreparePlaySound(SOUND_TELEPORTER,uDestManCoordinate);
    }
}


/*----------------------------------------------------------------------------
Name:           IsPipeWalkable
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Röhren-Element zu einer bestimmten Seite frei/begehbar ist.
Parameter
      Eingang: I, uint32_t, lineare Koordinate des Röhren-Elements
               uDSide, uint32_t, Seite, die geprüft werden soll
      Ausgang: -
Rückgabewert:  bool, true = frei/begehbar, sonst nicht
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
bool IsPipeWalkable(uint32_t I, uint32_t uSide) {
    bool bFree = false;
    uint16_t uPipeElement;

    uPipeElement = Playfield.pPipeLevel[I];
    switch (uSide) {
        case (PIPE_FREE_LEFT):
            switch (uPipeElement) {
                case (ELEMENT_PIPE_LEFT_RIGHT):
                case (ELEMENT_PIPE_LEFT_UP):
                case (ELEMENT_PIPE_LEFT_DOWN):
                case (ELEMENT_PIPE_LEFT_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP):
                case (ELEMENT_PIPE_LEFT_RIGHT_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP_DOWN):
                    bFree = true;
                    break;
            }
            break;
        case (PIPE_FREE_RIGHT):
            switch (uPipeElement) {
                case (ELEMENT_PIPE_LEFT_RIGHT):
                case (ELEMENT_PIPE_RIGHT_UP):
                case (ELEMENT_PIPE_RIGHT_DOWN):
                case (ELEMENT_PIPE_RIGHT_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP):
                case (ELEMENT_PIPE_LEFT_RIGHT_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP_DOWN):
                bFree =  true;
                break;
            }
            break;
        case (PIPE_FREE_UP):
            switch (uPipeElement) {
                case (ELEMENT_PIPE_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_UP):
                case (ELEMENT_PIPE_RIGHT_UP):
                case (ELEMENT_PIPE_LEFT_UP_DOWN):
                case (ELEMENT_PIPE_RIGHT_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP_DOWN):
                    bFree = true;
            }
            break;
        case (PIPE_FREE_DOWN):
            switch (uPipeElement) {
                case (ELEMENT_PIPE_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_DOWN):
                case (ELEMENT_PIPE_RIGHT_DOWN):
                case (ELEMENT_PIPE_LEFT_UP_DOWN):
                case (ELEMENT_PIPE_RIGHT_UP_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_DOWN):
                case (ELEMENT_PIPE_LEFT_RIGHT_UP_DOWN):
                    bFree = true;
                    break;
            }
            break;
    }
    return bFree;
}
