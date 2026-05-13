#include <gtest/gtest.h>

#include <fstream>
#include <span>
#include <vector>

#include "dal/i_variant_repository.h"
#include "domain/variant.h"
#include "pipeline/import_pipeline.h"

// In-memory repository for testing without a real database
class InMemoryRepository : public vcf::dal::IVariantRepository {
public:
    void init_schema()       override {}
    void begin_transaction() override {}
    void commit()            override {}
    void rollback()          override {}

    void insert_batch(
        std::span<const vcf::domain::Variant> batch) override
    {
        for (const auto& v : batch) {
            variants.push_back(v);
        }
    }

    std::vector<vcf::domain::Variant> variants;
};

namespace {

// Creates a minimal valid VCF file for testing
std::string write_temp_vcf(const std::string& path) {
    std::ofstream f(path);
    f << "##fileformat=VCFv4.3\n";
    f << "##INFO=<ID=DP,Number=1,Type=Integer,Description=\"Depth\">\n";
    f << "##FORMAT=<ID=GT,Number=1,Type=String,Description=\"Genotype\">\n";
    f << "#CHROM\tPOS\tID\tREF\tALT\tQUAL\tFILTER\tINFO\tFORMAT\tSAMPLE\n";
    f << "chr2\t200\t.\tA\tT\t.\tPASS\tDP=10\tGT\t0/1\n";
    f << "chr1\t100\t.\tG\tC\t.\tPASS\tDP=20\tGT\t0/0\n";
    f << "chr1\t300\t.\tT\tA\t.\tPASS\tDP=30\tGT\t1/1\n";
    return path;
}

}  // namespace

TEST(PipelineTest, ImportsAndSortsVariants) {
    std::string vcf_path = "/tmp/test_pipeline.vcf";
    write_temp_vcf(vcf_path);

    InMemoryRepository repo;

    vcf::pipeline::PipelineConfig config{
        vcf_path,
        /*num_threads=*/2,
        /*queue_size=*/100,
        /*batch_size=*/10
    };

    vcf::pipeline::ImportPipeline pipeline(config, repo);
    pipeline.run();

    // 3 variants should be imported
    ASSERT_EQ(repo.variants.size(), 3u);

    // Must be sorted by (chromosome, position)
    EXPECT_EQ(repo.variants[0].chromosome.as_int(), 1);
    EXPECT_EQ(repo.variants[0].position,            100);

    EXPECT_EQ(repo.variants[1].chromosome.as_int(), 1);
    EXPECT_EQ(repo.variants[1].position,            300);

    EXPECT_EQ(repo.variants[2].chromosome.as_int(), 2);
    EXPECT_EQ(repo.variants[2].position,            200);
}

TEST(PipelineTest, HandlesEmptyInfoAndFormat) {
    std::string vcf_path = "/tmp/test_pipeline_empty.vcf";
    {
        std::ofstream f(vcf_path);
        f << "##fileformat=VCFv4.3\n";
        f << "#CHROM\tPOS\tID\tREF\tALT\tQUAL\tFILTER\tINFO\n";
        f << "chr1\t100\t.\tA\tT\t.\tPASS\t.\n";
    }

    InMemoryRepository repo;
    vcf::pipeline::PipelineConfig config{vcf_path, 1, 100, 10};
    vcf::pipeline::ImportPipeline pipeline(config, repo);
    pipeline.run();

    ASSERT_EQ(repo.variants.size(), 1u);
    EXPECT_TRUE(repo.variants[0].info.empty());
}