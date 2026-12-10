/*
TODO
* doppeltes Rollen ("tanzen") der Elemente vermeiden, wenn diese nicht auf Laufband liegen, DC3 hat gleiches Problem
* Leveleditor
    * Undo für Editor
    * Bei Änderung(en) und "Quit" eine Warnmeldung ausgeben
* Tasten für Gamespeed und Quicksave konfigurierbar
* Leveleditor: Dynamit Phase 2,3 und 4 ergänzen
* Leveleditor: Fehlende Steel-Stripe-Elemente ergänzen

Für V 1.16
* Levelnummer kann nun schnell geändert werden, wenn Pfeiltaste gedrückt gehalten wird. Funktion GetMainMenuButton() überarbeitet, die Funktionen
GetPlayerListButton() und GetLevelgroupListButton() dafür entfernt.
* Replay (Aufzeichnen und Abspieles des Spielgeschehens)
* Musicplayer: Lautstärkeänderung funktioniert nun mit allen Formaten. War vorher nun für MOD-Files. PlayMusic() füllt den Ausgabepuffer möglichst voll.
  Sid-Player überarbeitet: tinysid -> sidplayer, tinysid hat nicht alle sids abgespielt, MP3-Files abspielbar -> minimp3.h
  Dateien umbenannt: modplay.c/modplay.h in musicplayer.c/musicplayer.h
* Yam entschärft Kontaktmine, wenn zwischen Yam und Kontaktmine ein Sapphire liegt, der gefressen wird.
* Panel_832.bmp entfernt
* Bugfix: Wenn Sapphire durch MagicWall fällt und dann Explosion auslöst, gibt es eine Daueranimation über MW und Sapphire ist noch vorhanden. Fehler in ElementGoesMagicWall()
* Datentyp "short" gegen "int16_t" ersetzt
* bin2c erzeugte ein schlechtes Headerfile (z.B. "music_compressed.h"), wenn Zeile ohne Rest gefüllt.
* RenderMOD() löscht nicht mehr den Puffer vor Befüllung
* Bugfix in GetFontElementByChar(): case-Zweige falsch
* Bugfix in CheckReplicators(): if-Abfrage mit I statt nI.
* Bugfix in randf(): fabs() statt abs().
* Doppelte Scrollgeschwindigkeit im Hauptmenü.
* End-Gong funktionierte mit Fast-Game-Speed nicht.
* Stern im Levelname wird jetzt in GetFontElementByChar() als "Platte" verarbeitet.
* Defines überarbeitet "EMERALD_"-Prefix entfernt
* CheckAndCreateDir() überarbeitet, Rechte beim Anlegen des Directorys von 0777 auf 0755 gesetzt.
* Struktur ManKey.x bereinigt
* Bugfix: Programmfehler/Absturz während der Anzeige von Importfiles
*/

#include "gfx/textures.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <math.h>
#include "alien.h"
#include "beetle.h"
#include "bomb.h"
#include "buttons_checkboxes.h"
#include "config.h"
#include "crystal.h"
#include "drop.h"
#include "earth.h"
#include "EmeraldMine.h"
#include "EmeraldMineMainMenu.h"
#include "emerald.h"
#include "explosion.h"
#include "GetTextureIndexByElement.h"
#include "highscores.h"
#include "KeyboardMouse.h"
#include "levelconverter.h"
#include "loadlevel.h"
#include "lightbarrier.h"
#include "magicwall.h"
#include "man.h"
#include "megabomb.h"
#include "mine.h"
#include "musicplayer.h"
#include "mole.h"
#include "mySDL.h"
#include "nut.h"
#include "panel.h"
#include "perl.h"
#include "quicksaveloadgame.h"
#include "RenderLevel.h"
#include "replay.h"
#include "replicator.h"
#include "ruby.h"
#include "sapphire.h"
#include "smileys.h"
#include "slime.h"
#include "sound.h"
#include "steel_wall_grow.h"
#include "stone.h"
#include "teleporter.h"
#include "yam.h"

PLAYFIELD Playfield;
extern bool g_bRecordReplayActive;                  // Aufnahmemodus ist (de)aktiv
uint32_t g_uGameSpeed;
extern CONFIG Config;
extern GAMESOUND GameSound;
extern INPUTSTATES InputStates;
extern MANKEY ManKey;
extern SMILEY Smileys[MAX_SMILEYS];
extern LEVELGROUP SelectedLevelgroup;
extern MAINMENU MainMenu;
extern AUDIOPLAYER Audioplayer;
extern VIDEO Video;


