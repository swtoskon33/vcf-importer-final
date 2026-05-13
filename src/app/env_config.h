#pragma once

#include <string>

#include "dal/postgres_variant_repository.h"

namespace vcf::app {

// Reads PostgreSQL connection config from environment variables.
// Throws ConfigError if any required variable is missing.
dal::PostgresConfig load_db_config();

}  // namespace vcf::app