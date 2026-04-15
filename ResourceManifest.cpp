#include "ResourceManifest.h"

#include <fstream>

namespace {
const char* const kManifestPath = "config/resource_manifest.cfg";
}

ResourceManifest::ResourceManifest() : loaded(false) {
    loadFromFile();
}

ResourceManifest& ResourceManifest::getInstance() {
    static ResourceManifest instance;
    return instance;
}

std::string ResourceManifest::trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }

    if (start >= s.size()) {
        return "";
    }

    size_t end = s.size() - 1;
    while (end > start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) {
        --end;
    }

    return s.substr(start, end - start + 1);
}

void ResourceManifest::loadFromFile() {
    std::ifstream fin(kManifestPath);
    if (!fin.is_open()) {
        loaded = false;
        return;
    }

    std::string line;
    while (std::getline(fin, line)) {
        std::string raw = trim(line);
        if (raw.empty() || raw[0] == '#' || raw[0] == ';') {
            continue;
        }

        size_t splitPos = raw.find('=');
        if (splitPos == std::string::npos) {
            continue;
        }

        std::string key = trim(raw.substr(0, splitPos));
        std::string value = trim(raw.substr(splitPos + 1));
        if (key.empty() || value.empty()) {
            continue;
        }

        valueMap[key] = value;
    }

    loaded = true;
}

std::string ResourceManifest::getOrDefault(const std::string& key, const std::string& defaultValue) const {
    auto it = valueMap.find(key);
    if (it == valueMap.end()) {
        return defaultValue;
    }
    return it->second;
}

