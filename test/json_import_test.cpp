#include <IotWebConfJsonImport.h>
#include <cstdio>
#include <cstdlib>

void check(bool condition, const char* message) {
  if (!condition) {
    std::fprintf(stderr, "FAIL: %s\n", message);
    std::exit(1);
  }
}

int main() {
  const char* validJson =
      "{\"iwcAll\":{\"iwcSys\":{\"iwcApPassword\":\"ap-password\","
      "\"iwcThingName\":\"Kamera_######\","
      "\"iwcWifi0\":{\"iwcWifiSsid\":\"network\","
      "\"iwcWifiPassword\":\"wifi-password\"}},"
      "\"iwcCustom\":{\"setting\":\"value\"}}}";
  fs::FS filesystem;
  iotwebconf::IotWebConf config;
  int unmounts = 0;
  int applied = 0;
  bool valid = true;
  bool verified = true;
  iotwebconf::JsonConfigImport importer(
      config, filesystem, [] { return true; }, [&] { ++unmounts; });
  iotwebconf::JsonConfigImport::CustomSettings hooks{
      [&](JsonObject custom) { return valid && custom["setting"] == "value"; },
      [&](JsonObject) { ++applied; },
      [&](JsonObject) { return verified; },
      [](JsonObject system) { system["iwcThingName"] = "Cam_######"; }};

  filesystem.files["/config.json"] = validJson;
  valid = false;
  importer.process(false, hooks);
  check(config.saveCount == 0 && applied == 0, "invalid custom settings not applied");
  check(filesystem.exists("/config.json"), "invalid input retained");

  valid = true;
  verified = false;
  importer.process(false, hooks);
  check(config.saveCount == 1 && applied == 1, "valid input saved");
  check(filesystem.exists("/config.json") && filesystem.exists("/config-import-pending"),
        "unverified save retains file and marker");
  importer.process(true, hooks);
  check(filesystem.exists("/config.json"), "pending file survives restart");

  verified = true;
  importer.process(false, hooks);
  check(config.saveCount == 2 && applied == 2, "verified input saved");
  check(std::strcmp(config.getThingNameParameter()->valueBuffer,   "Cam_A1B2C3") == 0,
          "system settings are processed and the MAC placeholder is resolved");
  check(!filesystem.exists("/config.json") && !filesystem.exists("/config-import-pending"),
        "verified import removes file and marker");
  check(unmounts == 4, "filesystem unmounted on every mounted path");

  filesystem.files["/config.json"] = validJson;
  config.loadSucceeds = false;
  importer.process(false, hooks);
  check(filesystem.exists("/config.json") && filesystem.exists("/config-import-pending"),
        "failed reload retains file and marker");

  filesystem.remove("/config-import-pending");
  const int savesBeforeExisting = config.saveCount;
  importer.process(true, hooks);
  check(config.saveCount == savesBeforeExisting && !filesystem.exists("/config.json"),
        "existing configuration is not overwritten");

  filesystem.files["/config.json"] = validJson;
  iotwebconf::JsonConfigImport mountFailure(
      config, filesystem, [] { return false; }, [&] { ++unmounts; });
  const int unmountsBeforeFailure = unmounts;
  mountFailure.process(false, hooks);
  check(filesystem.exists("/config.json") && unmounts == unmountsBeforeFailure,
        "mount failure leaves file untouched");
  std::puts("JSON import lifecycle tests passed.");
}
