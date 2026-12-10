#include "EmeraldMine.h"
#include "mystd.h"
#include "yam.h"
#include "sound.h"

extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           ControlYam
------------------------------------------------------------------------------
Beschreibung: Steuert einen Yam.
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Yam-Koordinate)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlYam(uint32_t I) {
    int32_t nRandom;
    uint32_t uAnimStatus;

    if ( ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN1) || ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_BORN2) ) {
        // Yam kann vom Replikator geboren werden, dann hier nichts machen
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
        return;
    }
    // Zunächst prüfen, ob es um den YAM einen Saphir gibt, den er fressen kann. Es werden keine "blitzenden" Saphire gefressen.
    if ((Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_SAPPHIRE) && (Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] == ANIM_STAND)) {
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_SAPPHIRE_SHRINK;
        Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED_EATEN; // YAM ist beim Fressen blockiert.
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_DOWN;
        // Entschärft Yam eine hinter dem Saphir liegende Kontaktbombe?
        if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension + Playfield.uLevel_X_Dimension] == ELEMENT_MINE_CONTACT) {
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension + Playfield.uLevel_X_Dimension] = ANIM_EXPLODE_CONTACT_MINE;
        }
        PreparePlaySound(SOUND_YAM,I);
    } else if ((Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_SAPPHIRE) && (Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] == ANIM_STAND)) {
        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_SAPPHIRE_SHRINK;
        Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED_EATEN; // YAM ist beim Fressen blockiert.
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_UP;
        // Entschärft Yam eine hinter dem Saphir liegende Kontaktbombe?
        if (Playfield.pLevel[I - Playfield.uLevel_X_Dimension - Playfield.uLevel_X_Dimension] == ELEMENT_MINE_CONTACT) {
            Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension - Playfield.uLevel_X_Dimension] = ANIM_EXPLODE_CONTACT_MINE;
        }
        PreparePlaySound(SOUND_YAM,I);
    } else if ((Playfield.pLevel[I + 1] == ELEMENT_SAPPHIRE) && (Playfield.pStatusAnimation[I + 1] == ANIM_STAND)) {
        Playfield.pStatusAnimation[I + 1] = ANIM_SAPPHIRE_SHRINK;
        Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED_EATEN; // YAM ist beim Fressen blockiert.
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_RIGHT;
        // Entschärft Yam eine hinter dem Saphir liegende Kontaktbombe?
        if (Playfield.pLevel[I + 2] == ELEMENT_MINE_CONTACT) {
            Playfield.pStatusAnimation[I + 2] = ANIM_EXPLODE_CONTACT_MINE;
        }
        PreparePlaySound(SOUND_YAM,I);
    } else if ((Playfield.pLevel[I - 1] == ELEMENT_SAPPHIRE) && (Playfield.pStatusAnimation[I - 1] == ANIM_STAND)) {
        Playfield.pStatusAnimation[I - 1] = ANIM_SAPPHIRE_SHRINK;
        Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED_EATEN; // YAM ist beim Fressen blockiert.
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_LEFT;
        // Entschärft Yam eine hinter dem Saphir liegende Kontaktbombe?
        if (Playfield.pLevel[I - 2] == ELEMENT_MINE_CONTACT) {
            Playfield.pStatusAnimation[I - 2] = ANIM_EXPLODE_CONTACT_MINE;
        }
        PreparePlaySound(SOUND_YAM,I);
    } else {
        // YAM frisst nicht
        uAnimStatus = Playfield.pLastYamSlimeDirection[I] << 8;
        switch (uAnimStatus) {
            case (ANIM_STAND):
                // Falls YAM steht und nichts frist, dann neue zufällige Richtung wählen
                nRandom = randn(1,4);       // Ergibt Zufallszahl zwischen 1-4  (1 = links, 2 = oben, 3 = rechts, 4 = runter)
                switch (nRandom) {
                    case (1):   // Links
                        CheckYamGoLeft(I);
                        break;
                    case (2):   // Oben
                        CheckYamGoUp(I);
                        break;
                    case (3):   // Rechts
                        CheckYamGoRight(I);
                        break;
                    case (4):   // Unten
                        CheckYamGoDown(I);
                        break;
                    default:
                        Playfield.pStatusAnimation[I] = ANIM_STAND | ANIM_YAM_WAS_BLOCKED; // YAM macht nichts.
                        PreparePlaySound(SOUND_YAM,I);
                        break;
                }
                break;
            case (ANIM_LEFT):
                CheckYamGoLeft(I);
                break;
            case (ANIM_UP):
                CheckYamGoUp(I);
                break;
            case (ANIM_RIGHT):
                CheckYamGoRight(I);
                break;
            case (ANIM_DOWN):
                CheckYamGoDown(I);
                break;
            default:
                // bei ANIM_BORN1 und ANIM_BORN2
                break;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           CheckYamGoLeft
------------------------------------------------------------------------------
Beschreibung: Prüft, ob Yam nach links laufen kann. Falls möglich, wird der Yam
              auf die neue Position gesetzt. Falls nicht, bleibt der Status auf "stand".
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Yam-Koordinate)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckYamGoLeft(uint32_t I) {
    if (IS_SPACE(I - 1)) {
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED_EATEN) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_LEFT;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            SetElementToNextPosition(I,ANIM_LEFT,ANIM_CLEAN_RIGHT,ELEMENT_YAM);
            Playfield.pLastYamSlimeDirection[I - 1] = LAST_YAM_DIR_LEFT;
        }
    } else if ((Playfield.pLevel[I - 1] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {  // Kann Man erwischt werden?
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            // SDL_Log("Yam kills man -> left");
            Playfield.pLevel[I] = ELEMENT_YAM_KILLS_MAN;
            Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_LEFT;
            Playfield.pLevel[I - 1] = ELEMENT_MAN_DIES;
            Playfield.pStatusAnimation[I - 1] = ANIM_MAN_DIES_P1;
            Playfield.bManDead = true;
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_LEFT;
            PreparePlaySound(SOUND_MAN_CRIES,I);
        }
    } else {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
        if (IsYamCompleteBlocked(I)) {
            Playfield.pStatusAnimation[I] |= ANIM_YAM_WAS_BLOCKED;
        }
        PreparePlaySound(SOUND_YAM,I);
    }
}


