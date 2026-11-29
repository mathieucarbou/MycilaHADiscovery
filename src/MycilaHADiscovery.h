// SPDX-License-Identifier: MIT
/*
 * Copyright (C) Mathieu Carbou
 */
#pragma once

#include <ArduinoJson.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define MYCILA_HA_VERSION          "9.0.1"
#define MYCILA_HA_VERSION_MAJOR    9
#define MYCILA_HA_VERSION_MINOR    0
#define MYCILA_HA_VERSION_REVISION 1

#ifndef MYCILA_HA_DISCOVERY_TOPIC
  #define MYCILA_HA_DISCOVERY_TOPIC "homeassistant"
#endif

namespace Mycila {
  namespace HA {
    enum class Category { NONE,
                          CONFIG,
                          DIAGNOSTIC };

    enum class StateClass { NONE,
                            GAUGE,
                            COUNTER,
                            TOTAL };

    enum class NumberMode { AUTO,
                            BOX,
                            SLIDER };

    typedef struct {
        std::string id;
        std::string name;
        std::string version;
        std::string model;
        std::string manufacturer;
        std::string url;
    } Device;

    class Component {
      public:
        Component(const char* type, std::string id, std::string name, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE) : type(type), id(std::move(id)), name(std::move(name)), deviceClass(deviceClass), icon(icon), category(category) {}
        virtual ~Component() = default;

        // Identity-only constructor for unpublish(): only the id is needed to remove an entity.
        Component(const char* type, std::string id) : type(type), id(std::move(id)) {}

        virtual void toJson(const JsonObject& root) {
          root["name"] = name.empty() ? nullptr : name.c_str();
          if (!defaultEntityId.empty())
            root["def_ent_id"] = defaultEntityId;
          if (enabledByDefault.has_value())
            root["en"] = enabledByDefault.value();
          if (deviceClass)
            root["dev_cla"] = deviceClass;
          if (icon)
            root["ic"] = icon;
          if (category == Category::CONFIG)
            root["ent_cat"] = "config";
          if (category == Category::DIAGNOSTIC)
            root["ent_cat"] = "diagnostic";
        }

      public:
        const char* type;
        std::string id;
        std::string name;
        const char* deviceClass;
        const char* icon;
        Category category;
        std::string configTopic; // Full discovery topic override, including /config. unpublish() must reuse the same override to clear the retained config.
        std::string uniqueId;
        std::string defaultEntityId;
        // Unset values preserve the discovery and Home Assistant defaults.
        std::optional<bool> enabledByDefault;
        bool useDeviceAvailability = true;
        std::string availabilityTopic;
        const char* availabilityTemplate = nullptr;
        const char* payloadAvailable = nullptr;
        const char* payloadNotAvailable = nullptr;
    };

    // https://www.home-assistant.io/integrations/button.mqtt/
    class Button : public Component {
      public:
        explicit Button(std::string id) : Component("button", std::move(id)) {}
        Button(std::string id, std::string name) : Button(std::move(id), std::move(name), {}) {}
        Button(std::string id, std::string name, std::string commandTopic, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE) : Component("button", std::move(id), std::move(name), deviceClass, icon, category) { this->commandTopic = std::move(commandTopic); }
        virtual ~Button() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (payloadPress)
            root["pl_prs"] = payloadPress;
        }

        std::string commandTopic;
        const char* payloadPress = nullptr;
    };

    // https://www.home-assistant.io/integrations/switch.mqtt/ (switch)
    class Switch : public Component {
      public:
        explicit Switch(std::string id) : Component("switch", std::move(id)) {}
        Switch(std::string id, std::string name) : Switch(std::move(id), std::move(name), {}, {}, nullptr, nullptr) {}
        Switch(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* payloadOn, const char* payloadOff, const char* icon = nullptr, const Category category = Category::NONE) : Component("switch", std::move(id), std::move(name), "switch", icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
          this->payloadOn = payloadOn;
          this->payloadOff = payloadOff;
        }
        virtual ~Switch() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* payloadOn = nullptr;
        const char* payloadOff = nullptr;
    };

    // https://www.home-assistant.io/integrations/switch.mqtt/ (outlet)
    class Outlet : public Component {
      public:
        explicit Outlet(std::string id) : Component("switch", std::move(id)) {}
        Outlet(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* payloadOn, const char* payloadOff, const char* icon = nullptr, const Category category = Category::NONE) : Component("switch", std::move(id), std::move(name), "outlet", icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
          this->payloadOn = payloadOn;
          this->payloadOff = payloadOff;
        }
        virtual ~Outlet() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* payloadOn = nullptr;
        const char* payloadOff = nullptr;
    };

    // https://www.home-assistant.io/integrations/select.mqtt/
    class Select : public Component {
      public:
        explicit Select(std::string id) : Component("select", std::move(id)) {}
        Select(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* icon = nullptr, const Category category = Category::NONE, std::vector<const char*> options = {}) : Component("select", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
          this->options = std::move(options);
        }
        virtual ~Select() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          JsonArray opts = root["options"].to<JsonArray>();
          for (auto& opt : options)
            opts.add(opt);
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        std::vector<const char*> options;
    };

    // https://www.home-assistant.io/integrations/text.mqtt/
    class Text : public Component {
      public:
        explicit Text(std::string id) : Component("text", std::move(id)) {}
        Text(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* pattern = nullptr, const char* icon = nullptr, const Category category = Category::NONE) : Component("text", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
          this->pattern = pattern;
        }
        virtual ~Text() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (pattern)
            root["ptrn"] = pattern;
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* pattern = nullptr;
    };

    // https://www.home-assistant.io/integrations/number.mqtt/
    class Number : public Component {
      public:
        explicit Number(std::string id) : Component("number", std::move(id)) {}
        Number(std::string id, std::string name) : Number(std::move(id), std::move(name), {}, {}) {}
        Number(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const NumberMode mode = NumberMode::AUTO, const std::optional<float> min = std::nullopt, const std::optional<float> max = std::nullopt, const float step = 1, const char* icon = nullptr, const Category category = Category::NONE) : Component("number", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
          this->mode = mode;
          this->min = min;
          this->max = max;
          this->step = step;
        }
        virtual ~Number() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (unit)
            root["unit_of_meas"] = unit;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          root["mode"] = mode == NumberMode::BOX ? "box" : (mode == NumberMode::SLIDER ? "slider" : "auto");
          if (min.has_value())
            root["min"] = min.value();
          if (max.has_value())
            root["max"] = max.value();
          root["step"] = step;
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* unit = nullptr;
        const char* valueTemplate = nullptr;
        NumberMode mode = NumberMode::AUTO; // always emitted; NumberMode::AUTO is the Home Assistant default
        std::optional<float> min; // unset preserves the Home Assistant default (0)
        std::optional<float> max; // unset preserves the Home Assistant default (100)
        float step = 1; // always emitted; 1 is the Home Assistant default
    };

