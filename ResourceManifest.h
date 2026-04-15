#pragma once

#include <string>
#include <unordered_map>

class ResourceManifest {
private:
    ResourceManifest();
    std::unordered_map<std::string, std::string> valueMap;
    bool loaded;

    static std::string trim(const std::string& s);
    void loadFromFile();

public:
    static ResourceManifest& getInstance();
    ResourceManifest(const ResourceManifest&) = delete;
    ResourceManifest& operator=(const ResourceManifest&) = delete;

    std::string getOrDefault(const std::string& key, const std::string& defaultValue) const;
    bool isLoaded() const { return loaded; }
};

