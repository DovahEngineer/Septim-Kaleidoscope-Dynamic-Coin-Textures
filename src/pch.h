#pragma once

#include "Utilities/Logger.h"

#include <nlohmann/json.hpp>

#include <SKSE/SKSE.h>
#include <RE/Skyrim.h>
#include <RE/M/Misc.h>

#include <RE/B/BSGeometry.h>
#include <RE/B/BSLightingShaderProperty.h>
#include <RE/B/BSShaderTextureSet.h>
#include <RE/B/BGSTextureSet.h>
#include <RE/N/NiRTTI.h>

#include <RE/H/HUDData.h>
#include <RE/I/InterfaceStrings.h>
#include <RE/U/UIMessageQueue.h>

#include <RE/B/BSSoundHandle.h>
#include <RE/B/BSAudioManager.h>

#include <sol/sol.hpp>
#include <MinHook.h>

#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>

using json = nlohmann::json;

// Comment this line out (or define it via xmake/CMake) to strip all dev logs at compile time
#define ENABLE_DEV_LOGS

#ifdef ENABLE_DEV_LOGS
    #define LOG_DEBUG(...) logger::debug(__VA_ARGS__)
    #define LOG_INFO(...)  logger::info(__VA_ARGS__)
    #define LOG_WARN(...)  logger::warn(__VA_ARGS__)
    #define LOG_ERROR(...) logger::error(__VA_ARGS__)
#else
    #define LOG_DEBUG(...) ((void)0)
    #define LOG_INFO(...)  ((void)0)
    #define LOG_WARN(...)  ((void)0)
    #define LOG_ERROR(...) ((void)0)
#endif


// CommonLib's generated plugin declaration uses string-view literals.
using namespace std::literals;
