#include "FujiHeatPump.h"

// The esphome ESP_LOGx macros expand to reference esp_log_printf_, but do so
// without using its namespace. https://github.com/esphome/issues/issues/3196
// The workaround is to pull that particular function into this namespace.
using esphome::esp_log_printf_;

FujiHeader FujiHeatPump::decodeHeader() {
    FujiHeader fh;

   fh.messageSource = readBuf[0];
   fh.messageDest = readBuf[1] & 0b01111111;
   fh.messageType = (readBuf[2] & 0b01110000) >> 4;

   fh.writeBit = (readBuf[2] & 0b00001000) != 0;
   fh.loginBit = (readBuf[1] & 0b00100000) != 0;
   fh.unknownBit = (readBuf[1] & 0b10000000) > 0;

    return fh;
}

void FujiHeatPump::encodeHeader(FujiHeader fh, byte buf[8]) {
   buf[0] = fh.messageSource;

   buf[1] &= 0b10000000;
   buf[1] |= fh.messageDest & 0b01111111;

   buf[2] &= 0b10001111;
   buf[2] |= fh.messageType << 4;

   if (fh.writeBit) {
    buf[2] |= 0b00001000;
   } else {
    buf[2] &= 0b11110111;
   }

   buf[1] &= 0b01111111;
   if (fh.unknownBit) {
    buf[1] |= 0b10000000;
   }

   if (fh.loginBit) {
    buf[1] |= 0b00100000;
   } else {
    buf[1] &= 0b11011111;
   }
}

FujiFrame FujiHeatPump::decodeFrame() {
    FujiFrame ff;	

    ff.acError = (readBuf[kErrorIndex] & kErrorMask) >> kErrorOffset;
    ff.temperature =
        (readBuf[kTemperatureIndex] & kTemperatureMask) >> kTemperatureOffset;
    ff.acMode = (readBuf[kModeIndex] & kModeMask) >> kModeOffset;
    ff.fanMode = (readBuf[kFanIndex] & kFanMask) >> kFanOffset;
    ff.economyMode = (readBuf[kEconomyIndex] & kEconomyMask) >> kEconomyOffset;
    ff.swingMode = (readBuf[kSwingIndex] & kSwingMask) >> kSwingOffset;
    ff.swingStep =
        (readBuf[kSwingStepIndex] & kSwingStepMask) >> kSwingStepOffset;
    ff.controllerPresent =
        (readBuf[kControllerPresentIndex] & kControllerPresentMask) >>
        kControllerPresentOffset;
    ff.updateMagic =
        (readBuf[kUpdateMagicIndex] & kUpdateMagicMask) >> kUpdateMagicOffset;
    ff.onOff = (readBuf[kEnabledIndex] & kEnabledMask) >> kEnabledOffset;
    ff.controllerTemp = (readBuf[kControllerTempIndex] & kControllerTempMask) >> kControllerTempOffset; // there is one leading bit here that is unknown - probably a sign bit for negative temps?

    return ff;
}

ZoneFrame FujiHeatPump::decodeZoneFrame() {
    ESP_LOGI("zone_decoding","%X %X %X %X %X %X %X %X  ", readBuf[0], readBuf[1], readBuf[2], readBuf[3],
        readBuf[4], readBuf[5], readBuf[6], readBuf[7]);
    ZoneFrame zf;

    // Decode enabled zones
    size_t n = sizeof(zf.zones)/sizeof(zf.zones[0]);
    for (int i = 0; i < n; i++) {
        zf.zones[i] = (readBuf[3] >> i) & 0b00000001;
    }

    zf.writeBit = (readBuf[kZoneWriteBitIndex] & kZoneWriteBitMask) >> kZoneWriteBitOffset;

    zf.zoneGroup = static_cast<FujiZoneGroup>((readBuf[kZoneGroupIndex] & kZoneGroupMask) >> kZoneGroupOffset);
    ESP_LOGI("zone_decoding", "Zone group is %X", zf.zoneGroup);

    // 1st 4 zones are in 5th byte
    // TODO make this n a constant and put everwhere where we do sizeof array stuff above or use size_t
    
    // size_t n = 8
    for (int i = 0; i < n; i++) {
        bool zoneEnabled = (readBuf[5] >> i) & 0b00000001;
        bool dayZone = (i % 2 == 0);
        int index = i/2;
        if (dayZone) {
            zf.dayZones[index] = zoneEnabled;
        } else {
            zf.nightZones[index] = zoneEnabled;
        }
    }

    // 2nd 4 zones are in 6th byte
    for (int i = 0; i < n; i++) {
        bool zoneEnabled = (readBuf[6] >> i) & 0b00000001;
        bool dayZone = ((i+8) % 2 == 0);
        int index = (i+8)/2;
        if (dayZone) {
            zf.dayZones[index] = zoneEnabled;
        } else {
            zf.nightZones[index] = zoneEnabled;
        }
    }

    return zf;
}

