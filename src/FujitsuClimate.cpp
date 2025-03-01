#include "FujitsuClimate.h"

#include "FujiHeatPump.h"

namespace esphome {
namespace fujitsu {

FujiHeatPump* _heatPump = new FujiHeatPump();
FujitsuZoneSwitch* zone1 = new FujitsuZoneSwitch(1, _heatPump);
FujitsuZoneSwitch* zone2 = new FujitsuZoneSwitch(2, _heatPump);
FujitsuZoneSwitch* zone3 = new FujitsuZoneSwitch(3, _heatPump);
FujitsuZoneSwitch* zone4 = new FujitsuZoneSwitch(4, _heatPump);
FujitsuZoneSwitch* zone5 = new FujitsuZoneSwitch(5, _heatPump);
FujitsuZoneSwitch* zone6 = new FujitsuZoneSwitch(6, _heatPump);
FujitsuZoneSwitch* zone7 = new FujitsuZoneSwitch(7, _heatPump);
FujitsuZoneSwitch* zone8 = new FujitsuZoneSwitch(8, _heatPump);
FujitsuZoneGroupSwitch* dayGroup = new FujitsuZoneGroupSwitch(FujiZoneGroup::DAY, _heatPump);
FujitsuZoneGroupSwitch* nightGroup = new FujitsuZoneGroupSwitch(FujiZoneGroup::NIGHT, _heatPump);
FujitsuZoneGroupSwitch* allGroup = new FujitsuZoneGroupSwitch(FujiZoneGroup::ALL, _heatPump);


void FujitsuClimate::setup() {
    ESP_LOGD("fuji", "Fuji initialized");
    _heatPump->connect(&Serial2, true);
}

optional<climate::ClimateMode> FujitsuClimate::fujiToEspMode(
    FujiMode fujiMode) {
    if (fujiMode == FujiMode::FAN) {
        return climate::ClimateMode::CLIMATE_MODE_FAN_ONLY;
    }
    if (fujiMode == FujiMode::DRY) {
        return climate::ClimateMode::CLIMATE_MODE_DRY;
    }
    if (fujiMode == FujiMode::COOL) {
        return climate::ClimateMode::CLIMATE_MODE_COOL;
    }
    if (fujiMode == FujiMode::HEAT) {
        return climate::ClimateMode::CLIMATE_MODE_HEAT;
    }
    if (fujiMode == FujiMode::AUTO) {
        return climate::ClimateMode::CLIMATE_MODE_AUTO;
    }
    return {};
}

optional<FujiMode> FujitsuClimate::espToFujiMode(climate::ClimateMode espMode) {
    if (espMode == climate::ClimateMode::CLIMATE_MODE_FAN_ONLY) {
        return FujiMode::FAN;
    }
    if (espMode == climate::ClimateMode::CLIMATE_MODE_DRY) {
        return FujiMode::DRY;
    }
    if (espMode == climate::ClimateMode::CLIMATE_MODE_COOL) {
        return FujiMode::COOL;
    }
    if (espMode == climate::ClimateMode::CLIMATE_MODE_HEAT) {
        return FujiMode::HEAT;
    }
    if (espMode == climate::ClimateMode::CLIMATE_MODE_AUTO) {
        return FujiMode::AUTO;
    }
    return {};
}

optional<climate::ClimateFanMode> FujitsuClimate::fujiToEspFanMode(
    FujiFanMode fujiFanMode) {
    if (fujiFanMode == FujiFanMode::FAN_AUTO) {
        return climate::ClimateFanMode::CLIMATE_FAN_AUTO;
    }

    if (fujiFanMode == FujiFanMode::FAN_HIGH) {
        return climate::ClimateFanMode::CLIMATE_FAN_HIGH;
    }

    if (fujiFanMode == FujiFanMode::FAN_MEDIUM) {
        return climate::ClimateFanMode::CLIMATE_FAN_MEDIUM;
    }

    if (fujiFanMode == FujiFanMode::FAN_LOW) {
        return climate::ClimateFanMode::CLIMATE_FAN_LOW;
    }

    return {};
}

optional<FujiFanMode> FujitsuClimate::espToFujiFanMode(
    climate::ClimateFanMode espFanMode) {
    if (espFanMode == climate::ClimateFanMode::CLIMATE_FAN_AUTO) {
        return FujiFanMode::FAN_AUTO;
    }

    if (espFanMode == climate::ClimateFanMode::CLIMATE_FAN_HIGH) {
        return FujiFanMode::FAN_HIGH;
    }

    if (espFanMode == climate::ClimateFanMode::CLIMATE_FAN_MEDIUM) {
        return FujiFanMode::FAN_MEDIUM;
    }

    if (espFanMode == climate::ClimateFanMode::CLIMATE_FAN_LOW) {
        return FujiFanMode::FAN_LOW;
    }

    return {};
}

void FujitsuClimate::updateState() {
    bool updated = false;

    if (_heatPump->getTemp() != this->target_temperature) {
        ESP_LOGD("fuji",
                "ctrl temp %d vs my temp %d", _heatPump->getTemp(), this->target_temperature);
        this->target_temperature = _heatPump->getTemp();
        updated = true;
    }

    auto newMode = fujiToEspMode((FujiMode)_heatPump->getMode());
    if (newMode.has_value() && _heatPump->getOnOff() && newMode.value() != this->mode) {
        ESP_LOGD("fuji",
                 "ctrl mode %d vs my mode %d", newMode.value(), this->mode);
        this->mode = newMode.value();
        updated = true;
    }

    auto newFanMode =
        fujiToEspFanMode((FujiFanMode)_heatPump->getFanMode());
    if (newFanMode.has_value() && newFanMode.value() != this->fan_mode) {
        ESP_LOGD(
            "fujitsu",
            "ctrl fan mode %d vs my fan mode %d", newFanMode.value(), this->fan_mode.value_or(-1));
        this->fan_mode = newFanMode.value();
        updated = true;
    }

    if (_heatPump->getEconomyMode() && this->preset != climate::ClimatePreset::CLIMATE_PRESET_ECO) {
        ESP_LOGD(
            "fujitsu",
            "ECO mode turned on by controller, adding preset change to call %d ", _heatPump->getEconomyMode());
        
        this->preset = climate::ClimatePreset::CLIMATE_PRESET_ECO;
        updated = true;
    }else if (!_heatPump->getEconomyMode() &&
        this->preset == climate::ClimatePreset::CLIMATE_PRESET_ECO) {
        ESP_LOGD(
            "fujitsu",
            "ECO mode turned off by controller, adding preset change to call, %d", _heatPump->getEconomyMode());
        
        this->preset = climate::ClimatePreset::CLIMATE_PRESET_NONE;
        updated = true;
    }

    if (!_heatPump->getOnOff() && this->mode != climate::ClimateMode::CLIMATE_MODE_OFF) {
        ESP_LOGD("fuji",
                 "Controller turned off AC, adding mode change to call");
        this->mode = climate::ClimateMode::CLIMATE_MODE_OFF;
        updated = true;
    }

    if (updated) {
        ESP_LOGD("fuji", "publishing state");
        this->publish_state();
    }
}

void FujitsuClimate::loop() {
    if (_heatPump->waitForFrame()) {
        delay(60);
        if (_heatPump->sendPendingFrame()) {
            delay(60);
            _heatPump->sendPendingZoneFrame();
        }
    }

    if (this->current_temperature != _heatPump->getControllerTemp()) {
        this->current_temperature = _heatPump->getControllerTemp();
        this->publish_state();
    }

    this->updateState();
}

void FujitsuClimate::control(const climate::ClimateCall &call) {
    bool updated = false;

    if (call.get_mode().has_value()) {
        climate::ClimateMode callMode = call.get_mode().value();
        ESP_LOGD("fuji", "Fuji setting mode %d", callMode);

        auto fujiMode = this->espToFujiMode(callMode);
        if (fujiMode.has_value()) {
            _heatPump->setMode(static_cast<byte>(fujiMode.value()));
            if (callMode != climate::ClimateMode::CLIMATE_MODE_OFF) {
                _heatPump->setOnOff(true);
            }
            updated = true;
        }

        if (callMode == climate::ClimateMode::CLIMATE_MODE_OFF) {
            _heatPump->setOnOff(false);
            updated = true;
        }
    }
    if (call.get_target_temperature().has_value()) {
        auto callTargetTemperatur = call.get_target_temperature().value();
        _heatPump->setTemp(callTargetTemperatur);
        updated = true;
        ESP_LOGD("fuji", "Fuji setting temperature %f", callTargetTemperatur);
    }

    if (call.get_preset().has_value()) {
        auto callPreset = call.get_preset().value();
        _heatPump->setEconomyMode(static_cast<byte>(callPreset == climate::ClimatePreset::CLIMATE_PRESET_ECO ? 1 : 0));
        updated = true;
        ESP_LOGD("fuji", "Fuji setting preset %d", callPreset);
    }

    if (call.get_fan_mode().has_value()) {
        auto callFanMode = call.get_fan_mode().value();
        auto fujiFanMode = this->espToFujiFanMode(callFanMode);
        if (fujiFanMode.has_value()) {
            _heatPump->setFanMode(static_cast<byte>(fujiFanMode.value()));
        }
        updated = true;
        ESP_LOGD("fuji", "Fuji setting fan mode %d", this->fan_mode);
    }

    if (updated) {
        if (_heatPump->waitForFrame()) {
            delay(60);
            ESP_LOGD("fuji", "sending pending frame after api update");
            _heatPump->sendPendingFrame();
        }
    }
}

climate::ClimateTraits FujitsuClimate::traits() {
    auto traits = climate::ClimateTraits();

    traits.set_supports_current_temperature(true);
    traits.set_supported_modes({
        climate::CLIMATE_MODE_AUTO,
        climate::CLIMATE_MODE_HEAT,
        climate::CLIMATE_MODE_FAN_ONLY,
        climate::CLIMATE_MODE_DRY,
        climate::CLIMATE_MODE_COOL,
        climate::CLIMATE_MODE_OFF,
    });

    traits.set_visual_temperature_step(1);
    traits.set_visual_min_temperature(16);
    traits.set_visual_max_temperature(30);

    traits.set_supported_fan_modes(
        {climate::CLIMATE_FAN_AUTO, climate::CLIMATE_FAN_LOW,
         climate::CLIMATE_FAN_MEDIUM, climate::CLIMATE_FAN_HIGH});
    traits.set_supported_presets({
        climate::CLIMATE_PRESET_ECO,
        climate::CLIMATE_PRESET_NONE,
    });

    return traits;
}
}  // namespace fujitsu
}  // namespace esphome