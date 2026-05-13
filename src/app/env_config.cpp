#include "app/env_config.h"

#include <cstdlib>
#include <string>

#include "core/error.h"

namespace vcf::app {

namespace {

std::string require_env(const char* name) {
    const char* val = std::getenv(name);
    if (!val || std::string(val).empty()) {
        throw ConfigError(
            std::string("Required environment variable not set: ") + name);
    }
    return val;
}

}  // namespace

dal::PostgresConfig load_db_config() {
    return dal::PostgresConfig{
        require_env("VCF_DB_HOST"),
        require_env("VCF_DB_PORT"),
        require_env("VCF_DB_NAME"),
        require_env("VCF_DB_USER"),
        require_env("VCF_DB_PASSWORD")
    };
}

}  // namespace vcf::app