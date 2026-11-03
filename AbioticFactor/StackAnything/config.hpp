#pragma once
#include <regex>
#include <string>
#include <utility>
#include <vector>

struct ConfigEntry {
    std::wstring pattern;
    std::wregex regex;
    int maxStack;
};

extern const std::vector<std::pair<const wchar_t*, int>> kDefaultStackSizes;

std::vector<ConfigEntry> buildConfig(const std::vector<std::pair<std::wstring, int>>& raw);

std::vector<std::pair<std::wstring, int>> parseConfigText(const std::wstring& content);

// The first match wins, so config must be sorted longest pattern first.
bool matchRowName(const std::vector<ConfigEntry>& config, const std::wstring& rowName, int& outMaxStack);

bool writeDefaultConfig(const std::wstring& path, const std::vector<std::pair<const wchar_t*, int>>& defaults);

std::vector<ConfigEntry> loadConfig(const std::wstring& path, const std::vector<std::pair<const wchar_t*, int>>& defaults);

bool parseDumpItemsFlag(const std::wstring& content);

bool loadDumpItemsFlag(const std::wstring& path);
