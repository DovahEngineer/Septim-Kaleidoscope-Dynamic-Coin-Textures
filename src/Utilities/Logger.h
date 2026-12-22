
#pragma once

#include <memory>
#include <utility>

#include <spdlog/logger.h>

namespace logger
{
    bool Initialize();

    void Shutdown();

    std::shared_ptr<spdlog::logger> GetLogger();

    template <typename... Args>
    void info(spdlog::format_string_t<Args...> format, Args&&... args)
    {
        if (auto log = GetLogger()) {
            log->info(format, std::forward<Args>(args)...);
        }
    }

    template <typename... Args>
    void warn(spdlog::format_string_t<Args...> format, Args&&... args)
    {
        if (auto log = GetLogger()) {
            log->warn(format, std::forward<Args>(args)...);
        }
    }

    template <typename... Args>
    void error(spdlog::format_string_t<Args...> format, Args&&... args)
    {
        if (auto log = GetLogger()) {
            log->error(format, std::forward<Args>(args)...);
        }
    }

    template <typename... Args>
    void debug(spdlog::format_string_t<Args...> format, Args&&... args)
    {
        if (auto log = GetLogger()) {
            log->debug(format, std::forward<Args>(args)...);
        }
    }
}
