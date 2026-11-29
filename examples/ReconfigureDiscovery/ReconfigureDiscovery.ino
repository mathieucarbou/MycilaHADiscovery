#include <MycilaHADiscovery.h>

#include <HardwareSerial.h>

#include <string>
#include <utility>

namespace HA = Mycila::HA;

void setup() {
  Serial.begin(115200);

  HA::Discovery discovery(
    {
      .id = "controller-01",
      .name = "Office controller",
      .version = "1.0.0",
      .model = "ESP32",
      .manufacturer = "Example",
      .url = "",
    },
    "office/controller",
    [](const char* topic, const std::string& payload) -> HA::err_t {
      // With an MQTT client, publish this payload with retain=true.
      Serial.println(topic);
      Serial.println(payload.c_str());
      return HA::Error::SUCCESS;
    });

  Serial.println("Before the move: readings on office/controller/temperature");
  discovery.publish<HA::Gauge>("temperature", "Temperature", "~/temperature", "temperature", nullptr, "°C");

  // Move the controller to the workshop, keeping its device ID.
  auto device = discovery.getDevice();
  device.name = "Workshop controller";
  discovery.setDevice(std::move(device));
  discovery.setBaseTopic("workshop/controller");

  // Republish the same sensor so Home Assistant receives the new name and base topic.
  Serial.println("After the move: readings on workshop/controller/temperature");
  discovery.publish<HA::Gauge>("temperature", "Temperature", "~/temperature", "temperature", nullptr, "°C");
}

void loop() {
  delay(1000);
}
