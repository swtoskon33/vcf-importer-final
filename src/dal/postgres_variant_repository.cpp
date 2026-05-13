#include "dal/postgres_variant_repository.h"

#include <pqxx/pqxx>
#include <nlohmann/json.hpp>

#include "core/error.h"
#include "parsing/variant_json_serializer.h"

namespace vcf::dal {

// ----------------------------------------------------------------
// Impl (hides pqxx from the header)
// ----------------------------------------------------------------

struct PostgresVariantRepository::Impl {
    pqxx::connection                    conn;
    std::unique_ptr<pqxx::work>         txn;
    vcf::parsing::VariantJsonSerializer serializer;

    explicit Impl(const std::string& conn_str)
        : conn(conn_str) {}
};

// ----------------------------------------------------------------
// Constructor / Destructor
// ----------------------------------------------------------------

PostgresVariantRepository::PostgresVariantRepository(
    const PostgresConfig& config)
{
    try {
        impl_ = std::make_unique<Impl>(config.connection_string());
    } catch (const std::exception& e) {
        throw DalError(
            std::string("Failed to connect to PostgreSQL: ") + e.what());
    }
}

PostgresVariantRepository::~PostgresVariantRepository() {
    if (impl_ && impl_->txn) {
        try { impl_->txn->abort(); } catch (...) {}
    }
}

// ----------------------------------------------------------------
// Schema
// ----------------------------------------------------------------

void PostgresVariantRepository::init_schema() {
    try {
        pqxx::work txn(impl_->conn);

        txn.exec(R"(
            CREATE TABLE IF NOT EXISTS variants (
                id         BIGSERIAL PRIMARY KEY,
                chromosome INTEGER   NOT NULL,
                position   BIGINT    NOT NULL,
                ref        TEXT      NOT NULL,
                alt        TEXT      NOT NULL,
                data       JSONB     NOT NULL
            )
        )");

        txn.exec(R"(
            CREATE INDEX IF NOT EXISTS idx_variants_chrom_pos
                ON variants (chromosome, position)
        )");

        txn.commit();
    } catch (const std::exception& e) {
        throw DalError(
            std::string("init_schema failed: ") + e.what());
    }
}

// ----------------------------------------------------------------
// Transaction management
// ----------------------------------------------------------------

void PostgresVariantRepository::begin_transaction() {
    if (impl_->txn) {
        throw DalError("Transaction already in progress");
    }
    try {
        impl_->txn = std::make_unique<pqxx::work>(impl_->conn);
    } catch (const std::exception& e) {
        throw DalError(
            std::string("begin_transaction failed: ") + e.what());
    }
}

void PostgresVariantRepository::commit() {
    if (!impl_->txn) {
        throw DalError("No active transaction to commit");
    }
    try {
        impl_->txn->commit();
        impl_->txn.reset();
    } catch (const std::exception& e) {
        throw DalError(
            std::string("commit failed: ") + e.what());
    }
}

void PostgresVariantRepository::rollback() {
    if (!impl_->txn) return;
    try {
        impl_->txn->abort();
        impl_->txn.reset();
    } catch (const std::exception& e) {
        throw DalError(
            std::string("rollback failed: ") + e.what());
    }
}

// ----------------------------------------------------------------
// Insert
// ----------------------------------------------------------------

void PostgresVariantRepository::insert_batch(
    std::span<const domain::Variant> batch)
{
    if (!impl_->txn) {
        throw DalError("insert_batch called without active transaction");
    }
    if (batch.empty()) return;

    try {
        static bool prepared = false;
        if (!prepared) {
            impl_->conn.prepare(
                "insert_variant",
                "INSERT INTO variants "
                "(chromosome, position, ref, alt, data) "
                "VALUES ($1, $2, $3, $4, $5)"
            );
            prepared = true;
        }

        for (const auto& v : batch) {
            std::string json = impl_->serializer.serialize(v);

            #if defined(__clang__)
            #pragma clang diagnostic push
            #pragma clang diagnostic ignored "-Wdeprecated-declarations"
            #elif defined(__GNUC__)
            #pragma GCC diagnostic push
            #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
            #endif

            impl_->txn->exec_prepared(
                "insert_variant",
                v.chromosome.as_int(),
                v.position,
                v.ref,
                v.alt,
                json
            );

            #if defined(__clang__)
            #pragma clang diagnostic pop
            #elif defined(__GNUC__)
            #pragma GCC diagnostic pop
            #endif
        }
    } catch (const DalError&) {
        throw;
    } catch (const std::exception& e) {
        throw DalError(
            std::string("insert_batch failed: ") + e.what());
    }
}

}  // namespace vcf::dal