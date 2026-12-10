#include "EmeraldMine.h"
#include "alien.h"
#include "beetle.h"
#include "bomb.h"
#include "checkelement.h"
#include "crystal.h"
#include "drop.h"
#include "emerald.h"
#include "explosion.h"
#include "megabomb.h"
#include "mine.h"
#include "mole.h"
#include "nut.h"
#include "perl.h"
#include "ruby.h"
#include "sapphire.h"
#include "slime.h"
#include "sound.h"
#include "stone.h"
#include "teleporter.h"
#include "yam.h"

extern PLAYFIELD Playfield;

// Alle Explosionen laufen über 2 Phasen.

/*----------------------------------------------------------------------------
Name:           ControlExplosionToElement
------------------------------------------------------------------------------
Beschreibung: Steuert eine Einzel-Explosion, die sich in ein beliebiges Element wandelt.
              Das zu erzeugende Element ist im Array Playfield.pStatusAnimation[] untergebracht.
              Wird in ControlPreElements() aufgerufen.

Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlExplosionToElement(uint32_t I) {
    uint16_t uNewElement;
    uint16_t uChestElement;
    uint8_t uChestIndex;

    if (Playfield.pLevel[I] == ELEMENT_EXPLOSION_TO_ELEMENT_1) {
        Playfield.pLevel[I] = ELEMENT_EXPLOSION_TO_ELEMENT_2;
    } else if (Playfield.pLevel[I] == ELEMENT_EXPLOSION_TO_ELEMENT_2) {
        uNewElement = Playfield.pStatusAnimation[I] & 0xFFFF;
        if ((uNewElement > ELEMENT_NONE) && (uNewElement <= MAX_ELEMENT)) {
            if (IsPipeElement(uNewElement)) {
                Playfield.pPipeLevel[I] = uNewElement;
                Playfield.pLevel[I] = ELEMENT_SPACE;
                Playfield.pStatusAnimation[I] = ANIM_STAND;
            } else {
                Playfield.pLevel[I] = uNewElement;
                if (uNewElement == ELEMENT_DYNAMITE_ON) {
                    Playfield.pStatusAnimation[I] = ANIM_DYNAMITE_ON_P1;
                } else if (uNewElement == ELEMENT_YAM) {
                    Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED;  // Wenn neuer Yam entsteht, diesen erstmal blocken
                } else if (uNewElement == ELEMENT_SLIME) {
                    Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_SLIME_STAND_PHASE1;  // Wenn neuer Schleim entsteht, diesen erstmal blocken
                } else if ((uNewElement == ELEMENT_TELEPORTER_RED) || (uNewElement == ELEMENT_TELEPORTER_YELLOW) || (uNewElement == ELEMENT_TELEPORTER_GREEN) || (uNewElement == ELEMENT_TELEPORTER_BLUE)) {
                    AddTeleporterCoordinate(uNewElement,I);
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                } else if ((uNewElement >= ELEMENT_TREASURECHEST_1) && (uNewElement < (ELEMENT_TREASURECHEST_1 + MAX_TREASURECHESTS))) {
                    uChestIndex = uNewElement - ELEMENT_TREASURECHEST_1;
                    uChestElement = Playfield.uTreasureChestElement[uChestIndex];
                    if ((IsElementAlive(uChestElement)) && (Playfield.bTreasureChestWarn[uChestIndex])) {
                        Playfield.pStatusAnimation[I] = ANIM_UP;
                    } else {
                        Playfield.pStatusAnimation[I] = ANIM_STAND;
                    }
                } else {
                    Playfield.pStatusAnimation[I] = ANIM_STAND;
                }
            }
        } else {
            SDL_Log("%s: Error: try to set bad element (0x%04x) at position %u",__FUNCTION__,uNewElement,I);
        }
    }
}


/*----------------------------------------------------------------------------
Name:           CleanInvalidFieldsForCentralExplosion
------------------------------------------------------------------------------
Beschreibung: Entfernt invalide Felder innerhalb des Explosionsbereichs. Die
              Routine sucht innerhalb des Bereichs nach beweglichen Elementen und
              deren invaliden Feldern.
              Objekte die in die Explosion hineingelaufen sind (also zeitlich vorher gesteuert wurden),
              werden neu (nach)gesteuert.

Parameter
      Eingang: nI, int32_t, Index im Level (zentraler Punkt)
               bMega, bool, true = Mega-Explosion, sonst 3x3
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CleanInvalidFieldsForCentralExplosion(int32_t nI, bool bMega) {
    uint32_t K, MaxK;
    int32_t nCoordinate;
    int32_t *pCoordArray;
    int32_t nX;     // Lineare nCoordinate in X-
    int32_t nY;     // und Y umgerechnet
    void (*pFunc)(uint32_t);    // Zeiger auf Control-Funktionen (z.B. ControlStone, COntrolEmerald, usw.)

    pFunc = NULL;
    if (bMega) {
        MaxK = 20;
        pCoordArray = Playfield.nCentralMegaExplosionCoordinates;
    } else {
        MaxK = 8;
        pCoordArray = Playfield.nCentralExplosionCoordinates;
    }
    // Pass 1: Entfernen der invaliden Elemente von Objekten, die sich innerhalb der Explosion befinden
    for (K = 0; K < MaxK; K++) {
        nCoordinate = nI + pCoordArray[K];
        // Mega-Explosionen könnten theoretisch das Spielfeld überwinden. Daher wird hier mit X/Y-Koordinaten abegrüft, ob innerhalb des Spielfeldes gearbeitet wird
        if (nCoordinate > 0) {
            nX = nCoordinate % Playfield.uLevel_X_Dimension;
            nY = nCoordinate / Playfield.uLevel_X_Dimension;
            if ((nX > 0) && (nX < (Playfield.uLevel_X_Dimension - 1)) && (nY > 0) && (nY < (Playfield.uLevel_Y_Dimension - 1))) {
                switch (Playfield.pLevel[nCoordinate]) {    // Element
                    case (ELEMENT_STONE):
                    case (ELEMENT_EMERALD):
                    case (ELEMENT_RUBY):
                    case (ELEMENT_SAPPHIRE):
                    case (ELEMENT_PERL):
                    case (ELEMENT_CRYSTAL):
                    case (ELEMENT_NUT):
                    case (ELEMENT_BOMB):
                    case (ELEMENT_MEGABOMB):
                    case (ELEMENT_MOLE_UP):
                    case (ELEMENT_MOLE_RIGHT):
                    case (ELEMENT_MOLE_DOWN):
                    case (ELEMENT_MOLE_LEFT):
                    case (ELEMENT_MINE_UP):
                    case (ELEMENT_MINE_RIGHT):
                    case (ELEMENT_MINE_DOWN):
                    case (ELEMENT_MINE_LEFT):
                    case (ELEMENT_BEETLE_UP):
                    case (ELEMENT_BEETLE_RIGHT):
                    case (ELEMENT_BEETLE_DOWN):
                    case (ELEMENT_BEETLE_LEFT):
                    case (ELEMENT_ALIEN):
                    case (ELEMENT_YAM):
                    case (ELEMENT_SLIME):
                    case (ELEMENT_GREEN_DROP):
                    case (ELEMENT_YELLOW_DROP):
                    case (ELEMENT_REMOTEBOMB):
                        switch (Playfield.pStatusAnimation[nCoordinate] & 0x0000FF00) { // Animationsstatus
                            case (ANIM_UP):
                            case (ANIM_SLIME_GO_UP_1):
                                if (Playfield.pLevel[nCoordinate - Playfield.uLevel_X_Dimension] == ELEMENT_INVALID) {
                                    Playfield.pLevel[nCoordinate - Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                                    Playfield.pSlimeElement[nCoordinate - Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pInvalidElement[nCoordinate - Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate - Playfield.uLevel_X_Dimension] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                    Playfield.pSlimeElement[nCoordinate] = ELEMENT_NONE;
                                }
                                break;
                            case (ANIM_RIGHT):
                            case (ANIM_SLIME_GO_RIGHT_1):
                                if (Playfield.pLevel[nCoordinate + 1] == ELEMENT_INVALID) {
                                    Playfield.pLevel[nCoordinate + 1] = ELEMENT_SPACE;
                                    Playfield.pSlimeElement[nCoordinate + 1] = ELEMENT_NONE;
                                    Playfield.pInvalidElement[nCoordinate + 1] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate + 1] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                    Playfield.pSlimeElement[nCoordinate] = ELEMENT_NONE;
                                }
                                break;
                            case (ANIM_DOWN):
                            case (ANIM_SLIME_GO_DOWN_1):
                                if (Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] == ELEMENT_INVALID) {
                                    Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                                    Playfield.pSlimeElement[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pInvalidElement[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                    Playfield.pSlimeElement[nCoordinate] = ELEMENT_NONE;
                                }
                                break;
                            case (ANIM_LEFT):
                            case (ANIM_SLIME_GO_LEFT_1):
                                if (Playfield.pLevel[nCoordinate - 1] == ELEMENT_INVALID) {
                                    Playfield.pLevel[nCoordinate - 1] = ELEMENT_SPACE;
                                    Playfield.pSlimeElement[nCoordinate - 1] = ELEMENT_NONE;
                                    Playfield.pInvalidElement[nCoordinate - 1] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate - 1] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                    Playfield.pSlimeElement[nCoordinate] = ELEMENT_NONE;
                                }
                                break;
                            default:
                                //
                                if ( (Playfield.pLevel[nCoordinate] == ELEMENT_GREEN_DROP) && (Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] == ELEMENT_INVALID) &&
                                     ((Playfield.pStatusAnimation[nCoordinate] ==  ANIM_DROP_1) ||(Playfield.pStatusAnimation[nCoordinate] == ANIM_DROP_2)) ) {
                                    Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                                    Playfield.pInvalidElement[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                } else if ( (Playfield.pLevel[nCoordinate] == ELEMENT_YELLOW_DROP) && (Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] == ELEMENT_INVALID) &&
                                     ((Playfield.pStatusAnimation[nCoordinate] ==  ANIM_DROP_1) ||(Playfield.pStatusAnimation[nCoordinate] == ANIM_DROP_2)) ) {
                                    Playfield.pLevel[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_SPACE;
                                    Playfield.pInvalidElement[nCoordinate + Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                                    Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] = ANIM_STAND;
                                    Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;   // Bewegtes Objekt zum Stillstand bringen
                                }
                        }
                        break;
                }
            }
        }
    }
    // Pass 2: Entfernen der invaliden Elemente von Objekten, die sich in die Explosion bewegen
    // Für diese Objekte dann Re-Kontrolle des Objektes veranlassen.
    for (K = 0; K < MaxK; K++) {
        nCoordinate = nI + pCoordArray[K];
        // Mega-Explosionen könnten theoretisch das Spielfeld überwinden. Daher wird hier mit X/Y-Koordinaten abegrüft, ob innerhalb des Spielfeldes gearbeitet wird
        if (nCoordinate > 0) {
            nX = nCoordinate % Playfield.uLevel_X_Dimension;
            nY = nCoordinate / Playfield.uLevel_X_Dimension;
            if ((nX > 0) && (nX < (Playfield.uLevel_X_Dimension - 1)) && (nY > 0) && (nY < (Playfield.uLevel_Y_Dimension - 1))) {
                if (Playfield.pLevel[nCoordinate] == ELEMENT_INVALID) {
                    // SDL_Log("%s[ELEMENT_INVALID]:  at K = %u",__FUNCTION__,K);
                    // SDL_Log("  element:   0x%X     old anim: 0x%X",Playfield.pInvalidElement[uCoordinate],Playfield.pLastStatusAnimation[uCoordinate]);
                    // Zunächst Re-Kontrolle durchführen.
                    // Das invalide Feld wird in der Funktion Pass2InvalidElement() zunächst belassen, damit das re-kontrollierte Objekt
                    // dort ein Hindernis erkennen kann und sich nicht erneut in die Explosion bewegt.
                    switch (Playfield.pInvalidElement[nCoordinate]) {    // Element
                        case (ELEMENT_REMOTEBOMB):
                            pFunc = NULL;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_STONE):
                            pFunc = &ControlStone;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_EMERALD):
                            pFunc = &ControlEmerald;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_RUBY):
                            pFunc = &ControlRuby;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_SAPPHIRE):
                            pFunc = &ControlSaphir;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_PERL):
                            pFunc = &ControlPerl;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_CRYSTAL):
                            pFunc = &ControlCrystal;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_NUT):
                            pFunc = &ControlNut;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_BOMB):
                            pFunc = &ControlBomb;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MEGABOMB):
                            pFunc = &ControlMegaBomb;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MOLE_RIGHT):
                            pFunc = &ControlMoleRight;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MOLE_LEFT):
                            pFunc = &ControlMoleLeft;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MOLE_DOWN):
                            pFunc = &ControlMoleDown;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MINE_RIGHT):
                            pFunc = &ControlMineRight;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MINE_LEFT):
                            pFunc = &ControlMineLeft;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_MINE_DOWN):
                            pFunc = &ControlMineDown;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_BEETLE_RIGHT):
                            pFunc = &ControlBeetleRight;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_BEETLE_LEFT):
                            pFunc = &ControlBeetleLeft;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_BEETLE_DOWN):
                            pFunc = &ControlBeetleDown;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_ALIEN):
                            pFunc = &ControlAlien;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_YAM):
                            pFunc = &ControlYam;
                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc);
                            break;
                        case (ELEMENT_SLIME):
                            // Schleim muss extra behandelt werden, da dieser, je nach Phase, bereits 16 Pixel animiert wurde. Rücksetzer ist störend sichtbar.
                            // Der Schleim wird nur dann zurück gesetzt, wenn die ersten 16 Pixel noch nicht animiert wurden, d.h. eines der folgenden Status hat:
                            // ANIM_SLIME_GO_LEFT_1,  Schleim, bewegt sich nach links, Phase 1
                            // ANIM_SLIME_GO_UP_1,    Schleim, bewegt sich nach open, Phase 1
                            // ANIM_SLIME_GO_RIGHT_1, Schleim, bewegt sich nach rechts, Phase 1
                            // ANIM_SLIME_GO_DOWN_1,  Schleim, bewegt sich nach unten, Phase 1
                            pFunc = &ControlSlime;
                            switch (Playfield.pLastStatusAnimation[nCoordinate]) {
                                case (ANIM_RIGHT):
                                    if (Playfield.pStatusAnimation[nCoordinate - 1] == ANIM_SLIME_GO_RIGHT_1) {
                                        // Mittelpunkt der Explosion liegt oberhalb des invaliden Feldes, d.h. Slime wird noch später gesteuert, daher ANIM_AVOID_DOUBLE_CONTROL.
                                        if (nI < nCoordinate) {
                                            Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                            Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                            Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                            Playfield.pStatusAnimation[nCoordinate - 1] = ANIM_RIGHT | ANIM_AVOID_DOUBLE_CONTROL | ANIM_SLIME_CLEAN;
                                        } else {
                                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc); // invalides Feld entfernen
                                        }
                                    } else  {
                                        // invalides Feld löschen
                                        Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                        Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                        Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                        // Slime in der nächsten Runde in ControlPreElements() löschen
                                        Playfield.pStatusAnimation[nCoordinate - 1] |= ANIM_SLIME_CLEAN;
                                    }
                                    break;
                                case (ANIM_LEFT):
                                    if (Playfield.pStatusAnimation[nCoordinate + 1] == ANIM_SLIME_GO_LEFT_1) {
                                        // Mittelpunkt der Explosion liegt oberhalb des invaliden Feldes, d.h. Slime wird noch später gesteuert, daher ANIM_AVOID_DOUBLE_CONTROL.
                                        if (nI < nCoordinate) {
                                            Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                            Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                            Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                            Playfield.pStatusAnimation[nCoordinate + 1] = ANIM_LEFT | ANIM_AVOID_DOUBLE_CONTROL | ANIM_SLIME_CLEAN;
                                        } else {
                                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc); // invalides Feld entfernen
                                        }
                                    } else {
                                        // invalides Feld löschen
                                        Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                        Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                        Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                        // Slime in der nächsten Runde in ControlPreElements() löschen
                                        Playfield.pStatusAnimation[nCoordinate + 1] |= ANIM_SLIME_CLEAN;
                                    }
                                    break;
                                case (ANIM_UP):
                                    if (Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] == ANIM_SLIME_GO_UP_1) {
                                        // Mittelpunkt der Explosion liegt oberhalb des invaliden Feldes, d.h. Slime wird noch später gesteuert, daher ANIM_AVOID_DOUBLE_CONTROL.
                                        if (nI < nCoordinate) {
                                            Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                            Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                            Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                            Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] = ANIM_UP | ANIM_AVOID_DOUBLE_CONTROL | ANIM_SLIME_CLEAN;
                                        } else {
                                            // SDL_Log("%s: slime earlier: up???",__FUNCTION__);
                                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc); // invalides Feld entfernen
                                        }
                                    } else {
                                        // invalides Feld löschen
                                        Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                        Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                        Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                        // Slime in der nächsten Runde in ControlPreElements() löschen
                                        Playfield.pStatusAnimation[nCoordinate + Playfield.uLevel_X_Dimension] |= ANIM_SLIME_CLEAN;
                                    }
                                    break;
                                case (ANIM_DOWN):
                                    if (Playfield.pStatusAnimation[nCoordinate - Playfield.uLevel_X_Dimension] == ANIM_SLIME_GO_DOWN_1) {
                                        // Mittelpunkt der Explosion liegt oberhalb des invaliden Feldes, d.h. Slime wird noch später gesteuert, daher ANIM_AVOID_DOUBLE_CONTROL.
                                        if (nI < nCoordinate) {
                                            // SDL_Log("%s: slime later: down???",__FUNCTION__);
                                            Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                            Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                            Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                            Playfield.pStatusAnimation[nCoordinate - Playfield.uLevel_X_Dimension] = ANIM_DOWN | ANIM_AVOID_DOUBLE_CONTROL | ANIM_SLIME_CLEAN;
                                        } else {
                                            Pass2InvalidElements(Playfield.pLastStatusAnimation[nCoordinate],nCoordinate,pFunc); // invalides Feld entfernen
                                        }
                                    } else  {
                                        // invalides Feld löschen
                                        Playfield.pLevel[nCoordinate] = ELEMENT_SPACE;
                                        Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                                        Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE;
                                        // Slime in der nächsten Runde in ControlPreElements() löschen
                                        Playfield.pStatusAnimation[nCoordinate - Playfield.uLevel_X_Dimension] |= ANIM_SLIME_CLEAN;
                                    }
                                    break;
                                default:
                                    SDL_Log("%s: warning, slime has invalid animstatus: %04x",__FUNCTION__,Playfield.pLastStatusAnimation[nCoordinate]);
                                    break;
                            }
                            break;
                        case (ELEMENT_GREEN_DROP):
                        case (ELEMENT_YELLOW_DROP):
                            pFunc = &ControlDrop;
                            Pass2InvalidElements(ANIM_DOWN,nCoordinate,pFunc);
                            break;
                        default:
                            SDL_Log("%s: warning, element 0x%X can not be controlled",__FUNCTION__,Playfield.pInvalidElement[nCoordinate]);
                            break;
                    }
                }
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           Pass2InvalidElements
------------------------------------------------------------------------------
Beschreibung: Hilfsfunktion für CleanInvalidFieldsForCentralExplosion(), die
              das Entfernen von invaliden Elementen übernimmt.
              In Abhängigkeit des Zeigers pControlFunction wird eine erneute
              Steuerung des Elements von der ursprünglichen Position durchgeführt.
Parameter
      Eingang: uLastStatusAnimation, uint32_t, letzte Animation des Objektes
               nCoordinate, int32_t, Position des invaliden Feldes
               pControlFunction, void *, Zeiger auf entsprechende Control-Funktion (z.B. ControlStone), darf NULL sein
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void Pass2InvalidElements(uint32_t uLastStatusAnimation, int32_t nCoordinate, void *pControlFunction) {
    int32_t nLastCoordinate;
    void (*pFunc)(uint32_t);

    switch (uLastStatusAnimation) {
        case (ANIM_RIGHT):
            nLastCoordinate = nCoordinate - 1;
            break;
        case (ANIM_LEFT):
            nLastCoordinate = nCoordinate + 1;
            break;
        case (ANIM_DOWN):
            nLastCoordinate = nCoordinate - Playfield.uLevel_X_Dimension;
            break;
        case (ANIM_UP):
            nLastCoordinate = nCoordinate + Playfield.uLevel_X_Dimension;
            break;
        default:
            nLastCoordinate = -1;
            break;
    }
    if (nLastCoordinate != -1) {
        if (Playfield.pLevel[nLastCoordinate] == Playfield.pInvalidElement[nCoordinate]) {
            // Bombe und Megabombe dürfen beim Fallen nicht neu gesteuert werden, da diese sonst "Pausieren".
            // Daher an dieser Stelle in entsprechende Explosionen wandeln.
            if ((Playfield.pLevel[nLastCoordinate] == ELEMENT_MEGABOMB) && (uLastStatusAnimation == ANIM_DOWN)) {
                Playfield.pLevel[nLastCoordinate] = ELEMENT_CENTRAL_EXPLOSION_MEGA;
                pControlFunction = NULL;
            } else if ((Playfield.pLevel[nLastCoordinate] == ELEMENT_BOMB) && (uLastStatusAnimation == ANIM_DOWN)) {
                Playfield.pLevel[nLastCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                pControlFunction = NULL;
            }
            Playfield.pStatusAnimation[nLastCoordinate] = ANIM_STAND;
            Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
            Playfield.pInvalidElement[nCoordinate] = ELEMENT_NONE; // invalides Feld löschen
            if (pControlFunction != NULL) {
                pFunc = pControlFunction;
                (*pFunc)(nLastCoordinate);
            }
            Playfield.pLevel[nCoordinate] = ELEMENT_SPACE; // Invalides Feld im Playfield löschen, muss ggf. >NACH< ControlFunction() aufgerufen werden!
        } else {
            SDL_Log("%s[LASTANIMSTATUS:0x%04X]: warning: Element 0x%04X not found. instead element: 0x%04X",
                    __FUNCTION__,uLastStatusAnimation,Playfield.pInvalidElement[nCoordinate],Playfield.pLevel[nLastCoordinate]);
        }
    } else {
        SDL_Log("%s: element 0x%04X with bad anim: 0x%X found",__FUNCTION__,Playfield.pInvalidElement[nCoordinate],Playfield.pLastStatusAnimation[nCoordinate]);
    }
}

/*----------------------------------------------------------------------------
Name:           ControlCentralExplosion
------------------------------------------------------------------------------
Beschreibung: Steuert eine zentrale Explosion (3x3).
Parameter
      Eingang: I, uint32_t, Index im Level (zentraler Punkt)
               uSlimeElement, uint16_t, Element für Schleim
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlCentralExplosion(uint32_t I, uint16_t uSlimeElement) {
    uint32_t K;
    uint32_t uCoordinate;
    uint32_t uCheckExplosion;

    if (Playfield.pStatusAnimation[I] == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    } else {
        Playfield.pLevel[I] = ELEMENT_EXPLOSION_TO_ELEMENT_1;    // Mittelpunkt wird auf jedem Fall zur Explosion
        Playfield.pStatusAnimation[I] = uSlimeElement;
        CleanInvalidFieldsForCentralExplosion(I,NO_MEGA_EXPLOSION);
        for (K = 0; K < 8; K++) {
            uCoordinate = I + Playfield.nCentralExplosionCoordinates[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            switch (uCheckExplosion & 0xFFFF) {
                case (EXPLOSION_EMPTY):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = ELEMENT_SPACE;
                    break;
                case (EXPLOSION_EMPTY_MAN):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = ELEMENT_EMERALD;
                    Playfield.bManDead = true;
                    PreparePlaySound(SOUND_MAN_CRIES,I);
                    break;
                case (EXPLOSION_ELEMENT):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = uCheckExplosion >> 16;
                    break;
                case (EXPLOSION_NEWCENTRAL):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
                case (EXPLOSION_NEWCENTRAL_MEGA):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_MEGA;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
                case (EXPLOSION_NEWCENTRAL_BEETLE):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlCircleExplosion
------------------------------------------------------------------------------
Beschreibung: Wie ControlCentralExplosion(), aber ohne Mittelpunkt
Parameter
      Eingang: I, uint32_t, Index im Level (zentraler Punkt)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlCircleExplosion(uint32_t I) {
    uint32_t K;
    uint32_t uCoordinate;
    uint32_t uCheckExplosion;

    CleanInvalidFieldsForCentralExplosion(I,NO_MEGA_EXPLOSION);
    for (K = 0; K < 8; K++) {
        uCoordinate = I + Playfield.nCentralExplosionCoordinates[K];
        uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
        switch (uCheckExplosion & 0xFFFF) {
            case (EXPLOSION_EMPTY):
                Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                Playfield.pStatusAnimation[uCoordinate] = ELEMENT_SPACE;
                break;
            case (EXPLOSION_EMPTY_MAN):
                Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                Playfield.pStatusAnimation[uCoordinate] = ELEMENT_EMERALD;
                Playfield.bManDead = true;
                PreparePlaySound(SOUND_MAN_CRIES,I);
                break;
            case (EXPLOSION_ELEMENT):
                Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                Playfield.pStatusAnimation[uCoordinate] = uCheckExplosion >> 16;
                break;
            case (EXPLOSION_NEWCENTRAL):
                Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                break;
            case (EXPLOSION_NEWCENTRAL_MEGA):
                Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_MEGA;
                Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                break;
            case (EXPLOSION_NEWCENTRAL_BEETLE):
                Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                break;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlCentralMegaExplosion
------------------------------------------------------------------------------
Beschreibung: Steuert eine Mega-Explosion (3x3) + (4x3)
Parameter
      Eingang: nI, int32_t, Index im Level (zentraler Punkt)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlCentralMegaExplosion(int32_t nI) {
    uint32_t K;
    int32_t nCoordinate;
    uint32_t uCheckExplosion;
    int32_t nX;     // Lineare nCoordinate in X-
    int32_t nY;     // und Y umgerechnet
    if (Playfield.pStatusAnimation[nI] == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[nI] = ANIM_STAND;
    } else {
        Playfield.pLevel[nI] = ELEMENT_EXPLOSION_TO_ELEMENT_1;    // Mittelpunkt wird auf jedem Fall zur Explosion
        Playfield.pStatusAnimation[nI] = ELEMENT_SPACE;
        CleanInvalidFieldsForCentralExplosion(nI,MEGA_EXPLOSION);
        for (K = 0; K < 20; K++) {
            nCoordinate = nI + Playfield.nCentralMegaExplosionCoordinates[K];
            // Mega-Explosionen könnten theoretisch das Spielfeld überwinden. Daher wird hier mit X/Y-Koordinaten abegrüft, ob innerhalb des Spielfeldes gesprengt wird
            if (nCoordinate > 0) {
                nX = nCoordinate % Playfield.uLevel_X_Dimension;
                nY = nCoordinate / Playfield.uLevel_X_Dimension;
                if ((nX > 0) && (nX < (Playfield.uLevel_X_Dimension - 1)) && (nY > 0) && (nY < (Playfield.uLevel_Y_Dimension - 1))) {
                    uCheckExplosion = CheckExplosionElement(Playfield.pLevel[nCoordinate],nCoordinate);
                    switch (uCheckExplosion & 0xFFFF) {
                        case (EXPLOSION_EMPTY):
                            Playfield.pLevel[nCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                            Playfield.pStatusAnimation[nCoordinate] = ELEMENT_SPACE;
                            break;
                        case (EXPLOSION_EMPTY_MAN):
                            Playfield.pLevel[nCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                            Playfield.pStatusAnimation[nCoordinate] = ELEMENT_EMERALD;
                            Playfield.bManDead = true;
                            PreparePlaySound(SOUND_MAN_CRIES,nI);
                            break;
                        case (EXPLOSION_ELEMENT):
                            Playfield.pLevel[nCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                            Playfield.pStatusAnimation[nCoordinate] = uCheckExplosion >> 16;
                            break;
                        case (EXPLOSION_NEWCENTRAL):
                            Playfield.pLevel[nCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                            if (nCoordinate > nI) {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                            } else {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                            }
                            break;
                        case (EXPLOSION_NEWCENTRAL_MEGA):
                            Playfield.pLevel[nCoordinate] = ELEMENT_CENTRAL_EXPLOSION_MEGA;
                            if (nCoordinate > nI) {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                            } else {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                            }
                            break;
                        case (EXPLOSION_NEWCENTRAL_BEETLE):
                            Playfield.pLevel[nCoordinate] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                            if (nCoordinate > nI) {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                            } else {
                                Playfield.pStatusAnimation[nCoordinate] = ANIM_STAND;
                            }
                            break;
                    }
                }
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlCentralBeetleExplosion
------------------------------------------------------------------------------
Beschreibung: Steuert eine zentrale Käfer-Explosion (3x3).
Parameter
      Eingang: I, uint32_t, Index im Level (zentraler Punkt)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlCentralBeetleExplosion(uint32_t I) {
    uint32_t K;
    uint32_t uCoordinate;
    uint32_t uCheckExplosion;

    if (Playfield.pStatusAnimation[I] == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    } else {
        Playfield.pLevel[I] = ELEMENT_EXPLOSION_TO_ELEMENT_1;    // Mittelpunkt wird auf jedem Fall zur Explosion
        Playfield.pStatusAnimation[I] = ELEMENT_SAPPHIRE;
        CleanInvalidFieldsForCentralExplosion(I,NO_MEGA_EXPLOSION);
        for (K = 0; K < 8; K++) {
            uCoordinate = I + Playfield.nCentralExplosionCoordinates[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            switch (uCheckExplosion & 0xFFFF) {
                case (EXPLOSION_EMPTY):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = ELEMENT_EMERALD;
                    break;
                case (EXPLOSION_EMPTY_MAN):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = ELEMENT_EMERALD;
                    Playfield.bManDead = true;
                    PreparePlaySound(SOUND_MAN_CRIES,I);
                    break;
                case (EXPLOSION_ELEMENT):   // Käfer sprengt Elemente aus Mauer frei statt Emeralds zu erzeugen
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = uCheckExplosion >> 16;
                    break;
                case (EXPLOSION_NEWCENTRAL):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
                case (EXPLOSION_NEWCENTRAL_MEGA):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_MEGA;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
                case (EXPLOSION_NEWCENTRAL_BEETLE):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlCentralYamExplosion
------------------------------------------------------------------------------
Beschreibung: Steuert eine zentrale Yam-Explosion (3x3).
Parameter
      Eingang: I, uint32_t, Index im Level (zentraler Punkt)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlCentralYamExplosion(uint32_t I) {
    uint32_t K;
    uint32_t uCoordinate;
    uint32_t uCheckExplosion;
    uint32_t Y;
    uint16_t YamElements[9];

    if (Playfield.pStatusAnimation[I] == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
    } else {
        // Kopie der Yam-Elemente machen, da diese für Replikator und Säurebecken ggf. angepasst werden müssen
        memcpy(YamElements,Playfield.YamExplosions[Playfield.uYamExplosion].uElement,9 * sizeof(uint16_t));
        CleanInvalidFieldsForCentralExplosion(I,NO_MEGA_EXPLOSION);
        CheckYamContents(I,YamElements);
        Playfield.pLevel[I] = ELEMENT_EXPLOSION_TO_ELEMENT_1;    // Mittelpunkt wird auf jedem Fall zur Explosion
        Playfield.pStatusAnimation[I] = YamElements[4];  // 4 ist das mittlere YAM-Element
        Y = 0;
        for (K = 0; K < 8; K++) {
            uCoordinate = I + Playfield.nCentralExplosionCoordinates[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            switch (uCheckExplosion & 0xFFFF) {
                case (EXPLOSION_EMPTY_MAN):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = ELEMENT_EMERALD;
                    Playfield.bManDead = true;
                    PreparePlaySound(SOUND_MAN_CRIES,I);
                    break;
                case (EXPLOSION_EMPTY):
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = YamElements[Y];
                    break;
                case (EXPLOSION_ELEMENT):   // Yam sprengt Elemente aus Mauer frei statt eigene Elemente zu erzeugen
                    Playfield.pLevel[uCoordinate] = ELEMENT_EXPLOSION_TO_ELEMENT_1;
                    Playfield.pStatusAnimation[uCoordinate] = uCheckExplosion >> 16;
                    break;
                case (EXPLOSION_NEWCENTRAL):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
                case (EXPLOSION_NEWCENTRAL_BEETLE):
                    Playfield.pLevel[uCoordinate] = ELEMENT_CENTRAL_EXPLOSION_BEETLE;
                    Playfield.pStatusAnimation[uCoordinate] = ANIM_AVOID_DOUBLE_CONTROL;
                    break;
            }
            Y++;
            if (Y == 4) {   // Mittelpunkt überspringen
                Y++;
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           CheckExplosionElement
------------------------------------------------------------------------------
Beschreibung: Prüft, wie sich ein bestehendes Objekt, das sich im Bereich einer Explosion
              befindet, verhalten soll.
Parameter
      Eingang: uElement, uint16_t, Element, das bewertet werden soll.
               uCoordinate, uint32_t, lineare Koordinate des Elements in Playfield.x
      Ausgang: -
Rückgabewert:  uint32_t LOW WORD: Explosionstype
                        HIGH WORD: Element das an dieser Szelle neu entsteht
                            EXPLOSION_NONE                  bei diesem Element kann keine Explosion stattfinden, z.B. Stahl
                            EXPLOSION_EMPTY                 an dieser Stelle wird eine Explosion durchgeführt und das bestehende Element entfernt
                            EXPLOSION_EMPTY_MAN             an dieser Stelle wird eine Explosion durchgeführt und der Man entfernt/geklillt
                            EXPLOSION_ELEMENT               an dieser Stelle entsteht nach der Explosion ein neues Element
                            EXPLOSION_NEWCENTRAL            an dieser Stelle entsteht eine neue zentrale 3x3-Explosion
                            EXPLOSION_NEWCENTRAL_MEGA       an dieser Stelle entsteht eine neue zentrale Mega-Explosion
                            EXPLOSION_NEWCENTRAL_BEETLE     an dieser Stelle entsteht eine neue zentrale Käferexploasion
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
uint32_t CheckExplosionElement(uint16_t uElement, uint32_t uCoordinate) {
    uint32_t  uExplosion;
    uint16_t  uNewElement;

    switch (uElement) {
        case (ELEMENT_EXPLOSION_TO_ELEMENT_1):  // Nachfolgende Sprengungen überschreiben ältere Sprengfelder.
        case (ELEMENT_EXPLOSION_TO_ELEMENT_2):  // Achtung folgende Ausnahmen: Säurebad und Replikator werden weiter unten extra behandelt.
        case (ELEMENT_NONE):
        case (ELEMENT_STONE):
        case (ELEMENT_SAPPHIRE):
        case (ELEMENT_PERL):
        case (ELEMENT_MOLE_UP):
        case (ELEMENT_MOLE_RIGHT):
        case (ELEMENT_MOLE_DOWN):
        case (ELEMENT_MOLE_LEFT):
        case (ELEMENT_MINE_UP):
        case (ELEMENT_MINE_RIGHT):
        case (ELEMENT_MINE_DOWN):
        case (ELEMENT_MINE_LEFT):
        case (ELEMENT_EMERALD):
        case (ELEMENT_RUBY):
        case (ELEMENT_TIME_COIN):
        case (ELEMENT_SHIELD_COIN):
        case (ELEMENT_NUT):
        case (ELEMENT_ALIEN):
        case (ELEMENT_YAM):
        case (ELEMENT_SLIME):
        case (ELEMENT_EARTH_MOLE):
        case (ELEMENT_GREEN_CHEESE_GOES):
        case (ELEMENT_YELLOW_CHEESE_GOES):
        case (ELEMENT_DYNAMITE_OFF):
        // case (ELEMENT_DYNAMITE_ON): // Ab 1.15: Nicht mehr DC3 kompatibel, aber mit Emerald Mine/RnD: Für Wonder Mine Level 66
        case (ELEMENT_DOOR_RED_WOOD):
        case (ELEMENT_DOOR_YELLOW_WOOD):
        case (ELEMENT_DOOR_BLUE_WOOD):
        case (ELEMENT_DOOR_GREEN_WOOD):
        case (ELEMENT_DOOR_WHITE_WOOD):
        case (ELEMENT_MESSAGE_1):
        case (ELEMENT_MESSAGE_2):
        case (ELEMENT_MESSAGE_3):
        case (ELEMENT_MESSAGE_4):
        case (ELEMENT_MESSAGE_5):
        case (ELEMENT_MESSAGE_6):
        case (ELEMENT_MESSAGE_7):
        case (ELEMENT_MESSAGE_8):
        case (ELEMENT_TREASURECHEST_1):
        case (ELEMENT_TREASURECHEST_2):
        case (ELEMENT_TREASURECHEST_3):
        case (ELEMENT_TREASURECHEST_4):
        case (ELEMENT_TREASURECHEST_5):
        case (ELEMENT_TREASURECHEST_6):
        case (ELEMENT_TREASURECHEST_7):
        case (ELEMENT_TREASURECHEST_8):
        case (ELEMENT_KEY_RED):
        case (ELEMENT_KEY_YELLOW):
        case (ELEMENT_KEY_BLUE):
        case (ELEMENT_KEY_GREEN):
        case (ELEMENT_KEY_WHITE):
        case (ELEMENT_KEY_GENERAL):
        case (ELEMENT_WALL_ROUND):
        case (ELEMENT_EARTH):
        case (ELEMENT_EARTH_INVISIBLE):
        case (ELEMENT_MINE_EARTH):
        case (ELEMENT_GRASS):
        case (ELEMENT_GRASS_COMES):
        case (ELEMENT_WALL_CORNERED):
        case (ELEMENT_WALL_GROW_LEFT):
        case (ELEMENT_WALL_GROW_RIGHT):
        case (ELEMENT_WALL_GROW_UP):
        case (ELEMENT_WALL_GROW_DOWN):
        case (ELEMENT_WALL_GROW_LEFT_RIGHT):
        case (ELEMENT_WALL_GROW_UP_DOWN):
        case (ELEMENT_WALL_GROW_ALL):
        case (ELEMENT_WALL_GROWING_LEFT):
        case (ELEMENT_WALL_GROWING_RIGHT):
        case (ELEMENT_WALL_GROWING_UP):
        case (ELEMENT_WALL_GROWING_DOWN):
        case (ELEMENT_DOOR_ONLY_UP_WALL):
        case (ELEMENT_DOOR_ONLY_DOWN_WALL):
        case (ELEMENT_DOOR_ONLY_LEFT_WALL):
        case (ELEMENT_DOOR_ONLY_RIGHT_WALL):
        case (ELEMENT_HAMMER):
        case (ELEMENT_MAGIC_WALL):
        case (ELEMENT_WHEEL):
        case (ELEMENT_QUICKSAND):
        case (ELEMENT_QUICKSAND_STONE):
        case (ELEMENT_STONE_SINK):
        case (ELEMENT_STONE_SAG):
        case (ELEMENT_QUICKSAND_SLOW):
        case (ELEMENT_QUICKSAND_STONE_SLOW):
        case (ELEMENT_STONE_SINK_SLOW):
        case (ELEMENT_STONE_SAG_SLOW):
        case (ELEMENT_DOOR_END_NOT_READY):
        case (ELEMENT_GREEN_DROP_COMES):
        case (ELEMENT_GREEN_DROP):
        case (ELEMENT_GREEN_CHEESE):
        case (ELEMENT_YELLOW_DROP_COMES):
        case (ELEMENT_YELLOW_DROP):
        case (ELEMENT_YELLOW_CHEESE):
        case (ELEMENT_WALL_ROUND_PIKE):
        case (ELEMENT_DOOR_END_READY):
        case (ELEMENT_WALL_NOT_ROUND):
        case (ELEMENT_WALL_INVISIBLE):
        case (ELEMENT_FONT_BLUE_EXCLAMATION):
        case (ELEMENT_FONT_BLUE_ARROW_RIGHT):
        case (ELEMENT_FONT_BLUE_ARROW_UP):
        case (ELEMENT_FONT_BLUE_ARROW_DOWN):
        case (ELEMENT_FONT_BLUE_APOSTROPHE):
        case (ELEMENT_FONT_BLUE_BRACE_OPEN):
        case (ELEMENT_FONT_BLUE_BRACE_CLOSE):
        case (ELEMENT_FONT_BLUE_COPYRIGHT):
        case (ELEMENT_FONT_BLUE_PLUS):
        case (ELEMENT_FONT_BLUE_COMMA):
        case (ELEMENT_FONT_BLUE_MINUS):
        case (ELEMENT_FONT_BLUE_DOT):
        case (ELEMENT_FONT_BLUE_SLASH):
        case (ELEMENT_FONT_BLUE_0):
        case (ELEMENT_FONT_BLUE_1):
        case (ELEMENT_FONT_BLUE_2):
        case (ELEMENT_FONT_BLUE_3):
        case (ELEMENT_FONT_BLUE_4):
        case (ELEMENT_FONT_BLUE_5):
        case (ELEMENT_FONT_BLUE_6):
        case (ELEMENT_FONT_BLUE_7):
        case (ELEMENT_FONT_BLUE_8):
        case (ELEMENT_FONT_BLUE_9):
        case (ELEMENT_FONT_BLUE_DOUBLE_DOT):
        case (ELEMENT_FONT_BLUE_PLATE):
        case (ELEMENT_FONT_BLUE_ARROW_LEFT):
        case (ELEMENT_FONT_BLUE_QUESTION_MARK):
        case (ELEMENT_FONT_BLUE_A):
        case (ELEMENT_FONT_BLUE_B):
        case (ELEMENT_FONT_BLUE_C):
        case (ELEMENT_FONT_BLUE_D):
        case (ELEMENT_FONT_BLUE_E):
        case (ELEMENT_FONT_BLUE_F):
        case (ELEMENT_FONT_BLUE_G):
        case (ELEMENT_FONT_BLUE_H):
        case (ELEMENT_FONT_BLUE_I):
        case (ELEMENT_FONT_BLUE_J):
        case (ELEMENT_FONT_BLUE_K):
        case (ELEMENT_FONT_BLUE_L):
        case (ELEMENT_FONT_BLUE_M):
        case (ELEMENT_FONT_BLUE_N):
        case (ELEMENT_FONT_BLUE_O):
        case (ELEMENT_FONT_BLUE_P):
        case (ELEMENT_FONT_BLUE_Q):
        case (ELEMENT_FONT_BLUE_R):
        case (ELEMENT_FONT_BLUE_S):
        case (ELEMENT_FONT_BLUE_T):
        case (ELEMENT_FONT_BLUE_U):
        case (ELEMENT_FONT_BLUE_V):
        case (ELEMENT_FONT_BLUE_W):
        case (ELEMENT_FONT_BLUE_X):
        case (ELEMENT_FONT_BLUE_Y):
        case (ELEMENT_FONT_BLUE_Z):
        case (ELEMENT_FONT_BLUE_AE):
        case (ELEMENT_FONT_BLUE_OE):
        case (ELEMENT_FONT_BLUE_UE):
        case (ELEMENT_FONT_GREEN_EXCLAMATION):
        case (ELEMENT_FONT_GREEN_ARROW_RIGHT):
        case (ELEMENT_FONT_GREEN_ARROW_UP):
        case (ELEMENT_FONT_GREEN_ARROW_DOWN):
        case (ELEMENT_FONT_GREEN_APOSTROPHE):
        case (ELEMENT_FONT_GREEN_BRACE_OPEN):
        case (ELEMENT_FONT_GREEN_BRACE_CLOSE):
        case (ELEMENT_FONT_GREEN_COPYRIGHT):
        case (ELEMENT_FONT_GREEN_PLUS):
        case (ELEMENT_FONT_GREEN_COMMA):
        case (ELEMENT_FONT_GREEN_MINUS):
        case (ELEMENT_FONT_GREEN_DOT):
        case (ELEMENT_FONT_GREEN_SLASH):
        case (ELEMENT_FONT_GREEN_0):
        case (ELEMENT_FONT_GREEN_1):
        case (ELEMENT_FONT_GREEN_2):
        case (ELEMENT_FONT_GREEN_3):
        case (ELEMENT_FONT_GREEN_4):
        case (ELEMENT_FONT_GREEN_5):
        case (ELEMENT_FONT_GREEN_6):
        case (ELEMENT_FONT_GREEN_7):
        case (ELEMENT_FONT_GREEN_8):
        case (ELEMENT_FONT_GREEN_9):
        case (ELEMENT_FONT_GREEN_DOUBLE_DOT):
        case (ELEMENT_FONT_GREEN_PLATE):
        case (ELEMENT_FONT_GREEN_ARROW_LEFT):
        case (ELEMENT_FONT_GREEN_QUESTION_MARK):
        case (ELEMENT_FONT_GREEN_A):
        case (ELEMENT_FONT_GREEN_B):
        case (ELEMENT_FONT_GREEN_C):
        case (ELEMENT_FONT_GREEN_D):
        case (ELEMENT_FONT_GREEN_E):
        case (ELEMENT_FONT_GREEN_F):
        case (ELEMENT_FONT_GREEN_G):
        case (ELEMENT_FONT_GREEN_H):
        case (ELEMENT_FONT_GREEN_I):
        case (ELEMENT_FONT_GREEN_J):
        case (ELEMENT_FONT_GREEN_K):
        case (ELEMENT_FONT_GREEN_L):
        case (ELEMENT_FONT_GREEN_M):
        case (ELEMENT_FONT_GREEN_N):
        case (ELEMENT_FONT_GREEN_O):
        case (ELEMENT_FONT_GREEN_P):
        case (ELEMENT_FONT_GREEN_Q):
        case (ELEMENT_FONT_GREEN_R):
        case (ELEMENT_FONT_GREEN_S):
        case (ELEMENT_FONT_GREEN_T):
        case (ELEMENT_FONT_GREEN_U):
        case (ELEMENT_FONT_GREEN_V):
        case (ELEMENT_FONT_GREEN_W):
        case (ELEMENT_FONT_GREEN_X):
        case (ELEMENT_FONT_GREEN_Y):
        case (ELEMENT_FONT_GREEN_Z):
        case (ELEMENT_FONT_GREEN_AE):
        case (ELEMENT_FONT_GREEN_OE):
        case (ELEMENT_FONT_GREEN_UE):
        case (ELEMENT_FONT_BLUE_SEMICOLON):
        case (ELEMENT_FONT_GREEN_SEMICOLON):
        case (ELEMENT_FONT_BLUE_DOUBLE_QUOTE):
        case (ELEMENT_FONT_GREEN_DOUBLE_QUOTE):
            uExplosion = EXPLOSION_EMPTY;
            if ((uElement == ELEMENT_WHEEL) && (Playfield.pStatusAnimation[uCoordinate] == ANIM_WHEEL_RUN)) {
                Playfield.bWheelRunning = false;
                Playfield.uTimeWheelRotationLeft = 0;
                Playfield.pStatusAnimation[uCoordinate] = ANIM_STAND;
                Playfield.uWheelRunningXpos = 0;
                Playfield.uWheelRunningYpos = 0;
            } else if ((uElement == ELEMENT_EXPLOSION_TO_ELEMENT_1) || (uElement == ELEMENT_EXPLOSION_TO_ELEMENT_2)) {
                // Hier muss geprüft werden, das eine überschreibende Explosion keine Säurebäder und Replikatoren zerstört.
                uNewElement = Playfield.pStatusAnimation[uCoordinate] & 0xFFFF; // Das ist ein Explosionsfeld, an dem ein Stück Säurebad/Replikator entsteht
                if (IsAcidPoolOrReplicatorElement(uNewElement)) {
                    uExplosion = EXPLOSION_NONE;    // Säurebad und Replikator belassen
                }
            }
            break;
        case (ELEMENT_SPACE):
            if (IS_SPACE(uCoordinate)) {
                uExplosion = EXPLOSION_EMPTY;
            } else {
                uExplosion = EXPLOSION_NONE;
            }
            break;
        case (ELEMENT_MAN):
            if ((Playfield.bManProtected) || (Playfield.uShieldCoinTimeLeft > 0)) {
                uExplosion = EXPLOSION_NONE;
            } else {
                uExplosion = EXPLOSION_EMPTY_MAN;
            }
            break;
        case (ELEMENT_WALL_WITH_TIME_COIN):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_TIME_COIN << 16);
            break;
        case (ELEMENT_WALL_WITH_SHIELD_COIN):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_SHIELD_COIN << 16);
            break;
        case (ELEMENT_WALL_WITH_EMERALD):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_EMERALD << 16);
            break;
        case (ELEMENT_WALL_WITH_RUBY):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_RUBY << 16);
            break;
        case (ELEMENT_WALL_WITH_SAPPHIRE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_SAPPHIRE << 16);
            break;
        case (ELEMENT_WALL_WITH_PERL):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_PERL << 16);
            break;
        case (ELEMENT_WALL_WITH_CRYSTAL):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_CRYSTAL << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_RED):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_RED << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_GREEN):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_GREEN << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_BLUE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_BLUE << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_YELLOW):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_YELLOW << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_WHITE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_WHITE << 16);
            break;
        case (ELEMENT_WALL_WITH_KEY_GENERAL):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_KEY_GENERAL << 16);
            break;
        case (ELEMENT_WALL_WITH_BOMB):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_BOMB << 16);
            break;
        case (ELEMENT_WALL_WITH_MEGABOMB):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_MEGABOMB << 16);
            break;
        case (ELEMENT_WALL_WITH_STONE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_STONE << 16);
            break;
        case (ELEMENT_WALL_WITH_NUT):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_NUT << 16);
            break;
        case (ELEMENT_WALL_WITH_WHEEL):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_WHEEL << 16);
            break;
        case (ELEMENT_WALL_WITH_DYNAMITE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_DYNAMITE_OFF << 16);
            break;
        case (ELEMENT_WALL_WITH_ENDDOOR):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_DOOR_END_NOT_READY << 16);
            break;
        case (ELEMENT_WALL_WITH_ENDDOOR_READY):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_DOOR_END_READY << 16);
            break;
        case (ELEMENT_WALL_WITH_MINE_UP):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_MINE_UP << 16);
            break;
        case (ELEMENT_WALL_WITH_MOLE_UP):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_MOLE_UP << 16);
            break;
        case (ELEMENT_WALL_WITH_GREEN_CHEESE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_GREEN_DROP << 16);
            break;
        case (ELEMENT_WALL_WITH_YELLOW_CHEESE):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_YELLOW_DROP << 16);
            break;
        case (ELEMENT_WALL_WITH_BEETLE_UP):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_BEETLE_UP << 16);
            break;
        case (ELEMENT_WALL_WITH_YAM):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_YAM << 16);
            break;
        case (ELEMENT_WALL_WITH_SLIME):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_SLIME << 16);
            break;
        case (ELEMENT_WALL_WITH_ALIEN):
            uExplosion = EXPLOSION_ELEMENT | (ELEMENT_ALIEN << 16);
            break;
        case (ELEMENT_BOMB):
        case (ELEMENT_REMOTEBOMB):
            uExplosion = EXPLOSION_NEWCENTRAL;
            break;
        case (ELEMENT_MEGABOMB):
            uExplosion = EXPLOSION_NEWCENTRAL_MEGA;
            break;
        case (ELEMENT_MINE_CONTACT):
            uExplosion = EXPLOSION_NEWCENTRAL;
            break;
        case (ELEMENT_BEETLE_UP):
        case (ELEMENT_BEETLE_RIGHT):
        case (ELEMENT_BEETLE_DOWN):
        case (ELEMENT_BEETLE_LEFT):
            uExplosion = EXPLOSION_NEWCENTRAL_BEETLE;
            break;
        default:
            uExplosion = EXPLOSION_NONE;
    }
    return uExplosion;
}


/*----------------------------------------------------------------------------
Name:           YamHasReplicatorAcidPool
------------------------------------------------------------------------------
Beschreibung:   Prüft, ob eine YAM-Explosion einen Replikator oder ein Säurebecken enthält.
                Der Leveleditor stellt bereits sicher, dass Replikator und Säurebecken
                korrekt in der Yam-Explosion kodiert sind.
Parameter
      Eingang: YamExplosion, uint16_t *, Zeiger auf 3x3 = 9 Explosions-Elemente eines Yams
      Ausgang: -
Rückgabewert:  int32_t
               0 = kein Replikator oder Säurebecken enthalten
               1 = Replikator in oberer Hälfte (0,1,2,3,5)
               2 = Replikator in unterer Hälfte (3,4,5,6,8)
               3 = Säurebecken in oberer Hälfte (0,1,2,3,4,5)
               4 = Säurebecken in unterer Hälfte (3,4,5,6,7,8)
Seiteneffekte: -
------------------------------------------------------------------------------*/
int32_t YamHasReplicatorAcidPool(uint16_t *YamExplosion) {
    int32_t nRet;

    nRet = 0;
    if  ( (YamExplosion[0] == ELEMENT_REPLICATOR_RED_TOP_LEFT) || (YamExplosion[0] == ELEMENT_REPLICATOR_GREEN_TOP_LEFT) || (YamExplosion[0] == ELEMENT_REPLICATOR_BLUE_TOP_LEFT) || (YamExplosion[0] == ELEMENT_REPLICATOR_YELLOW_TOP_LEFT) ) {
        nRet = 1;
    } else  if ( (YamExplosion[3] == ELEMENT_REPLICATOR_RED_TOP_LEFT) || (YamExplosion[3] == ELEMENT_REPLICATOR_GREEN_TOP_LEFT) || (YamExplosion[3] == ELEMENT_REPLICATOR_BLUE_TOP_LEFT) || (YamExplosion[3] == ELEMENT_REPLICATOR_YELLOW_TOP_LEFT) ) {
        nRet = 2;
    } else if  (YamExplosion[0] == ELEMENT_ACIDPOOL_TOP_LEFT) {
        nRet = 3;
    } else if  (YamExplosion[3] == ELEMENT_ACIDPOOL_TOP_LEFT) {
        nRet = 4;
    }
    return nRet;
}


