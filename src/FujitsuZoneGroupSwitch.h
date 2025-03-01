#pragma once
#include "FujiHeatPump.h"
#include "esphome.h"

namespace esphome {
namespace fujitsu {

class FujitsuZoneGroupSwitch : public switch_::Switch, public Component {
   public:
    // void setup() override;
    void loop() override;
    void write_state(bool state) override;
    FujitsuZoneGroupSwitch(FujiZoneGroup zoneGroup, FujiHeatPump* heatPump);

    private:
    FujiZoneGroup _zoneGroup;
    FujiHeatPump* _heatPump;
};

}  // namespace fujitsu
}  // namespace esphome
