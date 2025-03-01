#include "esphome.h"
#include "FujitsuZoneGroupSwitch.h"

namespace esphome {
namespace fujitsu {

FujitsuZoneGroupSwitch::FujitsuZoneGroupSwitch(FujiZoneGroup zoneGroup, FujiHeatPump* heatPump) {
        this->_zoneGroup = zoneGroup;
        this -> _heatPump = heatPump;
    }

void FujitsuZoneGroupSwitch::loop() {
    bool enabled = _heatPump->getZoneGroup() == _zoneGroup;

    // If the actual state of the zone differs from what the switch thinks it is, it's been changed
    // on the actual aircon so update the switch state
    if(this->state != enabled) {
        this->publish_state(enabled);
    }
}

void FujitsuZoneGroupSwitch::write_state(bool state) {
    ESP_LOGI("zone", "Turning zone group %d to %d", _zoneGroup, state);
    this->_heatPump->setZoneGroup(state? _zoneGroup : FujiZoneGroup::NONE);
}

}  // namespace fujitsu
}  // namespace esphome
