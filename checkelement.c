#include "checkelement.h"
#include "EmeraldMine.h"


/*----------------------------------------------------------------------------
Name:           IsElementAlive
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein angegebenes Element "lebt".

Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll
      Ausgang: -
Rückgabewert:  bool, true = Element lebt, sonst nicht
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsElementAlive(uint16_t uElement) {
    bool bAlive;

    switch (uElement) {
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
        case (ELEMENT_GREEN_DROP):
        case (ELEMENT_GREEN_CHEESE):
        case (ELEMENT_YELLOW_DROP):
        case (ELEMENT_YELLOW_CHEESE):
        case (ELEMENT_SLIME):
        case (ELEMENT_GRASS):
        case (ELEMENT_STEEL_GROW_LEFT):
        case (ELEMENT_STEEL_GROW_RIGHT):
        case (ELEMENT_STEEL_GROW_UP):
        case (ELEMENT_STEEL_GROW_DOWN):
        case (ELEMENT_STEEL_GROW_LEFT_RIGHT):
        case (ELEMENT_STEEL_GROW_UP_DOWN):
        case (ELEMENT_STEEL_GROW_ALL):
        case (ELEMENT_WALL_GROW_LEFT):
        case (ELEMENT_WALL_GROW_RIGHT):
        case (ELEMENT_WALL_GROW_UP):
        case (ELEMENT_WALL_GROW_DOWN):
        case (ELEMENT_WALL_GROW_LEFT_RIGHT):
        case (ELEMENT_WALL_GROW_UP_DOWN):
        case (ELEMENT_WALL_GROW_ALL):
            bAlive = true;
            break;
        default:
            bAlive = false;
            break;
    }
    return bAlive;
}


/*----------------------------------------------------------------------------
Name:           IsSteel
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element Stahleigenschaften hat.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft wird
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zum Stahl.
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsSteel(uint16_t uElement) {
    switch (uElement) {
        case (ELEMENT_STEEL):
        case (ELEMENT_STEEL_ROUND_PIKE):
        case (ELEMENT_STEEL_ROUND):
        case (ELEMENT_STEEL_WARNING):
        case (ELEMENT_STEEL_BIOHAZARD):
        case (ELEMENT_STEEL_DEADEND):
        case (ELEMENT_STEEL_STOP):
        case (ELEMENT_STEEL_PARKING):
        case (ELEMENT_STEEL_FORBIDDEN):
        case (ELEMENT_STEEL_EXIT):
        case (ELEMENT_STEEL_RADIOACTIVE):
        case (ELEMENT_STEEL_EXPLOSION):
        case (ELEMENT_STEEL_ACID):
        case (ELEMENT_STEEL_NOT_ROUND):
        case (ELEMENT_STEEL_STRIPE_LEFT_TOP):
        case (ELEMENT_STEEL_STRIPE_TOP):
        case (ELEMENT_STEEL_STRIPE_RIGHT_TOP):
        case (ELEMENT_STEEL_STRIPE_LEFT):
        case (ELEMENT_STEEL_STRIPE_RIGHT):
        case (ELEMENT_STEEL_STRIPE_LEFT_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_RIGHT_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_CORNER_LEFT_TOP):
        case (ELEMENT_STEEL_STRIPE_CORNER_RIGHT_TOP):
        case (ELEMENT_STEEL_STRIPE_CORNER_LEFT_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_CORNER_RIGHT_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_TOP_BOTTOM):
        case (ELEMENT_STEEL_STRIPE_LEFT_RIGHT):
        case (ELEMENT_STEEL_HEART):
        case (ELEMENT_STEEL_PLAYERHEAD):
        case (ELEMENT_STEEL_PLAYERHEAD_2):
        case (ELEMENT_STEEL_NO_ENTRY):
        case (ELEMENT_STEEL_GIVE_WAY):
        case (ELEMENT_STEEL_YING):
        case (ELEMENT_STEEL_WHEELCHAIR):
        case (ELEMENT_STEEL_ARROW_DOWN):
        case (ELEMENT_STEEL_ARROW_UP):
        case (ELEMENT_STEEL_ARROW_LEFT):
        case (ELEMENT_STEEL_ARROW_RIGHT):
        case (ELEMENT_STEEL_INVISIBLE):
        case (ELEMENT_DOOR_END_NOT_READY_STEEL):
        case (ELEMENT_DOOR_END_READY_STEEL):
        case (ELEMENT_STEEL_TRASHCAN):
        case (ELEMENT_STEEL_JOYSTICK):
        case (ELEMENT_STEEL_EDIT_LEVEL):
        case (ELEMENT_STEEL_MOVE_LEVEL):
        case (ELEMENT_STEEL_COPY_LEVEL):
        case (ELEMENT_STEEL_CLIPBOARD_LEVEL):
        case (ELEMENT_STEEL_LEVEL_IMPORT):
        case (ELEMENT_STEEL_ADD_LEVELGROUP):
        case (ELEMENT_REPLICATOR_RED_TOP_LEFT):
        case (ELEMENT_REPLICATOR_RED_TOP_MID):
        case (ELEMENT_REPLICATOR_RED_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_RED_SWITCH):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_MID):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_SWITCH):
        case (ELEMENT_MAGIC_WALL_SWITCH):
        case (ELEMENT_MAGIC_WALL_STEEL):
        case (ELEMENT_LIGHT_SWITCH):
        case (ELEMENT_REPLICATOR_GREEN_TOP_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_TOP_MID):
        case (ELEMENT_REPLICATOR_GREEN_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_SWITCH):
        case (ELEMENT_REPLICATOR_BLUE_TOP_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_TOP_MID):
        case (ELEMENT_REPLICATOR_BLUE_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_SWITCH):
        case (ELEMENT_LIGHTBARRIER_RED_UP):
        case (ELEMENT_LIGHTBARRIER_RED_DOWN):
        case (ELEMENT_LIGHTBARRIER_RED_LEFT):
        case (ELEMENT_LIGHTBARRIER_RED_RIGHT):
        case (ELEMENT_LIGHTBARRIER_GREEN_UP):
        case (ELEMENT_LIGHTBARRIER_GREEN_DOWN):
        case (ELEMENT_LIGHTBARRIER_GREEN_LEFT):
        case (ELEMENT_LIGHTBARRIER_GREEN_RIGHT):
        case (ELEMENT_LIGHTBARRIER_BLUE_UP):
        case (ELEMENT_LIGHTBARRIER_BLUE_DOWN):
        case (ELEMENT_LIGHTBARRIER_BLUE_LEFT):
        case (ELEMENT_LIGHTBARRIER_BLUE_RIGHT):
        case (ELEMENT_LIGHTBARRIER_YELLOW_UP):
        case (ELEMENT_LIGHTBARRIER_YELLOW_DOWN):
        case (ELEMENT_LIGHTBARRIER_YELLOW_LEFT):
        case (ELEMENT_LIGHTBARRIER_YELLOW_RIGHT):
        case (ELEMENT_LIGHTBARRIER_RED_SWITCH):
        case (ELEMENT_LIGHTBARRIER_GREEN_SWITCH):
        case (ELEMENT_LIGHTBARRIER_BLUE_SWITCH):
        case (ELEMENT_LIGHTBARRIER_YELLOW_SWITCH):
        case (ELEMENT_ACIDPOOL_TOP_LEFT):
        case (ELEMENT_ACIDPOOL_TOP_RIGHT):
        case (ELEMENT_ACIDPOOL_BOTTOM_LEFT):
        case (ELEMENT_ACIDPOOL_BOTTOM_MID):
        case (ELEMENT_ACIDPOOL_BOTTOM_RIGHT):
        case (ELEMENT_WHEEL_TIMEDOOR):
        case (ELEMENT_SWITCH_SWITCHDOOR):
        case (ELEMENT_CONVEYORBELT_SWITCH_RED):
        case (ELEMENT_CONVEYORBELT_SWITCH_GREEN):
        case (ELEMENT_CONVEYORBELT_SWITCH_BLUE):
        case (ELEMENT_CONVEYORBELT_SWITCH_YELLOW):
        case (ELEMENT_SWITCH_REMOTEBOMB_UP):
        case (ELEMENT_SWITCH_REMOTEBOMB_DOWN):
        case (ELEMENT_SWITCH_REMOTEBOMB_LEFT):
        case (ELEMENT_SWITCH_REMOTEBOMB_RIGHT):
        case (ELEMENT_SWITCH_REMOTEBOMB_IGNITION):
        case (ELEMENT_STEEL_MODERN_LEFT_END):
        case (ELEMENT_STEEL_MODERN_LEFT_RIGHT):
        case (ELEMENT_STEEL_MODERN_RIGHT_END):
        case (ELEMENT_STEEL_MODERN_UP_END):
        case (ELEMENT_STEEL_MODERN_UP_DOWN):
        case (ELEMENT_STEEL_MODERN_DOWN_END):
        case (ELEMENT_STEEL_MODERN_MIDDLE):
        case (ELEMENT_FONT_BLUE_STEEL_DOUBLE_QUOTE):
        case (ELEMENT_FONT_GREEN_STEEL_DOUBLE_QUOTE):
        case (ELEMENT_FONT_BLUE_STEEL_SEMICOLON):
        case (ELEMENT_FONT_GREEN_STEEL_SEMICOLON):
        case (ELEMENT_STEEL_GROW_LEFT):
        case (ELEMENT_STEEL_GROW_RIGHT):
        case (ELEMENT_STEEL_GROW_UP):
        case (ELEMENT_STEEL_GROW_DOWN):
        case (ELEMENT_STEEL_GROW_LEFT_RIGHT):
        case (ELEMENT_STEEL_GROW_UP_DOWN):
        case (ELEMENT_STEEL_GROW_ALL):
            return true;
        default:
            if (((uElement >= ELEMENT_FONT_GREEN_STEEL_EXCLAMATION) && (uElement <= ELEMENT_FONT_GREEN_STEEL_UE)) ||
                ((uElement >= ELEMENT_FONT_BLUE_STEEL_EXCLAMATION) && (uElement <= ELEMENT_FONT_BLUE_STEEL_UE))) {
                return true;
            } else {
                return false;
            }
    }
}


/*----------------------------------------------------------------------------
Name:           IsPipeElement
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element eine Röhre ist.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element ist eine Röhre
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsPipeElement(uint16_t uElement) {
    bool bIsPipe;

    switch (uElement) {
        case (ELEMENT_PIPE_UP_DOWN):
        case (ELEMENT_PIPE_LEFT_RIGHT):
        case (ELEMENT_PIPE_LEFT_UP):
        case (ELEMENT_PIPE_LEFT_DOWN):
        case (ELEMENT_PIPE_RIGHT_UP):
        case (ELEMENT_PIPE_RIGHT_DOWN):
        case (ELEMENT_PIPE_LEFT_UP_DOWN):
        case (ELEMENT_PIPE_RIGHT_UP_DOWN):
        case (ELEMENT_PIPE_LEFT_RIGHT_UP):
        case (ELEMENT_PIPE_LEFT_RIGHT_DOWN):
        case (ELEMENT_PIPE_LEFT_RIGHT_UP_DOWN):
            bIsPipe = true;
            break;
        default:
            bIsPipe = false;
            break;
    }
    return bIsPipe;
}


/*----------------------------------------------------------------------------
Name:           IsAcidPoolOrReplicatorElement
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem Säurebad oder Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu Säurebad oder Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsAcidPoolOrReplicatorElement(uint16_t uElement) {
    return IsReplicatorElement(uElement,NULL) || IsAcidPoolElement(uElement);
}


/*----------------------------------------------------------------------------
Name:           IsConveyorbeltElement
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem Laufband gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: puColor, uint8_t *, Zeiger auf Farbe, darf NULL sein
            COLOR_UNKNOWN
            COLOR_RED
            COLOR_YELLOW
            COLOR_GREEN
            COLOR_BLUE
Rückgabewert:  bool, true = Element gehört zu Laufband
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsConveyorbeltElement(uint16_t uElement, uint8_t *puColor) {
    bool bIsConveyorbeltElement;
    uint8_t uColor;

    switch (uElement) {
        case (ELEMENT_CONVEYORBELT_RED):
            bIsConveyorbeltElement = true;
            uColor = COLOR_RED;
            break;
        case (ELEMENT_CONVEYORBELT_YELLOW):
            bIsConveyorbeltElement = true;
            uColor = COLOR_YELLOW;
            break;
        case (ELEMENT_CONVEYORBELT_GREEN):
            bIsConveyorbeltElement = true;
            uColor = COLOR_GREEN;
            break;
        case (ELEMENT_CONVEYORBELT_BLUE):
            bIsConveyorbeltElement = true;
            uColor = COLOR_BLUE;
            break;
        default:
            bIsConveyorbeltElement = false;
            uColor = COLOR_UNKNOWN;
            break;
    }
    if (puColor != NULL) {
        *puColor = uColor;
    }
    return bIsConveyorbeltElement;
}


/*----------------------------------------------------------------------------
Name:           IsReplicatorElement
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: puColor, uint8_t *, Zeiger auf Farbe, darf NULL sein
            COLOR_UNKNOWN
            COLOR_RED
            COLOR_YELLOW
            COLOR_GREEN
            COLOR_BLUE
Rückgabewert:  bool, true = Element gehört zu Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsReplicatorElement(uint16_t uElement, uint8_t *puColor) {
    bool bIsReplicatorElement;
    uint8_t uColor;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_RED_TOP_LEFT):
        case (ELEMENT_REPLICATOR_RED_TOP_MID):
        case (ELEMENT_REPLICATOR_RED_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_RIGHT):
            bIsReplicatorElement = true;
            uColor = COLOR_RED;
            break;
        case (ELEMENT_REPLICATOR_YELLOW_TOP_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_MID):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_RIGHT):
            bIsReplicatorElement = true;
            uColor = COLOR_YELLOW;
            break;
        case (ELEMENT_REPLICATOR_GREEN_TOP_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_TOP_MID):
        case (ELEMENT_REPLICATOR_GREEN_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_RIGHT):
            bIsReplicatorElement = true;
            uColor = COLOR_GREEN;
            break;
        case (ELEMENT_REPLICATOR_BLUE_TOP_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_TOP_MID):
        case (ELEMENT_REPLICATOR_BLUE_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_RIGHT):
            bIsReplicatorElement = true;
            uColor = COLOR_BLUE;
            break;
        default:
            bIsReplicatorElement = false;
            uColor = COLOR_UNKNOWN;
            break;
    }
    if (puColor != NULL) {
        *puColor = uColor;
    }
    return bIsReplicatorElement;
}


/*----------------------------------------------------------------------------
Name:           GetReplicatorPosition
------------------------------------------------------------------------------
Beschreibung: Ermittelt, an welche Stelle ein Replikator-Element gehört
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  uint32_t, möglich sind folgende Werte:
                        REPLICATOR_UNKNOWN
                        REPLICATOR_TOP_LEFT
                        REPLICATOR_TOP_MID
                        REPLICATOR_TOP_RIGHT
                        REPLICATOR_BOTTOM_LEFT
                        REPLICATOR_BOTTOM_RIGHT
Seiteneffekte: -
------------------------------------------------------------------------------*/
uint32_t GetReplicatorPosition(uint16_t uElement) {
    uint32_t uReplicatorPosition;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_RED_TOP_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_TOP_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_TOP_LEFT):
            uReplicatorPosition = REPLICATOR_TOP_LEFT;
            break;
        case (ELEMENT_REPLICATOR_RED_TOP_MID):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_MID):
        case (ELEMENT_REPLICATOR_GREEN_TOP_MID):
        case (ELEMENT_REPLICATOR_BLUE_TOP_MID):
            uReplicatorPosition = REPLICATOR_TOP_MID;
            break;
        case (ELEMENT_REPLICATOR_RED_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_TOP_RIGHT):
            uReplicatorPosition = REPLICATOR_TOP_RIGHT;
            break;
        case (ELEMENT_REPLICATOR_RED_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_LEFT):
            uReplicatorPosition = REPLICATOR_BOTTOM_LEFT;
            break;
        case (ELEMENT_REPLICATOR_RED_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_RIGHT):
            uReplicatorPosition = REPLICATOR_BOTTOM_RIGHT;
            break;
        default:
            uReplicatorPosition = REPLICATOR_UNKNOWN;
            break;
    }
    return uReplicatorPosition;
}


