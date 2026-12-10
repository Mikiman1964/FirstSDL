#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include "buttons_checkboxes.h"
#include "config.h"
#include "EmeraldMine.h"
#include "EmeraldMineMainMenu.h"
#include "KeyboardMouse.h"
#include "levelconverter.h"
#include "miniz.h"
#include "musicplayer.h"
#include "mySDL.h"
#include "mystd.h"
#include "replay.h"

REPLAY Replay;
bool g_bRecordReplayActive = false;                 // Aufnahmemodus ist (de)aktiv
FILELIST ReplayFileList;

extern CONFIG Config;
extern LEVELGROUP SelectedLevelgroup;
extern MAINMENU MainMenu;
extern VIDEO Video;
extern INPUTSTATES InputStates;
extern PLAYFIELD Playfield;

/*----------------------------------------------------------------------------
Name:           PreInitReplayRecord
------------------------------------------------------------------------------
Beschreibung: Initialisiert die Struktur Replay.x.
              Funktion muss einmal zu Programmstart aufgerufen werden.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Replay.x, ReplayFileList.x
------------------------------------------------------------------------------*/
void PreInitReplayRecord(void) {
    memset(&Replay,0,sizeof(REPLAY));
    GetFileList(REPLAY_DIRECTORYNAME, (FILELIST*)&ReplayFileList);
}