void FujiHeatPump::encodeZoneFrame(FujiHeader fh, ZoneFrame zf) {
    memset(zoneWriteBuf, 0, 8);

    encodeHeader(fh, zoneWriteBuf);

    // Encode enabled zones
    size_t n = sizeof(zf.zones)/sizeof(zf.zones[0]);
    for(int i = 0; i < n; i++) {
        zoneWriteBuf[3] |= zf.zones[i] << i;
    }

    // Encode whether or not we are writing
    zoneWriteBuf[kZoneWriteBitIndex] |= zf.writeBit << kZoneWriteBitOffset;

    // Encode selected zone group
    zoneWriteBuf[kZoneGroupIndex] |= static_cast<byte>(zf.zoneGroup) << kZoneGroupOffset;

    ESP_LOGI("zone_encoding", "Zone group/writeBit is %X", zoneWriteBuf[4]);

    // size_t n = 8;
    
    // Encode 1st 4 zones group configuration
    for(int i = 0; i < n; i++) {
        bool dayZone = (i % 2 == 0);
        int index = i/2;
        if(dayZone) {
            zoneWriteBuf[5] |= zf.dayZones[index] << i;
        } else {
            zoneWriteBuf[5] |= zf.nightZones[index] << i;
        }
    }

    // Encode 2nd 4 zones group configuration
    for(int i = 0; i < n; i++) {
        bool dayZone = ((i+8) % 2 == 0);
        int index = (i+8)/2;
        if(dayZone) {
            zoneWriteBuf[6] |= zf.dayZones[index] << i;
        } else {
            zoneWriteBuf[6] |= zf.nightZones[index] << i;
        }
    }

    // Unknown - seems fixed? Have seen 0x41 at https://github.com/unreality/FujiHeatPump/issues/14#issue-1966859227 so change values if needed
    zoneWriteBuf[7] = 0x40;

    if (debugPrint) {
        ESP_LOGI("zone_encoding","%X %X %X %X %X %X %X %X  ", zoneWriteBuf[0], zoneWriteBuf[1], zoneWriteBuf[2], zoneWriteBuf[3],
            zoneWriteBuf[4], zoneWriteBuf[5], zoneWriteBuf[6], zoneWriteBuf[7]);
        ESP_LOGI("zone_encoding",
            " mSrc: %d mDst: %d mType: %d write: %d login: %d unknown: %d zone 1: "
            "%d zone 2: %d, zone 3: %d zone 4:%d zone 5:%d zone 6:%d zone 7:%d zone 8:%d \n",
            fh.messageSource, fh.messageDest, fh.messageType, fh.writeBit,
            fh.loginBit, fh.unknownBit, zf.zones[0], zf.zones[1], zf.zones[2],
            zf.zones[3], zf.zones[4], zf.zones[5], zf.zones[6], zf.zones[7]);
    }
}