/*----------------------------------------------------------------------------
Name:           IsReplicatorElementRed
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem roten Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu roten Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsReplicatorElementRed(uint16_t uElement) {
    bool bIsReplikatorElementRed;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_RED_TOP_LEFT):
        case (ELEMENT_REPLICATOR_RED_TOP_MID):
        case (ELEMENT_REPLICATOR_RED_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_RED_BOTTOM_RIGHT):
            bIsReplikatorElementRed = true;
            break;
        default:
            bIsReplikatorElementRed = false;
            break;
    }
    return bIsReplikatorElementRed;
}


/*----------------------------------------------------------------------------
Name:           IsReplicatorElementYellow
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem gelben Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu gelben Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsReplicatorElementYellow(uint16_t uElement) {
    bool bIsReplikatorElementYellow;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_YELLOW_TOP_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_MID):
        case (ELEMENT_REPLICATOR_YELLOW_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_YELLOW_BOTTOM_RIGHT):
            bIsReplikatorElementYellow = true;
            break;
        default:
            bIsReplikatorElementYellow = false;
            break;
    }
    return bIsReplikatorElementYellow;
}


/*----------------------------------------------------------------------------
Name:           IsReplicatorElementGreen
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem grünen Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu grünen Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsReplicatorElementGreen(uint16_t uElement) {
    bool bIsReplikatorElementGreen;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_GREEN_TOP_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_TOP_MID):
        case (ELEMENT_REPLICATOR_GREEN_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_GREEN_BOTTOM_RIGHT):
            bIsReplikatorElementGreen = true;
            break;
        default:
            bIsReplikatorElementGreen = false;
            break;
    }
    return bIsReplikatorElementGreen;
}


/*----------------------------------------------------------------------------
Name:           IsReplicatorElementBlue
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem blauen Replikator gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu blauen Replikator
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsReplicatorElementBlue(uint16_t uElement) {
    bool bIsReplikatorElementBlue;

    switch (uElement) {
        case (ELEMENT_REPLICATOR_BLUE_TOP_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_TOP_MID):
        case (ELEMENT_REPLICATOR_BLUE_TOP_RIGHT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_LEFT):
        case (ELEMENT_REPLICATOR_BLUE_BOTTOM_RIGHT):
            bIsReplikatorElementBlue = true;
            break;
        default:
            bIsReplikatorElementBlue = false;
            break;
    }
    return bIsReplikatorElementBlue;
}


/*----------------------------------------------------------------------------
Name:           IsAcidPoolElement
------------------------------------------------------------------------------
Beschreibung: Prüft, ob ein Element zu einem Säurebad gehört.
Parameter
      Eingang: uElement, uint16_t, Element, das geprüft werden soll.
      Ausgang: -
Rückgabewert:  bool, true = Element gehört zu Säurebad
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsAcidPoolElement(uint16_t uElement) {
    bool bIsAcidPoolElement;

    switch (uElement) {
        case (ELEMENT_ACIDPOOL_TOP_LEFT):
        case (ELEMENT_ACIDPOOL_TOP_MID):
        case (ELEMENT_ACIDPOOL_TOP_RIGHT):
        case (ELEMENT_ACIDPOOL_BOTTOM_LEFT):
        case (ELEMENT_ACIDPOOL_BOTTOM_MID):
        case (ELEMENT_ACIDPOOL_BOTTOM_RIGHT):
            bIsAcidPoolElement = true;
            break;
        default:
            bIsAcidPoolElement = false;
            break;
    }
    return bIsAcidPoolElement;
}


/*----------------------------------------------------------------------------
Name:           IsContactMineExplode
------------------------------------------------------------------------------
Beschreibung: Prüft für eine Kontakt-Mine, ob sich "Monster" in der Nähe befinden.
Parameter
      Eingang: uElement, uint16_t, Element
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: -
------------------------------------------------------------------------------*/
bool IsContactMineExplode(uint16_t uElement) {
    return ( (uElement == ELEMENT_ALIEN) || (uElement == ELEMENT_YAM) ||
             (uElement == ELEMENT_MINE_UP) || (uElement == ELEMENT_MINE_RIGHT) || (uElement == ELEMENT_MINE_DOWN) || (uElement == ELEMENT_MINE_LEFT) ||
             (uElement == ELEMENT_MOLE_UP) || (uElement == ELEMENT_MOLE_RIGHT) || (uElement == ELEMENT_MOLE_DOWN) || (uElement == ELEMENT_MOLE_LEFT) ||
             (uElement == ELEMENT_BEETLE_UP) || (uElement == ELEMENT_BEETLE_RIGHT) || (uElement == ELEMENT_BEETLE_DOWN) || (uElement == ELEMENT_BEETLE_LEFT) ||
             (uElement == ELEMENT_GREEN_CHEESE) ||
             (uElement == ELEMENT_SLIME)
             );
}
