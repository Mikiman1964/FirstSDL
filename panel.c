#include "gfx/textures.h"
#include <stdio.h>
#include "config.h"
#include "EmeraldMineMainMenu.h"
#include "EmeraldMine.h"
#include "GetTextureIndexByElement.h"
#include "KeyboardMouse.h"
#include "loadlevel.h"
#include "man.h"
#include "mySDL.h"
#include "panel.h"
#include "sound.h"

extern MANKEY ManKey;
extern PLAYFIELD Playfield;
extern VIDEO Video;
extern INPUTSTATES InputStates;
extern CONFIG Config;
extern uint32_t g_uGameSpeed;

/*----------------------------------------------------------------------------
Name:           CheckPlayTime
------------------------------------------------------------------------------
Beschreibung: Prüft, ob noch Spielzeit verfügbar ist und verringert dann nach
              jedem Frame die Spielzeit um 1.
              Diese Funktion wird aus RenderLevel() aufgerufen, d.h. bei jedem
              Frame. Zusätzlich wird hier auch der Frame-Counter erhöht.

Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x, g_uGameSpeed
------------------------------------------------------------------------------*/
void CheckPlayTime(void) {
    if (g_uGameSpeed == GAMESPEED_FAST) {
        Playfield.uFrameCounter = Playfield.uFrameCounter + 2;
    } else {
        Playfield.uFrameCounter++;
    }
    if (Playfield.uTimeToPlay > 0) {
        Playfield.uTimeToPlay--;
    }
}


