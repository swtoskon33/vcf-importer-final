#include "pipeline/import_pipeline.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/error.h"
#include "parsing/vcf_header_parser.h"
#include "parsing/vcf_line_parser.h"
#include "pipeline/bounded_queue.h"

#include <spdlog/spdlog.h>

namespace vcf::pipeline {

// ----------------------------------------------------------------
// Types
// ----------------------------------------------------------------

using LineBatch    = std::vector<std::string>;
using VariantBatch = std::vector<domain::Variant>;

// ----------------------------------------------------------------
// Constructor
// ----------------------------------------------------------------

ImportPipeline::ImportPipeline(
    PipelineConfig           config,
    dal::IVariantRepository& repository)
    : config_(std::move(config))
    , repository_(repository)
{}

// ----------------------------------------------------------------
// run()
// ----------------------------------------------------------------

void ImportPipeline::run() {
    // -- Open file --
    std::ifstream file(config_.vcf_path);
    if (!file.is_open()) {
        throw PipelineError("Cannot open VCF file: " + config_.vcf_path);
    }

    // -- Parse header (single-threaded, before spawning workers) --
    parsing::VcfHeaderParser header_parser;
    auto schema = header_parser.parse(file);
    spdlog::info("VCF header parsed successfully");

    // -- Shared state --
    BoundedQueue<LineBatch>    line_queue(config_.queue_size);
    BoundedQueue<VariantBatch> variant_queue(config_.queue_size);

    std::atomic<bool>       cancel_flag{false};
    std::exception_ptr      first_exception{nullptr};
    std::mutex              exception_mutex;

    auto store_exception = [&](std::exception_ptr ep) {
        std::lock_guard lock(exception_mutex);
        if (!first_exception) {
            first_exception = ep;
        }
        cancel_flag.store(true);
        line_queue.close();
        variant_queue.close();
    };

    // ----------------------------------------------------------------
    // Reader thread
    // Reads lines from file, pushes batches into line_queue.
    // ----------------------------------------------------------------
    std::thread reader([&] {
        try {
            LineBatch batch;
            batch.reserve(config_.batch_size);

            std::string line;
            while (std::getline(file, line)) {
                if (cancel_flag.load()) break;
                if (line.empty()) continue;

                batch.push_back(std::move(line));

                if (batch.size() >= config_.batch_size) {
                    line_queue.push(std::move(batch));
                    batch.clear();
                    batch.reserve(config_.batch_size);
                }
            }

            // Push remaining lines
            if (!batch.empty() && !cancel_flag.load()) {
                line_queue.push(std::move(batch));
            }
        } catch (...) {
            store_exception(std::current_exception());
        }
        line_queue.close();
    });

    // ----------------------------------------------------------------
    // Parser worker threads
    // Each worker pops line batches, parses them, pushes variant batches.
    // ----------------------------------------------------------------
    std::vector<std::thread> parsers;
    parsers.reserve(config_.num_threads);

    for (size_t i = 0; i < config_.num_threads; ++i) {
        parsers.emplace_back([&, i] {
            try {
                parsing::VcfLineParser line_parser(schema);
                size_t parsed = 0;

                while (!cancel_flag.load()) {
                    auto maybe_batch = line_queue.pop();
                    if (!maybe_batch) break;  // queue closed and empty

                    VariantBatch variants;
                    variants.reserve(maybe_batch->size());

                    for (const auto& line : *maybe_batch) {
                        try {
                            variants.push_back(line_parser.parse(line));
                            ++parsed;
                        } catch (const ParseError& e) {
                            // Skip malformed lines, log warning
                            spdlog::warn(
                                "Parser {}: skipping malformed line: {}",
                                i, e.what());
                        }
                    }

                    if (!variants.empty() && !cancel_flag.load()) {
                        variant_queue.push(std::move(variants));
                    }
                }

                spdlog::info("Parser worker {} done. Parsed {} variants.", i, parsed);

            } catch (...) {
                store_exception(std::current_exception());
            }
        });
    }

    // ----------------------------------------------------------------
    // Closer thread
    // Waits for all parsers to finish, then closes variant_queue.
    // ----------------------------------------------------------------
    std::thread closer([&] {
        for (auto& p : parsers) {
            if (p.joinable()) p.join();
        }
        variant_queue.close();
    });

    // ----------------------------------------------------------------
    // Writer thread
    // Collects all variants, sorts, bulk inserts via repository.
    // ----------------------------------------------------------------
    std::thread writer([&] {
        try {
            std::vector<domain::Variant> all_variants;

            while (!cancel_flag.load()) {
                auto maybe_batch = variant_queue.pop();
                if (!maybe_batch) break;  // queue closed and empty

                for (auto& v : *maybe_batch) {
                    all_variants.push_back(std::move(v));
                }
            }

            if (cancel_flag.load()) return;

            // Sort by (chromosome, position) as required by spec
            std::sort(all_variants.begin(), all_variants.end());

            spdlog::info(
                "Inserting {} variants into database...",
                all_variants.size());

            // Single transaction for entire import
            repository_.begin_transaction();
            try {
                repository_.insert_batch(all_variants);
                repository_.commit();
            } catch (...) {
                repository_.rollback();
                throw;
            }

            spdlog::info("Insert complete.");

        } catch (...) {
            store_exception(std::current_exception());
        }
    });

    // ----------------------------------------------------------------
    // Join all threads
    // ----------------------------------------------------------------
    if (reader.joinable())  reader.join();
    if (closer.joinable())  closer.join();
    if (writer.joinable())  writer.join();

    // Re-throw first exception that occurred in any thread
    if (first_exception) {
        std::rethrow_exception(first_exception);
    }

    spdlog::info("Import pipeline completed successfully.");
}

}  // namespace vcf::pipeline