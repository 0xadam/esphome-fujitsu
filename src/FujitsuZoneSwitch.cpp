#include "esphome.h"
#include "FujitsuZoneSwitch.h"

namespace esphome {
namespace fujitsu {

FujitsuZoneSwitch::FujitsuZoneSwitch(int zone, FujiHeatPump* heatPump) {
    // Zone's are 0 indexed by we are constructed with a 1 indexed zone
    this->_zone = zone - 1;
    this -> _heatPump = heatPump;
}

void FujitsuZoneSwitch::loop() {
    bool enabled = _heatPump->getZoneOnOff(_zone);

    // If the actual state of the zone differs from what the switch thinks it is, it's been changed
    // on the actual aircon so update the switch state
    if(this->state != enabled) {
        this->publish_state(enabled);
    }
}

void FujitsuZoneSwitch::write_state(bool state) {
    ESP_LOGI("zone", "Turning zone %d to %d", _zone, state);
    this->_heatPump->setZoneOnOff(_zone, state);
    this->_heatPump->setZoneGroup(FujiZoneGroup::NONE);
}

}  // namespace fujitsu
}  // namespace esphome