    // https://www.home-assistant.io/integrations/climate.mqtt/
    class Climate : public Component {
      public:
        explicit Climate(std::string id) : Component("climate", std::move(id)) {}
        Climate(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("climate", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~Climate() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (!powerCommandTopic.empty())
            root["pow_cmd_t"] = powerCommandTopic;
          if (powerCommandTemplate)
            root["pow_cmd_tpl"] = powerCommandTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (!currentTemperatureTopic.empty())
            root["curr_temp_t"] = currentTemperatureTopic;
          if (currentTemperatureTemplate)
            root["curr_temp_tpl"] = currentTemperatureTemplate;
          if (!temperatureCommandTopic.empty())
            root["temp_cmd_t"] = temperatureCommandTopic;
          if (temperatureCommandTemplate)
            root["temp_cmd_tpl"] = temperatureCommandTemplate;
          if (!temperatureStateTopic.empty())
            root["temp_stat_t"] = temperatureStateTopic;
          if (temperatureStateTemplate)
            root["temp_stat_tpl"] = temperatureStateTemplate;
          if (!modeCommandTopic.empty())
            root["mode_cmd_t"] = modeCommandTopic;
          if (modeCommandTemplate)
            root["mode_cmd_tpl"] = modeCommandTemplate;
          if (!modeStateTopic.empty())
            root["mode_stat_t"] = modeStateTopic;
          if (modeStateTemplate)
            root["mode_stat_tpl"] = modeStateTemplate;
          if (!modes.empty()) {
            JsonArray opts = root["modes"].to<JsonArray>();
            for (auto& opt : modes)
              opts.add(opt);
          }
          if (!actionTopic.empty())
            root["act_t"] = actionTopic;
          if (actionTemplate)
            root["act_tpl"] = actionTemplate;
          if (!presetModeCommandTopic.empty())
            root["pr_mode_cmd_t"] = presetModeCommandTopic;
          if (presetModeCommandTemplate)
            root["pr_mode_cmd_tpl"] = presetModeCommandTemplate;
          if (!presetModeStateTopic.empty())
            root["pr_mode_stat_t"] = presetModeStateTopic;
          if (presetModeValueTemplate)
            root["pr_mode_val_tpl"] = presetModeValueTemplate;
          if (!presetModes.empty()) {
            JsonArray opts = root["pr_modes"].to<JsonArray>();
            for (auto& opt : presetModes)
              opts.add(opt);
          }
          if (temperatureUnit)
            root["temp_unit"] = temperatureUnit;
          if (minTemp.has_value())
            root["min_temp"] = minTemp.value();
          if (maxTemp.has_value())
            root["max_temp"] = maxTemp.value();
          if (tempStep.has_value())
            root["temp_step"] = tempStep.value();
        }

        const char* valueTemplate = nullptr;
        std::string powerCommandTopic; // enables climate.turn_on / climate.turn_off
        const char* powerCommandTemplate = nullptr;
        const char* payloadOn = nullptr; // payloads for powerCommandTopic, used instead of the ON/OFF defaults
        const char* payloadOff = nullptr;
        std::string currentTemperatureTopic;
        const char* currentTemperatureTemplate = nullptr;
        std::string temperatureCommandTopic;
        const char* temperatureCommandTemplate = nullptr;
        std::string temperatureStateTopic;
        const char* temperatureStateTemplate = nullptr;
        std::string modeCommandTopic;
        const char* modeCommandTemplate = nullptr;
        std::string modeStateTopic;
        const char* modeStateTemplate = nullptr;
        std::vector<const char*> modes;
        std::string actionTopic;
        const char* actionTemplate = nullptr;
        std::string presetModeCommandTopic;
        const char* presetModeCommandTemplate = nullptr;
        std::string presetModeStateTopic;
        const char* presetModeValueTemplate = nullptr;
        std::vector<const char*> presetModes;
        const char* temperatureUnit = nullptr;
        std::optional<float> minTemp;
        std::optional<float> maxTemp;
        std::optional<float> tempStep;
    };

    // https://www.home-assistant.io/integrations/cover.mqtt/
    class Cover : public Component {
      public:
        explicit Cover(std::string id) : Component("cover", std::move(id)) {}
        Cover(std::string id, std::string name, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE) : Component("cover", std::move(id), std::move(name), deviceClass, icon, category) {}
        virtual ~Cover() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (!setPositionTopic.empty())
            root["set_pos_t"] = setPositionTopic;
          if (setPositionTemplate)
            root["set_pos_tpl"] = setPositionTemplate;
          if (!positionTopic.empty())
            root["pos_t"] = positionTopic;
          if (positionTemplate)
            root["pos_tpl"] = positionTemplate;
          if (payloadOpen)
            root["pl_open"] = payloadOpen;
          if (payloadClose)
            root["pl_cls"] = payloadClose;
          if (payloadStop)
            root["pl_stop"] = payloadStop;
          if (stateOpen)
            root["stat_open"] = stateOpen;
          if (stateOpening)
            root["stat_opening"] = stateOpening;
          if (stateClosed)
            root["stat_clsd"] = stateClosed;
          if (stateClosing)
            root["stat_closing"] = stateClosing;
          if (stateStopped)
            root["stat_stopped"] = stateStopped;
          if (positionOpen.has_value())
            root["pos_open"] = positionOpen.value();
          if (positionClosed.has_value())
            root["pos_clsd"] = positionClosed.value();
          if (!tiltCommandTopic.empty())
            root["tilt_cmd_t"] = tiltCommandTopic;
          if (tiltCommandTemplate)
            root["tilt_cmd_tpl"] = tiltCommandTemplate;
          if (!tiltStatusTopic.empty())
            root["tilt_status_t"] = tiltStatusTopic;
          if (tiltStatusTemplate)
            root["tilt_status_tpl"] = tiltStatusTemplate;
          if (payloadStopTilt)
            root["pl_stop_tilt"] = payloadStopTilt;
          if (tiltOpenedValue.has_value())
            root["tilt_opnd_val"] = tiltOpenedValue.value();
          if (tiltClosedValue.has_value())
            root["tilt_clsd_val"] = tiltClosedValue.value();
          if (tiltMin.has_value())
            root["tilt_min"] = tiltMin.value();
          if (tiltMax.has_value())
            root["tilt_max"] = tiltMax.value();
        }

