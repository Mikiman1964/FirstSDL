#ifndef MYSTD_H_INCLUDED
#define MYSTD_H_INCLUDED

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define KB  1024

#define SAFE_FREE(x) { if (x != NULL) { free(x); x = NULL; } }

#define MAX_FILENAME_LEN                        255                             // Maximale Filenamenlänge ist bei den meisten Dateisystemen 255
#define MAX_FILES_IN_FILELIST                   1000                            // Maximale Anzahl, die in eine File-Liste passen
#define MAX_PLAYERNAME_LEN                      29                              // Maximale Spielernamenlänge

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t z;
    uint32_t w;
} XORSHIFT;



typedef struct {
    char *pszString;
    int32_t  nLen;
} DYNSTRING;



typedef struct {
    char szFilename[MAX_FILENAME_LEN + 1];          // "Echter" Filename (zum Laden der Datei)
    char szShowFilename[MAX_FILENAME_LEN + 1];      // Anzeigename, Zeichensatz unterstützt nicht alle Zeichen, d.h. in der Regel kürzer als "echter" Name
    char szPlayername[MAX_PLAYERNAME_LEN + 1];      // Spieler, der Aufzeichnung gespielt hat
    char szRecordingDate[11];                       // "2026-11-14"  10 Zeichen + \0
    uint8_t uLevelType;                             // Leveltyp, z.B. IMPORT_LEVELTYPE_DC3
    uint32_t uFileSize;                             // Größe in Bytes
} FILEINFO;



typedef struct {
    FILEINFO FileInfo[MAX_FILES_IN_FILELIST];
    uint32_t uFileCount;                            // Anzahl Dateien in der Liste
    bool bNew;                                      // Eine Aktualisierung hat stattgefunden
} FILELIST;



// Dynamische Strings
DYNSTRING *DynStringInit(void);
int32_t DynStringAdd(DYNSTRING *DynString, char *pszString);
int32_t DynStringFree(DYNSTRING *DynString);

// Funktionen für Zufall
// https://stackoverflow.com/questions/22115241/how-to-generate-random-numbers-between-1-and-1-in-c
// von SteveL
void ShowXorShift(void);
void InitXorShift(void);
void LoadXorShift(XORSHIFT *pXorShift);
void SaveXorShift(XORSHIFT *pXorShift);
uint32_t xorshift128(void); // https://de.wikipedia.org/wiki/Xorshift
int32_t randn(int32_t low, int32_t high);
float randf(float low, float high);
float myrandom(void);
//
void GetMd5String(uint8_t *puMd5Hash, char *pszMd5String);
char *GetMd5String2(uint8_t *puMd5Hash);
void GetMd5HashFromString(char *pszMd5String, uint8_t *puMd5Hash);
void GetActualTimestamp(char *pszTimestamp);
uint32_t GetRainbowColors(uint16_t uWert);
void DumpMem(uint8_t *pcMem, int32_t nLen);
uint8_t *ReadFile(const char *pszFilename, uint32_t *puLen);
int32_t WriteFile(const char *pszFilename, uint8_t *pcData, uint32_t uLen, bool bAppend);
int32_t CheckAndCreateDir(char *pszDirectoryName);
int32_t GetFileList(char *pszDirectoryName, FILELIST *pFileList);
uint16_t Get16BitValueBigEndian(uint8_t *pMemory);
uint8_t *BinToBase64(uint8_t *pcBinary, uint32_t uBinaryLen, uint32_t *puBase64Len, bool bNewLine);
int32_t GetLineFeedCount(char *pszText);
int32_t GetLineLen(char *pszText, int32_t nCursorPos);

char* get_file_extension(char *filename);
void* memsearch(const void* haystack, size_t haystack_len, const void* needle, size_t needle_len);
/*
Copyright (c) 2012, Cameron Harper
All rights reserved.
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.
THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

int decode_char(uint8_t in);
int Base64ToBin(uint8_t *pcBinary, uint8_t *pcBase64, uint32_t uBase64Len, uint32_t *puBinaryLen);
#endif // MYSTD_H_INCLUDED