void FujiHeatPump::encodeFrame(FujiHeader fh, FujiFrame ff) {
    memset(writeBuf, 0, 8);

    encodeHeader(fh, writeBuf);

    writeBuf[kModeIndex] =
        (writeBuf[kModeIndex] & ~kModeMask) | (ff.acMode << kModeOffset);
    writeBuf[kModeIndex] = (writeBuf[kEnabledIndex] & ~kEnabledMask) |
                           (ff.onOff << kEnabledOffset);
    writeBuf[kFanIndex] =
        (writeBuf[kFanIndex] & ~kFanMask) | (ff.fanMode << kFanOffset);
    writeBuf[kErrorIndex] =
        (writeBuf[kErrorIndex] & ~kErrorMask) | (ff.acError << kErrorOffset);
    writeBuf[kEconomyIndex] = (writeBuf[kEconomyIndex] & ~kEconomyMask) |
                              (ff.economyMode << kEconomyOffset);
    writeBuf[kTemperatureIndex] =
        (writeBuf[kTemperatureIndex] & ~kTemperatureMask) |
        (ff.temperature << kTemperatureOffset);
    writeBuf[kSwingIndex] =
        (writeBuf[kSwingIndex] & ~kSwingMask) | (ff.swingMode << kSwingOffset);
    writeBuf[kSwingStepIndex] = (writeBuf[kSwingStepIndex] & ~kSwingStepMask) |
                                (ff.swingStep << kSwingStepOffset);
    writeBuf[kControllerPresentIndex] =
        (writeBuf[kControllerPresentIndex] & ~kControllerPresentMask) |
        (ff.controllerPresent << kControllerPresentOffset);
    writeBuf[kUpdateMagicIndex] =
        (writeBuf[kUpdateMagicIndex] & ~kUpdateMagicMask) |
        (ff.updateMagic << kUpdateMagicOffset);
    writeBuf[kControllerTempIndex] =
        (writeBuf[kControllerTempIndex] & ~kControllerTempMask) |
        (ff.controllerTemp << kControllerTempOffset);
}

void FujiHeatPump::connect(HardwareSerial *serial, bool secondary)
{
    return this->connect(serial, secondary, -1, -1);
}

void FujiHeatPump::connect(HardwareSerial *serial, bool secondary,
                           int rxPin = -1, int txPin = -1)
{
    _serial = serial;
    if (rxPin != -1 && txPin != -1)
    {
#ifdef ESP32
        _serial->begin(500, SERIAL_8E1, rxPin, txPin);
#else
        Serial.print("Setting RX/TX pin unsupported, using defaults.\n");
        _serial->begin(500, SERIAL_8E1);
#endif
    }
    else
    {
        _serial->begin(500, SERIAL_8E1);
    }
    _serial->setTimeout(200);

    if (secondary)
    {
        controllerIsPrimary = false;
        controllerAddress = static_cast<byte>(FujiAddress::SECONDARY);
    }
    else
    {
        controllerIsPrimary = true;
        controllerAddress = static_cast<byte>(FujiAddress::PRIMARY);
    }

    lastFrameReceived = 0;
}

void FujiHeatPump::printFrame(byte buf[8], FujiHeader fh, FujiFrame ff)
{
    ESP_LOGD("fuji", "%X %X %X %X %X %X %X %X  ", buf[0], buf[1], buf[2],
             buf[3], buf[4], buf[5], buf[6], buf[7]);
    ESP_LOGD(
        "fuji",
        " mSrc: %d mDst: %d mType: %d write: %d login: %d unknown: %d onOff: "
        "%d temp: %d, mode: %d cP:%d uM:%d cTemp:%d acError:%d \n",
        fh.messageSource, fh.messageDest, fh.messageType, fh.writeBit,
        fh.loginBit, fh.unknownBit, ff.onOff, ff.temperature, ff.acMode,
        ff.controllerPresent, ff.updateMagic, ff.controllerTemp, ff.acError);
}

bool FujiHeatPump::sendPendingFrame() {
    if (debugPrint) {
        ESP_LOGI("frames", "Sending pending frame");
    }
    if (pendingFrame && (millis() - lastFrameReceived) > 50) 
    {
        _serial->write(writeBuf, 8);
        _serial->flush();
        pendingFrame = false;
        updateFields = 0;

        _serial->readBytes(
            writeBuf,
            8);  // read back our own frame so we dont process it again
        return true;
    }
    return false;
}

bool FujiHeatPump::sendPendingZoneFrame() {
    if (initialZoneStateReceived && pendingZoneFrame) {
        ESP_LOGI("frames", "Sending pending zone frame");
        if (debugPrint) {
            ESP_LOGD("zone_frame","%X %X %X %X %X %X %X %X  ", zoneWriteBuf[0] ^ 0xFF, zoneWriteBuf[1] ^ 0xFF, zoneWriteBuf[2] ^ 0xFF, zoneWriteBuf[3] ^ 0xFF,
                zoneWriteBuf[4] ^ 0xFF, zoneWriteBuf[5] ^ 0xFF, zoneWriteBuf[6] ^ 0xFF, zoneWriteBuf[7] ^ 0xFF);
        }
        _serial->write(zoneWriteBuf, 8);
        _serial->flush();
        pendingZoneFrame = false;
        zoneUpdateFields = 0;
        zoneGroupUpdated = false;

        _serial->readBytes(
            zoneWriteBuf,
            8);  // read back our own frame so we dont process it again
        return true;
    }
    return false;
}

