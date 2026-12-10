#ifndef CONFIG_H_INCLUDED
#define CONFIG_H_INCLUDED

#include <stdbool.h>
#include <stdint.h>
#include "loadlevel.h"

#define CONFIG_FILENAME                 "config.xml"                            // Konfigurationsfile

typedef struct {
    bool        bStartDynamiteWithSpace;                                        // true = Dynamite wird mit Space gezündet
    bool        bFullScreen;                                                    // true = Spiel läuft als Fullscreen
    bool        bUseVSync;                                                      // Versucht V-Sync zu verwenden
    bool        bEditorZoom;                                                    // true = 32x32 Pixel, sonst 16x16 Pixel
    bool        bGameMusic;                                                     // true = Modfiles in den Gamemenüs abspielen
    bool        bShowHighscores;                                                // true = Highscores zeigen, wenn genug Punkte
    uint32_t    uGameSpeed;                                                     // Spielgeschwindigkeit, wenn V-SYNC nicht aktiv
    uint32_t    uResX;                                                          // Auflösung X bzw. Fensterbreite
    uint32_t    uResY;                                                          // Auflösung Y bzw. Fensterhöhe
    uint8_t     uLevelgroupMd5Hash[16];                                         // zuletzt gewählte Levelgruppe als MD5 Hash
    char        szPlayername[MAX_PLAYERNAME_LEN + 1];                           // letzter Spieler
    uint32_t    uInputdevice;                                                   // 0 = kein Input device (Keyboard), 1 = Joystick, 2 = Gamecontroller
    uint32_t    uDeviceIndex;                                                   // Standard ist 0, d.h. das zuerst Gefundene
    uint32_t    uControllerDirections;                                          // 0 = Digital Pad, 1 = Left Axis, 2 = Right Axis
    char        cControllerFireButton;                                          // 'A', 'B', 'X' oder 'Y'
    char        cControllerStartDynamiteButton;                                 // 'A', 'B', 'X' oder 'Y'
    char        cControllerExitButton;                                          // 'A', 'B', 'X' oder 'Y'
    int16_t     nAxisLeftThreshold;                                             // 0 bis 32767
    int16_t     nAxisRightThreshold;                                            // 0 bis 32767
    int16_t     nAxisUpThreshold;                                               // 0 bis 32767
    int16_t     nAxisDownThreshold;                                             // 0 bis 32767
    char        cJoystickFireButton;                                            // 'A', 'B', 'X' oder 'Y'
    char        cJoystickStartDynamiteButton;                                   // 'A', 'B', 'X' oder 'Y'
    char        cJoystickExitButton;                                            // 'A', 'B', 'X' oder 'Y'
    int32_t     nDisplay;                                                       // Ab 0 gezählt (eingestellt)
    int32_t     nDisplayUse;                                                    // Ab 0 gezählt (Dieses wird vervendet)
    uint32_t    uKeyboardScancodeLeft;                                          // SDL_SCANCODE für Links, Standard ist SDL_SCANCODE_LEFT
    uint32_t    uKeyboardScancodeRight;                                         // SDL_SCANCODE für Links, Standard ist SDL_SCANCODE_RIGHT
    uint32_t    uKeyboardScancodeUp;                                            // SDL_SCANCODE für Links, Standard ist SDL_SCANCODE_UP
    uint32_t    uKeyboardScancodeDown;                                          // SDL_SCANCODE für Links, Standard ist SDL_SCANCODE_DOWN
    uint32_t    uKeyboardScancodeFire;                                          // SDL_SCANCODE für Links, Standard ist SDL_SCANCODE_LCTRL
} CONFIG;


void ShowConfigFile(void);
int32_t WriteDefaultConfigFile(void);
int32_t WriteConfigFile(void);
int32_t ReadConfigFile(void);
int32_t ReadKeyboardConfig(ezxml_t inputdevice);

#endif // CONFIG_H_INCLUDED
