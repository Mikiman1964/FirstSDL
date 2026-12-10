#ifndef HIGHSCORES_H_INCLUDED
#define HIGHSCORES_H_INCLUDED

#include "loadlevel.h"

#define HIGHSCORES_DIRECTORYNAME            "highscores"                        // High-Scores-Directory
#define HIGHSCORES_FILENAME                 "high_"                             // High-Scores-Filename mit Gruppen-Hash
#define HIGHSCORES_FILENAME_EXTENSION       ".dat"                              // High-Scores-Extension
#define HIGHSCORE_LISTLEN                   20                                  // 20 Einträge pro Level


/*
1000 Level / Gruppe
29 Zeichen / Playername + 1 (String-Terminierung)
4 Bytes / Punktzahl
20 Einträge / Level

Max. Platzbedarf pro Levelgruppe:
1000 * 20 * (29 + 1 + 4) = 680.000 Bytes
*/


typedef struct {
    char szTopTwenty[HIGHSCORE_LISTLEN][MAX_PLAYERNAME_LEN + 1];
    uint32_t uHighScore[HIGHSCORE_LISTLEN];
} TOPTWENTY;


// Diese Struktur gilt für eine Levelgruppe
typedef struct {
    TOPTWENTY TopTwenty[MAX_LEVELCOUNT];
} HIGHSCOREFILE;


int32_t CheckHighScoresDir(void);
int32_t WriteHighScoreFile(uint8_t *puLevelgroupHash);
int32_t ReadHighScoreFile(uint8_t *puLevelgroupHash);
int32_t InsertScore(char *szName, uint32_t uLevel, uint32_t uScore, bool bWellDone);
int32_t CleanUpHighScoreDir(void);
#endif // HIGHSCORES_H_INCLUDED