/*----------------------------------------------------------------------------
Name:           FreeReplayRecord
------------------------------------------------------------------------------
Beschreibung: Gibt den Speicher einer Replaystruktur wieder frei.

Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  -
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
void FreeReplayRecord(void) {
    SAFE_FREE(Replay.pReplaySteps);
    memset(&Replay,0,sizeof(REPLAY));
    GetFileList(REPLAY_DIRECTORYNAME, (FILELIST*)&ReplayFileList);
}


/*----------------------------------------------------------------------------
Name:           InitReplayRecord
------------------------------------------------------------------------------
Beschreibung: Initialisiert den Replay-Rekorder.
              Im Erfolgsfall muss der Rekorder-Speicher außerhalb dieser
              Funktion wieder freigegeben werden.
Parameter
      Eingang: uLevel, uint32_t, Levelnummer der Levelgruppe
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Replay.x, Config.x, SelectedLevelgroup.x
------------------------------------------------------------------------------*/
int32_t InitReplayRecord(uint32_t uLevel) {
    int32_t nErrorCode;
    char szTimestamp[16];    // Format: YYYYMMDD_HHMMSS

    memset(&Replay,0,sizeof(REPLAY));
    SaveXorShift(&Replay.XorShift);
    Replay.uActualStep = 0;
    Replay.uSteps = 0;
    Replay.uLevel = uLevel;                                     // Levelnummer der Levelgruppe
    memcpy(Replay.uLevelgroupMd5Hash,SelectedLevelgroup.uMd5Hash,16);     // Levelgruppen-Hash
    strcpy(Replay.szPlayername,Config.szPlayername);            // Spieler, der sein Spiel aufzeichnet
    GetActualTimestamp(szTimestamp);                            // YYYYMMDD_HHMMSS
    memcpy(Replay.szRecordingDate,szTimestamp,4);               // Jahr
    Replay.szRecordingDate[4] = '-';
    memcpy(Replay.szRecordingDate + 5,szTimestamp + 4,2);       // Monat
    Replay.szRecordingDate[7] = '-';
    memcpy(Replay.szRecordingDate + 8,szTimestamp + 6,2);       // Tag
    Replay.szRecordingDate[10] = ' ';
    memcpy(Replay.szRecordingDate + 11,szTimestamp + 9,2);      // Stunde
    Replay.szRecordingDate[13] = ':';
    memcpy(Replay.szRecordingDate + 14,szTimestamp + 11,2);     // Minute
    Replay.szRecordingDate[16] = ':';
    memcpy(Replay.szRecordingDate + 17,szTimestamp + 13,2);     // Sekunde
    Replay.szRecordingDate[19] = '\0';
    strcpy(Replay.szVersion,PROGRAM_VERSION);
    Replay.pReplaySteps = malloc(REPLAY_MAX_STEPS * sizeof(REPLAYSTEP));
    if (Replay.pReplaySteps != NULL) {
        nErrorCode = 0;
    } else {
        nErrorCode = -1;
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           SaveReplayRecordStep
------------------------------------------------------------------------------
Beschreibung: Speichert einen Schritt in den Replay-Rekorder.

Parameter
      Eingang: pReplayStep, REPLAYSTEP *, Zeiger auf Schritt-Speicher
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
int SaveReplayRecordStep(REPLAYSTEP *pReplayStep) {
    int32_t nErrorCode;

    if ((pReplayStep != NULL) && (Replay.uActualStep < REPLAY_MAX_STEPS)) {
        // SDL_Log("Rec_Step: %u",Replay.uActualStep);
        memcpy(Replay.pReplaySteps + Replay.uActualStep,pReplayStep,sizeof(REPLAYSTEP));
        Replay.uActualStep++;
        nErrorCode = 0;
    } else {
        nErrorCode = -1;
    }
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           SaveReplayFile
------------------------------------------------------------------------------
Beschreibung: Speichert eine Replay-Datei aus der Replay.x-Struktur.

Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
int SaveReplayFile(void) {
    char szTimestamp[16];    // Format: YYYYMMDD_HHMMSS
    char szFilename[MAX_FILENAME_LEN];
    char szFullFilename[MAX_FILENAME_LEN * 2];
    FILE *Writefile;
    uint32_t uLen;
    uint32_t I;
    int32_t nErrorCode = -1;
    uint32_t uMaxCompressedSize;
    uint8_t *pcCompressedData;
    int32_t nMiniz;
    const char *invalidChars = "<>:\"/\\|?*";

    memset(Replay.szHeader,0,sizeof(Replay.szHeader));
    strcpy((char*)Replay.szHeader,REPLAY_HEADER);
    Replay.uSteps = Replay.uActualStep;
    // Replaydaten komprimieren
    uMaxCompressedSize = sizeof(REPLAYSTEP) * Replay.uSteps + 16 * KB;
    pcCompressedData = malloc(uMaxCompressedSize);
    if (pcCompressedData != NULL) {
        // uMaxCompressedSize ist hier noch Eingabeparameter, damit mz_compress2() weiß, wieviel Puffer zum Komprimieren bereit steht
        nMiniz = mz_compress2(pcCompressedData,(mz_ulong*)&uMaxCompressedSize,(uint8_t*)Replay.pReplaySteps,sizeof(REPLAYSTEP) * Replay.uSteps,MZ_UBER_COMPRESSION);
        if (nMiniz == MZ_OK) {
            GetActualTimestamp(szTimestamp);
            //SDL_Log("Groupname:   %s",SelectedLevelgroup.szLevelgroupname); // 25
            //SDL_Log("Level-Titel: %s",Playfield.szLevelTitle); // 32
            sprintf(szFilename,"%s - %s - %s.dat",SelectedLevelgroup.szLevelgroupname,Playfield.szLevelTitle,szTimestamp);
            // Dateiname bereinigen
            I = 0;
            while (szFilename[I] != 0) {
                szFilename[I] = tolower(szFilename[I]);
                // Steuerzeichen und ungültige Zeichen ersetzen
                if ((szFilename[I] < 32) || (strchr(invalidChars, szFilename[I]) != NULL)) {
                    szFilename[I] = '_';
                }
                I++;
            }
            // Vollen Dateinamen bauen
            sprintf(szFullFilename,"%s/%s",REPLAY_DIRECTORYNAME,szFilename);
            // SDL_Log("Filename: %s",szFullFilename);
            Writefile = fopen(szFullFilename,"wb");
            if (Writefile != NULL) {
                uLen = sizeof(Replay);
                // Header schreiben
                if (fwrite((uint8_t*)&Replay,1,uLen,Writefile) == uLen) {
                    // Komprimierte Replaydaten schreiben
                    if (fwrite((uint8_t*)pcCompressedData,1,uMaxCompressedSize,Writefile) == uMaxCompressedSize) {
                        nErrorCode = 0;
                    }
                }
                fclose(Writefile);
            }
        }
    }
    SAFE_FREE(pcCompressedData);
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           LoadReplayFile
------------------------------------------------------------------------------
Beschreibung: Lädt eine Replay-Datei. Die Funktion alloziert im Erfolgsfall
              Speicher (Replay.pReplaySteps), der außerhalb dieser Funktion
              wieder freigegeben werden muss.
Parameter
      Eingang: pszFilename, char*, Zeiger auf Dateinamen
      Ausgang: -
Rückgabewert:  int32_t, 0 = OK, sonst Fehler
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
int LoadReplayFile(char *pszFilename) {
    FILE *Readfile;
    uint32_t uLen;
    int32_t nErrorCode = -1;
    struct stat Fileinfo;
    uint32_t uCompressedLen;                       // Länge der komprimierten Daten
    uint32_t uDecompressedLen;
    uint8_t *pcCompressedData = NULL;
    int32_t nMiniz;

    if (pszFilename != NULL) {
        // SDL_Log("%s: filename: %s",__FUNCTION__ ,pszFilename);
        Readfile = fopen(pszFilename,"rb");
        if ((Readfile != NULL) && (stat(pszFilename,&Fileinfo) == 0)) {
            uLen = sizeof(Replay);
            uCompressedLen = Fileinfo.st_size - uLen;
            // Header lesen
            if (fread((uint8_t*)&Replay,1,uLen,Readfile) == uLen) { // Datei lesen
                if ((memcmp(Replay.szHeader,REPLAY_HEADER,sizeof(REPLAY_HEADER)) == 0) && (Replay.uSteps > 0)) {
                    /*
                    SDL_Log("%s: header ok",__FUNCTION__);
                    SDL_Log("%s: player name: %s",__FUNCTION__, Replay.szPlayername);
                    SDL_Log("%s: steps:       %u",__FUNCTION__, Replay.uSteps);
                    SDL_Log("%s: record date: %s",__FUNCTION__, Replay.szRecordingDate);
                    SDL_Log("%s: level:       %u",__FUNCTION__, Replay.uLevel);
                    SDL_Log("%s: version:     %s",__FUNCTION__, Replay.szVersion);
                    SDL_Log("%s: compr. len   %u",__FUNCTION__, uCompressedLen);
                    */
                    Replay.uActualStep = 0;
                    pcCompressedData = malloc(uCompressedLen);
                    if (pcCompressedData != NULL) {
                        // Komprimierte Replaydaten lesen
                        if (fread(pcCompressedData,1,uCompressedLen,Readfile) == uCompressedLen) { // Datei lesen
                            uDecompressedLen = sizeof(REPLAYSTEP) * Replay.uSteps;
                            Replay.pReplaySteps = malloc(uDecompressedLen);
                            if (Replay.pReplaySteps != NULL) {
                                nMiniz = mz_uncompress((uint8_t*)Replay.pReplaySteps,(mz_ulong*)&uDecompressedLen,pcCompressedData,(mz_ulong)uCompressedLen);
                                if (nMiniz == MZ_OK) {
                                    nErrorCode = 0;
                                } else {
                                    // SDL_Log("%s: mz_uncompress ERROR: %d",__FUNCTION__,nMiniz);
                                }
                            }
                        }
                    }
                } // else SDL_Log("%s: header problem",__FUNCTION__);
            } // else SDL_Log("%s: read header error",__FUNCTION__);
            fclose(Readfile);
        } else {
            SDL_Log("%s: can not open file: %s",__FUNCTION__, pszFilename);
        }
    }
    SAFE_FREE(pcCompressedData);
    return nErrorCode;
}


/*----------------------------------------------------------------------------
Name:           GetReplayStep
------------------------------------------------------------------------------
Beschreibung: Holt den nächsten Spielschritt aus den Replaydaten.
              Sind keine weiteren Spielschritte vorhanden, dann liefert
              diese Funktion NULL.
              Funktion wird nur aus UpdateManKey() aufgerufen.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  REPLAYSTEP, NULL = kein Spielschritt abrufbar,
                           sonst Spielschritt (Richtung des Mans, Fire und FireCounter
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
REPLAYSTEP *GetReplayStep(void) {
    REPLAYSTEP *pReplayStep = NULL;

    if ((Replay.uActualStep < Replay.uSteps) && (Replay.pReplaySteps != NULL)) {
        pReplayStep = (REPLAYSTEP*)((uint8_t*)Replay.pReplaySteps + Replay.uActualStep * sizeof(REPLAYSTEP));
        // SDL_Log("Load_Step: %u",Replay.uActualStep);
        Replay.uActualStep++;
    }
    return pReplayStep;
}


/*----------------------------------------------------------------------------
Name:           GetReplayLevel
------------------------------------------------------------------------------
Beschreibung: Holt die Levelnummer aus den aktuellen Replaydaten.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  uint32_t, Levelnummer, 0xFFFFFFFF wenn keine Replaydaten vorliegen.
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
uint32_t GetReplayLevel(void) {
    if (Replay.pReplaySteps != NULL) {
        return Replay.uLevel;
    } else {
        return 0xFFFFFFFF;
    }
}


/*----------------------------------------------------------------------------
Name:           GetReplayLevelgroupMd5Hash
------------------------------------------------------------------------------
Beschreibung: Holt den Levelgruppen-MD5-Hash aus den aktuellen Replaydaten.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  uint8_t *, Levelgruppen-Hash, NULL = Fehler
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
uint8_t *GetReplayLevelgroupMd5Hash(void) {
    if (Replay.pReplaySteps != NULL) {
        return Replay.uLevelgroupMd5Hash;
    } else {
        return NULL;
    }
}


/*----------------------------------------------------------------------------
Name:           SetReplayRandomGenerator
------------------------------------------------------------------------------
Beschreibung: Setzt den Status des Zufallszahlengenerators anhand der Replaydaten.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  uint8_t *, Levelgruppen-Hash, NULL = Fehler
Seiteneffekte: Replay.x
------------------------------------------------------------------------------*/
void SetReplayRandomGenerator(void) {
    if (Replay.pReplaySteps != NULL) {
        LoadXorShift(&Replay.XorShift);
    }
}


/*----------------------------------------------------------------------------
Name:           ChooseReplayfile
------------------------------------------------------------------------------
Beschreibung: Bietet eine Dateiauswahl für die Auswahl eines Replayfiles an.
Parameter
      Eingang: -
      Ausgang: -
Rückgabewert:  int32_t, 0 = Alles OK, sonst Fehler
Seiteneffekte: Inputstates.x, MainMenu.x, ReplayFileList.x, Ed.x, Video.x,
------------------------------------------------------------------------------*/
int32_t ChooseReplayfile(void) {
    int32_t nErrorCode = 0;
    int32_t nColorDimm;
    uint32_t uBeamPosition;
    uint8_t uMusicVolume;
    uint32_t I;
    uint32_t uRow;
    bool bExit = false;
    bool bPrepareExit = false;
    char szFullFilename[MAX_FILENAME_LEN * 2];  // Mit Directory
    bool bFileScroll;
    int32_t nLastButton = -1;
    int32_t nButton = -1;
    uint32_t uScrollFastCounter;
    uint32_t uShowFirstFileIndex;               // File, welches als Erstes in der Liste angezeigt wird, default = 0

    uScrollFastCounter = 0;
    uShowFirstFileIndex = 0;
    nColorDimm = 0;
    uMusicVolume = 0;
    SetMenuBorderAndClear();
    for (I = 1; I < MainMenu.uYdim - 1; I++) {
        MainMenu.pMenuScreen[I * MainMenu.uXdim + 24] = ELEMENT_STEEL;
        MainMenu.pMenuScreen[I * MainMenu.uXdim + 29] = ELEMENT_STEEL;
    }
    SetMenuText(MainMenu.pMenuScreen,"SELECT A REPLAY FILE",2,0,ELEMENT_FONT_BLUE_STEEL);
    SetMenuText(MainMenu.pMenuScreen,"DATE",25,0,ELEMENT_FONT_BLUE_STEEL);
    SetMenuText(MainMenu.pMenuScreen,"PLAYED BY",30,0,ELEMENT_FONT_BLUE_STEEL);
    bFileScroll = (ReplayFileList.uFileCount > MainMenu.uMaxVisibleFilesInList);
    if (bFileScroll) {
        MainMenu.pMenuScreen[MainMenu.uXdim + 39] = ELEMENT_STEEL_ARROW_UP;
        MainMenu.pMenuScreen[3 * MainMenu.uXdim + 39] = ELEMENT_STEEL_ARROW_DOWN;
    }
    while ((nErrorCode == 0) && (!bExit)) {
        UpdateInputStates();

        if (nErrorCode == 0) {
            nErrorCode = RenderMenuElements();
        }
        // Arrow-Buttons nur prüfen/auswerten, wenn es etwas zu scrollen gibt, d.h. mehr Files vorhanden sind, als angezeigt werden können.
        if (bFileScroll) {
            nLastButton = nButton;
            nButton = HandleFilelistButtons();  // 0 = kein Button, 13 = runter, 14 = hoch
            // Für das schnelle Scrollen der Level-Liste
            if ( ((nLastButton == 13) && (nButton == 13)) || ((nLastButton == 14) && (nButton == 14)) ) {
                uScrollFastCounter++;
            } else {
                uScrollFastCounter = 0;
            }
            if ( ((nLastButton == 0) || (uScrollFastCounter > 10)) && (nButton != 0) ) {
                switch (nButton) {
                    case (13):
                        if ( (uShowFirstFileIndex <= (ReplayFileList.uFileCount - uShowFirstFileIndex)) &&
                             ((ReplayFileList.uFileCount - uShowFirstFileIndex) > MainMenu.uMaxVisibleFilesInList) ) {
                            uShowFirstFileIndex++;
                        }
                        break;
                    case (14):
                        if (uShowFirstFileIndex > 0) {
                            uShowFirstFileIndex--;
                        }
                        break;
                }
            }
        }
        // Anzeige der Dateinamen
        uRow = 0;
        for (I = uShowFirstFileIndex;
            (I < ReplayFileList.uFileCount) && (I < (MainMenu.uMaxVisibleFilesInList + uShowFirstFileIndex)); I++) {
            ReplayFileList.FileInfo[I].szShowFilename[72] = 0; // Maximal 72 Zeichen anzeigen
            PrintLittleFont(40 + Video.uXoffs,37 + uRow * 20,0,ReplayFileList.FileInfo[I].szShowFilename,K_ABSOLUTE,1);
            PrintLittleFont(814 + Video.uXoffs,37 + uRow * 20,0,ReplayFileList.FileInfo[I].szRecordingDate,K_ABSOLUTE,1);
            PrintLittleFont(966 + Video.uXoffs,37 + uRow * 20,0,ReplayFileList.FileInfo[I].szPlayername,K_ABSOLUTE,1); // Maximal 29 Zeichen
            uRow++;
        }
        nErrorCode = MenuSelectFile(&ReplayFileList, uShowFirstFileIndex, &uBeamPosition);
        if ((uBeamPosition != 0xFFFFFFFF) && (!bPrepareExit) && (nErrorCode == 0)) {
            // Dateiname wurde ausgewählt
            strcpy(szFullFilename,REPLAY_DIRECTORYNAME);
            strcat(szFullFilename,"/");             // Funktioniert auch unter Windows
            strcat(szFullFilename,ReplayFileList.FileInfo[uBeamPosition + uShowFirstFileIndex].szFilename);
            if (LoadReplayFile(szFullFilename) == 0) {
                if (SelectLevelgroup(GetReplayLevelgroupMd5Hash(), false) == 0) {
                    nErrorCode = 0;
                    bPrepareExit = true;
                } else {
                    nErrorCode = -1;
                }
            }
            WaitNoKey();
        }
        ShowButtons(K_ABSOLUTE);
        if ( (InputStates.pKeyboardArray[SDL_SCANCODE_ESCAPE]) || (IsButtonPressed(BUTTONLABEL_EXIT_HIGHSCORES)) || (InputStates.bQuit) ) {
            bPrepareExit = true;
        }
        RenderPresentAndClear(GAMESPEED_DEFAULT);
        if ((!bPrepareExit) && (nColorDimm < 100)) {
            nColorDimm = nColorDimm + 4;
            SetAllTextureColors(nColorDimm);
            uMusicVolume = uMusicVolume + 4;
            SetMusicVolume(uMusicVolume);
        } else if (bPrepareExit) {
            if (nColorDimm > 0) {
                nColorDimm = nColorDimm - 4;
                SetAllTextureColors(nColorDimm);
                uMusicVolume = uMusicVolume -4;
                SetMusicVolume(uMusicVolume);
            } else {
                bExit = true;
            }
        }
        PlayMusic(false);
    }
    WaitNoKey();
    return nErrorCode;
}
