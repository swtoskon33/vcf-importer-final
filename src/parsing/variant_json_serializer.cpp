#include "parsing/variant_json_serializer.h"

#include <nlohmann/json.hpp>

namespace vcf::parsing {

namespace {

nlohmann::json field_value_to_json(const domain::FieldValue& fv) {
    return std::visit([](const auto& val) -> nlohmann::json {
        return val;
    }, fv);
}

nlohmann::json fields_to_json(
    const std::map<std::string, domain::FieldValue>& fields)
{
    nlohmann::json obj = nlohmann::json::object();
    for (const auto& [key, val] : fields) {
        obj[key] = field_value_to_json(val);
    }
    return obj;
}

}  // namespace

std::string VariantJsonSerializer::serialize(const domain::Variant& v) const {
    nlohmann::json j;

    // FILTER must be string per spec
    j["FILTER"] = v.filter;

    // QUAL must be numeric per spec, null if missing
    j["QUAL"] = v.qual.has_value()
        ? nlohmann::json(*v.qual)
        : nlohmann::json(nullptr);

    // INFO and FORMAT must be objects per spec
    j["INFO"]   = fields_to_json(v.info);
    j["FORMAT"] = fields_to_json(v.format);

    return j.dump();
}

}  // namespace vcf::parsing