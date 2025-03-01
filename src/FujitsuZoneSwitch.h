#pragma once
#include "FujiHeatPump.h"
#include "esphome.h"

namespace esphome {
namespace fujitsu {

class FujitsuZoneSwitch : public switch_::Switch, public Component {
   public:
    // void setup() override;
    void loop() override;
    void write_state(bool state) override;
    FujitsuZoneSwitch(int zone, FujiHeatPump* heatPump);

    private:
    FujiHeatPump* _heatPump;
    int _zone;
};

}  // namespace fujitsu
}  // namespace esphome
