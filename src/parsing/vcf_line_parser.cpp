#include "parsing/vcf_line_parser.h"

#include <sstream>
#include <string>
#include <vector>

#include "core/error.h"

namespace vcf::parsing {

namespace {

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string token;
    std::istringstream iss(s);
    while (std::getline(iss, token, delim)) {
        out.push_back(std::move(token));
    }
    return out;
}

// Converts raw string to typed FieldValue based on declared type.
// Multi-value fields (containing ',') are always stored as string per spec.
domain::FieldValue typed_value(const std::string& raw, FieldType type) {
    if (raw == "." || raw.empty()) {
        return raw;
    }

    // Multi-value -> store as comma-joined string per spec
    if (raw.find(',') != std::string::npos) {
        return raw;
    }

    switch (type) {
        case FieldType::Integer: {
            try {
                return static_cast<int64_t>(std::stoll(raw));
            } catch (...) {
                return raw;
            }
        }
        case FieldType::Float: {
            try {
                return std::stod(raw);
            } catch (...) {
                return raw;
            }
        }
        case FieldType::Flag:
            return true;
        case FieldType::String:
        case FieldType::Character:
        case FieldType::Unknown:
        default:
            return raw;
    }
}

void parse_info(
    const std::string& field,
    const VcfHeaderSchema& schema,
    domain::Variant& v)
{
    if (field == "." || field.empty()) return;

    for (const auto& kv : split(field, ';')) {
        auto eq = kv.find('=');
        if (eq == std::string::npos) {
            // Flag field - presence means true
            v.info[kv] = true;
        } else {
            std::string key = kv.substr(0, eq);
            std::string val = kv.substr(eq + 1);
            v.info[key] = typed_value(val, schema.info_type(key));
        }
    }
}

void parse_format(
    const std::string& fmt_keys,
    const std::string& sample,
    const VcfHeaderSchema& schema,
    domain::Variant& v)
{
    if (fmt_keys == "." || fmt_keys.empty()) return;
    if (sample == "."  || sample.empty())    return;

    auto keys   = split(fmt_keys, ':');
    auto values = split(sample,   ':');

    for (size_t i = 0; i < keys.size() && i < values.size(); ++i) {
        v.format[keys[i]] = typed_value(values[i], schema.format_type(keys[i]));
    }
}

}  // namespace

domain::Variant VcfLineParser::parse(const std::string& line) const {
    auto fields = split(line, '\t');

    // VCF requires at least 8 mandatory columns
    if (fields.size() < 8) {
        throw ParseError(
            "VCF line has fewer than 8 columns: " + line);
    }

    domain::Variant v{
        domain::Chromosome::from_string(fields[0]),  // CHROM
        0,                                            // POS (set below)
        fields[2],                                    // ID
        fields[3],                                    // REF
        fields[4],                                    // ALT
        std::nullopt,                                 // QUAL (set below)
        fields[6],                                    // FILTER
        {},                                           // INFO
        {}                                            // FORMAT
    };

    // POS
    try {
        v.position = std::stoll(fields[1]);
    } catch (...) {
        throw ParseError("Invalid POS value: " + fields[1]);
    }

    // QUAL - '.' means missing
    if (fields[5] != ".") {
        try {
            v.qual = std::stod(fields[5]);
        } catch (...) {
            throw ParseError("Invalid QUAL value: " + fields[5]);
        }
    }

    // INFO
    parse_info(fields[7], *schema_, v);

    // FORMAT + first sample (columns 9 and 10, 0-indexed 8 and 9)
    if (fields.size() >= 10) {
        parse_format(fields[8], fields[9], *schema_, v);
    }

    return v;
}

}  // namespace vcf::parsing