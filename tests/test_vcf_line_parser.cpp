#include <gtest/gtest.h>

#include <memory>

#include "core/error.h"
#include "parsing/vcf_header_schema.h"
#include "parsing/vcf_line_parser.h"

using vcf::ParseError;
using namespace vcf::parsing;

namespace {

std::shared_ptr<VcfHeaderSchema> make_schema() {
    auto s = std::make_shared<VcfHeaderSchema>();
    s->set_info("DP",     FieldType::Integer);
    s->set_info("AF",     FieldType::Float);
    s->set_info("SOMATIC",FieldType::Flag);
    s->set_format("GT",   FieldType::String);
    s->set_format("DP",   FieldType::Integer);
    return s;
}

}  // namespace

TEST(VcfLineParserTest, ParsesMandatoryFields) {
    VcfLineParser parser(make_schema());

    auto v = parser.parse(
        "chr1\t12345\trs1\tA\tT\t99.5\tPASS\tDP=30\tGT\t0/1");

    EXPECT_EQ(v.chromosome.as_int(), 1);
    EXPECT_EQ(v.position,            12345);
    EXPECT_EQ(v.id,                  "rs1");
    EXPECT_EQ(v.ref,                 "A");
    EXPECT_EQ(v.alt,                 "T");
    ASSERT_TRUE(v.qual.has_value());
    EXPECT_DOUBLE_EQ(*v.qual,        99.5);
    EXPECT_EQ(v.filter,              "PASS");
}

TEST(VcfLineParserTest, ParsesTypedInfoFields) {
    VcfLineParser parser(make_schema());

    auto v = parser.parse(
        "chr1\t100\t.\tA\tG\t.\tPASS\tDP=30;AF=0.25;SOMATIC\t.\t.");

    ASSERT_TRUE(std::holds_alternative<int64_t>(v.info.at("DP")));
    EXPECT_EQ(std::get<int64_t>(v.info.at("DP")), 30);

    ASSERT_TRUE(std::holds_alternative<double>(v.info.at("AF")));
    EXPECT_DOUBLE_EQ(std::get<double>(v.info.at("AF")), 0.25);

    ASSERT_TRUE(std::holds_alternative<bool>(v.info.at("SOMATIC")));
    EXPECT_TRUE(std::get<bool>(v.info.at("SOMATIC")));
}

TEST(VcfLineParserTest, MultiValueStoredAsString) {
    VcfLineParser parser(make_schema());

    auto v = parser.parse(
        "chr1\t100\t.\tA\tG\t.\tPASS\tAF=0.1,0.2,0.3\t.\t.");

    ASSERT_TRUE(std::holds_alternative<std::string>(v.info.at("AF")));
    EXPECT_EQ(std::get<std::string>(v.info.at("AF")), "0.1,0.2,0.3");
}

TEST(VcfLineParserTest, MissingQualIsNullopt) {
    VcfLineParser parser(make_schema());

    auto v = parser.parse(
        "chr1\t100\t.\tA\tG\t.\tPASS\t.\t.\t.");

    EXPECT_FALSE(v.qual.has_value());
}

TEST(VcfLineParserTest, ParsesFormatAndSample) {
    VcfLineParser parser(make_schema());

    auto v = parser.parse(
        "chr1\t100\t.\tA\tG\t.\tPASS\t.\tGT:DP\t0/1:25");

    ASSERT_TRUE(std::holds_alternative<std::string>(v.format.at("GT")));
    EXPECT_EQ(std::get<std::string>(v.format.at("GT")), "0/1");

    ASSERT_TRUE(std::holds_alternative<int64_t>(v.format.at("DP")));
    EXPECT_EQ(std::get<int64_t>(v.format.at("DP")), 25);
}

TEST(VcfLineParserTest, ThrowsOnTooFewColumns) {
    VcfLineParser parser(make_schema());
    EXPECT_THROW(parser.parse("chr1\t100\tA"), ParseError);
}