bool FujiHeatPump::waitForFrame() 
{
    FujiHeader fh;
    FujiFrame ff;
    FujiHeader zone_fh;

    if (_serial->available())
    {
        memset(readBuf, 0, 8);
        int bytesRead = _serial->readBytes(readBuf, 8);

        if (bytesRead < 8)
        {
            // skip incomplete frame
            return false;
        }

        if (debugPrint) {
            ESP_LOGI("frames", "Frame Read");
        }

        for (int i = 0; i < 8; i++) 
        {
            readBuf[i] ^= 0xFF;
        }

        fh = decodeHeader();
        zone_fh = decodeHeader();

        if (fh.messageType == static_cast<byte>(FujiMessageType::ZONE)) {
            // TODO what if we are primary - do we send on init a message to secondary about our zone state?
            ESP_LOGI("frames", "Zone Update");
            ZoneFrame zf = decodeZoneFrame();
            size_t n = sizeof(zf.zones)/sizeof(zf.zones[0]);

            if (debugPrint) {
                for (int i = 0; i < n; i++) {
                    ESP_LOGD("zone_frames", "Zone %d: %d", i+1, zf.zones[i]);
                }
            }

            memcpy(&currentZoneState, &zf, sizeof(ZoneFrame));
            initialZoneStateReceived = true;
        } else {
            ff = decodeFrame();

            if (debugPrint) {
                Serial.printf("<-- ");
                printFrame(readBuf, fh, ff);
            }

            if (fh.messageDest == controllerAddress) {
                lastFrameReceived = millis();

                if (fh.messageType == static_cast<byte>(FujiMessageType::STATUS)) {
                    if (ff.controllerPresent == 1) {
                        // we have logged into the indoor unit
                        // this is what most frames are
                        fh.messageSource = controllerAddress;

                        if (seenSecondaryController) {
                            fh.messageDest =
                                static_cast<byte>(FujiAddress::SECONDARY);
                            fh.loginBit = true;
                            ff.controllerPresent = 0;
                        } else {
                            fh.messageDest = static_cast<byte>(FujiAddress::UNIT);
                            fh.loginBit = false;
                            ff.controllerPresent = 1;
                        }

                        ff.updateMagic = 0;
                        fh.unknownBit = true;
                        fh.writeBit = 0;
                        fh.messageType = static_cast<byte>(FujiMessageType::STATUS);
                    } else {
                        if (controllerIsPrimary) {
                            // if this is the first message we have received,
                            // announce ourselves to the indoor unit
                            fh.messageSource = controllerAddress;
                            fh.messageDest = static_cast<byte>(FujiAddress::UNIT);
                            fh.loginBit = false;
                            ff.controllerPresent = 0;
                            ff.updateMagic = 0;
                            fh.unknownBit = true;
                            fh.writeBit = 0;
                            fh.messageType =
                                static_cast<byte>(FujiMessageType::LOGIN);

                            ff.onOff = 0;
                            ff.temperature = 0;
                            ff.acMode = 0;
                            ff.fanMode = 0;
                            ff.swingMode = 0;
                            ff.swingStep = 0;
                            ff.acError = 0;
                        } else {
                            // secondary controller never seems to get any other
                            // message types, only status with controllerPresent ==
                            // 0 the secondary controller seems to send the same
                            // flags no matter which message type

                            fh.messageSource = controllerAddress;
                            fh.messageDest = static_cast<byte>(FujiAddress::UNIT);
                            fh.loginBit = false;
                            ff.controllerPresent = 1;
                            ff.updateMagic = 2;
                            fh.unknownBit = true;
                            fh.writeBit = 0;
                        }
                    }

                    // if we have any updates, set the flags
                    if (updateFields) {
                        fh.writeBit = 1;
                    }

                    if (updateFields & kOnOffUpdateMask) {
                        ff.onOff = updateState.onOff;
                    }

                    if (updateFields & kTempUpdateMask) {
                        ff.temperature = updateState.temperature;
                    }

                    if (updateFields & kModeUpdateMask) {
                        ff.acMode = updateState.acMode;
                    }

                    if (updateFields & kFanModeUpdateMask) {
                        ff.fanMode = updateState.fanMode;
                    }

                    if (updateFields & kSwingModeUpdateMask) {
                        ff.swingMode = updateState.swingMode;
                    }

                    if (updateFields & kSwingStepUpdateMask) {
                        ff.swingStep = updateState.swingStep;
                    }

                    if(updateFields & kEconomyModeUpdateMask) {
                        ff.economyMode = updateState.economyMode;
                    }

                    memcpy(&currentState, &ff, sizeof(FujiFrame));
                } else if (fh.messageType ==
                            static_cast<byte>(FujiMessageType::LOGIN)) {
                    ESP_LOGI("frames", "Login");
                    printFrame(readBuf, fh, ff);
                    // received a login frame OK frame
                    // the primary will send packet to a secondary controller to see
                    // if it exists
                    fh.messageSource = controllerAddress;
                    fh.messageDest = static_cast<byte>(FujiAddress::SECONDARY);
                    fh.loginBit = true;
                    ff.controllerPresent = 1;
                    ff.updateMagic = 0;
                    fh.unknownBit = true;
                    fh.writeBit = 0;

                    ff.onOff = currentState.onOff;
                    ff.temperature = currentState.temperature;
                    ff.acMode = currentState.acMode;
                    ff.fanMode = currentState.fanMode;
                    ff.swingMode = currentState.swingMode;
                    ff.swingStep = currentState.swingStep;
                    ff.acError = currentState.acError;
                } else if (fh.messageType ==
                            static_cast<byte>(FujiMessageType::ERROR)) {
                    ESP_LOGI("frames", "AC ERROR RECV: ");
                    printFrame(readBuf, fh, ff);
                    // handle errors here
                    return false;
                } else {
                    ESP_LOGI("frames", "Unknown Frame: ");
                    printFrame(readBuf, fh, ff);
                }

                encodeFrame(fh, ff);

                if (debugPrint) {
                    Serial.printf("--> ");
                    printFrame(writeBuf, fh, ff);
                }

                for (int i = 0; i < 8; i++) {
                    writeBuf[i] ^= 0xFF;
                }

                pendingFrame = true;

                // Handle pending zone updates for zones with changed state of a zone group being changed
                if (zoneUpdateFields || zoneGroupUpdated) {
                    // TODO replace other memcpys with this if it works?
                    ZoneFrame zf = currentZoneState;

                    zf.writeBit = true;

                    if (zoneGroupUpdated) {
                        zf.zoneGroup = zoneUpdateState.zoneGroup;
                    } else {
                        zf.zoneGroup = currentZoneState.zoneGroup;
                    }
        
                    // Populate zones in zone frame
                    size_t n = sizeof(zf.zones)/sizeof(zf.zones[0]);
                    switch (zf.zoneGroup) {
                        case FujiZoneGroup::NONE:
                            ESP_LOGI("zones", "Single Zone encoding");
                            for (int i = 0; i < n; i++)
                            {
                                bool zoneRequiresUpdate = zoneUpdateFields & (1 << i);
                                if (zoneRequiresUpdate) {
                                    ESP_LOGI("zone", "Updating zone %d to %d", i + 1, zoneUpdateState.zones[i]);
                                    zf.zones[i] = zoneUpdateState.zones[i];
                                } else {
                                    zf.zones[i] = currentZoneState.zones[i];
                                }
                            }                        
                            break;
                        case FujiZoneGroup::DAY:
                            ESP_LOGI("zones", "Day Zone encoding");
                            memcpy(zf.zones, zf.dayZones, n);
                            break;
                        case FujiZoneGroup::NIGHT:
                            ESP_LOGI("zones", "Night Zone encoding");
                            memcpy(zf.zones, zf.nightZones, n);
                            break;
                        case FujiZoneGroup::ALL:
                            ESP_LOGI("zones", "All Zone encoding");
                            for (int i = 0; i < n; i++)
                            {
                                zf.zones[i] = true;
                            }    
                            break;
                        default:
                            ESP_LOGE("zones", "Got unknown zone group %d", zf.zoneGroup);
                            break;
                    }  
                    
                    // Generate header
                    // TODO only handling case of being secondary controller here
                    zone_fh.messageSource = controllerAddress;
                    zone_fh.messageDest = static_cast<byte>(FujiAddress::UNIT);
                    zone_fh.messageType = static_cast<byte>(FujiMessageType::ZONE);
                    zone_fh.loginBit = false;
                    zone_fh.unknownBit = true;
                    zone_fh.writeBit = 1;
                    zf.header = zone_fh;
                    encodeZoneFrame(zone_fh, zf);
                    for (int i = 0; i < 8; i++) {
                        zoneWriteBuf[i] ^= 0xFF;
                    }
        
                    pendingZoneFrame = true;       
                }
            } else if (fh.messageDest ==
                        static_cast<byte>(FujiAddress::SECONDARY)) {
                        // TODO only do this if not a zone message
                seenSecondaryController = true;
                currentState.controllerTemp =
                    ff.controllerTemp;  // we dont have a temp sensor, use the temp
                                        // reading from the secondary controller
            }

        return true;
        }
    }

    return false;
}

