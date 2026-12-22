
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "Core/ModInstance.h"

class ModManager
{
public:
    ModManager();
    ~ModManager();

    void LoadMods(const std::filesystem::path& directory);

    void DispatchEvent(const std::string& eventName);
private:
    bool LoadMod(const std::filesystem::path& directory);
    bool ReadManifest(const std::filesystem::path& directory, ModInstance& mod);

    std::vector<std::unique_ptr<ModInstance>> loadedMods;
};
