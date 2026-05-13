#include "parsing/vcf_header_parser.h"

#include <istream>
#include <string>

#include "core/error.h"

namespace vcf::parsing {

namespace {

// Extracts value of a key from inside <...>
// e.g. extract_field("ID=AF,Number=A,Type=Float", "Type") -> "Float"
std::string extract_field(const std::string& body, const std::string& key) {
    std::string needle = key + "=";
    auto pos = body.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();

    // Handle quoted values
    if (pos < body.size() && body[pos] == '"') {
        ++pos;
        auto end = body.find('"', pos);
        return (end == std::string::npos)
            ? body.substr(pos)
            : body.substr(pos, end - pos);
    }

    // Unquoted: ends at ',' or '>'
    auto end = body.find_first_of(",>", pos);
    return (end == std::string::npos)
        ? body.substr(pos)
        : body.substr(pos, end - pos);
}

void parse_meta_line(
    const std::string& line,
    bool is_info,
    VcfHeaderSchema& schema)
{
    auto lt = line.find('<');
    auto gt = line.rfind('>');
    if (lt == std::string::npos ||
        gt == std::string::npos ||
        gt <= lt) {
        return;  // malformed meta line, skip
    }

    std::string body = line.substr(lt + 1, gt - lt - 1);
    std::string id   = extract_field(body, "ID");
    std::string type = extract_field(body, "Type");

    if (id.empty()) return;

    FieldType ft = field_type_from_string(type);
    if (is_info) schema.set_info(id, ft);
    else         schema.set_format(id, ft);
}

}  // namespace

std::shared_ptr<const VcfHeaderSchema>
VcfHeaderParser::parse(std::istream& in) {
    auto schema = std::make_shared<VcfHeaderSchema>();

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;

        if (line.rfind("##INFO=", 0) == 0) {
            parse_meta_line(line, /*is_info=*/true, *schema);

        } else if (line.rfind("##FORMAT=", 0) == 0) {
            parse_meta_line(line, /*is_info=*/false, *schema);

        } else if (line.rfind("##", 0) == 0) {
            // Other meta lines (##fileformat, ##contig etc.) - ignore
            continue;

        } else if (line.rfind("#CHROM", 0) == 0) {
            // Column header line - header is complete
            return schema;

        } else {
            throw ParseError(
                "Data line encountered before #CHROM header line");
        }
    }

    throw ParseError("Reached EOF without finding #CHROM header line");
}

}  // namespace vcf::parsing