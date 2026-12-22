#pragma once

#include <memory>
#include <string>
#include <filesystem>

#include <sol/sol.hpp>

class ModInstance
{
public:
    ModInstance();

    ModInstance(
        std::string name,
        std::string version,
        const std::filesystem::path& directory
    );

    bool Initialize();

    bool ExecuteMain();

    void Shutdown();

    const std::string& GetName() const;

    sol::state& GetLuaState();

    void RegisterForEvent(
        const std::string& eventName,
        sol::protected_function callback
    );

    void DispatchEvent(const std::string& eventName);

// private:
    std::string name;
    std::string version;

    std::filesystem::path directory;
    std::filesystem::path mainFile;
    
    std::unique_ptr<sol::state> lua;

    bool initialized = false;

private:
    std::unordered_map<std::string, sol::protected_function> eventHandlers;
};
