#pragma once
#include "FujiHeatPump.h"
#include "FujitsuZoneSwitch.h"
#include "FujitsuZoneGroupSwitch.h"
#include "esphome.h"

namespace esphome {
namespace fujitsu {

class FujitsuClimate : public climate::Climate, public Component {
   public:
    void setup() override;
    void loop() override;
    void control(const climate::ClimateCall &call) override;
    climate::ClimateTraits traits() override;

   protected:
    void updateState();
    optional<climate::ClimateMode> fujiToEspMode(FujiMode fujiMode);
    optional<FujiMode> espToFujiMode(climate::ClimateMode espMode);
    
    optional<climate::ClimateFanMode> fujiToEspFanMode(FujiFanMode fujiFanMode);
    optional<FujiFanMode> espToFujiFanMode(climate::ClimateFanMode espFanMode);
};
extern FujiHeatPump* _heatPump;
extern FujitsuZoneSwitch* zone1;
extern FujitsuZoneSwitch* zone2;
extern FujitsuZoneSwitch* zone3;
extern FujitsuZoneSwitch* zone4;
extern FujitsuZoneSwitch* zone5;
extern FujitsuZoneSwitch* zone6;
extern FujitsuZoneSwitch* zone7;
extern FujitsuZoneSwitch* zone8;
extern FujitsuZoneGroupSwitch* dayGroup;
extern FujitsuZoneGroupSwitch* nightGroup;
extern FujitsuZoneGroupSwitch* allGroup;

extern FujiHeatPump* _heatPump;


}  // namespace fujitsu
}  // namespace esphome