/*----------------------------------------------------------------------------
Name:           Menu
------------------------------------------------------------------------------
Beschreibung: Hauptmenü, um den entsprechenden SDL2-Programmteil aufzurufen.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 1 = Game, 2 = SDL2-Demo, 3 = Quit
Seiteneffekte: Playfield.x für FrameCounter, Audioplayer.x, MainMenu.x,
               Video.x, ManKey.x, Config.x
------------------------------------------------------------------------------*/
int32_t Menu(void) {
    char * pWarnVsyncMessage = VSYNC_WARNING_MESSAGE;
    char * pNoUsageVsyncMessage = VSYNC_NOUSAGE_MESSAGE;
    uint8_t uMusicVolume;
    int32_t nErrorCode;
    int32_t nChoose;
    int32_t nColorDimm;
    float fAngle;
    SDL_Rect DestR;
    uint32_t uFrameCounter;
    uint32_t I;
    uint32_t uTextureIndex;
    uint32_t uPositionsAndElements[] = {// 1. Zeile
        352,64,ELEMENT_FONT_BLUE_W,384,64,ELEMENT_FONT_BLUE_E,416,64,ELEMENT_FONT_BLUE_L,448,64,ELEMENT_FONT_BLUE_C,480,64,ELEMENT_FONT_BLUE_O,512,64,ELEMENT_FONT_BLUE_M,544,64,ELEMENT_FONT_BLUE_E,
        608,64,ELEMENT_FONT_BLUE_T,640,64,ELEMENT_FONT_BLUE_O,
        80,128,ELEMENT_FONT_BLUE_APOSTROPHE,112,128,ELEMENT_FONT_BLUE_M,144,128,ELEMENT_FONT_BLUE_Y,208,128,ELEMENT_FONT_BLUE_F,240,128,ELEMENT_FONT_BLUE_I,272,128,ELEMENT_FONT_BLUE_R,304,128,ELEMENT_FONT_BLUE_S,
        336,128,ELEMENT_FONT_BLUE_T,400,128,ELEMENT_FONT_BLUE_S,432,128,ELEMENT_FONT_BLUE_D,464,128,ELEMENT_FONT_BLUE_L,496,128,ELEMENT_FONT_BLUE_2,560,128,ELEMENT_FONT_BLUE_A,592,128,ELEMENT_FONT_BLUE_P,
        624,128,ELEMENT_FONT_BLUE_P,656,128,ELEMENT_FONT_BLUE_L,688,128,ELEMENT_FONT_BLUE_I,720,128,ELEMENT_FONT_BLUE_C,752,128,ELEMENT_FONT_BLUE_A,784,128,ELEMENT_FONT_BLUE_T,816,128,ELEMENT_FONT_BLUE_I,
        848,128,ELEMENT_FONT_BLUE_O,880,128,ELEMENT_FONT_BLUE_N,912,128,ELEMENT_FONT_BLUE_APOSTROPHE,
        // Obere Stahl-Zeile
        -128,0,ELEMENT_STEEL,-96,0,ELEMENT_STEEL,-64,0,ELEMENT_STEEL,-32,0,ELEMENT_STEEL,0,0,ELEMENT_STEEL,32,0,ELEMENT_STEEL,64,0,ELEMENT_STEEL,96,0,ELEMENT_STEEL,128,0,ELEMENT_STEEL,160,0,ELEMENT_STEEL,192,0,ELEMENT_STEEL,224,0,ELEMENT_STEEL,256,0,ELEMENT_STEEL,
        288,0,ELEMENT_STEEL,320,0,ELEMENT_STEEL,352,0,ELEMENT_STEEL,384,0,ELEMENT_STEEL,416,0,ELEMENT_STEEL,448,0,ELEMENT_STEEL,480,0,ELEMENT_STEEL,512,0,ELEMENT_STEEL,544,0,ELEMENT_STEEL,
        576,0,ELEMENT_STEEL,608,0,ELEMENT_STEEL,640,0,ELEMENT_STEEL,672,0,ELEMENT_STEEL,704,0,ELEMENT_STEEL,736,0,ELEMENT_STEEL,768,0,ELEMENT_STEEL,800,0,ELEMENT_STEEL,832,0,ELEMENT_STEEL,
        864,0,ELEMENT_STEEL,896,0,ELEMENT_STEEL,928,0,ELEMENT_STEEL,960,0,ELEMENT_STEEL,992,0,ELEMENT_STEEL,1024,0,ELEMENT_STEEL,1056,0,ELEMENT_STEEL,1088,0,ELEMENT_STEEL,1120,0,ELEMENT_STEEL,
        // Untere Stahl-Zeile
        -128,736,ELEMENT_STEEL,-96,736,ELEMENT_STEEL,-64,736,ELEMENT_STEEL,-32,736,ELEMENT_STEEL,0,736,ELEMENT_STEEL,32,736,ELEMENT_STEEL,64,736,ELEMENT_STEEL,96,736,ELEMENT_STEEL,128,736,ELEMENT_STEEL,160,736,ELEMENT_STEEL,192,736,ELEMENT_STEEL,224,736,ELEMENT_STEEL,
        256,736,ELEMENT_STEEL,288,736,ELEMENT_STEEL,320,736,ELEMENT_STEEL,352,736,ELEMENT_STEEL,384,736,ELEMENT_STEEL,416,736,ELEMENT_STEEL,448,736,ELEMENT_STEEL,480,736,ELEMENT_STEEL,
        512,736,ELEMENT_STEEL,544,736,ELEMENT_STEEL,576,736,ELEMENT_STEEL,608,736,ELEMENT_STEEL,640,736,ELEMENT_STEEL,672,736,ELEMENT_STEEL,704,736,ELEMENT_STEEL,736,736,ELEMENT_STEEL,
        768,736,ELEMENT_STEEL,800,736,ELEMENT_STEEL,832,736,ELEMENT_STEEL,864,736,ELEMENT_STEEL,896,736,ELEMENT_STEEL,928,736,ELEMENT_STEEL,960,736,ELEMENT_STEEL,992,736,ELEMENT_STEEL,
        1024,736,ELEMENT_STEEL,1056,736,ELEMENT_STEEL,1088,736,ELEMENT_STEEL,1120,736,ELEMENT_STEEL,
        // Linke Stahl-Zeile
        -128,32,ELEMENT_STEEL,-128,64,ELEMENT_STEEL,-128,96,ELEMENT_STEEL,-128,128,ELEMENT_STEEL,-128,160,ELEMENT_STEEL,-128,192,ELEMENT_STEEL,-128,224,ELEMENT_STEEL,-128,256,ELEMENT_STEEL,-128,288,ELEMENT_STEEL,
        -128,320,ELEMENT_STEEL,-128,352,ELEMENT_STEEL,-128,384,ELEMENT_STEEL,-128,416,ELEMENT_STEEL,-128,448,ELEMENT_STEEL,-128,480,ELEMENT_STEEL,-128,512,ELEMENT_STEEL,-128,544,ELEMENT_STEEL,-128,576,ELEMENT_STEEL,
        -128,608,ELEMENT_STEEL,-128,640,ELEMENT_STEEL,-128,672,ELEMENT_STEEL,-128,704,ELEMENT_STEEL,
        // rechte Stahl-Zeile
        1120,32,ELEMENT_STEEL,1120,64,ELEMENT_STEEL,1120,96,ELEMENT_STEEL,1120,128,ELEMENT_STEEL,1120,160,ELEMENT_STEEL,1120,192,ELEMENT_STEEL,1120,224,ELEMENT_STEEL,1120,256,ELEMENT_STEEL,
        1120,288,ELEMENT_STEEL,1120,320,ELEMENT_STEEL,1120,352,ELEMENT_STEEL,1120,384,ELEMENT_STEEL,1120,416,ELEMENT_STEEL,1120,448,ELEMENT_STEEL,1120,480,ELEMENT_STEEL,1120,512,ELEMENT_STEEL,
        1120,544,ELEMENT_STEEL,1120,576,ELEMENT_STEEL,1120,608,ELEMENT_STEEL,1120,640,ELEMENT_STEEL,1120,672,ELEMENT_STEEL,1120,704,ELEMENT_STEEL,
        // "Menüpunkte"
        128,224,ELEMENT_RUBY,128,352,ELEMENT_SAPPHIRE,128,576,ELEMENT_STEEL_EXIT,
        // "PROGRAMMED IN 2022 - 2025"
        144,672,ELEMENT_FONT_BLUE_P,176,672,ELEMENT_FONT_BLUE_R,208,672,ELEMENT_FONT_BLUE_O,240,672,ELEMENT_FONT_BLUE_G,272,672,ELEMENT_FONT_BLUE_R,304,672,ELEMENT_FONT_BLUE_A,336,672,ELEMENT_FONT_BLUE_M,368,672,ELEMENT_FONT_BLUE_M,
        400,672,ELEMENT_FONT_BLUE_E,432,672,ELEMENT_FONT_BLUE_D,496,672,ELEMENT_FONT_BLUE_I,528,672,ELEMENT_FONT_BLUE_N,592,672,ELEMENT_FONT_BLUE_2,624,672,ELEMENT_FONT_BLUE_0,656,672,ELEMENT_FONT_BLUE_2,688,672,ELEMENT_FONT_BLUE_2,
        720,672,ELEMENT_FONT_BLUE_MINUS,752,672,ELEMENT_FONT_BLUE_2,784,672,ELEMENT_FONT_BLUE_0,816,672,ELEMENT_FONT_BLUE_2,848,672,ELEMENT_FONT_BLUE_6
    };

    InitSmileys();
    uFrameCounter = 0;
    nErrorCode = 0;
    nChoose = -1;
    // Buttons erzeugen
    nErrorCode = nErrorCode + CreateButton(BUTTONLABEL_CALL_GAME,"Try the game",320,228,true,false);
    nErrorCode = nErrorCode + CreateButton(BUTTONLABEL_CALL_DEMO,"SDL2 Demo",320,356,true,false);
    nErrorCode = nErrorCode + CreateButton(BUTTONLABEL_CALL_QUIT,"Quit program",320,580,true,false);
    nErrorCode = nErrorCode + SetMusic(5);
    SDL_PauseAudioDevice(Audioplayer.audio_device, 0);
    uMusicVolume = 0;
    SetMusicVolume(uMusicVolume);
    nColorDimm = 0;
    SetAllTextureColors(nColorDimm);

    memset(&Video.Fps,0,sizeof(Video.Fps));
    while (((nErrorCode == 0) && (nChoose == -1)) || (nColorDimm > 0)) {
        MeasureFps();
        MoveSmileys();
        UpdateManKey();
        GetFkeys();
        if (InputStates.bFkey[3]) {
            InputStates.bFkey[3] = false;
            if (Config.uGameSpeed < GAMESPEED_MAX) {
                Config.uGameSpeed++;
                WriteConfigFile();
            }
        } else if (InputStates.bFkey[4]) {
            InputStates.bFkey[4] = false;
            if (Config.uGameSpeed > GAMESPEED_MIN) {
                Config.uGameSpeed--;
                WriteConfigFile();
            }
        }
        if ((nChoose == -1) && (nColorDimm < 100)) {
            nColorDimm++;
            SetAllTextureColors(nColorDimm);
            uMusicVolume++;
            SetMusicVolume(uMusicVolume);
        }
        PlayMusic(true);
        for (I = 0; (I < sizeof(uPositionsAndElements) / (sizeof(uint32_t) * 3)) && (nErrorCode == 0); I++) {
            uTextureIndex = GetTextureIndexByElement(uPositionsAndElements[I * 3 + 2],uFrameCounter % 16,&fAngle,false,ELEMENT_CONVEYORBELT_OFF);
            DestR.x = 128 + Video.uXoffs + uPositionsAndElements[I * 3 + 0];
            DestR.y = Video.uYoffs + uPositionsAndElements[I * 3 + 1];
            DestR.w = FONT_W;
            DestR.h = FONT_H;
            if (nErrorCode == 0) {
                if (SDL_RenderCopyEx(Video.pRenderer,GetTextureByIndex(uTextureIndex),NULL,&DestR,fAngle,NULL, SDL_FLIP_NONE) != 0) {
                    nErrorCode = -1;
                    SDL_Log("%s: SDL_RenderCopyEx() failed: %s",__FUNCTION__,SDL_GetError());
                }
            }
        }
        // Try the game
        PrintLittleFont(448,232,0,"LEFT CONTROL = FIRE, FIRE CAN BE USED WITH CURSOR DIRECTION.",K_RELATIVE,1);
        PrintLittleFont(448,247,0,"F1 = NORMAL GAME SPEED, F2 = FAST GAME SPEED",K_RELATIVE,1);
        PrintLittleFont(448,262,0,"F9 = QUICK SAVE, F10 = QUICK LOAD",K_RELATIVE,1);
        PrintLittleFont(448,277,0,"IF V-SYNC IS DISABLED: F3 = DECREASE GAME SPEED, F4 = INCREASE GAME SPEED",K_RELATIVE,1);
        // SDL2 Demo
        PrintLittleFont(448,360,0,"USE THE FOLLOWING KEYS:",K_RELATIVE,1);
        PrintLittleFont(468,375,0,"* ESC OR LEFT MOUSEBUTTON TO EXIT",K_RELATIVE,1);
        PrintLittleFont(468,390,0,"* MOUSEWHEEL TO ZOOM BALLONS",K_RELATIVE,1);
        PrintLittleFont(468,405,0,"* 'A' / 'B' TO TOGGLE TEXTURE FOR BALLONS, ASTEROIDS AND SMILEYS",K_RELATIVE,1);
        PrintLittleFont(468,420,0,"* 'D' TO TOGGLE 'DRUNKEN ASTEROIDS' MODE",K_RELATIVE,1);
        PrintLittleFont(468,435,0,"* '1','2','3','4','5','6','7','8','9' AND '0' TO CHANGE MUSIC",K_RELATIVE,1);
        // End program
        PrintLittleFont(448,584,0,"NUFF SAID",K_RELATIVE,1);
        // Framerate anzeigen
        if (strlen(Video.Fps.szFramesPerSecond) > 0) {
            PrintLittleFont(32,744,0,Video.Fps.szFramesPerSecond,K_RELATIVE,1);
            PrintLittleFont(33,745,3,Video.Fps.szFramesPerSecond,K_RELATIVE,1);
            if (!Config.bUseVSync) {
                PrintLittleFont(266,744,0,pNoUsageVsyncMessage,K_RELATIVE,1);
                PrintLittleFont(267,745,3,pNoUsageVsyncMessage,K_RELATIVE,1);
            } else if (!Video.bVsync) {
                PrintLittleFont(266,744,0,pWarnVsyncMessage,K_RELATIVE,1);
                PrintLittleFont(267,745,3,pWarnVsyncMessage,K_RELATIVE,1);
            }
        }
        nErrorCode = ShowButtons(K_RELATIVE);
        if (IsButtonPressed(BUTTONLABEL_CALL_GAME) || (ManKey.bFire)) {
            nChoose = 1;
        } else if (IsButtonPressed(BUTTONLABEL_CALL_DEMO)) {
            nChoose = 2;
        } else if ((IsButtonPressed(BUTTONLABEL_CALL_QUIT)) || (InputStates.bQuit) || (InputStates.pKeyboardArray[SDL_SCANCODE_ESCAPE])) {
            nChoose = 3;
        }
        if ((nChoose != -1) && (nColorDimm > 0)) {
            nColorDimm--;
            SetAllTextureColors(nColorDimm);
            uMusicVolume--;
            SetMusicVolume(uMusicVolume);
        }
        RenderPresentAndClear(GAMESPEED_DEFAULT);
        uFrameCounter++;
        Playfield.uFrameCounter++;
    }
    // Buttons freigeben
    FreeButton(BUTTONLABEL_CALL_GAME);
    FreeButton(BUTTONLABEL_CALL_DEMO);
    FreeButton(BUTTONLABEL_CALL_QUIT);
    SetAllTextureColors(100);
    SetMusicVolume(100);
    return nChoose;
}


