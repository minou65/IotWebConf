#include "IotWebConfJsonImport.h"

#if defined(IOTWEBCONF_ENABLE_JSON) && defined(IOTWEBCONF_ENABLE_JSON_IMPORT)
#ifdef ESP8266
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif
#include <string>

namespace iotwebconf
{
namespace
{
bool validString(JsonString value, size_t minLength, size_t maxLength)
{
  return value && value.size() >= minLength && value.size() < maxLength &&
    strlen(value.c_str()) == value.size();
}

bool validTimeout(JsonString value)
{
  if (!value || value.size() == 0 || strlen(value.c_str()) != value.size())
  {
    return false;
  }
  unsigned int result = 0;
  for (size_t i = 0; i < value.size(); ++i)
  {
    const char digit = value.c_str()[i];
    if (digit < '0' || digit > '9' || result > (600U - (digit - '0')) / 10U)
    {
      return false;
    }
    result = result * 10U + (digit - '0');
  }
  return result > 0;
}

// Replaces "######" in the thing name with the last three bytes of the MAC address.
void resolveThingName(JsonObject system)
{
  JsonVariant thingName = system["iwcThingName"];
  const char* configuredName = thingName.as<const char*>();
  if (!configuredName || !strstr(configuredName, "######"))
  {
    return;
  }
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%02X%02X%02X", mac[3], mac[4], mac[5]);
  std::string resolvedName(configuredName);
  resolvedName.replace(resolvedName.find("######"), 6, suffix);
  thingName.set(resolvedName);
}
}

void JsonConfigImport::process(bool configLoaded)
{
  process(configLoaded, {
    [](JsonObject) { return true; },
    [](JsonObject) {},
    [](JsonObject) { return true; }
  });
}

void JsonConfigImport::process(bool configLoaded, const CustomSettings& customSettings)
{
  if (!_mount || !_unmount ||
      !customSettings.validate || !customSettings.apply || !customSettings.verify)
  {
    Serial.println(F("Initial configuration hooks are incomplete."));
    return;
  }
  if (!_mount())
  {
    Serial.println(F("Filesystem mount failed; initial configuration file not processed."));
    return;
  }
  if (!_filesystem.exists("/config.json"))
  {
    if (_filesystem.exists("/config-import-pending") &&
        !_filesystem.remove("/config-import-pending"))
    {
      Serial.println(F("Failed to remove initial configuration import marker."));
    }
    Serial.println(F("No initial configuration file found."));
    _unmount();
    return;
  }
  if (configLoaded)
  {
    if (_filesystem.exists("/config-import-pending"))
    {
      Serial.println(F("Previous import could not be verified; configuration file retained."));
    }
    else if (!_filesystem.remove("/config.json"))
    {
      Serial.println(F("Failed to remove unused initial configuration file."));
    }
    else
    {
      Serial.println(F("Unused initial configuration file removed."));
    }
    _unmount();
    return;
  }

  File file = _filesystem.open("/config.json", "r");
  if (!file)
  {
    Serial.println(F("Failed to open initial configuration file."));
    _unmount();
    return;
  }
  if (file.size() > 2048)
  {
    Serial.println(F("Initial configuration file exceeds 2048 bytes."));
    file.close();
    _unmount();
    return;
  }
  JsonDocument document;
  const DeserializationError error = deserializeJson(document, file);
  file.close();
  if (error)
  {
    Serial.printf("Failed to parse initial configuration: %s\n", error.c_str());
    _unmount();
    return;
  }

  JsonObject system = document["iwcAll"]["iwcSys"].as<JsonObject>();
  if (customSettings.processSystem)
  {
    customSettings.processSystem(system);
  }
  resolveThingName(system);
  JsonObject wifi = system["iwcWifi0"].as<JsonObject>();
  JsonVariantConst customValue = document["iwcAll"]["iwcCustom"];
  JsonObject custom = document["iwcAll"]["iwcCustom"].as<JsonObject>();
  JsonString ssid = wifi["iwcWifiSsid"].as<JsonString>();
  JsonString wifiPassword = wifi["iwcWifiPassword"].as<JsonString>();
  JsonString apPassword = system["iwcApPassword"].as<JsonString>();
  JsonVariantConst thingNameValue = system["iwcThingName"];
  JsonVariantConst apTimeoutValue = system["iwcApTimeout"];
  JsonString thingName = thingNameValue.as<JsonString>();
  JsonString apTimeout = apTimeoutValue.as<JsonString>();
  if ((!thingNameValue.isUnbound() &&
       !validString(thingName, 3, _config.getThingNameParameter()->getLength())) ||
      (!apTimeoutValue.isUnbound() &&
       (!validString(apTimeout, 1, _config.getApTimeoutParameter()->getLength()) ||
        !validTimeout(apTimeout))))
  {
    Serial.println(F("Invalid initial thing name or AP timeout; configuration not imported."));
    _unmount();
    return;
  }
  if (!validString(ssid, 1, _config.getWifiSsidParameter()->getLength()) ||
      !validString(wifiPassword, 0, _config.getWifiPasswordParameter()->getLength()) ||
      (wifiPassword.size() > 0 && wifiPassword.size() < 8) ||
      !validString(apPassword, 8, _config.getApPasswordParameter()->getLength()))
  {
    Serial.println(F("Invalid initial WiFi or AP settings; configuration not imported."));
    _unmount();
    return;
  }
  if ((!customValue.isUnbound() && !customValue.is<JsonObjectConst>()) ||
      !customSettings.validate(custom))
  {
    Serial.println(F("Invalid initial custom settings; configuration not imported."));
    _unmount();
    return;
  }

  File marker = _filesystem.open("/config-import-pending", "w");
  if (!marker || marker.write(static_cast<uint8_t>(1)) != 1)
  {
    Serial.println(F("Failed to mark initial configuration import; file retained."));
    if (marker) marker.close();
    _unmount();
    return;
  }
  marker.close();
  _config.getApPasswordParameter()->loadFromJson(system);
  _config.getThingNameParameter()->loadFromJson(system);
  _config.getApTimeoutParameter()->loadFromJson(system);
  _config.getWifiParameterGroup()->loadFromJson(system);
  customSettings.apply(custom);
  _config.saveConfig();
  if (!_config.loadConfig() ||
      strcmp(_config.getWifiSsidParameter()->valueBuffer, ssid.c_str()) != 0 ||
      strcmp(_config.getWifiPasswordParameter()->valueBuffer, wifiPassword.c_str()) != 0 ||
      strcmp(_config.getApPassword(), apPassword.c_str()) != 0 ||
      (!thingNameValue.isUnbound() &&
       strcmp(_config.getThingNameParameter()->valueBuffer, thingName.c_str()) != 0) ||
      (!apTimeoutValue.isUnbound() &&
       strcmp(_config.getApTimeoutParameter()->valueBuffer, apTimeout.c_str()) != 0) ||
      !customSettings.verify(custom))
  {
    Serial.println(F("Failed to verify saved initial configuration; file retained."));
    _unmount();
    return;
  }
  if (!_filesystem.remove("/config.json"))
  {
    Serial.println(F("Initial configuration saved, but file removal failed."));
  }
  else
  {
    Serial.println(F("Initial configuration imported."));
  }
  if (!_filesystem.remove("/config-import-pending"))
  {
    Serial.println(F("Failed to remove initial configuration import marker."));
  }
  _unmount();
}
}
#endif
