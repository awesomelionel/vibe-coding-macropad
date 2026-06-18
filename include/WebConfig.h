#pragma once

#include "ButtonConfig.h"

constexpr char kSetupApSsid[] = "COMPUTAH-Setup";
constexpr char kSetupApPassword[] = "";
constexpr char kSetupApIp[] = "1.1.1.1";
constexpr char kSetupApUrl[] = "http://1.1.1.1";

bool waitForSetupModeGesture(uint8_t d1Pin, uint8_t d2Pin, uint8_t ledPin);

void webConfigBegin(PadConfig& config);
void webConfigLoop();
bool webConfigIsActive();

void updateSetupModeLed(uint8_t ledPin);
