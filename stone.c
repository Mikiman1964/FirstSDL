#include "EmeraldMine.h"
#include "explosion.h"
#include "magicwall.h"
#include "man.h"
#include "mystd.h"
#include "slime.h"
#include "sound.h"
#include "stone.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlStone
------------------------------------------------------------------------------
Beschreibung: Steuert einen Stein.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlStone(uint32_t I) {
    uint8_t uFree;              // Richtung, in die Stone rollen könnte: 0 = kann nicht rollen, 1 = kann links rollen, 2 = kann rechts rollen, 3 = kann links und rechts rollen
    uint16_t uHitElement;       // Element, welches getroffen wird
    uint32_t uHitCoordinate;    // Lineare Koordinate des getroffenen Elements

    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    }
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_RIGHT) {
        Playfield.pStatusAnimation[I] = ANIM_MAN_PUSH_RIGHT2 | ANIM_RIGHT;
        return;
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_LEFT) {
        Playfield.pStatusAnimation[I] = ANIM_MAN_PUSH_LEFT2 | ANIM_LEFT;
        return;
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_SINK_IN_MAGIC_WALL) {
        Playfield.pLevel[I] = ELEMENT_SPACE;    // Stein ist in Magic Wall eingetaucht und wird zu Space
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        return;
    }
    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_RIGHT2) ||
          ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_MAN_PUSH_LEFT2) ||
          ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_SAPPHIRE_SQUEAK) ) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    }
    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) || ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2) ) {
        // Stein kann vom Replikator geboren werden, dann hier nichts machen
        return;
    } else if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {   // Ist nach unten frei?
        SetElementToNextPosition(I,ANIM_DOWN,ANIM_DOWN_SELF | ANIM_CLEAN_UP,ELEMENT_STONE);
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_ACIDPOOL) {   // Fällt Stein ins Säurebecken?
        // SDL_Log("Stone falls in pool");
        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
        Playfield.pInvalidElement[I] = ELEMENT_STONE;
        PreparePlaySound(SOUND_POOL_BLUB,I + Playfield.uLevel_X_Dimension);
        return;
     } else {                            // Unten ist nicht frei
        // Stone bleibt zunächst auf Platz liegen
        uHitCoordinate = I + Playfield.uLevel_X_Dimension;
        uHitElement = Playfield.pLevel[uHitCoordinate];
        if ( (Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_DOWN_SELF) {  // Stein noch in Bewegung
            Playfield.pStatusAnimation[I] &= 0x00FFFFFF;
            switch (uHitElement) {
                case (ELEMENT_SLIME):
                    // SDL_Log("Stone hit slime -> direkt");
                    // Es kann sein, dass der getroffene Schleim bereits ein invalides Feld besetzt hat. Falls ja, dieses in Space wandeln
                    if ((Playfield.pStatusAnimation[uHitCoordinate] == ANIM_SLIME_GO_LEFT_1) && (Playfield.pLevel[uHitCoordinate - 1] == ELEMENT_INVALID)) {
                        Playfield.pLevel[uHitCoordinate - 1] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uHitCoordinate - 1] = ANIM_STAND;
                    } else if ((Playfield.pStatusAnimation[uHitCoordinate] == ANIM_SLIME_GO_RIGHT_1) && (Playfield.pLevel[uHitCoordinate + 1] == ELEMENT_INVALID)) {
                        Playfield.pLevel[uHitCoordinate + 1] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uHitCoordinate + 1] = ANIM_STAND;
                    } else if ((Playfield.pStatusAnimation[uHitCoordinate] == ANIM_SLIME_GO_DOWN_1) && (Playfield.pLevel[uHitCoordinate + Playfield.uLevel_X_Dimension] == ELEMENT_INVALID)) {
                        Playfield.pLevel[uHitCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uHitCoordinate + Playfield.uLevel_X_Dimension] = ANIM_STAND;
                    } else if ((Playfield.pStatusAnimation[uHitCoordinate] == ANIM_SLIME_GO_UP_1) && (Playfield.pLevel[uHitCoordinate - Playfield.uLevel_X_Dimension] == ELEMENT_INVALID)) {
                        Playfield.pLevel[uHitCoordinate - Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[uHitCoordinate - Playfield.uLevel_X_Dimension] = ANIM_STAND;
                    }
                    ControlSlimeExplosion(uHitCoordinate);
                    break;
                case (ELEMENT_INVALID):
                    if (Playfield.pInvalidElement[uHitCoordinate] == ELEMENT_SLIME) {
                        // SDL_Log("Stone hit slime -> invalid element");
                        ControlSlimeExplosion(uHitCoordinate);
                    } else {
                        SDL_Log("Stone hit unhandled invalid element: -> 0x%04x",Playfield.pInvalidElement[uHitCoordinate]);
                        PreparePlaySound(SOUND_STONE_FALL,I);
                    }
                    break;
                case (ELEMENT_NUT):
                    // SDL_Log("Stone hit nut");
                    PreparePlaySound(SOUND_NUT_CRACK,uHitCoordinate);
                    Playfield.pStatusAnimation[uHitCoordinate] = ANIM_NUT_CRACK1;
                    Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreNutCracking;
                    break;
                case (ELEMENT_SAPPHIRE):
                    // SDL_Log("Stone hit sapphire");
                    if (Playfield.pStatusAnimation[uHitCoordinate] == ANIM_SAPPHIRE_SHRINK) { // Könnte auch gerade von Man aufgenommen worden sein
                        Playfield.pStatusAnimation[I] = ANIM_STAND;
                        PreparePlaySound(SOUND_STONE_FALL,I);
                    } else {
                        // ursprüngliche Stone-Position mit Space besetzen
                        Playfield.pLevel[I] = ELEMENT_SPACE;
                        Playfield.pStatusAnimation[I] = ANIM_STAND;
                        // Stone auf neue Position setzen
                        Playfield.pLevel[uHitCoordinate] = ELEMENT_STONE;
                        Playfield.pStatusAnimation[uHitCoordinate] = ANIM_AVOID_DOUBLE_CONTROL | ANIM_DOWN | ANIM_SAPPHIRE_SQUEAK;
                        PreparePlaySound(SOUND_SQUEAK,uHitCoordinate);
                    }
                    return;     // Stone wurde bereits vollständig gesteuert, daher hier beenden
                    break;
                case (ELEMENT_QUICKSAND):
                    // SDL_Log("Stone hit empty quicksand");
                    // Stein in versumpften Stein wandeln
                    Playfield.pLevel[I] = ELEMENT_STONE_SINK;
                    Playfield.pStatusAnimation[I] = ANIM_STONE_QUICKSAND1;
                    PreparePlaySound(SOUND_STONE_FALL,I);
                    break;
                case (ELEMENT_QUICKSAND_SLOW):
                    // SDL_Log("Stone hit empty slow quicksand");
                    // Stein in versumpften Stein wandeln
                    Playfield.pLevel[I] = ELEMENT_STONE_SINK_SLOW;
                    Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND1;
                    PreparePlaySound(SOUND_STONE_FALL,I);
                    break;
                case (ELEMENT_MAGIC_WALL):
                case (ELEMENT_MAGIC_WALL_STEEL):
                    if (Playfield.bMagicWallRunning) {
                        // SDL_Log("Stone hit running magic wall");
                        Playfield.pStatusAnimation[I] = ANIM_SINK_IN_MAGIC_WALL;
                        ElementGoesMagicWall(I,ELEMENT_EMERALD);
                        PreparePlaySound(SOUND_SQUEAK,uHitCoordinate);
                    } else if ((!Playfield.bMagicWallWasOn) && (Playfield.uTimeMagicWall > 0)) {
                        Playfield.pStatusAnimation[I] = ANIM_SINK_IN_MAGIC_WALL;
                        // SDL_Log("Stone start magic wall");
                        Playfield.bMagicWallWasOn = true;
                        Playfield.uTimeMagicWallLeft = Playfield.uTimeMagicWall;
                        Playfield.bMagicWallRunning = true;
                        ElementGoesMagicWall(I,ELEMENT_EMERALD);
                        PreparePlaySound(SOUND_SQUEAK,uHitCoordinate);
                    } else {
                        // SDL_Log("Stone hit used magic wall");
                        PreparePlaySound(SOUND_STONE_FALL,I);
                    }
                    break;
                case (ELEMENT_ALIEN):
                    // SDL_Log("Stone hit alien");
                    Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreStoningAlien;
                    ControlCentralExplosion(uHitCoordinate,ELEMENT_SPACE);
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_MINE_UP):
                case (ELEMENT_MINE_RIGHT):
                case (ELEMENT_MINE_DOWN):
                case (ELEMENT_MINE_LEFT):
                    // SDL_Log("Stone hit mine");
                    Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreStoningMine;
                    ControlCentralExplosion(uHitCoordinate,ELEMENT_SPACE);
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_MINE_CONTACT):
                case (ELEMENT_BOMB):
                case (ELEMENT_REMOTEBOMB):
                    // SDL_Log("Stone hit 'normal' explosive");
                    ControlCentralExplosion(uHitCoordinate,ELEMENT_SPACE);
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_MEGABOMB):
                    // SDL_Log("Stone hit megabomb");
                    ControlCentralMegaExplosion(uHitCoordinate);
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_BEETLE_UP):
                case (ELEMENT_BEETLE_RIGHT):
                case (ELEMENT_BEETLE_DOWN):
                case (ELEMENT_BEETLE_LEFT):
                    // SDL_Log("Stone hit beetle");
                    Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreStoningBeetle;
                    ControlCentralBeetleExplosion(uHitCoordinate);
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_PERL):
                    // SDL_Log("Stone hit perl");
                    if (Playfield.pStatusAnimation[uHitCoordinate] == ANIM_PERL_SHRINK) { // Könnte auch gerade von Man aufgenommen worden sein
                        Playfield.pStatusAnimation[I] = ANIM_STAND;
                        PreparePlaySound(SOUND_STONE_FALL,I);
                    } else {
                        Playfield.pStatusAnimation[uHitCoordinate] = ANIM_PERL_BREAK;
                        PreparePlaySound(SOUND_SQUEAK,uHitCoordinate);
                    }
                    return; // Nichts mehr machen, damit Stein nicht von gebrochener Perle runter rollt
                    break;
                case (ELEMENT_YAM):
                    // SDL_Log("Stone hit yam, YamExplosion (%u)/MaxYamExplosionIndex(%u)",Playfield.uYamExplosion,Playfield.uMaxYamExplosionIndex);
                    Playfield.uTotalScore = Playfield.uTotalScore + Playfield.uScoreStoningYam;
                    ControlCentralYamExplosion(uHitCoordinate); // Yam-Explosion mit aktuellem Wer 'Playfield.uYamExplosion' durchführen
                    Playfield.uYamExplosion++;
                    if (Playfield.uYamExplosion > Playfield.uMaxYamExplosionIndex) {
                        Playfield.uYamExplosion = 0;
                    }
                    PreparePlaySound(SOUND_EXPLOSION,I);
                    break;
                case (ELEMENT_MAN):
                    if ((!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {
                        // SDL_Log("Stone kills man");
                        Playfield.pLevel[uHitCoordinate] = ELEMENT_MAN_DIES;
                        Playfield.pStatusAnimation[uHitCoordinate] = ANIM_AVOID_DOUBLE_CONTROL | ANIM_MAN_DIES_P1;
                        PreparePlaySound(SOUND_MAN_CRIES,I);
                        PreparePlaySound(SOUND_STONE_FALL,I);
                        Playfield.bManDead = true;
                        return;
                    }
                    // Extra ohne break;
                default:
                    // SDL_Log("Stone hit other element");
                    PreparePlaySound(SOUND_STONE_FALL,I);
                    break;
            }
        } else {
            if (uHitElement == ELEMENT_QUICKSAND) {
                // SDL_Log("Stone lies on empty quicksand");
                // Stein in versumpften Stein wandeln
                Playfield.pLevel[I] = ELEMENT_STONE_SINK;
                Playfield.pStatusAnimation[I] = ANIM_STONE_QUICKSAND1;
            } else if (uHitElement == ELEMENT_QUICKSAND_SLOW) {
                // SDL_Log("Stone lies on empty slow quicksand");
                // Stein in versumpften Stein wandeln
                Playfield.pLevel[I] = ELEMENT_STONE_SINK_SLOW;
                Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND1;
            }
        }
        if ((Playfield.uRollUnderground[uHitElement] & CHECKROLL_STONE) != 0) {
            uFree = GetFreeRollDirections(I);
            if (uFree == 1) {   // Stone kann links rollen
                SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_STONE);
            } else if (uFree == 2) {    // Stone kann rechts rollen
                SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_STONE);
            } else if (uFree == 3) {    // Stpne kann in beide Richtungen rollen
                // Hier entscheiden, ob links oder rechts gerollt wird
                if (randn(0,1) == 0) {  // links
                    SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_STONE);
                } else {                // rechts
                    SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_STONE);
                }
            }
        // Ab hier prüfen, ob Stein durch Laufband bewegt werden kann
        } else if ((IS_SPACE(I - 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_LEFT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_LEFT)))) {
            SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_STONE);
        } else if ((IS_SPACE(I + 1)) && (((uHitElement == ELEMENT_CONVEYORBELT_RED) && (Playfield.uConveyorbeltRedState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_YELLOW) && (Playfield.uConveyorbeltYellowState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_GREEN) && (Playfield.uConveyorbeltGreenState == ELEMENT_CONVEYORBELT_RIGHT)) ||
                                         ((uHitElement == ELEMENT_CONVEYORBELT_BLUE) && (Playfield.uConveyorbeltBlueState == ELEMENT_CONVEYORBELT_RIGHT)))) {
            SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_STONE);
        } else {
            // SDL_Log("Stone sleeps, Hitelement = %x",uHitElement);
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlStoneSink
------------------------------------------------------------------------------
Beschreibung: Steuert einen versinkenden Stein in den Treibsand.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlStoneSink(uint32_t I) {
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_QUICKSAND1) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_QUICKSAND2;  // Von Phase 1 in 2
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_QUICKSAND2) {
        Playfield.pLevel[I] = ELEMENT_SPACE;      // Stein ist versackt
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE;      // Treibsand ist nun mit Stein besetzt
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlStoneSag
------------------------------------------------------------------------------
Beschreibung: Steuert einen durchsackenden Stein, der den Treibsand verlässt.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlStoneSag(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        return;
    }
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_QUICKSAND1) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_QUICKSAND2;  // Von Phase 1 in 2
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_QUICKSAND2) {
        Playfield.pLevel[I] = ELEMENT_STONE;      // Stein ist durchgesackt
        Playfield.pStatusAnimation[I] = ANIM_DOWN_SELF;
        ControlStone(I);
    }
}