/*----------------------------------------------------------------------------
Name:           ShowPanel
------------------------------------------------------------------------------
Beschreibung: Zeigt das Spielepanel mit den aktuellen Werten wie z.B. Time,
              Score, Emeralds, usw.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Playfield.x, Video.x, Config.x
------------------------------------------------------------------------------*/
int32_t ShowPanel(void) {
    SDL_Rect DestR;         // Zum Kopieren in den Renderer
    int32_t nErrorCode;
    char szNumber[8];
    uint32_t uRemainingSeconds;
    uint32_t uWarnRecWidth;
    uint32_t uTicks;

    // Totalscore muss 5-stellig bleiben
    if (Playfield.uTotalScore > 99999) {
        Playfield.uTotalScore = 99999;
    }
    // Die folgenden Werte müssen 4-stellig bleiben
    if (Playfield.uEmeraldsToCollect > 9999) {
        Playfield.uEmeraldsToCollect = 9999;
    }
    uRemainingSeconds = Playfield.uTimeToPlay / Video.DesktopDisplayMode.refresh_rate;
    if (uRemainingSeconds > 9999) {
        uRemainingSeconds = 9999;
    }
    // Anzeige-Panel erzeugen
    DestR.x = 0;
    DestR.y = Config.uResY - FONT_H;
    DestR.w = Config.uResX;
    DestR.h = PANEL_H;
    if (SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_PANEL_1024),NULL,&DestR) != 0) {
        SDL_Log("%s: SDL_RenderCopy() failed: %s",__FUNCTION__,SDL_GetError());
        return - 1;
    }
    if ((uRemainingSeconds <= WARN_LOW_TIME) && (!Playfield.bManDead) && (!Playfield.bUnlimtedTime) && (!Playfield.bWellDone)) {
        if (uRemainingSeconds >= 10) {
            uWarnRecWidth = 124;
        } else {
            uWarnRecWidth = 108;
        }
        uTicks = SDL_GetTicks();
        if (uTicks - Playfield.uLastGongTime > 1000) {
            PreparePlaySound(SOUND_END_BELL,0);
            Playfield.uLastGongTime = uTicks;
        }

        if ((Playfield.uFrameCounter % Video.DesktopDisplayMode.refresh_rate) == 0) {
            nErrorCode = CopyColorRect(255,0,0,6,Config.uResY - 26,uWarnRecWidth,20,K_ABSOLUTE);
        } else {
            nErrorCode = CopyColorRect(255 - 4 * (Playfield.uFrameCounter % 60),0,0,6,Config.uResY - 26,uWarnRecWidth,20,K_ABSOLUTE);
        }
    } else {
        nErrorCode = 0;
    }
    if (nErrorCode == 0) {
        nErrorCode = -1;
        if (WritePanelText("TIME:",8, Config.uResY - FONT_H + 7, 18, EMERALD_FONT_BLUE) == 0) {
            if (Playfield.bUnlimtedTime) {
                strcpy(szNumber,"----");
            } else {
                sprintf(szNumber,"%u",uRemainingSeconds);
            }
            if (PrintLittleFont(96,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szNumber,K_ABSOLUTE,2.2) == 0) {
                if (WritePanelText("SCORE:",184,Config.uResY - FONT_H + 7,18, EMERALD_FONT_BLUE) == 0) {
                    sprintf(szNumber,"%u",Playfield.uTotalScore);
                    if (PrintLittleFont(290,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szNumber,K_ABSOLUTE,2.2) == 0) {
                        if (WritePanelText("EMERALDS:",396,Config.uResY - FONT_H + 7,18, EMERALD_FONT_BLUE) == 0) {
                            sprintf(szNumber,"%u",Playfield.uEmeraldsToCollect);
                            if (PrintLittleFont(556,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szNumber,K_ABSOLUTE,2.2) == 0) {
                                if (WritePanelDynamitHammerKeys() == 0) {
                                    if (WriteShieldValue() == 0) {
                                        nErrorCode = 0;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           WriteShieldValue
------------------------------------------------------------------------------
Beschreibung: Zeichnet für die Schildmünze den verbleibenden Schutz.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Playfield.x, Config.x, Video.x
------------------------------------------------------------------------------*/
int32_t WriteShieldValue(void) {
    SDL_Rect DestR;             // Zum Kopieren in den Renderer
    int32_t nErrorCode;
    char szShieldString[16];    // ":xxxx", 6 Bytes inkl. \0
    uint32_t uShieldValue;      // verbleibender Schutz

    nErrorCode = -1;
    uShieldValue = Playfield.uShieldCoinTimeLeft;
    // Anzeige muss 4-stellig bleiben
    if (uShieldValue > 9999) {
        uShieldValue = 9999;
    }
    DestR.x = 1170;
    DestR.y = Config.uResY - FONT_H + 6;
    DestR.w = FONT_H / 2 + 4;
    DestR.h = FONT_H / 2 + 4;
    if (SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_COIN_SHIELD_1),NULL,&DestR) == 0) {
        sprintf(szShieldString,"%u",uShieldValue);
        if (WritePanelText(":",1188,Config.uResY - FONT_H + 7,18,EMERALD_FONT_BLUE) == 0) {
            if (PrintLittleFont(1204,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szShieldString,K_ABSOLUTE,2.2) == 0) {
                nErrorCode = 0;
            }
        }
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           WritePanelDynamitHammerKeys
------------------------------------------------------------------------------
Beschreibung: Zeichnet Dynamit- und Hammer-Anzahl ins Panel.
              Zusätzlich werden noch aufgesammelte Schlüssel eingeblendet.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Playfield.x, Config.x, Video.x
------------------------------------------------------------------------------*/
int32_t WritePanelDynamitHammerKeys(void) {
    SDL_Rect DestR;         // Zum Kopieren in den Renderer
    int32_t nErrorCode;
    uint32_t uDynamiteCount;
    uint32_t uHammerCount;
    uint32_t uWhiteKeyCount;
    char szString[16];   // ":xxxx", 6 Bytes inkl. \0

    nErrorCode = -1;
    // Anzeige muss 4-stellig bleiben
    uDynamiteCount = Playfield.uDynamiteCount;
    if (uDynamiteCount > 9999) {
        uDynamiteCount = 9999;
    }
    uHammerCount = Playfield.uHammerCount;
    if (uHammerCount > 999) {
        uHammerCount = 999;
    }
    uWhiteKeyCount = Playfield.uWhiteKeyCount;
    if (uWhiteKeyCount > 999) {
        uWhiteKeyCount = 999;
    }
    DestR.x = 642;
    DestR.y = Config.uResY - FONT_H + 6;
    DestR.w = FONT_H / 2 + 4;
    DestR.h = FONT_H / 2 + 4;

    if (SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_DYNAMITE_OFF),NULL,&DestR) == 0) {
        if (WritePanelText(":",658,Config.uResY - FONT_H + 7,18,EMERALD_FONT_BLUE) == 0) {
            sprintf(szString,"%u",uDynamiteCount);
            if (PrintLittleFont(674,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szString,K_ABSOLUTE,2.2) == 0) {
                if (WritePanelText(":",1080,Config.uResY - FONT_H + 7,18, EMERALD_FONT_BLUE) == 0) {
                    sprintf(szString,"%u",uHammerCount);
                    if (PrintLittleFont(1096,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szString,K_ABSOLUTE,2.2) == 0) {
                        if (WritePanelText(":",972,Config.uResY - FONT_H + 7,18,EMERALD_FONT_BLUE) == 0) {
                            sprintf(szString,"%u",uWhiteKeyCount);
                            if (PrintLittleFont(988,Config.uResY - 3 * FONT_ARCADE_H + 1,4,szString,K_ABSOLUTE,2.2) == 0) {
                                DestR.x = 1060;
                                DestR.y = Config.uResY - FONT_H + 6;
                                DestR.w = FONT_W / 2 + 4;
                                DestR.h = FONT_H / 2 + 4;
                                if (SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_HAMMER),NULL,&DestR) == 0) { // Hammer
                                    DestR.x = 952;
                                    DestR.y = Config.uResY - FONT_H + 6;
                                    DestR.w = FONT_W / 2 + 4;
                                    DestR.h = FONT_H / 2 + 4;
                                    if (SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_WHITE),NULL,&DestR) == 0) { // Weißer Schlüssel
                                        nErrorCode = 0;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if ((Playfield.bHasRedKey) && (nErrorCode == 0)) {
        DestR.x = 778;
        DestR.y = Config.uResY - FONT_H + 6;
        DestR.w = FONT_W - 12;
        DestR.h = FONT_H - 12;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_RED),NULL,&DestR); // roter Schlüssel
    }
    if ((Playfield.bHasYellowKey) && (nErrorCode == 0)) {
        DestR.x = 804;
        DestR.y = Config.uResY - FONT_H + 6;
        DestR.w = FONT_W - 12;
        DestR.h = FONT_H - 12;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_YELLOW),NULL,&DestR); // gelber Schlüssel
    }
    if ((Playfield.bHasGreenKey) && (nErrorCode == 0)) {
        DestR.x = 830;
        DestR.y = Config.uResY - FONT_H + 6;
        DestR.w = FONT_W - 12;
        DestR.h = FONT_H - 12;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_GREEN),NULL,&DestR); // grüner Schlüssel
    }
    if ((Playfield.bHasBlueKey) && (nErrorCode == 0)) {
        DestR.x = 856;
        DestR.y = Config.uResY - FONT_H + 6;
        DestR.w = FONT_W - 12;
        DestR.h = FONT_H - 12;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_BLUE),NULL,&DestR); // blauer Schlüssel
    }
    if ((Playfield.bHasGeneralKey) && (nErrorCode == 0)) {
        DestR.x = 882;
        DestR.y = Config.uResY - FONT_H;
        DestR.w = FONT_W;
        DestR.h = FONT_H;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(TEX_KEY_GENERAL),NULL,&DestR); // General-Schlüssel
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           WritePanelText
------------------------------------------------------------------------------
Beschreibung: Schreibt Text in den Renderer.

Parameter
      Eingang: szText, const char *, Zeiger auf Text
               nXpos, int32_t, X-Position in Pixeln
               nYpos, int32_t, Y-Position in Pixeln
               nFontSize, int32_t, Skalierung für Font (Standard = 32, für Panel = 16)
               uFont, uint32_t, möglich ist Folgendes:
                    EMERALD_FONT_BLUE
                    EMERALD_FONT_STEEL_BLUE
                    EMERALD_FONT_GREEN
                    EMERALD_FONT_STEEL_GREEN

      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Video.x
------------------------------------------------------------------------------*/
int32_t WritePanelText(const char *szText, int32_t nXpos, int32_t nYpos, int32_t nFontSize, uint32_t uFont) {
    int32_t nErrorCode;
    int32_t nI;
    SDL_Rect DestR;         // Zum Kopieren in den Renderer

    if (szText == NULL) {
        return -1;
    }
    nI = 0;
    nErrorCode = 0;
    while ((nErrorCode == 0) && (szText[nI] != 0)) {
        DestR.x = nXpos;
        DestR.y = nYpos;
        DestR.w = nFontSize;
        DestR.h = nFontSize;
        nErrorCode = SDL_RenderCopy(Video.pRenderer,GetTextureByIndex(GetTextureIndexByElement(GetFontElementByChar(szText[nI],uFont),0,NULL,false,ELEMENT_CONVEYORBELT_OFF)),NULL,&DestR);
        nI++;
        nXpos = nXpos + nFontSize;
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           ConfirmMessage
------------------------------------------------------------------------------
Beschreibung: Erzeugt ein Fenster mit Text und wartet auf "Fire" oder "Space".
              Wurde keine Text hinterlegt, so wird ein Standardtext angezeigt.

Parameter
      Eingang: uRunMode, uint32_t
                    RUNMODE_NORMAL      Normaler Spielmodus
                    RUNMODE_EDITOR      Test-Spiel, gestartet aus Editor
                    RUNMODE_TAPE        Tape-Spiel / Aufzeichnung abspielen, gestartet aus Editor
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Video.x
------------------------------------------------------------------------------*/
int32_t ConfirmMessage(uint32_t uRunMode) {
    char szText[128];
    uint32_t uFireState;
    uint32_t uSpaceState;
    char *pszMessage;
    int32_t nErrorCode;
    uint32_t uWaitCounter;

    strcpy(szText,"NO MESSAGE!\n\nPRESS FIRE OR SPACE TO CONFIRM!");
    pszMessage = Playfield.pMessage[Playfield.uShowMessageNo - 1];
    if (pszMessage == NULL) {
        pszMessage = szText;
    }
    uWaitCounter = 0;
    nErrorCode = -1;
    uFireState = 0;
    uSpaceState = 0;
    if (CreateMessageWindow(-1,-1,0,pszMessage,NULL,NULL) == 0) {
        nErrorCode = 0;
        SDL_RenderPresent(Video.pRenderer);   // Renderer anzeigen, lässt Hauptschleife mit ~ 60 Hz (Bild-Wiederholfrequenz) laufen
        do {
            UpdateManKey();
            if ((uFireState == 0) && (!ManKey.bFire)) {
                uFireState = 1;
            } else if ((uFireState == 1) && (ManKey.bFire)) {
                uFireState = 2;
            } else if ((uFireState == 2) && (!ManKey.bFire)) {
                uFireState = 3;
            }
            if ((uSpaceState == 0) && (InputStates.pKeyboardArray[SDL_SCANCODE_SPACE] == 0)) {
                uSpaceState = 1;
            } else if ((uSpaceState == 1) && (InputStates.pKeyboardArray[SDL_SCANCODE_SPACE])) {
                uSpaceState = 2;
            } else if ((uSpaceState == 2) && (InputStates.pKeyboardArray[SDL_SCANCODE_SPACE] == 0)) {
                uSpaceState = 3;
            }
            if (uRunMode == RUNMODE_TAPE) {
                uWaitCounter++;
            }
            SDL_Delay(100);
        } while ((uFireState != 3) && (uSpaceState != 3) && (uWaitCounter < 30));
    }
    Playfield.uShowMessageNo = 0;
    return nErrorCode;
}

