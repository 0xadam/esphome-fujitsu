#pragma once

#include "esphome.h"
#include "HardwareSerial.h"

const byte kModeIndex = 3;
const byte kModeMask = 0b00001110;
const byte kModeOffset = 1;

const byte kFanIndex = 3;
const byte kFanMask = 0b01110000;
const byte kFanOffset = 4;

const byte kEnabledIndex = 3;
const byte kEnabledMask = 0b00000001;
const byte kEnabledOffset = 0;

const byte kErrorIndex = 3;
const byte kErrorMask = 0b10000000;
const byte kErrorOffset = 7;

const byte kEconomyIndex = 4;
const byte kEconomyMask = 0b10000000;
const byte kEconomyOffset = 7;

const byte kTemperatureIndex = 4;
const byte kTemperatureMask = 0b01111111;
const byte kTemperatureOffset = 0;

const byte kUpdateMagicIndex = 5;
const byte kUpdateMagicMask = 0b11110000;
const byte kUpdateMagicOffset = 4;

const byte kSwingIndex = 5;
const byte kSwingMask = 0b00000100;
const byte kSwingOffset = 2;

const byte kSwingStepIndex = 5;
const byte kSwingStepMask = 0b00000010;
const byte kSwingStepOffset = 1;

const byte kControllerPresentIndex = 6;
const byte kControllerPresentMask = 0b00000001;
const byte kControllerPresentOffset = 0;

const byte kControllerTempIndex = 6;
const byte kControllerTempMask = 0b01111110;
const byte kControllerTempOffset = 1;

// Zone message
const byte kZoneGroupIndex = 4;
const byte kZoneGroupMask = 0b00011111;
const byte kZoneGroupOffset = 0;

const byte kZoneWriteBitIndex = 4;
const byte kZoneWriteBitMask = 0b10000000;
const byte kZoneWriteBitOffset = 7;

const size_t kZoneCount = 8;

typedef struct FujiHeaders {
    byte messageSource = 0;
    byte messageDest = 0;
    byte messageType = 0;

    bool writeBit = false;
    bool loginBit = false;
    bool unknownBit = false;  // unsure what this bit indicates
} FujiHeader;

typedef struct FujiFrames : FujiHeader {
    byte onOff = 0;
    byte temperature = 16;
    byte acMode = 0;
    byte fanMode = 0;
    byte acError = 0;
    byte economyMode = 0;
    byte swingMode = 0;
    byte swingStep = 0;
    byte controllerPresent = 0;
    byte updateMagic = 0;  // unsure what this value indicates
    byte controllerTemp = 16;
} FujiFrame;

enum class FujiZoneGroup : byte {
    NONE = 0x0,
    DAY = 0x8,
    NIGHT = 0x10,
    ALL = 0x18,
};

typedef struct ZoneFrames : FujiHeader {
    bool zones[kZoneCount];
    FujiZoneGroup zoneGroup;
    // Unsure if this is right name but when get periodic updates that come from "UNIT", this bit is 0, and when changing from controller this
    // bit is 1
    bool zoneWriteBit;
    bool dayZones[kZoneCount];
    bool nightZones[kZoneCount];

} ZoneFrame;

class FujiHeatPump {
   private:
    HardwareSerial *_serial;
    byte readBuf[8];
    byte writeBuf[8];
    byte zoneWriteBuf[8];

    byte controllerAddress;
    bool controllerIsPrimary = true;
    bool seenSecondaryController = false;
    bool controllerLoggedIn = false;
    unsigned long lastFrameReceived;

    byte updateFields;
    byte zoneUpdateFields;
    bool zoneGroupUpdated;
    FujiFrame updateState;
    ZoneFrame zoneUpdateState;
    FujiFrame currentState;
    ZoneFrame currentZoneState;

    void decodeHeader(FujiHeader &fh);
    FujiFrame decodeFrame();
    ZoneFrame decodeZoneFrame();
    void encodeHeader(FujiHeader &fh, byte buf[8]);
    void encodeFrame(FujiFrame &ff);
    void encodeZoneFrame(ZoneFrame &ff);
    void printFrame(byte buf[8], FujiFrame &ff);

    bool initialZoneStateReceived = false;
    bool pendingFrame = false;
    bool pendingZoneFrame = false;

   public:
    uint32_t diag_rx = 0;
    uint32_t diag_partial = 0;
    uint32_t diag_zone = 0;
    uint32_t diag_primary = 0;
    uint32_t diag_addressed = 0;
    uint32_t diag_status = 0;
    uint32_t diag_login = 0;
    uint32_t diag_tx = 0;
    uint32_t diag_ztx = 0;
    uint32_t diag_shortwrite = 0;
    uint32_t diag_echo = 0;
    float diag_age() const { return diag_addressed ? (millis() - lastFrameReceived) / 1000.0f : -1.0f; }
    void connect(HardwareSerial *serial, bool secondary);
    void connect(HardwareSerial *serial, bool secondary, int rxPin, int txPin);

    bool waitForFrame();
    bool sendPendingFrame();
    bool sendPendingZoneFrame();
    bool isBound();
    bool updatePending();

    void setZoneGroup(FujiZoneGroup zoneGroup);
    void setZoneOnOff(int zone, bool o);
    void setOnOff(bool o);
    void setTemp(byte t);
    void setMode(byte m);
    void setFanMode(byte fm);
    void setEconomyMode(byte em);
    void setSwingMode(byte sm);
    void setSwingStep(byte ss);

    FujiZoneGroup getZoneGroup();
    bool getZoneOnOff(int zone);
    bool getOnOff();
    byte getTemp();
    byte getMode();
    byte getFanMode();
    byte getEconomyMode();
    byte getSwingMode();
    byte getSwingStep();
    byte getControllerTemp();

    FujiFrame *getCurrentState();
    FujiFrame *getUpdateState();
    byte getUpdateFields();

    bool debugPrint = false;
};

enum class FujiMode : byte {
    UNKNOWN = 0,
    FAN = 1,
    DRY = 2,
    COOL = 3,
    HEAT = 4,
    AUTO = 5,
};

enum class FujiMessageType : byte {
    STATUS = 0,
    ERROR = 1,
    LOGIN = 2,
    UNKNOWN = 3,
    ZONE = 5
};

enum class FujiAddress : byte {
    START = 0,
    UNIT = 1,
    PRIMARY = 32,
    SECONDARY = 33,
};

enum class FujiFanMode : byte {
    FAN_AUTO = 0,
    FAN_QUIET = 1,
    FAN_LOW = 2,
    FAN_MEDIUM = 3,
    FAN_HIGH = 4
};

const byte kOnOffUpdateMask = 0b10000000;
const byte kTempUpdateMask = 0b01000000;
const byte kModeUpdateMask = 0b00100000;
const byte kFanModeUpdateMask = 0b00010000;
const byte kEconomyModeUpdateMask = 0b00001000;
const byte kSwingModeUpdateMask = 0b00000100;
const byte kSwingStepUpdateMask = 0b00000010;