/*----------------------------------------------------------------------------
Name:           RunGame
------------------------------------------------------------------------------
Beschreibung: Hauptschleifen-Funktion für das Spielen eines Levels.
Parameter
      Eingang: -
               uLevel, uint32_t, Levelnummer
               uRunMode, uint32_t, Modus
                    RUNMODE_NORMAL      Normaler Spielmodus
                    RUNMODE_RECORD      Spiel-Aufzeichnung, gestartet aus Editor
                    RUNMODE_TAPE        Tape-Spiel / Aufzeichnung abspielen, gestartet aus Editor
      Ausgang: -

Rückgabewert:  int32_t, 0 = kein Fehler, sonst Fehler
Seiteneffekte: Playfield.x, InputStates.x, ManKey.x, GameSound.x,
               g_uGameSpeed, Video.x, g_bRecordReplayActive
------------------------------------------------------------------------------*/
int32_t RunGame(uint32_t uLevel, uint32_t uRunMode) {
    bool bLevelRun;
    bool bPrepareLevelExit;
    bool bPause;
    int32_t nColorDimm;
    int32_t nAnimationStep;
    uint32_t uManDirection = ANIM_STAND;     // Rückgabe von CheckLevel() -> Wohin ist der Man gelaufen?
    uint8_t uKey;
    uint32_t I;
    bool bDimmIn = true;
    uint32_t uQuitTime;
    int32_t nRet;
    uint32_t uShowQuickSaveMessageTicks;
    uint32_t uShowGameSpeedIncreased;
    uint32_t uShowGameSpeedDecreased;
    uint32_t uGameSpeed;
    char szGameSpeedMessage[32];
    REPLAYSTEP ReplayStep;          // Aufzeichnung
    REPLAYSTEP *pReplayStep;        // Wiedergabe

    uShowQuickSaveMessageTicks = 0xFFFFFFFF;
    uShowGameSpeedIncreased = 0xFFFFFFFF;
    uShowGameSpeedDecreased = 0xFFFFFFFF;
    uGameSpeed = GAMESPEED_MAX - Config.uGameSpeed + 1;
    bPause = false;
    nRet = 0;
    nColorDimm = 0;
    FillCheeseRandomNumbers();
    bLevelRun = (InitialisePlayfield(uLevel) == 0);
    // Renderer mit schwarz löschen
    SDL_SetRenderDrawColor(Video.pRenderer,0,0,0,SDL_ALPHA_OPAQUE);
    RenderPresentAndClear(GAMESPEED_DEFAULT);
    bPrepareLevelExit = false;
    if (bLevelRun) {
        SetPipeLevel();
        SetActiveDynamite();
        if (uRunMode == RUNMODE_RECORD) {
            SetGameSpeed(GAMESPEED_NORMAL);
            // Funktion alloziert Speicher in Replay.pReplaySteps und setzt Replay.uActualStep = 0
            if (InitReplayRecord(uLevel) != 0) {
                return -2;
            }
        } else if (uRunMode == RUNMODE_TAPE) {
            SetGameSpeed(GAMESPEED_NORMAL);
            // Zufallszahlengenerator initialisieren
            SetReplayRandomGenerator();
        }
        nRet = ShowAuthorAndLevelname(uLevel, uRunMode);
        if (nRet < 0) {
            bLevelRun = false; // Ein Fehler ist aufgetreten
        } else if (nRet > 0) {  // Abbruch durch ESC
            bPrepareLevelExit = true;
        }
    }
    SetAllTextureColors(0);
    Playfield.uPlayTimeStart = SDL_GetTicks();
    uQuitTime = 0xFFFFFFFF;
    nAnimationStep = 0;
    ManKey.uLastActiveDirection = MANKEY_NONE;
    ManKey.uLastDirectionFrameCount = 0;
    ManKey.uFireCount = 0;
    ManKey.bExit = false;
    SDL_ShowCursor(SDL_DISABLE);    // Mauspfeil verstecken
    SetTreasureChestStart();
    ClearFkeys();
    Playfield.uFrameCounter = 0;    // Sicherstellen, dass Aufnahme und Wiedergabe immer gleich laufen
    while (bLevelRun) {
        UpdateManKey();
        if ((InputStates.pKeyboardArray[SDL_SCANCODE_ESCAPE]) || (InputStates.bQuit) || (ManKey.bExit)) {
            bPrepareLevelExit = true;
            ManKey.bExit = false; // hier bestätigen
        }
        if ((Playfield.bManDead) || (Playfield.bWellDone)) {
            if (uQuitTime == 0xFFFFFFFF) {
                uQuitTime = SDL_GetTicks();
            }
            if ((uQuitTime != 0xFFFFFFFF) && ((SDL_GetTicks() - uQuitTime) > 1000) && ((ManKey.bFire) || (InputStates.pKeyboardArray[SDL_SCANCODE_SPACE])))   {
                bPrepareLevelExit = true;
            }
        }
        GetFkeys();

        if ((InputStates.pKeyboardArray[SDL_SCANCODE_P]) || ((bPause) && (ManKey.bFire))) {
            bPause = !bPause;
            if (!bPause) {
                bDimmIn = true; // Nach Pause wieder aufdimmen
            }
            WaitNoSpecialKey(SDL_SCANCODE_P);   // warten, dass "P" wieder losgelassen wird
        }
        // Aufzeichnung (bisher) nur in RUNMODE_NORMAL
        if ((nAnimationStep == 0) && (!bPause)) {
            if ((InputStates.bFkey[1]) && (uRunMode != RUNMODE_RECORD)) {
                SetGameSpeed(GAMESPEED_NORMAL);
                InputStates.bFkey[1] = false;
            } else if ((InputStates.bFkey[2]) && (uRunMode != RUNMODE_RECORD)) {
                SetGameSpeed(GAMESPEED_FAST);
                InputStates.bFkey[2] = false;
            } else if (InputStates.bFkey[3]) {
                InputStates.bFkey[3] = false;
                if ((Config.uGameSpeed < GAMESPEED_MAX) && (!Video.bVsync)) {
                    Config.uGameSpeed++;
                    WriteConfigFile();
                    uGameSpeed = GAMESPEED_MAX - Config.uGameSpeed + 1;
                    sprintf(szGameSpeedMessage,"GAME SPEED DECREASED TO %u/%u",uGameSpeed,GAMESPEED_MAX - GAMESPEED_MIN + 1);
                    uShowGameSpeedDecreased = SDL_GetTicks();
                }
            } else if (InputStates.bFkey[4]) {
                InputStates.bFkey[4] = false;
                if ((Config.uGameSpeed > GAMESPEED_MIN) && (!Video.bVsync)) {
                    Config.uGameSpeed--;
                    WriteConfigFile();
                    uGameSpeed = GAMESPEED_MAX - Config.uGameSpeed + 1;
                    sprintf(szGameSpeedMessage,"GAME SPEED INCREASED TO %u/%u",uGameSpeed,GAMESPEED_MAX - GAMESPEED_MIN + 1);
                    uShowGameSpeedIncreased = SDL_GetTicks();
                }
            } else if (uRunMode == RUNMODE_NORMAL) {
                // Quicksave funktioniert (bisher) nur im Normalmodus
                if (InputStates.bFkey[9]) {
                    if ((Playfield.bQuicksaveAllowed) && (!Playfield.bManDead)) {
                        QuickSaveGame();
                    }
                    WaitNoSpecialKey(SDL_SCANCODE_F9);   // warten, dass "F9" wieder losgelassen wird
                    InputStates.bFkey[9] = false;
                    uShowQuickSaveMessageTicks = SDL_GetTicks();
                } else if (InputStates.bFkey[10]) {
                    if (IsQuickLoadGameAvailable()) {
                        InputStates.bFkey[10] = false;
                        // Aktuelles Playfield abdimmen
                        while (nColorDimm > 0) {
                            UpdateManKey();
                            if (nColorDimm > 2) {
                                nColorDimm = nColorDimm - 2;
                            } else {
                                nColorDimm = 0;
                            }
                            SetAllTextureColors(nColorDimm);
                            RenderLevel(&Playfield.nTopLeftXpos,&Playfield.nTopLeftYpos,nAnimationStep);
                            RenderPresentAndClear(GAMESPEED_DEFAULT);
                        }
                        QuickLoadGame();
                        // Neues Playfield aufdimmen
                        while (nColorDimm < 100) {
                            UpdateManKey();
                            if (nColorDimm < 98) {
                                nColorDimm = nColorDimm + 2;
                            } else {
                                nColorDimm = 100;
                            }
                            SetAllTextureColors(nColorDimm);
                            RenderLevel(&Playfield.nTopLeftXpos,&Playfield.nTopLeftYpos,nAnimationStep);
                            RenderPresentAndClear(GAMESPEED_DEFAULT);
                        }
                    }
                }
            }
            if ((ManKey.uDirection == MANKEY_NONE) && ((Playfield.uFrameCounter - ManKey.uLastDirectionFrameCount) <= (15 * (g_uGameSpeed + 1)))) {
                // SDL_Log("%s: use buffered key: dir: %u   dif:%u",__FUNCTION__,ManKey.uLastActiveDirection,Playfield.uFrameCounter - ManKey.uLastDirectionFrameCount);
                uKey = ManKey.uLastActiveDirection;
            } else {
                uKey = ManKey.uDirection;
            }
            if (uRunMode == RUNMODE_RECORD) {
                ReplayStep.uDirection = uKey;
                ReplayStep.bFire = ManKey.bFire;
                ReplayStep.uFireCount = ManKey.uFireCount;
                SaveReplayRecordStep(&ReplayStep);
            } else if (uRunMode == RUNMODE_TAPE) {
                pReplayStep = GetReplayStep();
                if (pReplayStep != NULL) {
                    uKey = pReplayStep->uDirection;
                    ManKey.bFire = pReplayStep->bFire;
                    ManKey.uFireCount = pReplayStep->uFireCount;
                } else {
                   uKey = MANKEY_NONE;
                    ManKey.bFire = false;
                    ManKey.uFireCount = 0;
                    ManKey.bExit = true;
                }
            }
            uManDirection = ControlGame(uKey);
            if ((Playfield.uEmeraldsToCollect == 0) && (!Playfield.bReadyToGo)) {
                Playfield.bReadyToGo = true;
                PreparePlaySound(SOUND_REPLICATOR_PLOP,Playfield.uManXpos + Playfield.uManYpos * Playfield.uLevel_X_Dimension);
            }
            if (nRet == 0) {   // Falls in ShowAuthorAndLevelname() ESC-Taste gedrückt wurde, Spielsound unterdrücken
                PlayAllSounds();
            }
        }
        if (!bPause) {
            // SDL_Log("Y: %u",Playfield.uManYpos);
            for (I = 0; I < (g_uGameSpeed + 1); I++) {
                ScrollAndCenterLevel(uManDirection);
                CheckRunningWheel();
                CheckRunningMagicWall();
                CheckLight();
                CheckTimeDoorOpen();
                CheckPlayTime();    // erhöht auch Playfield.uFrameCounter
            }
        } else {
            // Pause abdimmen
            if (nColorDimm > 20) {
                nColorDimm = nColorDimm - 2;
                SetAllTextureColors(nColorDimm);
            }
        }
        RenderLevel(&Playfield.nTopLeftXpos,&Playfield.nTopLeftYpos,nAnimationStep);  // nAnimationStep 0 ... 15
        if (uShowQuickSaveMessageTicks != 0xFFFFFFFF) {
            if (SDL_GetTicks() - uShowQuickSaveMessageTicks < 5000) {
                if (Playfield.bQuicksaveAllowed) {
                    if (Playfield.bManDead) {
                        CreateMessageWindow(10,10, 0, "YOU ARE DEAD! GAME NOT SAVED",NULL,NULL);
                    } else {
                        CreateMessageWindow(10,10, 0, "GAME SAVED",NULL,NULL);
                    }
                } else {
                    CreateMessageWindow(10,10, 0, "QUICKSAVE NOT ALLOWED",NULL,NULL);
                }
            } else {
                uShowQuickSaveMessageTicks = 0xFFFFFFFF;
            }
        }
        if (uShowGameSpeedDecreased != 0xFFFFFFFF) {
            if (SDL_GetTicks() - uShowGameSpeedDecreased < 1500) {
                CreateMessageWindow(10,60, 0,szGameSpeedMessage,NULL,NULL);
            } else {
                uShowGameSpeedDecreased = 0xFFFFFFFF;
            }
        } else if (uShowGameSpeedIncreased != 0xFFFFFFFF) {
            if (SDL_GetTicks() - uShowGameSpeedIncreased < 1500) {
                CreateMessageWindow(10,60, 0,szGameSpeedMessage,NULL,NULL);
            } else {
                uShowGameSpeedIncreased = 0xFFFFFFFF;
            }
        }
        if (!bPause) {
            if (g_uGameSpeed == GAMESPEED_FAST) {
                nAnimationStep = nAnimationStep + 2;
            } else {
                nAnimationStep++;
            }
        }
        if (nAnimationStep == 16) {
            nAnimationStep = 0;
        }
        if (bPrepareLevelExit) {
            if (nColorDimm > 0) {
                nColorDimm = nColorDimm - 2;
                if (nColorDimm < 0) {
                    nColorDimm = 0;
                }
                SetAllTextureColors(nColorDimm);
            } else {
                bLevelRun = false;
            }
        }
        if ((bDimmIn) && (!bPrepareLevelExit)) {
            nColorDimm = nColorDimm + 4;
            if (nColorDimm >= 100) {
                nColorDimm = 100;
                bDimmIn = false;;
            }
            SetAllTextureColors(nColorDimm);
        }
        if (Playfield.uShowMessageNo != 0) {
            ConfirmMessage(uRunMode);  // Spiel pausiert hier, bis Nachricht bestätigt wurde
        }
        RenderPresentAndClear(Config.uGameSpeed);
    }
    SDL_ShowCursor(SDL_ENABLE);    // Mauspfeil verstecken
    Playfield.uPlayTimeEnd = SDL_GetTicks();
    SetAllTextureColors(100);           // Farben beim Verlassen wieder auf volle Helligekit
    SAFE_FREE(Playfield.pLevel);
    SAFE_FREE(Playfield.pPipeLevel);
    SAFE_FREE(Playfield.pInvalidElement);
    SAFE_FREE(Playfield.pSlimeElement);
    SAFE_FREE(Playfield.pStatusAnimation);
    SAFE_FREE(Playfield.pLastStatusAnimation);
    SAFE_FREE(Playfield.pLastYamSlimeDirection);
    FreeTeleporterCoordinates();
    for (I = 0; I < MAX_MESSAGES; I++) {
        SAFE_FREE(Playfield.pMessage[I]);
    }
    if (uRunMode == RUNMODE_RECORD) {
        SaveReplayFile();
        FreeReplayRecord();
    } else if (uRunMode == RUNMODE_TAPE) {
        FreeReplayRecord();
    }
    WaitNoKey();
    return 0;
}


