#include <cstdlib>
#include <iostream>

#include <spdlog/spdlog.h>

#include "app/arg_parser.h"
#include "app/env_config.h"
#include "core/error.h"
#include "core/logger.h"
#include "dal/postgres_variant_repository.h"
#include "pipeline/import_pipeline.h"

int main(int argc, char* argv[]) {
    vcf::init_logger();

    try {
        // 1. Parse CLI arguments
        auto args = vcf::app::parse_args(argc, argv);

        // 2. Load DB config from environment variables
        auto db_config = vcf::app::load_db_config();

        // 3. Create repository (opens DB connection)
        vcf::dal::PostgresVariantRepository repository(db_config);

        // 4. Create schema if it does not exist
        repository.init_schema();

        // 5. Run import pipeline
        vcf::pipeline::PipelineConfig pipeline_config{
            args.vcf_path,
            args.num_threads
        };

        vcf::pipeline::ImportPipeline pipeline(pipeline_config, repository);

        spdlog::info(
            "Starting import: file={} threads={}",
            args.vcf_path,
            args.num_threads);

        pipeline.run();

        spdlog::info("Import finished successfully.");
        return EXIT_SUCCESS;

    } catch (const vcf::ConfigError& e) {
        spdlog::error("Configuration error: {}", e.what());
        return 1;
    } catch (const vcf::ParseError& e) {
        spdlog::error("Parse error: {}", e.what());
        return 2;
    } catch (const vcf::DalError& e) {
        spdlog::error("Database error: {}", e.what());
        return 3;
    } catch (const vcf::PipelineError& e) {
        spdlog::error("Pipeline error: {}", e.what());
        return 4;
    } catch (const std::exception& e) {
        spdlog::error("Unexpected error: {}", e.what());
        return 5;
    }
}