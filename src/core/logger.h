#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace vcf {

inline void init_logger() {
    auto sink   = std::make_shared<spdlog::sinks::stderr_color_sink_mt>();
    auto logger = std::make_shared<spdlog::logger>("vcf", sink);
    logger->set_pattern("[%H:%M:%S.%e] [%^%l%$] [thread %t] %v");
    logger->set_level(spdlog::level::info);
    spdlog::set_default_logger(logger);
}

}  // namespace vcf