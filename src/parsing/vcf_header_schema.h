#pragma once

#include <string>
#include <unordered_map>

#include "parsing/field_type.h"

namespace vcf::parsing {

// Immutable after construction.
// Shared across parser workers via shared_ptr<const VcfHeaderSchema>.
class VcfHeaderSchema {
public:
    void set_info(const std::string& id, FieldType type) {
        info_types_[id] = type;
    }

    void set_format(const std::string& id, FieldType type) {
        format_types_[id] = type;
    }

    FieldType info_type(const std::string& id) const {
        auto it = info_types_.find(id);
        return it != info_types_.end() ? it->second : FieldType::Unknown;
    }

    FieldType format_type(const std::string& id) const {
        auto it = format_types_.find(id);
        return it != format_types_.end() ? it->second : FieldType::Unknown;
    }

private:
    std::unordered_map<std::string, FieldType> info_types_;
    std::unordered_map<std::string, FieldType> format_types_;
};

}  // namespace vcf::parsing