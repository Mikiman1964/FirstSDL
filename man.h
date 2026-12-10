#ifndef MAN_H_INCLUDED
#define MAN_H_INCLUDED

#define     MANKEY_NONE                    0x00000000
#define     MANKEY_RIGHT                   0x00000001
#define     MANKEY_LEFT                    0x00000002
#define     MANKEY_UP                      0x00000003
#define     MANKEY_DOWN                    0x00000004

#define     PIPE_FREE_LEFT                 0x00
#define     PIPE_FREE_RIGHT                0x01
#define     PIPE_FREE_UP                   0x02
#define     PIPE_FREE_DOWN                 0x03


typedef struct {
    uint8_t uDirection;
    uint8_t uLastDirection;                 // letzte Richtung
    bool bFire;
    bool bExit;                             // nur über GameController
    uint16_t uFireCount;                    // Für Zündung von Dynamit.
    uint8_t uLastActiveDirection;           // letzte aktive Richtung, die bestand
    uint32_t uLastDirectionFrameCount;      // Frame, an dem zuletzt eine neue Richtungsauslösung erfolgte
} MANKEY;

// Prototypen zur Steuerung des Mans und Rads
void ControlManDies(uint32_t I);
void ControlManWithDynamiteOn(uint32_t I);
uint32_t ControlMan(uint32_t I, uint8_t uDirection);
void UpdateManKey(void);
uint32_t ManTouchElement(uint32_t uActPos, uint32_t uTouchPos, uint32_t uAnimation);
void ControlWheels(uint32_t I);
void CheckRunningWheel(void);
void ControlEnddoorReady(uint32_t I);
void ControlEnddoorReadySteel(uint32_t I);
void ManGoUp(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed);
void ManGoLeft(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed);
void ManGoDown(uint32_t I, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed);
void ManGoRight(uint32_t, uint32_t uAdditionalAnimStatus, bool bDoubleSpeed);
void SetManArm(uint32_t I, uint32_t uAnimation);
void ManGoTeleporter(uint32_t uActCoordinate, uint32_t uDestTeleporterCoordinate, uint32_t uAnimation);
bool IsPipeWalkable(uint32_t I, uint32_t uSide);
#endif // MAN_H_INCLUDED
