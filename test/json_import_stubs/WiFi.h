#pragma once
#include <cstdint>
#include <cstring>

struct TestWiFi {
  void macAddress(uint8_t* mac) {
    const uint8_t address[6] = {0x01, 0x02, 0x03, 0xA1, 0xB2, 0xC3};
    std::memcpy(mac, address, sizeof(address));
  }
};
static TestWiFi WiFi;
