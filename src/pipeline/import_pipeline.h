#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "dal/i_variant_repository.h"
#include "parsing/vcf_header_schema.h"

namespace vcf::pipeline {

struct PipelineConfig {
    std::string vcf_path;
    size_t      num_threads{4};
    size_t      queue_size{1000};
    size_t      batch_size{500};
};

class ImportPipeline {
public:
    ImportPipeline(
        PipelineConfig              config,
        dal::IVariantRepository&    repository);

    // Runs the full import:
    // 1. Parses VCF header
    // 2. Spawns reader + N parser workers + writer
    // 3. Sorts variants by (chromosome, position)
    // 4. Bulk inserts via repository in a single transaction
    void run();

private:
    PipelineConfig           config_;
    dal::IVariantRepository& repository_;
};

}  // namespace vcf::pipeline