#include <gtest/gtest.h>

#include "core/error.h"
#include "domain/chromosome.h"

using vcf::ParseError;
using vcf::domain::Chromosome;

TEST(ChromosomeTest, ParsesNumericWithPrefix) {
    EXPECT_EQ(Chromosome::from_string("chr1").as_int(),  1);
    EXPECT_EQ(Chromosome::from_string("chr22").as_int(), 22);
}

TEST(ChromosomeTest, ParsesNumericWithoutPrefix) {
    EXPECT_EQ(Chromosome::from_string("1").as_int(),  1);
    EXPECT_EQ(Chromosome::from_string("22").as_int(), 22);
}

TEST(ChromosomeTest, ParsesSpecialChromosomes) {
    EXPECT_EQ(Chromosome::from_string("chrX").as_int(),  23);
    EXPECT_EQ(Chromosome::from_string("chrY").as_int(),  24);
    EXPECT_EQ(Chromosome::from_string("chrM").as_int(),  25);
    EXPECT_EQ(Chromosome::from_string("chrMT").as_int(), 25);
}

TEST(ChromosomeTest, NumericOrderingIsCorrect) {
    // Critical: lexicographic would give chr10 < chr2, which is WRONG
    auto c2  = Chromosome::from_string("chr2");
    auto c10 = Chromosome::from_string("chr10");
    EXPECT_TRUE(c2 < c10);
    EXPECT_FALSE(c10 < c2);
}

TEST(ChromosomeTest, SpecialChromosomesAfterNumeric) {
    auto c22 = Chromosome::from_string("chr22");
    auto cX  = Chromosome::from_string("chrX");
    auto cY  = Chromosome::from_string("chrY");
    auto cM  = Chromosome::from_string("chrM");
    EXPECT_TRUE(c22 < cX);
    EXPECT_TRUE(cX  < cY);
    EXPECT_TRUE(cY  < cM);
}

TEST(ChromosomeTest, EqualityWorks) {
    EXPECT_EQ(
        Chromosome::from_string("chr1"),
        Chromosome::from_string("1"));
}

TEST(ChromosomeTest, PreservesOriginalString) {
    EXPECT_EQ(Chromosome::from_string("chr1").as_string(), "chr1");
    EXPECT_EQ(Chromosome::from_string("X").as_string(),    "X");
}

TEST(ChromosomeTest, ThrowsOnUnknown) {
    EXPECT_THROW(Chromosome::from_string("chrFoo"),          ParseError);
    EXPECT_THROW(Chromosome::from_string("chrUn_GL000220"),  ParseError);
    EXPECT_THROW(Chromosome::from_string(""),                ParseError);
    EXPECT_THROW(Chromosome::from_string("chr0"),            ParseError);
    EXPECT_THROW(Chromosome::from_string("chr23"),           ParseError);
}