#pragma once

#include <string>

namespace vcf::parsing {

enum class FieldType {
    Integer,
    Float,
    String,
    Flag,
    Character,
    Unknown
};

inline FieldType field_type_from_string(const std::string& s) {
    if (s == "Integer")   return FieldType::Integer;
    if (s == "Float")     return FieldType::Float;
    if (s == "String")    return FieldType::String;
    if (s == "Flag")      return FieldType::Flag;
    if (s == "Character") return FieldType::Character;
    return FieldType::Unknown;
}

}  // namespace vcf::parsing