        std::string commandTopic; // open/close/stop commands
        std::string stateTopic; // reports open/opening/closed/closing/stopped
        const char* valueTemplate = nullptr;
        std::string setPositionTopic; // receives position 0-100 when the cover is controllable
        const char* setPositionTemplate = nullptr;
        std::string positionTopic; // optional separate topic reporting current position 0-100
        const char* positionTemplate = nullptr;
        const char* payloadOpen = nullptr; // default OPEN
        const char* payloadClose = nullptr; // default CLOSE
        const char* payloadStop = nullptr; // default STOP
        const char* stateOpen = nullptr; // default open
        const char* stateOpening = nullptr; // default opening
        const char* stateClosed = nullptr; // default closed
        const char* stateClosing = nullptr; // default closing
        const char* stateStopped = nullptr; // default stopped
        std::optional<int> positionOpen; // default 100
        std::optional<int> positionClosed; // default 0
        std::string tiltCommandTopic;
        const char* tiltCommandTemplate = nullptr;
        std::string tiltStatusTopic;
        const char* tiltStatusTemplate = nullptr;
        const char* payloadStopTilt = nullptr; // default STOP
        std::optional<int> tiltOpenedValue; // default 100
        std::optional<int> tiltClosedValue; // default 0
        std::optional<int> tiltMin; // default 0
        std::optional<int> tiltMax; // default 100
    };

    // https://www.home-assistant.io/integrations/fan.mqtt/
    class Fan : public Component {
      public:
        explicit Fan(std::string id) : Component("fan", std::move(id)) {}
        Fan(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("fan", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~Fan() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (stateValueTemplate)
            root["stat_val_tpl"] = stateValueTemplate;
          if (!percentageCommandTopic.empty())
            root["pct_cmd_t"] = percentageCommandTopic;
          if (percentageCommandTemplate)
            root["pct_cmd_tpl"] = percentageCommandTemplate;
          if (!percentageStateTopic.empty())
            root["pct_stat_t"] = percentageStateTopic;
          if (percentageValueTemplate)
            root["pct_val_tpl"] = percentageValueTemplate;
          if (payloadResetPercentage)
            root["pl_rst_pct"] = payloadResetPercentage;
          if (speedRangeMin.has_value())
            root["spd_rng_min"] = speedRangeMin.value();
          if (speedRangeMax.has_value())
            root["spd_rng_max"] = speedRangeMax.value();
          if (!oscillationCommandTopic.empty())
            root["osc_cmd_t"] = oscillationCommandTopic;
          if (oscillationCommandTemplate)
            root["osc_cmd_tpl"] = oscillationCommandTemplate;
          if (!oscillationStateTopic.empty())
            root["osc_stat_t"] = oscillationStateTopic;
          if (oscillationValueTemplate)
            root["osc_val_tpl"] = oscillationValueTemplate;
          if (payloadOscillationOn)
            root["pl_osc_on"] = payloadOscillationOn;
          if (payloadOscillationOff)
            root["pl_osc_off"] = payloadOscillationOff;
          if (!directionCommandTopic.empty())
            root["dir_cmd_t"] = directionCommandTopic;
          if (directionCommandTemplate)
            root["dir_cmd_tpl"] = directionCommandTemplate;
          if (!directionStateTopic.empty())
            root["dir_stat_t"] = directionStateTopic;
          if (directionValueTemplate)
            root["dir_val_tpl"] = directionValueTemplate;
          if (!presetModeCommandTopic.empty())
            root["pr_mode_cmd_t"] = presetModeCommandTopic;
          if (presetModeCommandTemplate)
            root["pr_mode_cmd_tpl"] = presetModeCommandTemplate;
          if (!presetModeStateTopic.empty())
            root["pr_mode_stat_t"] = presetModeStateTopic;
          if (presetModeValueTemplate)
            root["pr_mode_val_tpl"] = presetModeValueTemplate;
          if (payloadResetPresetMode)
            root["pl_rst_pr_mode"] = payloadResetPresetMode;
          if (!presetModes.empty()) {
            JsonArray opts = root["pr_modes"].to<JsonArray>();
            for (auto& opt : presetModes)
              opts.add(opt);
          }
        }

        std::string stateTopic; // reports on/off
        std::string commandTopic;
        const char* commandTemplate = nullptr;
        const char* payloadOn = nullptr; // default ON
        const char* payloadOff = nullptr; // default OFF
        const char* stateValueTemplate = nullptr; // template for stateTopic when on/off payloads are custom
        std::string percentageCommandTopic; // 0-100 speed
        const char* percentageCommandTemplate = nullptr;
        std::string percentageStateTopic;
        const char* percentageValueTemplate = nullptr;
        const char* payloadResetPercentage = nullptr; // default None; payload resetting speed to HA default
        std::optional<int> speedRangeMin; // default 1
        std::optional<int> speedRangeMax; // default 100
        std::string oscillationCommandTopic;
        const char* oscillationCommandTemplate = nullptr;
        std::string oscillationStateTopic;
        const char* oscillationValueTemplate = nullptr;
        const char* payloadOscillationOn = nullptr; // default oscillate_on
        const char* payloadOscillationOff = nullptr; // default oscillate_off
        std::string directionCommandTopic; // forward/reverse
        const char* directionCommandTemplate = nullptr;
        std::string directionStateTopic;
        const char* directionValueTemplate = nullptr;
        std::string presetModeCommandTopic; // must be set together with presetModes
        const char* presetModeCommandTemplate = nullptr;
        std::string presetModeStateTopic;
        const char* presetModeValueTemplate = nullptr;
        const char* payloadResetPresetMode = nullptr; // default None
        std::vector<const char*> presetModes;
    };

    // https://www.home-assistant.io/integrations/date.mqtt/
    // State and commands are ISO 8601 dates (YYYY-MM-DD).
    class Date : public Component {
      public:
        explicit Date(std::string id) : Component("date", std::move(id)) {}
        Date(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* icon = nullptr, const Category category = Category::NONE) : Component("date", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
        }
        virtual ~Date() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
        }

        std::string commandTopic;
        const char* commandTemplate = nullptr;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
    };

    // https://www.home-assistant.io/integrations/time.mqtt/
    // State and commands are ISO 8601 times (HH:MM:SS).
    class Time : public Component {
      public:
        explicit Time(std::string id) : Component("time", std::move(id)) {}
        Time(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* icon = nullptr, const Category category = Category::NONE) : Component("time", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
        }
        virtual ~Time() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
        }

