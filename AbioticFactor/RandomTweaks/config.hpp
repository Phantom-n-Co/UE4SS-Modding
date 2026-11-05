#pragma once
#include <optional>
#include <string>

struct TweakConfig {
    bool instantButcher = false;
    bool debugLogging = false;
    std::optional<double> walkSpeed;
    std::optional<double> sprintSpeed;
    std::optional<double> staminaDrainRate;
    std::optional<double> staminaRegainRate;
    std::optional<double> interactionRange;
    std::optional<double> ladderClimbSpeed;
    std::optional<double> jumpHeight;
    std::optional<double> lightIntensity;
    std::optional<double> lanternIntensity;
    bool disableWatchLight = false;
    bool wishingShelfTopUp = true;
    bool transmogHideSuitAndBackpack = true;
    bool nameableTeleporters = true;
};

extern const TweakConfig kDefaultTweaks;

TweakConfig parseConfig(const std::wstring& content);

TweakConfig loadConfig(const std::wstring& path);

bool writeDefaultConfig(const std::wstring& path);
