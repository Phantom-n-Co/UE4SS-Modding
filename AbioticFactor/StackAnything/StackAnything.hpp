#pragma once
#include <vector>
#include "config.hpp"

bool initGameLayout();

void applyStackTweaks(const std::vector<ConfigEntry>& config, const std::wstring& dumpPath);

int registerHooks();