/*----------------------------------------------------------------------------
Name:           ControlQuicksandStone
------------------------------------------------------------------------------
Beschreibung: Steuert Treibsand, der einen Stein enthält.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlQuicksandStone(uint32_t I) {
    if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {  // Kann Stein in Space durchsacken?
        // SDL_Log("%s: Stone can leave quicksand in Space",__FUNCTION__);
        Playfield.pLevel[I] = ELEMENT_QUICKSAND;    // Treibsand ist nun leer
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_STONE_SAG;
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND1 | ANIM_AVOID_DOUBLE_CONTROL;
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_QUICKSAND) {  // Kann Stein in anderen (normalen) Treibsand durchsacken?
        if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND) {
            // SDL_Log("%s: Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND1;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND1) {
            // SDL_Log("%s: P1 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND2;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND2) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND3;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND3) {
            // SDL_Log("%s: P3 Stone can leave quicksand into another quicksand",__FUNCTION__);
            // Aktuelles Feld von Treibsand+Stein in Treibsand wandeln
            Playfield.pLevel[I] = ELEMENT_QUICKSAND;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
            // Unteres Feld von Treibsand in Treibsand+Stein wandeln
            Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE;
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
        }
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_QUICKSAND_SLOW) {  // Kann Stein in anderen (langsamen) Treibsand durchsacken?
        if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND) {
            // SDL_Log("%s: Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND1;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND1) {
            // SDL_Log("%s: P1 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND2;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND2) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND3;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND3) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND4;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND4) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND5;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND5) {
            // SDL_Log("%s: P3 Stone can leave quicksand into another quicksand",__FUNCTION__);
            // Aktuelles Feld von Treibsand+Stein in Treibsand wandeln
            Playfield.pLevel[I] = ELEMENT_QUICKSAND;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
            // Unteres Feld von Treibsand in Treibsand+Stein wandeln
            Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE_SLOW;
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlStoneSinkSlow
------------------------------------------------------------------------------
Beschreibung: Steuert einen versinkenden Stein in den langsamen Treibsand.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlStoneSinkSlow(uint32_t I) {
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND1) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND2;  // Von Phase 1 in 2
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND2) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND3;  // Von Phase 2 in 3
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND3) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND4;  // Von Phase 3 in 4
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND4) {
        Playfield.pLevel[I] = ELEMENT_SPACE;      // Stein ist versackt
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE_SLOW;      // Langsamer Treibsand ist nun mit Stein besetzt
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
    }
}


/*----------------------------------------------------------------------------
Name:           ControlStoneSagSlow
------------------------------------------------------------------------------
Beschreibung: Steuert einen durchsackenden Stein, der den langsamen Treibsand verlässt.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlStoneSagSlow(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        return;
    }
    if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND1) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND2;  // Von Phase 1 in 2

    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND2) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND3;  // Von Phase 2 in 3

    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND3) {
        Playfield.pStatusAnimation[I] = ANIM_STONE_SLOW_QUICKSAND4;  // Von Phase 3 in 4
    } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_STONE_SLOW_QUICKSAND4) {
        Playfield.pLevel[I] = ELEMENT_STONE;      // Stein ist durchgesackt
        Playfield.pStatusAnimation[I] = ANIM_DOWN_SELF;
        ControlStone(I);
    }
}


/*----------------------------------------------------------------------------
Name:           ControlQuicksandStoneSlow
------------------------------------------------------------------------------
Beschreibung: Steuert langsamen Treibsand, der einen Stein enthält.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlQuicksandStoneSlow(uint32_t I) {
    if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {  // Kann Stein in Space durchsacken?
        // SDL_Log("%s: Stone can leave quicksand in Space",__FUNCTION__);
        Playfield.pLevel[I] = ELEMENT_QUICKSAND_SLOW;    // Treibsand ist nun leer
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_STONE_SAG_SLOW;
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND1 | ANIM_AVOID_DOUBLE_CONTROL;
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_QUICKSAND) {  // Kann Stein in anderen (normalen) Treibsand durchsacken?
        if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND) {
            // SDL_Log("%s: Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND1;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND1) {
            // SDL_Log("%s: P1 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND2;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND2) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_QUICKSAND3;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_QUICKSAND3) {
            // SDL_Log("%s: P3 Stone can leave quicksand into another quicksand",__FUNCTION__);
            // Aktuelles Feld von Treibsand+Stein in Treibsand wandeln
            Playfield.pLevel[I] = ELEMENT_QUICKSAND_SLOW;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
            // Unteres Feld von Treibsand in Treibsand+Stein wandeln
            Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE;
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
        }
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_QUICKSAND_SLOW) {  // Kann Stein in anderen (langsamen) Treibsand durchsacken?
        if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND) {
            // SDL_Log("%s: Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND1;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND1) {
            // SDL_Log("%s: P1 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND2;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND2) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND3;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND3) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND4;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND4) {
            // SDL_Log("%s: P2 Stone can leave quicksand into another quicksand",__FUNCTION__);
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STONE_SLOW_QUICKSAND5;
        } else if (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STONE_SLOW_QUICKSAND5) {
            // SDL_Log("%s: P3 Stone can leave quicksand into another quicksand",__FUNCTION__);
            // Aktuelles Feld von Treibsand+Stein in Treibsand wandeln
            Playfield.pLevel[I] = ELEMENT_QUICKSAND_SLOW;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
            // Unteres Feld von Treibsand in Treibsand+Stein wandeln
            Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_QUICKSAND_STONE_SLOW;
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
        }
    }
}
