#ifndef REPLAY_H_INCLUDED
#define REPLAY_H_INCLUDED

#include "loadlevel.h"
#include "mystd.h"

#define REPLAY_DIRECTORYNAME                    "replays"       // Directory für Aufzeichnungen
#define REPLAY_MAX_STEPS                        500000          // Maximale Anzahl von Spielschritten für die Aufzeichnung
#define REPLAY_HEADER                           "REPLAY"

typedef struct {
    bool bFire;
    uint16_t uFireCount;
    uint8_t uDirection;
} REPLAYSTEP;

typedef struct {                                                // Offset (dezimal)
    uint8_t szHeader[8];                                        // 0 - 7                "REPLAY"
    uint32_t uLevel;                                            // 8 - 11               Levelnummer der Levelgruppe
    uint32_t uActualStep;                                       // 12 - 16              Aktueller Spielschritt
    uint32_t uSteps;                                            // 16 - 19              Spielschritte
    XORSHIFT XorShift;                                          // 20 - 35              Zustand des Zufallsgenerators beim Start der Aufzeichnung
    uint8_t uLevelgroupMd5Hash[16];                             // 36 - 51              Levelgruppen-Hash
    char szPlayername[MAX_PLAYERNAME_LEN + 1];                  // 52 - 81              Spieler, der Aufzeichnung gespielt hat
    char szRecordingDate[20];                                   // 82 - 101             "2026-11-14 20:49:30"  19 Zeichen + \0
    char szVersion[PROGRAM_VERSION_LEN + 1];                    // 102 - 107            z.B. "01.00"
    REPLAYSTEP *pReplaySteps;                                   // 108 - 111            Speicher für Replayfile
} REPLAY;


// Prototypen
void PreInitReplayRecord(void);
int32_t InitReplayRecord(uint32_t uLevel);                      // Initialisiert den Replay-Rekorder
int SaveReplayRecordStep(REPLAYSTEP *pReplayStep);
int32_t SaveReplayFile(void);
int LoadReplayFile(char *pszFilename);
void FreeReplayRecord(void);
uint32_t GetReplayLevel(void);
REPLAYSTEP *GetReplayStep(void);
uint8_t *GetReplayLevelgroupMd5Hash(void);
void SetReplayRandomGenerator(void);
int32_t ChooseReplayfile(void);
#endif // REPLAY_H_INCLUDED
