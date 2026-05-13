#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "domain/variant.h"
#include "parsing/variant_json_serializer.h"

using namespace vcf;
using namespace vcf::domain;
using namespace vcf::parsing;

TEST(JsonSerializerTest, ProducesCorrectShape) {
    Variant v{
        Chromosome::from_string("chr1"),
        12345,
        "rs1",
        "A",
        "T",
        99.5,
        "PASS",
        { {"DP", int64_t(30)}, {"AF", 0.5} },
        { {"GT", std::string("0/1")} }
    };

    VariantJsonSerializer ser;
    auto j = nlohmann::json::parse(ser.serialize(v));

    // FILTER must be string per spec
    ASSERT_TRUE(j["FILTER"].is_string());
    EXPECT_EQ(j["FILTER"].get<std::string>(), "PASS");

    // QUAL must be numeric per spec
    ASSERT_TRUE(j["QUAL"].is_number());
    EXPECT_DOUBLE_EQ(j["QUAL"].get<double>(), 99.5);

    // INFO must be object per spec
    ASSERT_TRUE(j["INFO"].is_object());
    EXPECT_EQ(j["INFO"]["DP"].get<int64_t>(), 30);
    EXPECT_DOUBLE_EQ(j["INFO"]["AF"].get<double>(), 0.5);

    // FORMAT must be object per spec
    ASSERT_TRUE(j["FORMAT"].is_object());
    EXPECT_EQ(j["FORMAT"]["GT"].get<std::string>(), "0/1");
}

TEST(JsonSerializerTest, MissingQualIsNull) {
    Variant v{
        Chromosome::from_string("chr1"),
        12345, ".", "A", "T",
        std::nullopt, "PASS", {}, {}
    };

    VariantJsonSerializer ser;
    auto j = nlohmann::json::parse(ser.serialize(v));

    EXPECT_TRUE(j["QUAL"].is_null());
}

TEST(JsonSerializerTest, EmptyInfoAndFormatAreObjects) {
    Variant v{
        Chromosome::from_string("chr1"),
        12345, ".", "A", "T",
        std::nullopt, ".", {}, {}
    };

    VariantJsonSerializer ser;
    auto j = nlohmann::json::parse(ser.serialize(v));

    EXPECT_TRUE(j["INFO"].is_object());
    EXPECT_TRUE(j["FORMAT"].is_object());
}