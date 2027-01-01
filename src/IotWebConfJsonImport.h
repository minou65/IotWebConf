#ifndef IOTWEBCONF_JSON_IMPORT_H
#define IOTWEBCONF_JSON_IMPORT_H

#include "IotWebConf.h"

#if defined(IOTWEBCONF_ENABLE_JSON) && defined(IOTWEBCONF_ENABLE_JSON_IMPORT)
#include <ArduinoJson.h>
#include <FS.h>
#include <functional>

namespace iotwebconf
{

class JsonConfigImport
{
public:
  struct CustomSettings
  {
    std::function<bool(JsonObject)> validate;
    std::function<void(JsonObject)> apply;
    std::function<bool(JsonObject)> verify;
    std::function<void(JsonObject)> processSystem;
  };

  JsonConfigImport(IotWebConf& config, fs::FS& filesystem,
    std::function<bool()> mount, std::function<void()> unmount)
    : _config(config), _filesystem(filesystem), _mount(mount), _unmount(unmount) {}
  void process(bool configLoaded);
  void process(bool configLoaded, const CustomSettings& customSettings);

private:
  IotWebConf& _config;
  fs::FS& _filesystem;
  std::function<bool()> _mount;
  std::function<void()> _unmount;
};

} // namespace iotwebconf
#endif

#endif