/*----------------------------------------------------------------------------
Name:           CheckYamGoRight
------------------------------------------------------------------------------
Beschreibung: Prüft, ob Yam nach rechts laufen kann. Falls möglich, wird der Yam
              auf die neue Position gesetzt. Falls nicht, bleibt der Status auf "stand".
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Yam-Koordinate)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckYamGoRight(uint32_t I) {
    if (IS_SPACE(I + 1)) {
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED_EATEN) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_RIGHT;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            SetElementToNextPosition(I,ANIM_RIGHT,ANIM_CLEAN_LEFT,ELEMENT_YAM);
            Playfield.pLastYamSlimeDirection[I + 1] = LAST_YAM_DIR_RIGHT;
        }
    } else if ((Playfield.pLevel[I + 1] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {  // Kann Man erwischt werden?
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            // SDL_Log("Yam kills man -> right");
            Playfield.pLevel[I] = ELEMENT_YAM_KILLS_MAN;
            Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_RIGHT | ANIM_AVOID_DOUBLE_CONTROL;
            Playfield.pLevel[I + 1] = ELEMENT_MAN_DIES;
            Playfield.pStatusAnimation[I + 1] = ANIM_MAN_DIES_P1 | ANIM_AVOID_DOUBLE_CONTROL;
            Playfield.bManDead = true;
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_RIGHT;
            PreparePlaySound(SOUND_MAN_CRIES,I);
        }
    } else {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
        if (IsYamCompleteBlocked(I)) {
            Playfield.pStatusAnimation[I] |= ANIM_YAM_WAS_BLOCKED;
        }
        PreparePlaySound(SOUND_YAM,I);
    }
}


/*----------------------------------------------------------------------------
Name:           CheckYamGoUp
------------------------------------------------------------------------------
Beschreibung: Prüft, ob Yam nach oben laufen kann. Falls möglich, wird der Yam
              auf die neue Position gesetzt. Falls nicht, bleibt der Status auf "stand".
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Yam-Koordinate)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckYamGoUp(uint32_t I) {
    if (IS_SPACE(I - Playfield.uLevel_X_Dimension)) {
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED_EATEN) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_UP;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            SetElementToNextPosition(I,ANIM_UP,ANIM_CLEAN_DOWN,ELEMENT_YAM);
            Playfield.pLastYamSlimeDirection[I - Playfield.uLevel_X_Dimension] = LAST_YAM_DIR_UP;
        }
    } else if ((Playfield.pLevel[I - Playfield.uLevel_X_Dimension] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {  // Kann Man erwischt werden?
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            // SDL_Log("Yam kills man -> up");
            Playfield.pLevel[I] = ELEMENT_YAM_KILLS_MAN;
            Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_UP;
            Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = ELEMENT_MAN_DIES;
            Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_MAN_DIES_P1;
            Playfield.bManDead = true;
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_UP;
            PreparePlaySound(SOUND_MAN_CRIES,I);
        }
    } else {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
        if (IsYamCompleteBlocked(I)) {
            Playfield.pStatusAnimation[I] |= ANIM_YAM_WAS_BLOCKED;
        }
        PreparePlaySound(SOUND_YAM,I);
    }
}


/*----------------------------------------------------------------------------
Name:           CheckYamGoDown
------------------------------------------------------------------------------
Beschreibung: Prüft, ob Yam nach unten laufen kann. Falls möglich, wird der Yam
              auf die neue Position gesetzt. Falls nicht, bleibt der Status auf "stand".
Parameter
      Eingang: I, uint32_t, Index im Level (lineare Yam-Koordinate)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void CheckYamGoDown(uint32_t I) {
    if (IS_SPACE(I + Playfield.uLevel_X_Dimension)) {
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED_EATEN) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_DOWN;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            SetElementToNextPosition(I,ANIM_DOWN,ANIM_CLEAN_UP,ELEMENT_YAM);
            Playfield.pLastYamSlimeDirection[I + Playfield.uLevel_X_Dimension] = LAST_YAM_DIR_DOWN;
        }
    } else if (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_ACIDPOOL) {   // Fällt Yam ins Säurebecken?
        // SDL_Log("Yam falls in pool");
        Playfield.pLevel[I] = ELEMENT_ACIDPOOL_DESTROY;
        Playfield.pInvalidElement[I] = ELEMENT_YAM;
        PreparePlaySound(SOUND_POOL_BLUB,I);
        return;
    } else if ((Playfield.pLevel[I + Playfield.uLevel_X_Dimension] == ELEMENT_MAN) && (!Playfield.bManProtected) && (Playfield.uShieldCoinTimeLeft == 0)) {  // Kann Man erwischt werden?
        // Yam ist jetzt frei: War der Yam letzte Runde blockiert, dann noch mindestens eine Runde warten und Blockadenflag löschen
        if ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_YAM_WAS_BLOCKED) {
            Playfield.pStatusAnimation[I] = ANIM_STAND; // löscht auch Blockadenflag
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            PreparePlaySound(SOUND_YAM,I);
        } else {
            // SDL_Log("Yam kills man -> down");
            Playfield.pLevel[I] = ELEMENT_YAM_KILLS_MAN;
            Playfield.pStatusAnimation[I] = ANIM_MONSTER_KILLS_DOWN | ANIM_AVOID_DOUBLE_CONTROL;
            Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_MAN_DIES;
            Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_MAN_DIES_P1 | ANIM_AVOID_DOUBLE_CONTROL;
            Playfield.bManDead = true;
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_DOWN;
            PreparePlaySound(SOUND_MAN_CRIES,I);
        }
    } else {
        Playfield.pStatusAnimation[I] = ANIM_STAND;
        Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
        if (IsYamCompleteBlocked(I)) {
            Playfield.pStatusAnimation[I] |= ANIM_YAM_WAS_BLOCKED;
        }
        PreparePlaySound(SOUND_YAM,I);
    }
}


/*----------------------------------------------------------------------------
Name:           ControlYamKillsMan
------------------------------------------------------------------------------
Beschreibung: Steuert die Tötung des Mans durch einen Yam.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlYamKillsMan(uint32_t I) {
    // Doppelte Steuerung vermeiden
    if ((Playfield.pStatusAnimation[I] & 0x00FF0000) == ANIM_AVOID_DOUBLE_CONTROL) {
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
        // SDL_Log("%s: ack double control",__FUNCTION__);
        return;
    }
    // Ab hier: Nach Tötung des Mans den Yam auf ursprüngliche Man-Position setzen
    if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_UP) {
        Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = ELEMENT_YAM;
        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_LEFT) {
        Playfield.pLevel[I - 1] = ELEMENT_YAM;
        Playfield.pStatusAnimation[I - 1] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_RIGHT) {
        Playfield.pLevel[I + 1] = ELEMENT_YAM;
        Playfield.pStatusAnimation[I + 1] = ANIM_STAND;
    } else if (Playfield.pStatusAnimation[I] == ANIM_MONSTER_KILLS_DOWN) {
        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = ELEMENT_YAM;
        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
    }
    Playfield.pLevel[I] = ELEMENT_SPACE;
    Playfield.pStatusAnimation[I] = ANIM_STAND;
    Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
}


/*----------------------------------------------------------------------------
Name:           IsYamCompleteBlocked
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Yam komplett (zu allen Seiten) blockiert ist.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  bool, true = Yam komplett blockiert
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
bool IsYamCompleteBlocked(uint32_t I) {
    return ((!IS_SPACE(I - Playfield.uLevel_X_Dimension)) && (Playfield.pLevel[I - Playfield.uLevel_X_Dimension] != ELEMENT_MAN) &&
           (!IS_SPACE(I - 1)) && (Playfield.pLevel[I - 1] != ELEMENT_MAN) &&
           (!IS_SPACE(I + 1)) && (Playfield.pLevel[I + 1] != ELEMENT_MAN) &&
           (!IS_SPACE(I + Playfield.uLevel_X_Dimension)) && (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] != ELEMENT_MAN) && (Playfield.pLevel[I + Playfield.uLevel_X_Dimension] != ELEMENT_ACIDPOOL_TOP_MID));
}