/*----------------------------------------------------------------------------
Name:           CheckYamContents
------------------------------------------------------------------------------
Beschreibung:   Falls eine Yam-Explosion einen Replikator oder ein Säurebecken enthält,
                muss ggf. vorher die Yam-Explosion angepasst werden, wenn der R. oder das S.
                nicht vollständig platziert werden kann.
                Kann die Platzierung nicht vollständig erfolgen, so werden
                die R./S.-Elemente durch ELEMENT_STEEL_WARNING ersetzt.
Parameter
      Eingang: I, uint32_t, Zentrum der Yam-Explosion
               YamElements, uint16_t *, Zeiger auf bisherige Yam-Elemente
      Ausgang: YamElements, uint16_t *, Zeiger auf angepasste Yam-Elemente
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckYamContents(uint32_t I, uint16_t *YamElements) {
    bool bReplace;
    uint32_t K;
    uint32_t uCoordinate;
    uint32_t uCheckExplosion;
    int32_t nYamContent;
    // YamContent
    // 0 = kein Replikator oder Säurebecken enthalten
    // 1 = Replikator in oberer Hälfte (0,1,2,3,5)
    // 2 = Replikator in unterer Hälfte (3,4,5,6,8)
    // 3 = Säurebecken in oberer Hälfte (0,1,2,3,4,5)
    // 4 = Säurebecken in unterer Hälfte (3,4,5,6,7,8)
    bReplace = false;
    nYamContent = YamHasReplicatorAcidPool(YamElements);
    if (nYamContent == 0) {
        return;                         // Yam-Explosion enthält keine Maschine (Replikator oder Säurebecken)
    } else if (nYamContent == 1) {      // Replikator in oberer Hälfte
        for (K = 0; (K < 5) && (!bReplace); K++) {
            uCoordinate = I + Playfield.nCheckReplicatorForYamExplosionTop[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            bReplace = (uCheckExplosion == EXPLOSION_NONE); // true = Replikator-Teil-Element kann nicht erzeugt werden
        }
        if (bReplace) {
            for (K = 0; K <= 5; K++) {
                YamElements[K] = ELEMENT_STEEL_WARNING;     // Statt Replikator Stahl-Warnschilder erzeugen
            }
        } else {
            // Replikator kann vollständig erzeugt werden -> Sicherheitshalber im Level an dieser Stelle Spaces erzeugen
            for (K = 0; (K < 5); K++) {
                uCoordinate = I + Playfield.nCheckReplicatorForYamExplosionTop[K];
                Playfield.pLevel[uCoordinate] = ELEMENT_SPACE;
            }
        }
    } else if (nYamContent == 2) {      // Replikator in unterer Hälfte
        for (K = 0; (K < 5) && (!bReplace); K++) {
            uCoordinate = I + Playfield.nCheckReplicatorForYamExplosionButtom[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            bReplace = (uCheckExplosion == EXPLOSION_NONE); // true = Replikator-Teil-Element kann nicht erzeugt werden
        }
        if (bReplace) {
            for (K = 0; K <= 5; K++) {
                YamElements[3 + K] = ELEMENT_STEEL_WARNING;     // Statt Replikator Stahl-Warnschilder erzeugen
            }
        } else {
            // Replikator kann vollständig erzeugt werden -> Sicherheitshalber im Level an dieser Stelle Spaces erzeugen
            for (K = 0; (K < 5); K++) {
                uCoordinate = I + Playfield.nCheckReplicatorForYamExplosionButtom[K];
                Playfield.pLevel[uCoordinate] = ELEMENT_SPACE;
            }
        }
    } else if (nYamContent == 3) {       // Säurebecken in oberer Hälfte
        for (K = 0; (K < 6) && (!bReplace); K++) {
            uCoordinate = I + Playfield.nCheckAcidPoolForYamExplosionTop[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            bReplace = (uCheckExplosion == EXPLOSION_NONE); // true = Säurebecken-Teil-Element kann nicht erzeugt werden
        }
        if (bReplace) {
            for (K = 0; K <= 5; K++) {
                YamElements[K] = ELEMENT_STEEL_WARNING;     // Statt Säurebecken Stahl-Warnschilder erzeugen
            }
        } else {
            // Säurebecken kann vollständig erzeugt werden -> Sicherheitshalber im Level an dieser Stelle Spaces erzeugen
            for (K = 0; (K < 6); K++) {
                uCoordinate = I + Playfield.nCheckAcidPoolForYamExplosionTop[K];
                Playfield.pLevel[uCoordinate] = ELEMENT_SPACE;
            }
        }
    } else {                            // Säurebecken in unterer Hälfte
        for (K = 0; (K < 6) && (!bReplace); K++) {
            uCoordinate = I + Playfield.nCheckAcidPoolForYamExplosionButtom[K];
            uCheckExplosion = CheckExplosionElement(Playfield.pLevel[uCoordinate],uCoordinate);
            bReplace = (uCheckExplosion == EXPLOSION_NONE); // true = Säurebecken-Teil-Element kann nicht erzeugt werden
        }
        if (bReplace) {
            for (K = 0; K <= 5; K++) {
                YamElements[3 + K] = ELEMENT_STEEL_WARNING;     // Statt Säurebecken Stahl-Warnschilder erzeugen
            }
        } else {
            // Säurebecken kann vollständig erzeugt werden -> Sicherheitshalber im Level an dieser Stelle Spaces erzeugen
            for (K = 0; (K < 6); K++) {
                uCoordinate = I + Playfield.nCheckAcidPoolForYamExplosionButtom[K];
                Playfield.pLevel[uCoordinate] = ELEMENT_SPACE;
            }
        }
    }
}


/*----------------------------------------------------------------------------
Name:           IsDangerousEnemyAround
------------------------------------------------------------------------------
Beschreibung: Prüft, ob sich ein "gefährlicher" Feind (Standmine, Käfer oder Mine)
              um Position I befindet. Die Funktion wird nur in ControlMan() aufgerufen.
Parameter
      Eingang: I, uint32_t, Index im Level, Position, an der geprüft werden soll
      Ausgang: puDangerPos, uint32_t *, Zeiger auf Positionen der gefährlichen Elemente
                            Speicher für mindestens 4 uint32_t
                            Falls Position = 0xFFFFFFFF, dann ungültig
               puElement, uint16_t *, Zeiger auf Gefährlichkeits-Element,
                            Speicher für mindestens 4 uint16_t
                        ELEMENT_BEETLE_LEFT
                        ELEMENT_MINE_LEFT (auch für EMERALD_STANDMINE)
Rückgabewert:  bool, true = "gefährlicher" Feind hat Kontakt mit Position I
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
bool IsDangerousEnemyAround(uint32_t I, uint32_t *puDangerPos, uint16_t *puElement) {
    uint32_t K;

    if ((puDangerPos == NULL) || (puElement == NULL)) {
        return false;
    }

    for (K = 0; K < 4; K++) {
        puDangerPos[K] = 0xFFFFFFFF;
        puElement[K] = ELEMENT_INVALID;
    }
    K = 0;
    if ( (Playfield.pLevel[I - 1] == ELEMENT_MINE_CONTACT) ||
         (Playfield.pLevel[I - 1] == ELEMENT_MINE_DOWN) ||
         (Playfield.pLevel[I - 1] == ELEMENT_MINE_UP) ||
         (Playfield.pLevel[I - 1] == ELEMENT_MINE_LEFT) ||
         (Playfield.pLevel[I - 1] == ELEMENT_MINE_RIGHT) ) {
            puDangerPos[K] = I - 1;
            puElement[K] = ELEMENT_MINE_LEFT;
            K++;
    } else if ( (Playfield.pLevel[I - 1] == ELEMENT_BEETLE_DOWN) ||
                (Playfield.pLevel[I - 1] == ELEMENT_BEETLE_UP) ||
                (Playfield.pLevel[I - 1] == ELEMENT_BEETLE_LEFT) ||
                (Playfield.pLevel[I - 1] == ELEMENT_BEETLE_RIGHT) ) {
            puDangerPos[K] = I - 1;
            puElement[K] = ELEMENT_BEETLE_LEFT;
            K++;
    }
    if ( (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_CONTACT) ||
         (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_DOWN) ||
         (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_UP) ||
         (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_LEFT) ||
         (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_RIGHT) ) {
            puDangerPos[K] = I - Playfield.uLevel_X_Dimension;
            puElement[K] = ELEMENT_MINE_LEFT;
            K++;
    } else if ( (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_DOWN) ||
                (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_UP) ||
                (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_LEFT) ||
                (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_RIGHT) ) {
            puDangerPos[K] = I - Playfield.uLevel_X_Dimension;
            puElement[K] = ELEMENT_BEETLE_LEFT;
            K++;
    }
    if ( (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_CONTACT) ||
         (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_DOWN) ||
         (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_UP) ||
         (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_LEFT) ||
         (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_RIGHT) ) {
            puDangerPos[K] = I + Playfield.uLevel_X_Dimension;
            puElement[K] = ELEMENT_MINE_LEFT;
            K++;
    } else if ( (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_DOWN) ||
                (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_UP) ||
                (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_LEFT) ||
                (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_BEETLE_RIGHT) ) {
            puDangerPos[K] = I + Playfield.uLevel_X_Dimension;
            puElement[K] = ELEMENT_BEETLE_LEFT;
            K++;
    }
    if ( (Playfield.pLevel[I + 1] == ELEMENT_MINE_CONTACT) ||
         (Playfield.pLevel[I + 1] == ELEMENT_MINE_DOWN) ||
         (Playfield.pLevel[I + 1] == ELEMENT_MINE_UP) ||
         (Playfield.pLevel[I + 1] == ELEMENT_MINE_LEFT) ||
         (Playfield.pLevel[I + 1] == ELEMENT_MINE_RIGHT) ) {
            puDangerPos[K] = I + 1;
            puElement[K] = ELEMENT_MINE_LEFT;
            K++;
    } else if ( (Playfield.pLevel[I + 1] == ELEMENT_BEETLE_DOWN) ||
         (Playfield.pLevel[I + 1] == ELEMENT_BEETLE_UP) ||
         (Playfield.pLevel[I + 1] == ELEMENT_BEETLE_LEFT) ||
         (Playfield.pLevel[I + 1] == ELEMENT_BEETLE_RIGHT) ) {
            puDangerPos[K] = I + 1;
            puElement[K] = ELEMENT_BEETLE_LEFT;
            K++;
    }
    return (K > 0);
}