bool FujiHeatPump::isBound()
{
    if (millis() - lastFrameReceived < 1000)
    {
        return true;
    }
    return false;
}

bool FujiHeatPump::updatePending()
{
    if (updateFields)
    {
        return true;
    }
    return false;
}

// TODO bounds checking on  - 1 indexed
void FujiHeatPump::setZoneOnOff(int zone, bool o) {
    ESP_LOGI("zone", "Requesting zone %d to %d", zone, o);
    zoneUpdateFields |= 1 << (zone -1);
    zoneUpdateState.zones[zone - 1] = o ? 1 : 0;
}
void FujiHeatPump::setZoneGroup(FujiZoneGroup zoneGroup) {
    zoneGroupUpdated = true;
    zoneUpdateState.zoneGroup = zoneGroup;
 }

void FujiHeatPump::setOnOff(bool o) 
{
    updateFields |= kOnOffUpdateMask;
    updateState.onOff = o ? 1 : 0;
}
void FujiHeatPump::setTemp(byte t)
{
    updateFields |= kTempUpdateMask;
    updateState.temperature = t;
}
void FujiHeatPump::setMode(byte m)
{
    updateFields |= kModeUpdateMask;
    updateState.acMode = m;
}
void FujiHeatPump::setFanMode(byte fm)
{
    updateFields |= kFanModeUpdateMask;
    updateState.fanMode = fm;
}
void FujiHeatPump::setEconomyMode(byte em)
{
    updateFields |= kEconomyModeUpdateMask;
    updateState.economyMode = em;
}
void FujiHeatPump::setSwingMode(byte sm)
{
    updateFields |= kSwingModeUpdateMask;
    updateState.swingMode = sm;
}
void FujiHeatPump::setSwingStep(byte ss)
{
    updateFields |= kSwingStepUpdateMask;
    updateState.swingStep = ss;
}

bool FujiHeatPump::getZoneOnOff(int zone) { return currentZoneState.zones[zone - 1]; }
FujiZoneGroup FujiHeatPump::getZoneGroup() {return currentZoneState.zoneGroup; }

bool FujiHeatPump::getOnOff() { return currentState.onOff == 1 ? true : false; }
byte FujiHeatPump::getTemp() { return currentState.temperature; }
byte FujiHeatPump::getMode() { return currentState.acMode; }
byte FujiHeatPump::getFanMode() { return currentState.fanMode; }
byte FujiHeatPump::getEconomyMode() { return currentState.economyMode; }
byte FujiHeatPump::getSwingMode() { return currentState.swingMode; }
byte FujiHeatPump::getSwingStep() { return currentState.swingStep; }
byte FujiHeatPump::getControllerTemp() { return currentState.controllerTemp; }

FujiFrame *FujiHeatPump::getCurrentState() { return &currentState; }

FujiFrame *FujiHeatPump::getUpdateState() { return &updateState; }

byte FujiHeatPump::getUpdateFields() { return updateFields; }
