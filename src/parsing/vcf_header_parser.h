#pragma once

#include <istream>
#include <memory>

#include "parsing/vcf_header_schema.h"

namespace vcf::parsing {

class VcfHeaderParser {
public:
    // Reads all ## lines and the #CHROM line from the stream.
    // Stops right before the first data line.
    // Returns the parsed schema to be shared with line parsers.
    std::shared_ptr<const VcfHeaderSchema> parse(std::istream& in);
};

}  // namespace vcf::parsing