/*----------------------------------------------------------------------------
Name:           SetElementToNextPosition
------------------------------------------------------------------------------
Beschreibung: Setzt ein Element auf die nächste Position. Die nächste Position ist abhängig von uStatusAnimation.
Parameter
      Eingang: I, uint32_t, aktuelle Position/lineare Koordinate
               uStatusAnimation, uint32_t, Animation/Status
               uNextStatusAnimation, uint32_t, Animation-, Clean-, Self-Status für die nächste Position
               uInvalidElement, uint16_t, Element, das auf die nächste Position verschoben werden soll
      Ausgang: -

Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void SetElementToNextPosition(uint32_t I, uint32_t uStatusAnimation, uint32_t uNextStatusAnimation, uint16_t uInvalidElement) {
    uint32_t uNextPos;

    switch (uStatusAnimation) {
        case (ANIM_RIGHT):
            uNextPos = I + 1;
            break;
        case (ANIM_LEFT):
            uNextPos = I - 1;
            break;
        case (ANIM_UP):
            uNextPos = I - Playfield.uLevel_X_Dimension;
            break;
        case (ANIM_DOWN):
            uNextPos = I + Playfield.uLevel_X_Dimension;
            break;
        default:
            SDL_Log("%s: WARNING: bad Status/Animation at position %u with element : 0x%04x",__FUNCTION__,I,uInvalidElement);
            return;     // Nichts machen, schwerer Fehler!
    }
    // Animation für aktuelles Element setzen
    Playfield.pStatusAnimation[I] = uStatusAnimation;
    // neuen Platz mit ungültigem Element besetzen
    Playfield.pLevel[uNextPos] = ELEMENT_INVALID;
    // Damit ungültiges Feld später auf richtiges Element gesetzt werden kann
    Playfield.pInvalidElement[uNextPos] = uInvalidElement;
    Playfield.pLastStatusAnimation[uNextPos] = uStatusAnimation;
    Playfield.pStatusAnimation[uNextPos] = uNextStatusAnimation;
}


/*----------------------------------------------------------------------------
Name:           ControlGame
------------------------------------------------------------------------------
Beschreibung: Alle 16 Frames bzw. alle 16 Aniomationsschritte wird diese Funktion aufgerufen, um das Spiel zu steuern.
Parameter
      Eingang: uDirection, uint8_t, gewünschte Richtung des Man
      Ausgang: -

Rückgabewert:  uint32_t, tatsächliche Richtung des Man (damit wird Levelscrolling gesteuert)
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
uint32_t ControlGame(uint8_t uDirection) {
    uint32_t uManDirection;
    uint32_t I;
    uint16_t uLevelElement;
    uint16_t uCleanElement;
    uint32_t uAnimStatus;
    uint32_t uCleanStatus;
    bool     bSlime;

    uManDirection = ANIM_STAND;
    Playfield.bSwitchRemoteBombLeft = false;
    Playfield.bSwitchRemoteBombRight = false;
    Playfield.bSwitchRemoteBombDown = false;
    Playfield.bSwitchRemoteBombUp = false;
    Playfield.bSwitchRemoteBombIgnition = false;
    Playfield.bRemoteBombMoved = false;
    // Ab hier das Level und den Status für alle Elemente aus voriger Steuerung vorbereiten
    for (I = 0; I < Playfield.uLevel_XY_Dimension; I++) {
        // Dieser Block sorgt bei bewegten Objekten dafür, dass diese
        // ihren neuen Platz (invalides Feld) einnehmen.
        bSlime = (Playfield.pInvalidElement[I] == ELEMENT_SLIME);
        uAnimStatus = Playfield.pStatusAnimation[I] & 0x0000FFFF00;
        if (Playfield.pLevel[I] == ELEMENT_INVALID) {
            uCleanStatus = Playfield.pStatusAnimation[I] & 0x00FF0000;
             // Wird für grüne Tropfen und Schleim verwendet
            if (uCleanStatus != ANIM_CLEAN_NOTHING) {
                if (Playfield.pInvalidElement[I] == ELEMENT_NONE) {
                    SDL_Log("%s: warning, set element ELEMENT_NONE at position %d",__FUNCTION__,I);
                }
                Playfield.pLevel[I] = Playfield.pInvalidElement[I]; // von invalides auf nächstes Element setzen
                Playfield.pInvalidElement[I] = ELEMENT_NONE;
                // Neue Element-Koordinaten des Man berechnen
                if (Playfield.pLevel[I] == ELEMENT_MAN) {
                    Playfield.uManXpos = I % Playfield.uLevel_X_Dimension;
                    Playfield.uManYpos = I / Playfield.uLevel_X_Dimension;
                }
                if ( (Playfield.pLevel[I] == ELEMENT_MOLE_LEFT) ||
                     (Playfield.pLevel[I] == ELEMENT_MOLE_RIGHT) ||
                     (Playfield.pLevel[I] == ELEMENT_MOLE_UP) ||
                     (Playfield.pLevel[I] == ELEMENT_MOLE_DOWN) )  {
                    uCleanElement = ELEMENT_EARTH_MOLE;
                } else {
                    uCleanElement = ELEMENT_SPACE;
                }
                switch (uCleanStatus) {
                    case (ANIM_CLEAN_UP):
                        Playfield.pLevel[I - Playfield.uLevel_X_Dimension] = uCleanElement;
                        Playfield.pStatusAnimation[I - Playfield.uLevel_X_Dimension] = ANIM_STAND;
                        if (bSlime) {
                            Playfield.pSlimeElement[I - Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                        }
                        break;
                    case (ANIM_CLEAN_RIGHT):
                        Playfield.pLevel[I + 1] = uCleanElement;
                        Playfield.pStatusAnimation[I + 1] = ANIM_STAND;
                        if (bSlime) {
                            Playfield.pSlimeElement[I + 1] = ELEMENT_NONE;
                        }
                        break;
                    case (ANIM_CLEAN_DOWN):
                        Playfield.pLevel[I + Playfield.uLevel_X_Dimension] = uCleanElement;
                        Playfield.pStatusAnimation[I + Playfield.uLevel_X_Dimension] = ANIM_STAND;
                        if (bSlime) {
                            Playfield.pSlimeElement[I + Playfield.uLevel_X_Dimension] = ELEMENT_NONE;
                        }
                        break;
                    case (ANIM_CLEAN_LEFT):
                        Playfield.pLevel[I - 1] = uCleanElement;
                        Playfield.pStatusAnimation[I - 1] = ANIM_STAND;
                        if (bSlime) {
                            Playfield.pSlimeElement[I - 1] = ELEMENT_NONE;
                        }
                        break;
                    case (ANIM_CLEAN_UP_DOUBLESPEED):
                        Playfield.pLevel[I - 2 * Playfield.uLevel_X_Dimension] = uCleanElement;
                        Playfield.pStatusAnimation[I - 2 * Playfield.uLevel_X_Dimension] = ANIM_STAND;
                        break;
                    case (ANIM_CLEAN_RIGHT_DOUBLESPEED):
                        Playfield.pLevel[I + 2] = uCleanElement;
                        Playfield.pStatusAnimation[I + 2] = ANIM_STAND;
                        break;
                    case (ANIM_CLEAN_DOWN_DOUBLESPEED):
                        Playfield.pLevel[I + 2 * Playfield.uLevel_X_Dimension] = uCleanElement;
                        Playfield.pStatusAnimation[I + 2 * Playfield.uLevel_X_Dimension] = ANIM_STAND;
                        break;
                    case (ANIM_CLEAN_LEFT_DOUBLESPEED):
                        Playfield.pLevel[I - 2] = uCleanElement;
                        Playfield.pStatusAnimation[I - 2] = ANIM_STAND;
                        break;
                    default:
                        SDL_Log("%s: invalid clean status: %x, animstatus: %x, bSlime: %d",__FUNCTION__,uCleanStatus,Playfield.pStatusAnimation[I],bSlime);
                        break;
                }
            }
        } else if (Playfield.pLevel[I] == ELEMENT_ACIDPOOL_DESTROY) {
            // ELEMENT_ACIDPOOL_DESTROY muss im Vorwege "behandelt" werden, da sonst Elemente auf ELEMENT_ACIDPOOL_DESTROY fallen können.
            // Mole down muss beim Säürebecken gesondert behandelt werden, da beim Gang ins Säurebecken noch Erde über dem Becken erzeugt werden muss
            if (Playfield.pInvalidElement[I] == ELEMENT_MOLE_DOWN) {
                Playfield.pLevel[I] = ELEMENT_EARTH_MOLE;
                Playfield.pStatusAnimation[I] = ANIM_MOLE_GOES_ACID;
            } else {
                Playfield.pLevel[I] = ELEMENT_SPACE;
                Playfield.pStatusAnimation[I] = ANIM_STAND;
            }
        }
        // Dieser Block sorgt bei drehenden Objekten (Minen+Käfer+Mole) dafür, dass diese
        // nach der Drehung in die richtige Richtung zeigen.
        if ((uAnimStatus == ANIM_SPIN_UP_TO_RIGHT) || (uAnimStatus == ANIM_SPIN_DOWN_TO_RIGHT)) {
            // Ab hier auf Mine, Käfer und Mole prüfen
            if ((Playfield.pLevel[I] == ELEMENT_MINE_UP) || (Playfield.pLevel[I] == ELEMENT_MINE_DOWN)) {
                Playfield.pLevel[I] = ELEMENT_MINE_RIGHT;
            } else if ((Playfield.pLevel[I] == ELEMENT_BEETLE_UP) || (Playfield.pLevel[I] == ELEMENT_BEETLE_DOWN)) {
                Playfield.pLevel[I] = ELEMENT_BEETLE_RIGHT;
            } else if ((Playfield.pLevel[I] == ELEMENT_MOLE_UP) || (Playfield.pLevel[I] == ELEMENT_MOLE_DOWN)) {
                Playfield.pLevel[I] = ELEMENT_MOLE_RIGHT;
            }
        } else if ((uAnimStatus == ANIM_SPIN_RIGHT_TO_DOWN) || (uAnimStatus == ANIM_SPIN_LEFT_TO_DOWN)) {
            // Ab hier auf Mine, Käfer und Mole prüfen
            if ((Playfield.pLevel[I] == ELEMENT_MINE_RIGHT) || (Playfield.pLevel[I] == ELEMENT_MINE_LEFT)) {
                Playfield.pLevel[I] = ELEMENT_MINE_DOWN;
            } else if ((Playfield.pLevel[I] == ELEMENT_BEETLE_RIGHT) || (Playfield.pLevel[I] == ELEMENT_BEETLE_LEFT)) {
                Playfield.pLevel[I] = ELEMENT_BEETLE_DOWN;
            } else if ((Playfield.pLevel[I] == ELEMENT_MOLE_RIGHT) || (Playfield.pLevel[I] == ELEMENT_MOLE_LEFT)) {
                Playfield.pLevel[I] = ELEMENT_MOLE_DOWN;
            }
        } else if ((uAnimStatus == ANIM_SPIN_DOWN_TO_LEFT) || (uAnimStatus == ANIM_SPIN_UP_TO_LEFT)) {
            // Ab hier auf Mine, Käfer und Mole prüfen
            if ((Playfield.pLevel[I] == ELEMENT_MINE_DOWN) || (Playfield.pLevel[I] == ELEMENT_MINE_UP)) {
                Playfield.pLevel[I] = ELEMENT_MINE_LEFT;
            } else if ((Playfield.pLevel[I] == ELEMENT_BEETLE_DOWN) || (Playfield.pLevel[I] == ELEMENT_BEETLE_UP)) {
                Playfield.pLevel[I] = ELEMENT_BEETLE_LEFT;
            } else if ((Playfield.pLevel[I] == ELEMENT_MOLE_DOWN) || (Playfield.pLevel[I] == ELEMENT_MOLE_UP)) {
                Playfield.pLevel[I] = ELEMENT_MOLE_LEFT;
            }
        } else if ((uAnimStatus == ANIM_SPIN_LEFT_TO_UP) || (uAnimStatus == ANIM_SPIN_RIGHT_TO_UP)) {
            // Ab hier auf Mine, Käfer und Mole prüfen
            if ((Playfield.pLevel[I] == ELEMENT_MINE_LEFT) || (Playfield.pLevel[I] == ELEMENT_MINE_RIGHT)) {
                Playfield.pLevel[I] = ELEMENT_MINE_UP;
            } else if ((Playfield.pLevel[I] == ELEMENT_BEETLE_LEFT) || (Playfield.pLevel[I] == ELEMENT_BEETLE_RIGHT)) {
                Playfield.pLevel[I] = ELEMENT_BEETLE_UP;
            } else if ((Playfield.pLevel[I] == ELEMENT_MOLE_LEFT) || (Playfield.pLevel[I] == ELEMENT_MOLE_RIGHT)) {
                Playfield.pLevel[I] = ELEMENT_MOLE_UP;
            }
        }
        uCleanStatus = Playfield.pStatusAnimation[I] & 0xFF000000;
        // Es muss hier auch mit dem Levelelement UND-Verknüpft werden, da der Man unter Umständen auf das Objekt zuläuft und es aufnimmt
        if (    ((uCleanStatus == ANIM_KEY_RED_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_RED)) ||
                ((uCleanStatus == ANIM_KEY_GREEN_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_GREEN)) ||
                ((uCleanStatus == ANIM_KEY_BLUE_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_BLUE)) ||
                ((uCleanStatus == ANIM_KEY_YELLOW_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_YELLOW))  ||
                ((uCleanStatus == ANIM_KEY_WHITE_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_WHITE))  ||
                ((uCleanStatus == ANIM_KEY_GENERAL_SHRINK) && (Playfield.pLevel[I] == ELEMENT_KEY_GENERAL))  ||
                ((uCleanStatus == ANIM_EARTH_SHRINK) && (Playfield.pLevel[I] == ELEMENT_EARTH)) ||
                ((uCleanStatus == ANIM_EARTH_INVISIBLE_SHRINK) && (Playfield.pLevel[I] == ELEMENT_EARTH_INVISIBLE)) ||
                ((uCleanStatus == ANIM_GRASS_SHRINK) && (Playfield.pLevel[I] == ELEMENT_GRASS)) ||
                ((uCleanStatus == ANIM_EMERALD_SHRINK) && (Playfield.pLevel[I] == ELEMENT_EMERALD)) ||
                ((uCleanStatus == ANIM_RUBY_SHRINK) && (Playfield.pLevel[I] == ELEMENT_RUBY)) ||
                ((uCleanStatus == ANIM_PERL_SHRINK) && (Playfield.pLevel[I] == ELEMENT_PERL)) ||
                ((uCleanStatus == ANIM_CRYSTAL_SHRINK) && (Playfield.pLevel[I] == ELEMENT_CRYSTAL)) ||
                ((uCleanStatus == ANIM_TIME_COIN_SHRINK) && (Playfield.pLevel[I] == ELEMENT_TIME_COIN)) ||
                ((uCleanStatus == ANIM_SHIELD_COIN_SHRINK) && (Playfield.pLevel[I] == ELEMENT_SHIELD_COIN)) ||
                ((uCleanStatus == ANIM_HAMMER_SHRINK) && (Playfield.pLevel[I] == ELEMENT_HAMMER)) ||
                ((uCleanStatus == ANIM_DYNAMITE_SHRINK) && (Playfield.pLevel[I] == ELEMENT_DYNAMITE_OFF)) ||
                ((uCleanStatus == ANIM_MESSAGE_SHRINK) && (Playfield.pLevel[I] >= ELEMENT_MESSAGE_1) && (Playfield.pLevel[I] <= ELEMENT_MESSAGE_8)) ||
                ((uCleanStatus == ANIM_SAPPHIRE_SHRINK) && (Playfield.pLevel[I] == ELEMENT_SAPPHIRE)) ) {
            Playfield.pLevel[I] = ELEMENT_SPACE;
            Playfield.pStatusAnimation[I] = NO_ADDITIONAL_ANIMSTATUS;
        }
        // "Geboren" wird über 2 Steuerungsrunden, da sonst zu schnell geboren wird
        if (uCleanStatus == ANIM_BORN1) {
            Playfield.pStatusAnimation[I] = ANIM_BORN2;
        } else if (uCleanStatus == ANIM_BORN2) {
            Playfield.pStatusAnimation[I] = ANIM_STAND;
            Playfield.pLastStatusAnimation[I] = ANIM_STAND;
            Playfield.pLastYamSlimeDirection[I] = LAST_YAM_DIR_BLOCKED;
            Playfield.pSlimeElement[I] = ELEMENT_NONE;
            PreparePlaySound(SOUND_REPLICATOR_PLOP,I);
        }
        // "Selbststeuernde" Animationen und Animationsstatus nicht zurücksetzen,
        // Nur Clean-Status zurücksetzen
        Playfield.pStatusAnimation[I] = Playfield.pStatusAnimation[I] & 0xFF00FFFF;
    }
    if (Playfield.uTimeDoorTimeLeft == 0) {
        // Zeit-Tür schließen, da Zeit abgelaufen ist
        Playfield.bTimeDoorOpen = false;
    }
    // Ab hier beginnt eine neue Steuerung für alle Elemente
    ControlPreElements();   // ggf. Spaces für Elemente einsetzen, die sich auflösen, Molen-Erde in normale Erde wandeln
    // Man als Zweites steuern !
    uManDirection = ControlMan(Playfield.uManYpos * Playfield.uLevel_X_Dimension + Playfield.uManXpos,uDirection);
    //SDL_Log("Man protected: %d",Playfield.bManProtected);
    ControlLightBarriers();
    if (Playfield.uDynamitePos != 0xFFFFFFFF) {
        ControlManWithDynamiteOn(Playfield.uDynamitePos);
    }
    for (I = 0; I < Playfield.uLevel_XY_Dimension; I++) {
        uLevelElement = Playfield.pLevel[I];
        switch (uLevelElement) {
            case (ELEMENT_SLIME):
                ControlSlime(I);
                break;
            case (ELEMENT_REMOTEBOMB):
                ControlRemoteBomb(I);
                break;
            case (ELEMENT_WALL_GROW_LEFT):
                ControlWallGrowLeft(I);
                break;
            case (ELEMENT_WALL_GROWING_LEFT):
                ControlWallGrowingLeft(I);
                break;
            case (ELEMENT_WALL_GROW_RIGHT):
                ControlWallGrowRight(I);
                break;
            case (ELEMENT_WALL_GROWING_RIGHT):
                ControlWallGrowingRight(I);
                break;
            case (ELEMENT_WALL_GROW_UP):
                ControlWallGrowUp(I);
                break;
            case (ELEMENT_WALL_GROWING_UP):
                ControlWallGrowingUp(I);
                break;
            case (ELEMENT_WALL_GROW_DOWN):
                ControlWallGrowDown(I);
                break;
            case (ELEMENT_WALL_GROWING_DOWN):
                ControlWallGrowingDown(I);
                break;
            case (ELEMENT_WALL_GROW_LEFT_RIGHT):
                ControlWallGrowLeftRight(I);
                break;
            case (ELEMENT_WALL_GROW_UP_DOWN):
                ControlWallGrowUpDown(I);
                break;
            case (ELEMENT_WALL_GROW_ALL):
                ControlWallGrowAllDirections(I);
                break;
            case (ELEMENT_STEEL_GROW_LEFT):
                ControlSteelGrowLeft(I);
                break;
            case (ELEMENT_STEEL_GROWING_LEFT):
                ControlSteelGrowingLeft(I);
                break;
            case (ELEMENT_STEEL_GROW_RIGHT):
                ControlSteelGrowRight(I);
                break;
            case (ELEMENT_STEEL_GROWING_RIGHT):
                ControlSteelGrowingRight(I);
                break;
            case (ELEMENT_STEEL_GROW_UP):
                ControlSteelGrowUp(I);
                break;
            case (ELEMENT_STEEL_GROWING_UP):
                ControlSteelGrowingUp(I);
                break;
            case (ELEMENT_STEEL_GROW_DOWN):
                ControlSteelGrowDown(I);
                break;
            case (ELEMENT_STEEL_GROWING_DOWN):
                ControlSteelGrowingDown(I);
                break;
            case (ELEMENT_STEEL_GROW_LEFT_RIGHT):
                ControlSteelGrowLeftRight(I);
                break;
            case (ELEMENT_STEEL_GROW_UP_DOWN):
                ControlSteelGrowUpDown(I);
                break;
            case (ELEMENT_STEEL_GROW_ALL):
                ControlSteelGrowAllDirections(I);
                break;
            case (ELEMENT_YAM_KILLS_MAN):
                ControlYamKillsMan(I);
                break;
            case (ELEMENT_ALIEN_KILLS_MAN):
                ControlAlienKillsMan(I);
                break;
            case (ELEMENT_MAN_DIES):
                ControlManDies(I);
                break;
            case (ELEMENT_DYNAMITE_ON):
                ControlDynamiteOn(I);
                break;
            case (ELEMENT_CENTRAL_EXPLOSION_BEETLE):
                ControlCentralBeetleExplosion(I);       // 3x3-Käferexplosion
                PreparePlaySound(SOUND_EXPLOSION,I);
                break;
            case (ELEMENT_CENTRAL_EXPLOSION):
                ControlCentralExplosion(I,ELEMENT_SPACE);             // Normale 3x3 Explosion
                PreparePlaySound(SOUND_EXPLOSION,I);
                break;
            case (ELEMENT_CENTRAL_EXPLOSION_MEGA):
                ControlCentralMegaExplosion(I);         // Mega-Explosion
                PreparePlaySound(SOUND_EXPLOSION,I);
                break;
            case (ELEMENT_SWITCHDOOR_OPEN):
                // wird nach der Steuerungsrunde durchgeführt in ControlSwitchDoors();
                break;
            case (ELEMENT_SWITCHDOOR_CLOSED):
                // wird nach der Steuerungsrunde durchgeführt in ControlSwitchDoors();
                break;
            case (ELEMENT_DOOR_TIME):
                ControlTimeDoor(I);
                break;
            case (ELEMENT_WHEEL_TIMEDOOR):
                if (Playfield.bTimeDoorOpen) {
                    PreparePlaySound(SOUND_WHEEL_TIMEDOOR,I);
                }
                break;
            case (ELEMENT_EARTH_MOLE):
                // Wird vorher in ControlPreElements() durchgeführt
                break;
            case (ELEMENT_MINE_CONTACT):
                ControlContactMine(I);
                break;
            case (ELEMENT_GREEN_DROP_COMES):
            case (ELEMENT_YELLOW_DROP_COMES):
                ControlSpreadCheese(I);
                break;
            case (ELEMENT_GREEN_CHEESE):
            case (ELEMENT_YELLOW_CHEESE):
                ControlCheese(I);
                break;
            case (ELEMENT_GREEN_DROP):
            case (ELEMENT_YELLOW_DROP):
                ControlDrop(I);
                break;
            case (ELEMENT_YAM):
                ControlYam(I);
                break;
            case(ELEMENT_DOOR_END_READY):
                ControlEnddoorReady(I);
                break;
            case(ELEMENT_DOOR_END_READY_STEEL):
                ControlEnddoorReadySteel(I);
                break;
            case (ELEMENT_DOOR_END_NOT_READY):
                if (Playfield.uEmeraldsToCollect == 0) {
                    Playfield.pLevel[I] = ELEMENT_DOOR_END_READY;
                }
                break;
            case (ELEMENT_DOOR_END_NOT_READY_STEEL):
                if (Playfield.uEmeraldsToCollect == 0) {
                    Playfield.pLevel[I] = ELEMENT_DOOR_END_READY_STEEL;
                }
                break;
            case (ELEMENT_EXPLOSION_TO_ELEMENT_1):
            case (ELEMENT_EXPLOSION_TO_ELEMENT_2):
                //ControlExplosion(I);
                break;
            case (ELEMENT_MAGIC_WALL):
            case (ELEMENT_MAGIC_WALL_STEEL):
                ControlMagicWall(I);
                break;
            case (ELEMENT_ACIDPOOL_DESTROY):
                // wird oben im Vorwege bereits behandelt und kommt hier nicht mehr vor, da bereits in Space gewandelt
                break;
            case (ELEMENT_STONE_SAG):
                ControlStoneSag(I);
                break;
            case (ELEMENT_QUICKSAND_STONE):
                ControlQuicksandStone(I);
                break;
            case (ELEMENT_STONE_SINK):
                ControlStoneSink(I);
                break;
            case (ELEMENT_STONE_SAG_SLOW):
                ControlStoneSagSlow(I);
                break;
            case (ELEMENT_QUICKSAND_STONE_SLOW):
                ControlQuicksandStoneSlow(I);
                break;
            case (ELEMENT_STONE_SINK_SLOW):
                ControlStoneSinkSlow(I);
                break;
            case (ELEMENT_EMERALD):
                ControlEmerald(I);
                break;
            case (ELEMENT_RUBY):
                ControlRuby(I);
                break;
            case (ELEMENT_PERL):
                ControlPerl(I);
                break;
            case (ELEMENT_CRYSTAL):
                ControlCrystal(I);
                break;
            case (ELEMENT_SAPPHIRE):
                ControlSaphir(I);
                break;
            case (ELEMENT_BOMB):
                ControlBomb(I);
                break;
            case (ELEMENT_MEGABOMB):
                ControlMegaBomb(I);
                break;
            case (ELEMENT_NUT):
                ControlNut(I);
                break;
            case (ELEMENT_STONE):
                ControlStone(I);
                break;
            case (ELEMENT_EARTH):
                ControlEarth(I);
                break;
            case (ELEMENT_EARTH_INVISIBLE):
                ControlEarthInvisible(I);
                break;
            case (ELEMENT_MINE_EARTH):
                ControlEarthMine(I);
                break;
            case (ELEMENT_GRASS):
                ControlGrass(I);
                break;
            case (ELEMENT_GRASS_COMES):
                ControlGrassComes(I);
                break;
            case (ELEMENT_REPLICATOR_RED_TOP_MID):
                ControlRedReplicator(I);
                break;
            case (ELEMENT_REPLICATOR_YELLOW_TOP_MID):
                ControlYellowReplicator(I);
                break;
            case (ELEMENT_REPLICATOR_GREEN_TOP_MID):
                ControlGreenReplicator(I);
                break;
            case (ELEMENT_REPLICATOR_BLUE_TOP_MID):
                ControlBlueReplicator(I);
                break;
            case (ELEMENT_CONVEYORBELT_RED):
                if (Playfield.uConveyorbeltRedState != ELEMENT_CONVEYORBELT_OFF) {
                    PreparePlaySound(SOUND_CONVEYORBELT,I);
                }
                break;
            case (ELEMENT_CONVEYORBELT_YELLOW):
                if (Playfield.uConveyorbeltYellowState != ELEMENT_CONVEYORBELT_OFF) {
                    PreparePlaySound(SOUND_CONVEYORBELT,I);
                }
                break;
            case (ELEMENT_CONVEYORBELT_GREEN):
                if (Playfield.uConveyorbeltGreenState != ELEMENT_CONVEYORBELT_OFF) {
                    PreparePlaySound(SOUND_CONVEYORBELT,I);
                }
                break;
            case (ELEMENT_CONVEYORBELT_BLUE):
                if (Playfield.uConveyorbeltBlueState != ELEMENT_CONVEYORBELT_OFF) {
                    PreparePlaySound(SOUND_CONVEYORBELT,I);
                }
                break;
            case (ELEMENT_MAN):
                // Man wird vorab gesteuert, siehe oben
                break;
            case (ELEMENT_MOLE_UP):
                ControlMoleUp(I);
                PreparePlaySound(SOUND_MOLE,I);
                break;
            case (ELEMENT_MOLE_RIGHT):
                ControlMoleRight(I);
                PreparePlaySound(SOUND_MOLE,I);
                break;
            case (ELEMENT_MOLE_DOWN):
                ControlMoleDown(I);
                PreparePlaySound(SOUND_MOLE,I);
                break;
            case (ELEMENT_MOLE_LEFT):
                ControlMoleLeft(I);
                PreparePlaySound(SOUND_MOLE,I);
                break;
            case (ELEMENT_MINE_UP):
                ControlMineUp(I);
                PreparePlaySound(SOUND_MINE,I);
                break;
            case (ELEMENT_MINE_RIGHT):
                ControlMineRight(I);
                PreparePlaySound(SOUND_MINE,I);
                break;
            case (ELEMENT_MINE_DOWN):
                ControlMineDown(I);
                PreparePlaySound(SOUND_MINE,I);
                break;
            case (ELEMENT_MINE_LEFT):
                ControlMineLeft(I);
                PreparePlaySound(SOUND_MINE,I);
                break;
            case (ELEMENT_BEETLE_UP):
                ControlBeetleUp(I);
                PreparePlaySound(SOUND_BEETLE,I);
                break;
            case (ELEMENT_BEETLE_RIGHT):
                ControlBeetleRight(I);
                PreparePlaySound(SOUND_BEETLE,I);
                break;
            case (ELEMENT_BEETLE_DOWN):
                ControlBeetleDown(I);
                PreparePlaySound(SOUND_BEETLE,I);
                break;
            case (ELEMENT_BEETLE_LEFT):
                ControlBeetleLeft(I);
                PreparePlaySound(SOUND_BEETLE,I);
                break;
            case (ELEMENT_ALIEN):
                ControlAlien(I);
                break;
            case (ELEMENT_WHEEL):
                if (Playfield.bWheelRunning) {
                    PreparePlaySound(SOUND_WHEEL,I);
                }
                break;
        }
    }
    PostControlSwitchDoors();
    if ((Playfield.bSwitchRemoteBombDown) || (Playfield.bSwitchRemoteBombUp) || (Playfield.bSwitchRemoteBombLeft) || (Playfield.bSwitchRemoteBombRight)) {
        if (Playfield.bRemoteBombMoved) {
            PreparePlaySound(SOUND_REMOTE_BOMB,0);
        } else {
            PreparePlaySound(SOUND_SWITCH,0);
        }
    }
    if (Playfield.uShieldCoinTimeLeft > 0) {
        if (Playfield.uShieldCoinTimeLeft == 1) {
            PreparePlaySound(SOUND_SHIELD_END,0);
        }
        Playfield.uShieldCoinTimeLeft--;
    }
    return uManDirection;
}


/*----------------------------------------------------------------------------
Name:           ScrollAndCenterLevel
------------------------------------------------------------------------------
Beschreibung: Scrollt und zentriert das Level, wenn sich der Man bewegt.
Parameter
      Eingang: uManDirection, uint32_t, aktuelle Richtung des Man
      Ausgang: -

Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ScrollAndCenterLevel(uint32_t uManDirection) {
    switch (uManDirection) {
        case (ANIM_UP):
            if (Playfield.uManYpos < (Playfield.uLevel_Y_Dimension - Playfield.uVisibleCenterY)) {
                Playfield.nTopLeftYpos -= 2;
            }
            break;
        case (ANIM_RIGHT):
            if (Playfield.uManXpos >= Playfield.uVisibleCenterX) {
                Playfield.nTopLeftXpos += 2;
            }
            break;
        case (ANIM_DOWN):
            if (Playfield.uManYpos >= Playfield.uVisibleCenterY) {
                Playfield.nTopLeftYpos += 2;
            }
            break;
        case (ANIM_LEFT):
            if (Playfield.uManXpos < (Playfield.uLevel_X_Dimension - Playfield.uVisibleCenterX)) {
                Playfield.nTopLeftXpos -= 2;
            }
            break;
        case (ANIM_UP_DOUBLESPEED):
            if (Playfield.uManYpos < (Playfield.uLevel_Y_Dimension - Playfield.uVisibleCenterY)) {
                Playfield.nTopLeftYpos -= 4;
            }
            break;
        case (ANIM_RIGHT_DOUBLESPEED):
            if (Playfield.uManXpos >= Playfield.uVisibleCenterX) {
                Playfield.nTopLeftXpos += 4;
            }
            break;
        case (ANIM_DOWN_DOUBLESPEED):
            if (Playfield.uManYpos >= Playfield.uVisibleCenterY) {
                Playfield.nTopLeftYpos += 4;
            }
            break;
        case (ANIM_LEFT_DOUBLESPEED):
            if (Playfield.uManXpos < (Playfield.uLevel_X_Dimension - Playfield.uVisibleCenterX)) {
                Playfield.nTopLeftXpos -= 4;
            }
            break;
    }
}


/*----------------------------------------------------------------------------
Name:           GetTextureIndexByElementForAcidPool
------------------------------------------------------------------------------
Beschreibung: Holt den entsprechenden Texture-Index anhand eines Elements und des
              Animations-Schrittes. Die Funktion ist speziell für Elemente, die
              ins Säurebecken fallen können.
Parameter
      Eingang: uElement, uint16_t, Element, z.B. ELEMENT_MINE_RIGHT
               nAnimationCount, int32_t, Animationsschritt
      Ausgang: pfAngle, float *, Winkel für Texture;
Rückgabewert:  uint32_t , Texture, wenn keine Texture ermittelt werden kann, wird
                SPACE (ELEMENT_SPACE) zurückgegeben.
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
uint32_t GetTextureIndexByElementForAcidPool(uint16_t uElement, int32_t nAnimationCount, float *pfAngle) {
    uint32_t uTextureIndex;
    uint32_t K;
    float fAngle = 0;

    switch (uElement) {
        case (ELEMENT_GREEN_DROP):
            uTextureIndex = TEX_DROP_GREEN;
            break;
        case (ELEMENT_YELLOW_DROP):
            uTextureIndex = TEX_DROP_YELLOW;
            break;
        case (ELEMENT_EMERALD):
            uTextureIndex = TEX_EMERALD_1 + nAnimationCount / 2;     // Emerald, liegend
            break;
        case (ELEMENT_RUBY):
            uTextureIndex = TEX_RUBY_1 + nAnimationCount / 2;     // Rubin, liegend
            break;
        case (ELEMENT_CRYSTAL):
            uTextureIndex = TEX_CRYSTAL;                            // Kristall, liegend
            break;
        case (ELEMENT_SAPPHIRE):
            uTextureIndex = TEX_SAPPHIRE_1 + ((Playfield.uFrameCounter & 0xFFFFFFFE) >> 1) % 9; // Saphir fallend
            break;
        case (ELEMENT_NUT):
            uTextureIndex = TEX_NUT;
            break;
        case (ELEMENT_STONE):
            uTextureIndex = TEX_STONE;
            break;
        case (ELEMENT_YAM):
            K = Playfield.uFrameCounter % 11;               // Y von 0 bis 10
            if (K <= 5) {                                   // 0,1,2,3,4,5
                uTextureIndex = TEX_YAM_MOVE_1 + K;         // 362 - 367
            } else {                                        // 6,7,8,9,10
                uTextureIndex = TEX_YAM_MOVE_6 + 5 - K;     // 366 - 362
            }
            break;
        case (ELEMENT_SLIME):
            uTextureIndex = TEX_SLIME;
            break;
        case (ELEMENT_ALIEN):
            if ((nAnimationCount >= 4) && (nAnimationCount <= 11)) {
                uTextureIndex = TEX_ALIEN_MOVE_1;                        // Alien geht 1
            } else {
                uTextureIndex = TEX_ALIEN_MOVE_2;                        // Alien geht 2, Flügel voll ausgebreitet
            }
            break;
        case (ELEMENT_MOLE_UP):
        case (ELEMENT_MOLE_RIGHT):
        case (ELEMENT_MOLE_DOWN):
        case( ELEMENT_MOLE_LEFT):
            fAngle = 270;
            uTextureIndex = TEX_MOLE_01 + Playfield.uFrameCounter % 11;     // Mole links
            break;
        case (ELEMENT_MINE_UP):
        case (ELEMENT_MINE_RIGHT):
        case (ELEMENT_MINE_DOWN):
        case( ELEMENT_MINE_LEFT):
            fAngle = 270;
            if ( ((nAnimationCount >= 0) && (nAnimationCount <= 3)) || ((nAnimationCount >= 8) && (nAnimationCount <=11)) ) {
                uTextureIndex = TEX_MINE_LEFT_OFF;     // Mine links
            } else {
                uTextureIndex = TEX_MINE_LEFT_ON;     // Mine links an
            }
            break;
        case (ELEMENT_BEETLE_UP):
        case (ELEMENT_BEETLE_RIGHT):
        case (ELEMENT_BEETLE_DOWN):
        case (ELEMENT_BEETLE_LEFT):
            uTextureIndex = TEX_BEETLE_LEFT_1 + nAnimationCount % 8;     // Käfer links
            fAngle = 270;
            break;
        case (ELEMENT_MAN):
            uTextureIndex = TEX_MAN_DOWN_1 + nAnimationCount % 8;     // Man runter
            break;
        case (ELEMENT_BOMB):
            uTextureIndex = TEX_BOMB_1 + nAnimationCount % 8;
            break;
        case (ELEMENT_MEGABOMB):
            uTextureIndex = TEX_BOMB_MEGA_1 + ((Playfield.uFrameCounter & 0xFFFFFFFC) >> 2) % 5;
            break;
        case (ELEMENT_PERL):
            uTextureIndex = TEX_PERL_1 + nAnimationCount % 8;
            break;
        case (ELEMENT_REMOTEBOMB):
            uTextureIndex = TEX_BOMB_REMOTE;
            fAngle = nAnimationCount * 22.5;
            break;
        default:
            SDL_Log("%s: unknown element: %x",__FUNCTION__,uElement);
            uTextureIndex = 0;     // Space
            break;
    }
    *pfAngle = fAngle;
    return uTextureIndex;
}


/*----------------------------------------------------------------------------
Name:           InitRollUnderground
------------------------------------------------------------------------------
Beschreibung: Initialisiert das Array Playfield.uRollUnderground[256]. Hier ist für
              maximal 65536 Elemente (Element-Index, z.B. ELEMENT_SAPPHIRE) abgelegt,
              ob Elemente von einem anderen Element herunterrollen.
              Bit 0 = Emerald, Bit 1 = Saphir, Bit 2 = Stone, Bit 3 = Nut, Bit 4 = Bomb, Bit 5 = Rubin, Bit 6 = Kristall, Bit 7 = Perle, Bit 8 = Megabombe
              Beispiel: Playfield.uRollUnderground[ELEMENT_KEY_GREEN] = 0x03.
              -> Emerald (Bit 1) und Saphir (Bit 2) rollt von grünem Schlüssel
              Funktion wird 1-malig zu Programmbeginn aufgerufen.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void InitRollUnderground(void) {
    memset(Playfield.uRollUnderground,0,sizeof(Playfield.uRollUnderground));
    Playfield.uRollUnderground[ELEMENT_STONE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_SAPPHIRE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_BOMB] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_MEGABOMB] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_EMERALD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_RUBY] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_PERL] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_CRYSTAL] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_NUT] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_WALL_ROUND] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_WALL_ROUND_PIKE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_STEEL_ROUND_PIKE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_STEEL] = 0xEB;                                   // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_LEFT] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_RIGHT] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_UP] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_DOWN] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_LEFT_RIGHT] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_UP_DOWN] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_GROW_ALL] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_LEFT] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_RIGHT] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_UP] = 0xEB;                            // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_DOWN] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_LEFT_RIGHT] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_UP_DOWN] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_GROW_ALL] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_CORNERED] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_WALL_INVISIBLE] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_LEFT_END] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_LEFT_RIGHT] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_RIGHT_END] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_UP_END] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_UP_DOWN] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_DOWN_END] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_MODERN_MIDDLE] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    // Bei DC3 rollt nichts von den Schaltern für ferngesteuerte Bombe
    Playfield.uRollUnderground[ELEMENT_SWITCH_REMOTEBOMB_UP] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_SWITCH_REMOTEBOMB_DOWN] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_SWITCH_REMOTEBOMB_LEFT] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_SWITCH_REMOTEBOMB_RIGHT] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_SWITCH_REMOTEBOMB_IGNITION] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_REMOTEBOMB] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_WHEEL] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_ACIDPOOL_TOP_LEFT] = 0x1FF;                      // nicht bei DC3
    Playfield.uRollUnderground[ELEMENT_ACIDPOOL_TOP_RIGHT] = 0x1FF;                     // nicht bei DC3
    Playfield.uRollUnderground[ELEMENT_DOOR_RED] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_YELLOW] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_BLUE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREEN] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_WHITE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_EMERALD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_MULTICOLOR] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_RED_WOOD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_YELLOW_WOOD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_BLUE_WOOD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREEN_WOOD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_WHITE_WOOD] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREY_RED] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREY_YELLOW] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREY_GREEN] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREY_BLUE] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_DOOR_GREY_WHITE] = 0x1FF;
	Playfield.uRollUnderground[ELEMENT_WHEEL_TIMEDOOR] = 0x1FF;
	Playfield.uRollUnderground[ELEMENT_DOOR_TIME] = 0x1FF;
	Playfield.uRollUnderground[ELEMENT_SWITCHDOOR_OPEN] = 0x1FF;
	Playfield.uRollUnderground[ELEMENT_SWITCHDOOR_CLOSED] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_STEEL_ROUND] = 0x1FF;
    Playfield.uRollUnderground[ELEMENT_STEEL_WARNING] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_BIOHAZARD] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_DEADEND] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STOP] = 0xEB;                              // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_PARKING] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_FORBIDDEN] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_EXIT] = 0xEB;                              // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_RADIOACTIVE] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_EXPLOSION] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_ACID] = 0xEB;                              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_HEART] = 0xEB;                             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_PLAYERHEAD] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_PLAYERHEAD_2] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_NO_ENTRY] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_GIVE_WAY] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_YING] = 0xEB;                              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_WHEELCHAIR] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_ARROW_DOWN] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_ARROW_UP] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_ARROW_LEFT] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_ARROW_RIGHT] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_INVISIBLE] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_LEFT_TOP] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_TOP] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_RIGHT_TOP] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_LEFT] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_RIGHT] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_LEFT_BOTTOM] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_BOTTOM] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_RIGHT_BOTTOM] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_CORNER_LEFT_TOP] = 0xEB;            // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_CORNER_RIGHT_TOP] = 0xEB;           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_CORNER_LEFT_BOTTOM] = 0xEB;         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_CORNER_RIGHT_BOTTOM] = 0xEB;        // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_TOP_BOTTOM] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_STEEL_STRIPE_LEFT_RIGHT] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_GROW_RIGHT] = 0xEB;                        // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_STEEL_GROWING_RIGHT] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_GROW_LEFT] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_STEEL_GROWING_LEFT] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_GROW_UP] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_STEEL_GROWING_UP] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_STEEL_GROW_DOWN] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    // Playfield.uRollUnderground[ELEMENT_STEEL_GROWING_DOWN] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_WALL_GROW_RIGHT] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_WALL_GROWING_RIGHT] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_WALL_GROW_LEFT] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_WALL_GROWING_LEFT] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_WALL_GROW_UP] = 0xEB;                            // Nur Steine und Bomben rollen hier nicht herunter
	// Playfield.uRollUnderground[ELEMENT_WALL_GROWING_UP] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_WALL_GROW_DOWN] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    // Playfield.uRollUnderground[ELEMENT_WALL_GROWING_DOWN] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_EXCLAMATION] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_ARROW_RIGHT] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_ARROW_UP] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_ARROW_DOWN] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_APOSTROPHE] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_BRACE_OPEN] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_BRACE_CLOSE] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_COPYRIGHT] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_PLUS] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_COMMA] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_MINUS] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_DOT] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_SLASH] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_0] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_1] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_2] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_3] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_4] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_5] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_6] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_7] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_8] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_9] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_DOUBLE_DOT] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_PLATE] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_ARROW_LEFT] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_QUESTION_MARK] = 0xEB;           // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_A] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_B] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_C] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_D] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_E] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_F] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_G] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_H] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_I] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_J] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_K] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_L] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_M] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_N] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_O] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_P] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_Q] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_R] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_S] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_T] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_U] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_V] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_W] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_X] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_Y] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_Z] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_AE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_OE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_BLUE_STEEL_UE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_EXCLAMATION] = 0xEB;            // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_ARROW_RIGHT] = 0xEB;            // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_ARROW_UP] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_ARROW_DOWN] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_APOSTROPHE] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_BRACE_OPEN] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_BRACE_CLOSE] = 0xEB;            // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_COPYRIGHT] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_PLUS] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_COMMA] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_MINUS] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_DOT] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_SLASH] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_0] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_1] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_2] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_3] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_4] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_5] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_6] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_7] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_8] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_9] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_DOUBLE_DOT] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_PLATE] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_ARROW_LEFT] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_QUESTION_MARK] = 0xEB;          // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_A] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_B] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_C] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_D] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_E] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_F] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_G] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_H] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_I] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_J] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_K] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_L] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_M] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_N] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_O] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_P] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_Q] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_R] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_S] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_T] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_U] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_V] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_W] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_X] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_Y] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_Z] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_AE] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_OE] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_FONT_GREEN_STEEL_UE] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_EMERALD] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_RUBY] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_SAPPHIRE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_PERL] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_RED] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_GREEN] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_BLUE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_YELLOW] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_WHITE] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_KEY_GENERAL] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_BOMB] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_MEGABOMB] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_STONE] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_NUT] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_WHEEL] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_DYNAMITE] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_ENDDOOR] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_ENDDOOR_READY] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_MINE_UP] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_MOLE_UP] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_GREEN_CHEESE] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_YELLOW_CHEESE] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_BEETLE_UP] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_YAM] = 0xEB;                           // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_ALIEN] = 0xEB;                         // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_CRYSTAL] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_TIME_COIN] = 0xEB;                     // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_WALL_WITH_SHIELD_COIN] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_RED_TOP_LEFT] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_RED_TOP_RIGHT] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_GREEN_TOP_LEFT] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_GREEN_TOP_RIGHT] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_YELLOW_TOP_LEFT] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_YELLOW_TOP_RIGHT] = 0xEB;             // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_BLUE_TOP_LEFT] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_ONLY_UP_STEEL] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_ONLY_DOWN_STEEL] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_ONLY_LEFT_STEEL] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_ONLY_RIGHT_STEEL] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_RED_SWITCH] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_GREEN_SWITCH] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_BLUE_SWITCH] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_YELLOW_SWITCH] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_RED_SWITCH] = 0xEB;                   // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_YELLOW_SWITCH] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_GREEN_SWITCH] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_REPLICATOR_BLUE_SWITCH] = 0xEB;                  // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHT_SWITCH] = 0xEB;                            // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_MAGIC_WALL_SWITCH] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_SWITCH_SWITCHDOOR] = 0xEB;                       // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_CONVEYORBELT_SWITCH_RED] = 0xEB;                 // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_CONVEYORBELT_SWITCH_GREEN] = 0xEB;               // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_CONVEYORBELT_SWITCH_BLUE] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_CONVEYORBELT_SWITCH_YELLOW] = 0xEB;              // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_END_NOT_READY_STEEL] = 0xEB;                // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_END_READY_STEEL] = 0xEB;                    // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_DOOR_END_READY] = 0xEB;                          // Nur Steine und Bomben rollen hier nicht herunter
    Playfield.uRollUnderground[ELEMENT_DOOR_END_NOT_READY] = 0xEB;                      // Nur Steine und Bomben rollen hier nicht herunter
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_RED_UP] = 0x1FF;                    // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_RED_DOWN] = 0x1FF;                  // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_RED_LEFT] = 0x1FF;                  // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_RED_RIGHT] = 0x1FF;                 // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_GREEN_UP] = 0x1FF;                  // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_GREEN_DOWN] = 0x1FF;                // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_GREEN_LEFT] = 0x1FF;                // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_GREEN_RIGHT] = 0x1FF;               // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_BLUE_UP] = 0x1FF;                   // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_BLUE_DOWN] = 0x1FF;                 // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_BLUE_LEFT] = 0x1FF;                 // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_BLUE_RIGHT] = 0x1FF;                // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_YELLOW_UP] = 0x1FF;                 // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_YELLOW_DOWN] = 0x1FF;               // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_YELLOW_LEFT] = 0x1FF;               // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_LIGHTBARRIER_YELLOW_RIGHT] = 0x1FF;              // Alles rollt von Lichtschranken
	Playfield.uRollUnderground[ELEMENT_TIME_COIN] = 0x1FF;                              // Alles rollt von Münzen
	Playfield.uRollUnderground[ELEMENT_SHIELD_COIN] = 0x1FF;                            // Alles rollt von Münzen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_1] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_2] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_3] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_4] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_5] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_6] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_7] = 0x1FF;                        // Alles rollt von Schatztruhen
	Playfield.uRollUnderground[ELEMENT_TREASURECHEST_8] = 0x1FF;                        // Alles rollt von Schatztruhen
}


/*----------------------------------------------------------------------------
Name:           GetFreeRollDirections
------------------------------------------------------------------------------
Beschreibung: Prüft freie Roll-Richtungen
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  uint8_t, 0 = kann nicht rollen, 1 = kann links rollen, 2 = kann rechts rollen, 3 = kann links und rechts rollen
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
uint8_t GetFreeRollDirections(uint32_t I) {
    uint8_t uFreeDirs = 0;

    // Kann Element links rollen?
    if (IS_SPACE(I - 1) && (IS_SPACE(I + Playfield.uLevel_X_Dimension - 1) || (Playfield.pLevel[I + Playfield.uLevel_X_Dimension - 1] == ELEMENT_ACIDPOOL)) ) {
        uFreeDirs = uFreeDirs | 0x01;
    }
    // Kann Element rechts rollen?
    if (IS_SPACE(I + 1) && (IS_SPACE(I + Playfield.uLevel_X_Dimension + 1) || (Playfield.pLevel[I + Playfield.uLevel_X_Dimension + 1] == ELEMENT_ACIDPOOL)) ) {
        uFreeDirs = uFreeDirs | 0x02;
    }
    return uFreeDirs;
}


/*----------------------------------------------------------------------------
Name:           GetTextureIndexByShrink
------------------------------------------------------------------------------
Beschreibung: Ermittelt anhand einer "Shrink-Animation" den Texture-Index
Parameter
      Eingang: uShrinkAnimation, uint32_t, Shrink-Animation, z.B.: ANIM_KEY_RED_SHRINK
Rückgabewert:  uint32_t, TextureIndex, 0 = Space = nicht verfügbar
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
uint32_t GetTextureIndexByShrink(uint32_t uShrinkAnimation) {
    uint32_t uTextureIndex;

    switch (uShrinkAnimation) {
        case (ANIM_MESSAGE_SHRINK):
            uTextureIndex = TEX_MESSAGE;
            break;
        case (ANIM_KEY_RED_SHRINK):
            uTextureIndex = TEX_KEY_RED;
            break;
        case (ANIM_KEY_GREEN_SHRINK):
            uTextureIndex = TEX_KEY_GREEN;
            break;
        case (ANIM_KEY_BLUE_SHRINK):
            uTextureIndex = TEX_KEY_BLUE;
            break;
        case (ANIM_KEY_YELLOW_SHRINK):
            uTextureIndex = TEX_KEY_YELLOW;
            break;
        case (ANIM_KEY_WHITE_SHRINK):
            uTextureIndex = TEX_KEY_WHITE;
            break;
        case (ANIM_KEY_GENERAL_SHRINK):
            uTextureIndex = TEX_KEY_GENERAL;
            break;
        case (ANIM_EARTH_SHRINK):
            uTextureIndex = TEX_EARTH_LEFT_RIGHT_TOP_BOTTOM;
            break;
        case (ANIM_EARTH_INVISIBLE_SHRINK):
            uTextureIndex = TEX_EARTH_INVISIBLE_LEFT_RIGHT_TOP_BOTTOM;
            break;
        case (ANIM_GRASS_SHRINK):
            uTextureIndex = TEX_GRASS_LEFT_RIGHT_TOP_BOTTOM;
            break;
        case (ANIM_EMERALD_SHRINK):
            uTextureIndex = TEX_EMERALD_1;
            break;
        case (ANIM_RUBY_SHRINK):
            uTextureIndex = TEX_RUBY_1;
            break;
        case (ANIM_PERL_SHRINK):
            uTextureIndex = TEX_PERL_1;
            break;
        case (ANIM_CRYSTAL_SHRINK):
            uTextureIndex = TEX_CRYSTAL;
            break;
        case (ANIM_SAPPHIRE_SHRINK):
            uTextureIndex = TEX_SAPPHIRE_1;
            break;
        case (ANIM_TIME_COIN_SHRINK):
            uTextureIndex = TEX_COIN_TIME_1;
            break;
        case (ANIM_SHIELD_COIN_SHRINK):
            uTextureIndex = TEX_COIN_SHIELD_1;
            break;
        case (ANIM_HAMMER_SHRINK):
            uTextureIndex = TEX_HAMMER;
            break;
        case (ANIM_DYNAMITE_SHRINK):
            uTextureIndex = TEX_DYNAMITE_OFF;
            break;
        default:
            uTextureIndex = TEX_SPACE; // Space
            SDL_Log("%s: Animation (%d) not found",__FUNCTION__,uShrinkAnimation);
            break;
    }
    return uTextureIndex;
}


/*----------------------------------------------------------------------------
Name:           ControlPreElements
------------------------------------------------------------------------------
Beschreibung: Erzeugt ggf. Spaces für Elemente, die sich auflösen.
              Molen-Erde wird in normale Erde gewandelt.
              Schaltet Schalttüren ggf. um.
              Geknackte Nüsse in Emerald wandeln
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlPreElements(void) {
    uint32_t I;

    for (I = 0; I < Playfield.uLevel_XY_Dimension; I++) {
        if (IS_SPACE(I)) {
            Playfield.pStatusAnimation[I] = ANIM_STAND;     // setzt ggf. ANIM_BLOCK_MAN zurück
        } else if ( (Playfield.pLevel[I] == ELEMENT_GREEN_CHEESE_GOES) || (Playfield.pLevel[I] == ELEMENT_YELLOW_CHEESE_GOES) ||
             ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_SINK_IN_MAGIC_WALL) ||   // Für Elemente, die im Magic Wall eintauchen
             (Playfield.pStatusAnimation[I] == ANIM_PERL_BREAK) ) {                         // Zerbrechende Perle
           Playfield.pLevel[I] = ELEMENT_SPACE;           // Enstehenden Tropfen in Tropfen wandeln.
           Playfield.pStatusAnimation[I] = ANIM_STAND;
        } else if (Playfield.pLevel[I] == ELEMENT_EARTH_MOLE) {
            if (Playfield.pStatusAnimation[I] == ANIM_MOLE_GOES_ACID) {
                Playfield.pStatusAnimation[I] = ANIM_STAND;
            } else {
                Playfield.pLevel[I] = ELEMENT_EARTH;     // Molen-Erde in normale Erde wandeln
                Playfield.pStatusAnimation[I] = ANIM_STAND;
            }
        } else if ((Playfield.pLevel[I] == ELEMENT_SWITCHDOOR_CLOSED) && (Playfield.pStatusAnimation[I] == ANIM_DOOR_OPEN)) {
            Playfield.pLevel[I] = ELEMENT_SWITCHDOOR_OPEN;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
        } else if ((Playfield.pLevel[I] == ELEMENT_SWITCHDOOR_OPEN) && (Playfield.pStatusAnimation[I] == ANIM_DOOR_CLOSE)) {
            Playfield.pLevel[I] = ELEMENT_SWITCHDOOR_CLOSED;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
        } else if ((Playfield.pLevel[I] == ELEMENT_EXPLOSION_TO_ELEMENT_1) || (Playfield.pLevel[I] == ELEMENT_EXPLOSION_TO_ELEMENT_2)) {
            ControlExplosionToElement(I);
        } else if ((Playfield.pLevel[I] == ELEMENT_NUT) && ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_NUT_CRACK2)) {
            Playfield.pLevel[I] = ELEMENT_EMERALD;
            Playfield.pStatusAnimation[I] = ANIM_STAND;
        } else if (((Playfield.pLevel[I]) == ELEMENT_SLIME) && ((Playfield.pStatusAnimation[I] & 0xFF000000) == ANIM_SLIME_CLEAN)) {
            Playfield.pLevel[I] = ELEMENT_SPACE;           // Schleim, der in der 2. Phase in eine Explosion gelaufen ist.
            Playfield.pStatusAnimation[I] = ANIM_STAND;
        }
    }
}


/*----------------------------------------------------------------------------
Name:           ControlTimeDoor
------------------------------------------------------------------------------
Beschreibung: Steuert die Zeit-Tür.
Parameter
      Eingang: I, uint32_t, Index im Level
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void ControlTimeDoor(uint32_t I) {
    bool bActDoorOpenState;     // false = geschlossen, true = geöffnet

    Playfield.pStatusAnimation[I] &= 0x00FFFFFF;    // Selbststeuernden Animationsstatus zurücksetzen

    bActDoorOpenState = ((Playfield.pStatusAnimation[I] & 0xFF00) == STATUS_DOOR_OPEN);
    if (Playfield.bTimeDoorOpen != bActDoorOpenState) {
        if (Playfield.bTimeDoorOpen) {
            // SDL_Log("%s: Time door opens",__FUNCTION__);
            Playfield.pStatusAnimation[I] = STATUS_DOOR_OPEN | ANIM_DOOR_OPEN;
            PreparePlaySound(SOUND_DOOR_OPEN_CLOSE,I);
        } else {
            // SDL_Log("%s: Time door closes",__FUNCTION__);
            Playfield.pStatusAnimation[I] = STATUS_DOOR_CLOSE | ANIM_DOOR_CLOSE;
            PreparePlaySound(SOUND_DOOR_OPEN_CLOSE,I);
        }
    }
}


/*----------------------------------------------------------------------------
Name:           PostControlSwitchDoors
------------------------------------------------------------------------------
Beschreibung: Steuert die Schalttüren unmittelbar nach der Haupt-Steuerungsrunde, wenn
              der Man einen Schalt-Impuls gegeben hat.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Playfield.x
------------------------------------------------------------------------------*/
void PostControlSwitchDoors(void) {
    uint32_t I;

    if (Playfield.bSwitchDoorImpluse) {
        for (I = 0; I < Playfield.uLevel_XY_Dimension; I++) {
            if (Playfield.pLevel[I] == ELEMENT_SWITCHDOOR_CLOSED) {
                Playfield.pStatusAnimation[I] = ANIM_DOOR_OPEN;     // Öffnen der Schalttür einleiten
                PreparePlaySound(SOUND_DOOR_OPEN_CLOSE,I);
            } else if (Playfield.pLevel[I] == ELEMENT_SWITCHDOOR_OPEN) {
                Playfield.pStatusAnimation[I] = ANIM_DOOR_CLOSE;    // Schließen der Schalttür einleiten
                PreparePlaySound(SOUND_DOOR_OPEN_CLOSE,I);
            }
        }
        Playfield.bSwitchDoorImpluse = false;
    }
}


