#pragma once
#define IotWebConf_h
#define F(value) value

#include <ArduinoJson.h>
#include <cstring>
#include <string>

struct TestSerial {
  void println(const char*) {}
  template <typename... Args> void printf(const char*, Args...) {}
};
static TestSerial Serial;

namespace iotwebconf {
class Parameter {
public:
  Parameter(const char* id) : id_(id) {}
  int getLength() { return sizeof(buffer_); }
  void loadFromJson(JsonObject object) {
    const char* value = object[id_].as<const char*>();
    if (value) {
      strncpy(buffer_, value, sizeof(buffer_) - 1);
      buffer_[sizeof(buffer_) - 1] = '\0';
    }
  }
  char* valueBuffer = buffer_;

private:
  const char* id_;
  char buffer_[33] = {};
};

class WifiParameterGroup {
public:
  WifiParameterGroup(Parameter& ssid, Parameter& password) : ssid_(ssid), password_(password) {}
  void loadFromJson(JsonObject system) {
    JsonObject wifi = system["iwcWifi0"].as<JsonObject>();
    ssid_.loadFromJson(wifi);
    password_.loadFromJson(wifi);
  }

private:
  Parameter& ssid_;
  Parameter& password_;
};

class IotWebConf {
public:
  Parameter* getThingNameParameter() { return &thing_; }
  Parameter* getApPasswordParameter() { return &apPassword_; }
  Parameter* getApTimeoutParameter() { return &timeout_; }
  Parameter* getWifiSsidParameter() { return &ssid_; }
  Parameter* getWifiPasswordParameter() { return &wifiPassword_; }
  WifiParameterGroup* getWifiParameterGroup() { return &wifi_; }
  const char* getApPassword() { return apPassword_.valueBuffer; }
  void saveConfig() { ++saveCount; }
  bool loadConfig() { return loadSucceeds; }
  int saveCount = 0;
  bool loadSucceeds = true;

private:
  Parameter thing_{"iwcThingName"};
  Parameter apPassword_{"iwcApPassword"};
  Parameter timeout_{"iwcApTimeout"};
  Parameter ssid_{"iwcWifiSsid"};
  Parameter wifiPassword_{"iwcWifiPassword"};
  WifiParameterGroup wifi_{ssid_, wifiPassword_};
};
}
