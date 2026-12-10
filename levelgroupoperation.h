#ifndef LEVELGROUPOPERATION_H_INCLUDED
#define LEVELGROUPOPERATION_H_INCLUDED

uint8_t *GetLevelFromLevelgroup(uint8_t *pszLevelgroup, uint32_t uLevelNumber);
int32_t GetLevelTitleFromLevel(uint8_t *pszLevel, uint8_t *pszLevelTitle);
int32_t LevelgroupOperation_Edit(uint32_t uLevelNumber, DYNSTRING *NewLevel);
int32_t LevelgroupOperation_Copy(uint32_t uLevelNumber);
int32_t LevelgroupOperation_CopyClipboard(uint32_t uLevelNumber);
int32_t LevelgroupOperation_Delete(uint32_t uLevelNumber);
int32_t LevelgroupOperation_Move(uint32_t uSrcLevelNumber, uint32_t uDestLevelNumber);
int32_t LevelgroupOperation_NewGroup(void);
int32_t LevelgroupOperation_RenameGroupname(void);
int32_t LevelgroupOperation_Password(void);
int32_t LevelgroupOperation_AskPassword(void);
int32_t LevelgroupOperation_LevelImport(void);
#endif // LEVELGROUPOPERATION_H_INCLUDED