/*----------------------------------------------------------------------------
Name:           CheckGameDirectorys
------------------------------------------------------------------------------
Beschreibung: Prüft, ob alle benötigten Directorys vorhanden sind und legt diese
              ggf. an.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = Alles OK, sonst Fehler
Seiteneffekte: -
------------------------------------------------------------------------------*/
int32_t CheckGameDirectorys(void) {
    int32_t nErrorCode = -1;

    if (CheckHighScoresDir() == 0) {
        if (CheckAndCreateDir(IMPORT_DIRECTORYNAME) == 0) {
            if (CheckAndCreateDir(LEVELGROUPS_DIRECTORYNAME) == 0) {
                nErrorCode = CheckAndCreateDir(REPLAY_DIRECTORYNAME);
            }
        }
    }
    if (nErrorCode != 0) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Directory problem","Can not create directory!\nPlease check write permissions.",NULL);
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           SetGameSpeed
------------------------------------------------------------------------------
Beschreibung: Setzt die Spielgeschwindigkeit. Die Geschwindigkeit sollte/darf nur
              außerhalb eines Animationsablaufes geändert werden.
Parameter
      Eingang: uGameSpeed, uint32_t, zur Zeit sind folgende Geschwindigkeiten möglich:
                    GAMESPEED_NORMAL (2 Pixel / Frame)
                    GAMESPEED_FAST   (4 Pixel / Frame)
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: g_uGameSpeed
------------------------------------------------------------------------------*/
void SetGameSpeed(uint32_t uGameSpeed) {
    g_uGameSpeed = uGameSpeed;
}
