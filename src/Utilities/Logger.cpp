
#include "Logger.h"

#include <filesystem>
#include <mutex>

#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace logger
{
    namespace
    {
        std::shared_ptr<spdlog::logger> g_logger;
        std::mutex g_mutex;
    }

    bool Initialize()
    {
        std::scoped_lock lock(g_mutex);

        if (g_logger) {
            return true;
        }

        try {
            auto path = SKSE::log::log_directory();

            if (!path) {
                return false;
            }

            *path /= "LuaLoader.log";

            auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
                path->string(),
                true
            );

            g_logger = std::make_shared<spdlog::logger>(
                "LuaLoader",
                std::move(sink)
            );

            g_logger->set_level(spdlog::level::debug);

            g_logger->flush_on(spdlog::level::info);

            g_logger->info("================================");
            g_logger->info("LuaLoader logging initialized.");
            g_logger->info("================================");

            return true;
        }
        catch (const spdlog::spdlog_ex& e) {
            g_logger.reset();
            return false;
        }
    }

    void Shutdown()
    {
        std::scoped_lock lock(g_mutex);

        if (g_logger) {
            g_logger->info("LuaLoader logging shutdown.");
            g_logger->flush();
            g_logger.reset();
        }
    }

    std::shared_ptr<spdlog::logger> GetLogger()
    {
        std::scoped_lock lock(g_mutex);
        return g_logger;
    }
}
