#pragma once

#include <memory>
#include <string>

#include "domain/variant.h"
#include "parsing/vcf_header_schema.h"

namespace vcf::parsing {

class VcfLineParser {
public:
    explicit VcfLineParser(std::shared_ptr<const VcfHeaderSchema> schema)
        : schema_(std::move(schema)) {}

    // Parses a single VCF data line into a Variant.
    // Throws ParseError on malformed input.
    domain::Variant parse(const std::string& line) const;

private:
    std::shared_ptr<const VcfHeaderSchema> schema_;
};

}  // namespace vcf::parsing