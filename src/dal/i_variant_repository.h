#pragma once

#include <span>
#include <vector>

#include "domain/variant.h"

namespace vcf::dal {

class IVariantRepository {
public:
    virtual ~IVariantRepository() = default;

    // Creates the variants table and index if they do not exist.
    // Safe to call multiple times (idempotent).
    virtual void init_schema() = 0;

    virtual void begin_transaction() = 0;
    virtual void commit()            = 0;
    virtual void rollback()          = 0;

    // Bulk insert a batch of variants.
    // Variants must already be sorted by (chromosome, position).
    virtual void insert_batch(std::span<const domain::Variant> batch) = 0;
};

}  // namespace vcf::dal