        std::string commandTopic;
        const char* commandTemplate = nullptr;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
    };

    // https://www.home-assistant.io/integrations/datetime.mqtt/
    // State and commands are ISO 8601 datetimes (YYYY-MM-DDTHH:MM:SS[±HH:MM]).
    class Datetime : public Component {
      public:
        explicit Datetime(std::string id) : Component("datetime", std::move(id)) {}
        Datetime(std::string id, std::string name, std::string commandTopic, std::string stateTopic, const char* icon = nullptr, const Category category = Category::NONE) : Component("datetime", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->stateTopic = std::move(stateTopic);
        }
        virtual ~Datetime() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (timezone)
            root["tz"] = timezone;
        }

        std::string commandTopic;
        const char* commandTemplate = nullptr;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* timezone = nullptr; // IANA name (e.g. Europe/Paris) used when the payload has no timezone
    };

    // https://www.home-assistant.io/integrations/notify.mqtt/
    // Home Assistant publishes the notification text to the command topic; the rendered
    // text is available in the command template as {{ value }}. Without command_topic,
    // the notify entity cannot send messages.
    class Notify : public Component {
      public:
        explicit Notify(std::string id) : Component("notify", std::move(id)) {}
        Notify(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("notify", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~Notify() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
        }

        std::string commandTopic; // required for the entity to send messages
        const char* commandTemplate = nullptr;
    };

    // https://www.home-assistant.io/integrations/siren.mqtt/
    // With no command topic and template, Home Assistant publishes {"state": "on", "tone": ...,
    // "duration": ..., "volume_level": ...} as JSON to the command topic. With a template,
    // those values are available as variables named state, tone, duration and volume_level.
    // Without command_topic, Home Assistant runs the siren in receive-only mode.
    class Siren : public Component {
      public:
        explicit Siren(std::string id) : Component("siren", std::move(id)) {}
        Siren(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("siren", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~Siren() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (commandOffTemplate)
            root["cmd_off_tpl"] = commandOffTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (stateOn)
            root["stat_on"] = stateOn;
          if (stateOff)
            root["stat_off"] = stateOff;
          if (stateValueTemplate)
            root["stat_val_tpl"] = stateValueTemplate;
          if (!availableTones.empty()) {
            JsonArray opts = root["av_tones"].to<JsonArray>();
            for (auto& opt : availableTones)
              opts.add(opt);
          }
          if (supportDuration.has_value())
            root["sup_dur"] = supportDuration.value();
          if (supportVolumeSet.has_value())
            root["sup_vol"] = supportVolumeSet.value();
        }

        std::string stateTopic;
        std::string commandTopic; // required for the siren to be controllable from Home Assistant
        const char* commandTemplate = nullptr;
        const char* commandOffTemplate = nullptr;
        const char* payloadOn = nullptr; // default ON
        const char* payloadOff = nullptr; // default OFF
        const char* stateOn = nullptr; // default on
        const char* stateOff = nullptr; // default off
        const char* stateValueTemplate = nullptr;
        std::vector<const char*> availableTones; // enables the tone capability
        std::optional<bool> supportDuration; // default true
        std::optional<bool> supportVolumeSet; // default true
    };

    // https://www.home-assistant.io/integrations/valve.mqtt/
    // stateTopic accepts state payloads (open, opening, closed, closing) or, when
    // reportsPosition is true, numeric position values 0-100.
    class Valve : public Component {
      public:
        explicit Valve(std::string id) : Component("valve", std::move(id)) {}
        Valve(std::string id, std::string name, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE) : Component("valve", std::move(id), std::move(name), deviceClass, icon, category) {}
        virtual ~Valve() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (reportsPosition.has_value())
            root["pos"] = reportsPosition.value();
          if (positionOpen.has_value())
            root["pos_open"] = positionOpen.value();
          if (positionClosed.has_value())
            root["pos_clsd"] = positionClosed.value();
          if (payloadOpen)
            root["pl_open"] = payloadOpen;
          if (payloadClose)
            root["pl_cls"] = payloadClose;
          if (payloadStop)
            root["pl_stop"] = payloadStop;
          if (stateOpen)
            root["stat_open"] = stateOpen;
          if (stateOpening)
            root["stat_opening"] = stateOpening;
          if (stateClosed)
            root["stat_clsd"] = stateClosed;
          if (stateClosing)
            root["stat_closing"] = stateClosing;
        }

        std::string commandTopic; // open/close (payloads) or position when reportsPosition is true
        const char* commandTemplate = nullptr;
        std::string stateTopic; // states or position values; enables non-optimistic mode
        const char* valueTemplate = nullptr;
        std::optional<bool> reportsPosition; // default false; enables position state/commands
        std::optional<int> positionOpen; // default 100; used with reportsPosition
        std::optional<int> positionClosed; // default 0; used with reportsPosition
        const char* payloadOpen = nullptr; // default OPEN
        const char* payloadClose = nullptr; // default CLOSE
        const char* payloadStop = nullptr; // unset = HA's valve.stop action unavailable
        const char* stateOpen = nullptr; // default open
        const char* stateOpening = nullptr; // default opening
        const char* stateClosed = nullptr; // default closed
        const char* stateClosing = nullptr; // default closing
    };

    // https://www.home-assistant.io/integrations/humidifier.mqtt/
    class Humidifier : public Component {
      public:
        explicit Humidifier(std::string id) : Component("humidifier", std::move(id)) {}
        Humidifier(std::string id, std::string name, std::string commandTopic, std::string targetHumidityCommandTopic, const char* deviceClass = "humidifier", const char* icon = nullptr, const Category category = Category::NONE) : Component("humidifier", std::move(id), std::move(name), deviceClass, icon, category) {
          this->commandTopic = std::move(commandTopic);
          this->targetHumidityCommandTopic = std::move(targetHumidityCommandTopic);
        }
        virtual ~Humidifier() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (stateValueTemplate)
            root["stat_val_tpl"] = stateValueTemplate;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (!currentHumidityTopic.empty())
            root["curr_hum_t"] = currentHumidityTopic;
          if (currentHumidityTemplate)
            root["curr_hum_tpl"] = currentHumidityTemplate;
          if (!targetHumidityCommandTopic.empty())
            root["hum_cmd_t"] = targetHumidityCommandTopic;
          if (targetHumidityCommandTemplate)
            root["hum_cmd_tpl"] = targetHumidityCommandTemplate;
          if (!targetHumidityStateTopic.empty())
            root["hum_stat_t"] = targetHumidityStateTopic;
          if (targetHumidityStateTemplate)
            root["hum_state_tpl"] = targetHumidityStateTemplate;
          if (payloadResetHumidity)
            root["pl_rst_hum"] = payloadResetHumidity;
          if (minHumidity.has_value())
            root["min_hum"] = minHumidity.value();
          if (maxHumidity.has_value())
            root["max_hum"] = maxHumidity.value();
          if (!modeCommandTopic.empty())
            root["mode_cmd_t"] = modeCommandTopic;
          if (modeCommandTemplate)
            root["mode_cmd_tpl"] = modeCommandTemplate;
          if (!modeStateTopic.empty())
            root["mode_stat_t"] = modeStateTopic;
          if (modeStateTemplate)
            root["mode_stat_tpl"] = modeStateTemplate;
          if (payloadResetMode)
            root["pl_rst_mode"] = payloadResetMode;
          if (!modes.empty()) {
            JsonArray opts = root["modes"].to<JsonArray>();
            for (auto& opt : modes)
              opts.add(opt);
          }
          if (!actionTopic.empty())
            root["act_t"] = actionTopic;
          if (actionTemplate)
            root["act_tpl"] = actionTemplate;
        }

        std::string stateTopic; // reports on/off
        const char* stateValueTemplate = nullptr;
        std::string commandTopic; // required: on/off commands
        const char* commandTemplate = nullptr;
        const char* payloadOn = nullptr; // default ON
        const char* payloadOff = nullptr; // default OFF
        std::string currentHumidityTopic;
        const char* currentHumidityTemplate = nullptr;
        std::string targetHumidityCommandTopic; // required: humidity 0-100 commands
        const char* targetHumidityCommandTemplate = nullptr;
        std::string targetHumidityStateTopic;
        const char* targetHumidityStateTemplate = nullptr;
        const char* payloadResetHumidity = nullptr; // default None
        std::optional<float> minHumidity; // default 0
        std::optional<float> maxHumidity; // default 100
        std::string modeCommandTopic; // normal/boost/eco/etc., set together with modes
        const char* modeCommandTemplate = nullptr;
        std::string modeStateTopic;
        const char* modeStateTemplate = nullptr;
        const char* payloadResetMode = nullptr; // default None
        std::vector<const char*> modes;
        std::string actionTopic; // humidifying/drying/idle/off
        const char* actionTemplate = nullptr;
    };

    // https://www.home-assistant.io/integrations/lock.mqtt/
    class Lock : public Component {
      public:
        explicit Lock(std::string id) : Component("lock", std::move(id)) {}
        Lock(std::string id, std::string name, std::string commandTopic, const char* icon = nullptr, const Category category = Category::NONE) : Component("lock", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
        }
        virtual ~Lock() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (commandTemplate)
            root["cmd_tpl"] = commandTemplate;
          if (codeFormat)
            root["cod_form"] = codeFormat;
          if (payloadLock)
            root["pl_lock"] = payloadLock;
          if (payloadUnlock)
            root["pl_unlk"] = payloadUnlock;
          if (payloadOpen)
            root["pl_open"] = payloadOpen;
          if (payloadReset)
            root["pl_rst"] = payloadReset;
          if (stateLocked)
            root["stat_locked"] = stateLocked;
          if (stateUnlocking)
            root["stat_unlocking"] = stateUnlocking;
          if (stateUnlocked)
            root["stat_unlocked"] = stateUnlocked;
          if (stateLocking)
            root["stat_locking"] = stateLocking;
          if (stateJammed)
            root["stat_jam"] = stateJammed;
        }

        std::string stateTopic; // reports locked/unlocked/locking/unlocking/jammed
        const char* valueTemplate = nullptr;
        std::string commandTopic; // required: lock/unlock (and optionally open) commands
        const char* commandTemplate = nullptr;
        const char* codeFormat = nullptr; // regex validating the code passed by users
        const char* payloadLock = nullptr; // default LOCK
        const char* payloadUnlock = nullptr; // default UNLOCK
        const char* payloadOpen = nullptr; // unset = HA's lock.open action unavailable
        const char* payloadReset = nullptr; // default None
        const char* stateLocked = nullptr; // default LOCKED
        const char* stateUnlocking = nullptr; // default UNLOCKING
        const char* stateUnlocked = nullptr; // default UNLOCKED
        const char* stateLocking = nullptr; // default LOCKING
        const char* stateJammed = nullptr; // default JAMMED
    };

    // https://www.home-assistant.io/integrations/water_heater.mqtt/
    // Modes are a subset of: off, eco, electric, gas, heat_pump, high_demand, performance.
    class WaterHeater : public Component {
      public:
        explicit WaterHeater(std::string id) : Component("water_heater", std::move(id)) {}
        WaterHeater(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("water_heater", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~WaterHeater() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!currentTemperatureTopic.empty())
            root["curr_temp_t"] = currentTemperatureTopic;
          if (currentTemperatureTemplate)
            root["curr_temp_tpl"] = currentTemperatureTemplate;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (precision.has_value())
            root["precision"] = precision.value();
          if (!powerCommandTopic.empty())
            root["pow_cmd_t"] = powerCommandTopic;
          if (powerCommandTemplate)
            root["pow_cmd_tpl"] = powerCommandTemplate;
          if (!temperatureCommandTopic.empty())
            root["temp_cmd_t"] = temperatureCommandTopic;
          if (temperatureCommandTemplate)
            root["temp_cmd_tpl"] = temperatureCommandTemplate;
          if (!temperatureStateTopic.empty())
            root["temp_stat_t"] = temperatureStateTopic;
          if (temperatureStateTemplate)
            root["temp_stat_tpl"] = temperatureStateTemplate;
          if (temperatureUnit)
            root["temp_unit"] = temperatureUnit;
          if (minTemp.has_value())
            root["min_temp"] = minTemp.value();
          if (maxTemp.has_value())
            root["max_temp"] = maxTemp.value();
          if (!modeCommandTopic.empty())
            root["mode_cmd_t"] = modeCommandTopic;
          if (modeCommandTemplate)
            root["mode_cmd_tpl"] = modeCommandTemplate;
          if (!modeStateTopic.empty())
            root["mode_stat_t"] = modeStateTopic;
          if (modeStateTemplate)
            root["mode_stat_tpl"] = modeStateTemplate;
          if (!modes.empty()) {
            JsonArray opts = root["modes"].to<JsonArray>();
            for (auto& opt : modes)
              opts.add(opt);
          }
          if (initial.has_value())
            root["init"] = initial.value();
        }

        std::string currentTemperatureTopic;
        const char* currentTemperatureTemplate = nullptr;
        std::string commandTopic; // on/off power commands
        const char* payloadOn = nullptr; // default ON
        const char* payloadOff = nullptr; // default OFF
        std::optional<float> precision; // 0.1, 0.5 or 1.0; default per temperature unit
        std::string powerCommandTopic;
        const char* powerCommandTemplate = nullptr;
        std::string temperatureCommandTopic;
        const char* temperatureCommandTemplate = nullptr;
        std::string temperatureStateTopic;
        const char* temperatureStateTemplate = nullptr;
        const char* temperatureUnit = nullptr; // C or F
        std::optional<float> minTemp;
        std::optional<float> maxTemp;
        std::string modeCommandTopic; // operation mode
        const char* modeCommandTemplate = nullptr;
        std::string modeStateTopic;
        const char* modeStateTemplate = nullptr;
        std::vector<const char*> modes;
        std::optional<float> initial; // initial target temperature on startup
    };

    // https://www.home-assistant.io/integrations/device_tracker.mqtt/
    // stateTopic payloads are home, not_home or a custom location/zone name; when
    // jsonAttributesTopic publishes GPS data, stateTopic can be omitted.
    class DeviceTracker : public Component {
      public:
        explicit DeviceTracker(std::string id) : Component("device_tracker", std::move(id)) {}
        DeviceTracker(std::string id, std::string name, const char* icon = nullptr, const Category category = Category::NONE) : Component("device_tracker", std::move(id), std::move(name), nullptr, icon, category) {}
        virtual ~DeviceTracker() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (!jsonAttributesTopic.empty())
            root["json_attr_t"] = jsonAttributesTopic;
          if (jsonAttributesTemplate)
            root["json_attr_tpl"] = jsonAttributesTemplate;
          if (payloadHome)
            root["pl_home"] = payloadHome;
          if (payloadNotHome)
            root["pl_not_home"] = payloadNotHome;
          if (payloadReset)
            root["pl_rst"] = payloadReset;
          if (sourceType)
            root["src_type"] = sourceType;
        }

        std::string stateTopic; // home / not_home / custom location; omitted when jsonAttributesTopic is used
        const char* valueTemplate = nullptr;
        std::string jsonAttributesTopic; // publishes GPS/JSON location data
        const char* jsonAttributesTemplate = nullptr;
        const char* payloadHome = nullptr; // default home
        const char* payloadNotHome = nullptr; // default not_home
        const char* payloadReset = nullptr; // default None; falls back to zone-derived location
        const char* sourceType = nullptr; // gps, router, bluetooth or bluetooth_le
    };

    // https://www.home-assistant.io/integrations/light.mqtt/
    // "basic" schema only. color mode is derived from the configured topics unless
    // colorModeStateTopic is set; hs, xy, rgb, rgbw and rgbww are mutually exclusive
    // color styles in practical use.
    class Light : public Component {
      public:
        explicit Light(std::string id) : Component("light", std::move(id)) {}
        Light(std::string id, std::string name, std::string commandTopic, const char* icon = nullptr, const Category category = Category::NONE) : Component("light", std::move(id), std::move(name), nullptr, icon, category) {
          this->commandTopic = std::move(commandTopic);
        }
        virtual ~Light() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (stateValueTemplate)
            root["stat_val_tpl"] = stateValueTemplate;
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (onCommandType)
            root["on_cmd_type"] = onCommandType;
          if (!brightnessCommandTopic.empty())
            root["bri_cmd_t"] = brightnessCommandTopic;
          if (brightnessCommandTemplate)
            root["bri_cmd_tpl"] = brightnessCommandTemplate;
          if (!brightnessStateTopic.empty())
            root["bri_stat_t"] = brightnessStateTopic;
          if (brightnessValueTemplate)
            root["bri_val_tpl"] = brightnessValueTemplate;
          if (brightnessScale.has_value())
            root["bri_scl"] = brightnessScale.value();
          if (!colorTempCommandTopic.empty())
            root["clr_temp_cmd_t"] = colorTempCommandTopic;
          if (colorTempCommandTemplate)
            root["clr_temp_cmd_tpl"] = colorTempCommandTemplate;
          if (!colorTempStateTopic.empty())
            root["clr_temp_stat_t"] = colorTempStateTopic;
          if (colorTempValueTemplate)
            root["clr_temp_val_tpl"] = colorTempValueTemplate;
          if (colorTempKelvin.has_value())
            root["clr_temp_k"] = colorTempKelvin.value();
          if (minKelvin.has_value())
            root["min_k"] = minKelvin.value();
          if (maxKelvin.has_value())
            root["max_k"] = maxKelvin.value();
          if (minMireds.has_value())
            root["min_mirs"] = minMireds.value();
          if (maxMireds.has_value())
            root["max_mirs"] = maxMireds.value();
          if (!hsCommandTopic.empty())
            root["hs_cmd_t"] = hsCommandTopic;
          if (hsCommandTemplate)
            root["hs_cmd_tpl"] = hsCommandTemplate;
          if (!hsStateTopic.empty())
            root["hs_stat_t"] = hsStateTopic;
          if (hsValueTemplate)
            root["hs_val_tpl"] = hsValueTemplate;
          if (!xyCommandTopic.empty())
            root["xy_cmd_t"] = xyCommandTopic;
          if (xyCommandTemplate)
            root["xy_cmd_tpl"] = xyCommandTemplate;
          if (!xyStateTopic.empty())
            root["xy_stat_t"] = xyStateTopic;
          if (xyValueTemplate)
            root["xy_val_tpl"] = xyValueTemplate;
          if (!rgbCommandTopic.empty())
            root["rgb_cmd_t"] = rgbCommandTopic;
          if (rgbCommandTemplate)
            root["rgb_cmd_tpl"] = rgbCommandTemplate;
          if (!rgbStateTopic.empty())
            root["rgb_stat_t"] = rgbStateTopic;
          if (rgbValueTemplate)
            root["rgb_val_tpl"] = rgbValueTemplate;
          if (!rgbwCommandTopic.empty())
            root["rgbw_cmd_t"] = rgbwCommandTopic;
          if (rgbwCommandTemplate)
            root["rgbw_cmd_tpl"] = rgbwCommandTemplate;
          if (!rgbwStateTopic.empty())
            root["rgbw_stat_t"] = rgbwStateTopic;
          if (rgbwValueTemplate)
            root["rgbw_val_tpl"] = rgbwValueTemplate;
          if (!rgbwwCommandTopic.empty())
            root["rgbww_cmd_t"] = rgbwwCommandTopic;
          if (rgbwwCommandTemplate)
            root["rgbww_cmd_tpl"] = rgbwwCommandTemplate;
          if (!rgbwwStateTopic.empty())
            root["rgbww_stat_t"] = rgbwwStateTopic;
          if (rgbwwValueTemplate)
            root["rgbww_val_tpl"] = rgbwwValueTemplate;
          if (!whiteCommandTopic.empty())
            root["whit_cmd_t"] = whiteCommandTopic;
          if (whiteScale.has_value())
            root["whit_scl"] = whiteScale.value();
          if (!colorModeStateTopic.empty())
            root["clrm_stat_t"] = colorModeStateTopic;
          if (colorModeValueTemplate)
            root["clrm_val_tpl"] = colorModeValueTemplate;
          if (!effectCommandTopic.empty())
            root["fx_cmd_t"] = effectCommandTopic;
          if (effectCommandTemplate)
            root["fx_cmd_tpl"] = effectCommandTemplate;
          if (!effectStateTopic.empty())
            root["fx_stat_t"] = effectStateTopic;
          if (effectValueTemplate)
            root["fx_val_tpl"] = effectValueTemplate;
          if (!effectList.empty()) {
            JsonArray opts = root["fx_list"].to<JsonArray>();
            for (auto& opt : effectList)
              opts.add(opt);
          }
        }

        std::string stateTopic; // reports on/off
        const char* stateValueTemplate = nullptr;
        std::string commandTopic; // required: on/off and, unless separate style topics exist, styles too
        const char* payloadOn = nullptr; // default ON
        const char* payloadOff = nullptr; // default OFF
        const char* onCommandType = nullptr; // last (default), first or brightness
        std::string brightnessCommandTopic;
        const char* brightnessCommandTemplate = nullptr;
        std::string brightnessStateTopic;
        const char* brightnessValueTemplate = nullptr;
        std::optional<int> brightnessScale; // default 255
        std::string colorTempCommandTopic; // mireds, or kelvin when colorTempKelvin is true
        const char* colorTempCommandTemplate = nullptr;
        std::string colorTempStateTopic;
        const char* colorTempValueTemplate = nullptr;
        std::optional<bool> colorTempKelvin; // default false; payloads in kelvin instead of mireds
        std::optional<int> minKelvin; // default 2000; with colorTempKelvin
        std::optional<int> maxKelvin; // default 6535; with colorTempKelvin
        std::optional<int> minMireds;
        std::optional<int> maxMireds;
        std::string hsCommandTopic; // hue 0-360, saturation 0-100
        const char* hsCommandTemplate = nullptr;
        std::string hsStateTopic;
        const char* hsValueTemplate = nullptr;
        std::string xyCommandTopic; // CIE 1931 x,y coordinates
        const char* xyCommandTemplate = nullptr;
        std::string xyStateTopic;
        const char* xyValueTemplate = nullptr;
        std::string rgbCommandTopic; // r,g,b 0-255
        const char* rgbCommandTemplate = nullptr;
        std::string rgbStateTopic;
        const char* rgbValueTemplate = nullptr;
        std::string rgbwCommandTopic; // r,g,b,w
        const char* rgbwCommandTemplate = nullptr;
        std::string rgbwStateTopic;
        const char* rgbwValueTemplate = nullptr;
        std::string rgbwwCommandTopic; // r,g,b,ww,cw
        const char* rgbwwCommandTemplate = nullptr;
        std::string rgbwwStateTopic;
        const char* rgbwwValueTemplate = nullptr;
        std::string whiteCommandTopic;
        std::optional<int> whiteScale; // default 255
        std::string colorModeStateTopic; // color_mode (on/off, color_temp, hs, xy, rgb, ...)
        const char* colorModeValueTemplate = nullptr;
        std::string effectCommandTopic;
        const char* effectCommandTemplate = nullptr;
        std::string effectStateTopic;
        const char* effectValueTemplate = nullptr;
        std::vector<const char*> effectList;
    };

    // https://www.home-assistant.io/integrations/binary_sensor.mqtt/
    class State : public Component {
      public:
        explicit State(std::string id) : Component("binary_sensor", std::move(id)) {}
        State(std::string id, std::string name) : State(std::move(id), std::move(name), {}, nullptr, nullptr) {}
        State(std::string id, std::string name, std::string stateTopic, const char* payloadOn, const char* payloadOff, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE)
            : Component("binary_sensor", std::move(id), std::move(name), deviceClass, icon, category) {
          this->stateTopic = std::move(stateTopic);
          this->payloadOn = payloadOn;
          this->payloadOff = payloadOff;
        }
        virtual ~State() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (payloadOn)
            root["pl_on"] = payloadOn;
          if (payloadOff)
            root["pl_off"] = payloadOff;
          if (expireAfter.value_or(0) > 0)
            root["exp_aft"] = expireAfter.value();
        }

        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* payloadOn = nullptr;
        const char* payloadOff = nullptr;
        std::optional<uint32_t> expireAfter; // expire_after in seconds; unset or 0 disables expiration
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/
    class Sensor : public Component {
      public:
        explicit Sensor(std::string id) : Component("sensor", std::move(id)) {}
        Sensor(std::string id, std::string name, std::string stateTopic, const StateClass stateClass = StateClass::NONE, const char* deviceClass = nullptr, const char* icon = nullptr, const char* unit = nullptr, const Category category = Category::NONE)
            : Component("sensor", std::move(id), std::move(name), deviceClass, icon, category) {
          this->unit = unit;
          this->stateTopic = std::move(stateTopic);
          this->stateClass = stateClass;
        }
        virtual ~Sensor() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (stateClass == StateClass::COUNTER)
            root["stat_cla"] = "total_increasing";
          if (stateClass == StateClass::GAUGE)
            root["stat_cla"] = "measurement";
          if (stateClass == StateClass::TOTAL)
            root["stat_cla"] = "total";
          if (unit)
            root["unit_of_meas"] = unit;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (expireAfter.value_or(0) > 0)
            root["exp_aft"] = expireAfter.value();
        }

        const char* unit = nullptr;
        std::string stateTopic;
        StateClass stateClass = StateClass::NONE;
        const char* valueTemplate = nullptr;
        std::optional<uint32_t> expireAfter; // expire_after in seconds; unset or 0 disables expiration
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/ (measurement)
    class Gauge : public Sensor {
      public:
        explicit Gauge(std::string id) : Sensor(std::move(id)) {}
        Gauge(std::string id, std::string name) : Gauge(std::move(id), std::move(name), {}) {}
        Gauge(std::string id, std::string name, std::string stateTopic, const char* deviceClass = nullptr, const char* icon = nullptr, const char* unit = nullptr, const Category category = Category::NONE, const char* valueTemplate = nullptr)
            : Sensor(std::move(id), std::move(name), std::move(stateTopic), StateClass::GAUGE, deviceClass, icon, unit, category) {
          this->valueTemplate = valueTemplate;
        }
        virtual ~Gauge() = default;
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/ (total_increasing)
    class Counter : public Sensor {
      public:
        explicit Counter(std::string id) : Sensor(std::move(id)) {}
        Counter(std::string id, std::string name) : Counter(std::move(id), std::move(name), {}) {}
        Counter(std::string id, std::string name, std::string stateTopic, const char* deviceClass = nullptr, const char* icon = nullptr, const char* unit = nullptr, const Category category = Category::NONE, const char* valueTemplate = nullptr)
            : Sensor(std::move(id), std::move(name), std::move(stateTopic), StateClass::COUNTER, deviceClass, icon, unit, category) {
          this->valueTemplate = valueTemplate;
        }
        virtual ~Counter() = default;
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/ (total)
    class Total : public Sensor {
      public:
        explicit Total(std::string id) : Sensor(std::move(id)) {}
        Total(std::string id, std::string name, std::string stateTopic, const char* deviceClass = nullptr, const char* icon = nullptr, const char* unit = nullptr, const Category category = Category::NONE)
            : Sensor(std::move(id), std::move(name), std::move(stateTopic), StateClass::TOTAL, deviceClass, icon, unit, category) {}
        virtual ~Total() = default;
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/ (no state class)
    class Value : public Sensor {
      public:
        explicit Value(std::string id) : Sensor(std::move(id)) {}
        Value(std::string id, std::string name) : Value(std::move(id), std::move(name), {}) {}
        Value(std::string id, std::string name, std::string stateTopic, const char* deviceClass = nullptr, const char* icon = nullptr, const Category category = Category::NONE, const char* valueTemplate = nullptr)
            : Sensor(std::move(id), std::move(name), std::move(stateTopic), StateClass::NONE, deviceClass, icon, nullptr, category) {
          this->valueTemplate = valueTemplate;
        }
        virtual ~Value() = default;
    };

    // https://www.home-assistant.io/integrations/sensor.mqtt/ (enum: closed set of possible values)
    class Enum : public Sensor {
      public:
        explicit Enum(std::string id) : Sensor(std::move(id)) {}
        Enum(std::string id, std::string name, std::string stateTopic, std::vector<const char*> options, const char* icon = nullptr, const Category category = Category::NONE, const char* valueTemplate = nullptr)
            : Sensor(std::move(id), std::move(name), std::move(stateTopic), StateClass::NONE, "enum", icon, nullptr, category) {
          this->valueTemplate = valueTemplate;
          this->options = std::move(options);
        }
        virtual ~Enum() = default;

        void toJson(const JsonObject& root) override {
          Sensor::toJson(root);
          JsonArray opts = root["options"].to<JsonArray>();
          for (auto& opt : options)
            opts.add(opt);
        }

        std::vector<const char*> options;
    };

    // https://www.home-assistant.io/integrations/update.mqtt/ (no state class)
    class Update : public Component {
      public:
        // stateTopic is required by Home Assistant. Pass "" for url or latestVersionTopic when not used.
        explicit Update(std::string id) : Component("update", std::move(id)) {}
        Update(std::string id, std::string name, std::string url, std::string stateTopic, std::string latestVersionTopic = {}, const char* deviceClass = "firmware", const char* icon = nullptr, const Category category = Category::NONE)
            : Component("update", std::move(id), std::move(name), deviceClass, icon, category) {
          this->stateTopic = std::move(stateTopic);
          this->url = std::move(url);
          this->latestVersionTopic = std::move(latestVersionTopic);
        }
        virtual ~Update() = default;

        void toJson(const JsonObject& root) override {
          Component::toJson(root);
          if (!commandTopic.empty())
            root["cmd_t"] = commandTopic;
          if (payloadInstall)
            root["pl_inst"] = payloadInstall;
          if (!stateTopic.empty())
            root["stat_t"] = stateTopic;
          if (valueTemplate)
            root["val_tpl"] = valueTemplate;
          if (!url.empty())
            root["rel_u"] = url;
          if (!latestVersionTopic.empty())
            root["l_ver_t"] = latestVersionTopic;
        }

        std::string commandTopic;
        std::string stateTopic;
        const char* valueTemplate = nullptr;
        const char* payloadInstall = nullptr; // payload published to commandTopic when Home Assistant installs the update
        std::string url;
        std::string latestVersionTopic;
    };

    // Error codes returned by Discovery::publish() and Discovery::unpublish().
    // Codes below Error::ERR_MQTT_PUBLISHER (32) are reserved by the library; codes from
    // Error::ERR_MQTT_PUBLISHER on are free for applications and can be returned by the
    // publisher callback to propagate transport-specific errors to the caller.
    enum class Error : uint8_t {
      SUCCESS = 0,          // published / unpublished
      NO_DISCOVERY_TOPIC,   // discovery topic is empty
      NO_BASE_TOPIC,        // base topic is empty
      NO_PUBLISHER,         // no publisher callback
      NO_DEVICE_ID,         // device id is empty
      OUT_OF_MEMORY,        // not enough memory to serialize the config

      // first code usable by applications and the publisher callback
      ERR_MQTT_PUBLISHER = 32
    };

    typedef Error err_t;

    typedef std::function<err_t(const char* topic, const std::string& payload)> PublisherCallback;

    // https://www.home-assistant.io/integrations/mqtt/#mqtt-discovery
    class Discovery {
      public:
        Discovery() = default;
        explicit Discovery(PublisherCallback publisher) : _publisher(std::move(publisher)) {}
        Discovery(
          Device device,
          std::string baseTopic,
          PublisherCallback publisher) :
          _device(std::move(device)),
          _publisher(std::move(publisher)),
          _baseTopic(std::move(baseTopic)) {}

        void setDevice(Device device) { _device = std::move(device); }
        const Device& getDevice() const { return _device; }

        void setBaseTopic(std::string baseTopic) { _baseTopic = std::move(baseTopic); }
        const std::string& getBaseTopic() const { return _baseTopic; }

        void setPublisher(PublisherCallback publisher) { _publisher = std::move(publisher); }

        // OPTIONAL: HA discovery topic, default to MYCILA_HA_DISCOVERY_TOPIC
        void setDiscoveryTopic(std::string discoveryTopic) { _discoveryTopic = std::move(discoveryTopic); };
        const std::string& getDiscoveryTopic() const { return _discoveryTopic; }

        // OPTIONAL: set will topic (absolute), default to empty string, which is disabled
        void setWillTopic(std::string willTopic) { _willTopic = std::move(willTopic); };
        const std::string& getWillTopic() const { return _willTopic; }

        // Publish a component, transferring ownership.
        // The component is allocated on the heap, serialized, then automatically freed.
        // Returns Error::SUCCESS, a library Error code, or any code returned by the
        // publisher callback.
        err_t publish(std::unique_ptr<Component> component);

        // Unpublish (remove) a component, transferring ownership.
        // The component is allocated on the heap, its discovery topic is cleared, then automatically freed.
        // Returns Error::SUCCESS, a library Error code, or any code returned by the
        // publisher callback.
        err_t unpublish(std::unique_ptr<Component> component);

        // Convenience overload: construct the component in-place on the heap.
        // Equivalent to publish(std::make_unique<T>(args...)).
        //
        // Example:
        //   haDiscovery.publish<Mycila::HA::Button>("restart", "Restart", "~/system/restart", "restart");
        template<typename T, typename... Args>
        err_t publish(Args&&... args) {
          return publish(std::make_unique<T>(std::forward<Args>(args)...));
        }

        // Convenience overload: construct the component in-place on the heap.
        // Equivalent to unpublish(std::make_unique<T>(args...)).
        template<typename T, typename... Args>
        err_t unpublish(Args&&... args) {
          return unpublish(std::make_unique<T>(std::forward<Args>(args)...));
        }

      private:
        // Discovery topic for a component: its configTopic override, or <discovery>/<type>/<device>/<id>/config
        static std::string componentConfigTopic(const Component* component, const std::string& discoveryTopic, const std::string& deviceId) {
          if (!component->configTopic.empty())
            return component->configTopic;

          std::string topic;
          topic.reserve(discoveryTopic.length() + 1 + strlen(component->type) + 1 + deviceId.length() + 1 + component->id.length() + 7);
          topic.append(discoveryTopic);
          topic.append("/");
          topic.append(component->type);
          topic.append("/");
          topic.append(deviceId);
          topic.append("/");
          topic.append(component->id);
          topic.append("/config");
          return topic;
        }

        Device _device;
        PublisherCallback _publisher = nullptr;
        std::string _baseTopic;
        std::string _discoveryTopic = MYCILA_HA_DISCOVERY_TOPIC;
        std::string _willTopic;
    };
  } // namespace HA
} // namespace Mycila
