#pragma once

#include <memory>
#include <string>

#include "dal/i_variant_repository.h"

// Forward declare to avoid exposing pqxx in headers
namespace pqxx { class connection; }

namespace vcf::dal {

struct PostgresConfig {
    std::string host;
    std::string port;
    std::string dbname;
    std::string user;
    std::string password;

    std::string connection_string() const {
        return "host="     + host     +
               " port="    + port     +
               " dbname="  + dbname   +
               " user="    + user     +
               " password="+ password;
    }
};

class PostgresVariantRepository : public IVariantRepository {
public:
    explicit PostgresVariantRepository(const PostgresConfig& config);
    ~PostgresVariantRepository() override;

    void init_schema()       override;
    void begin_transaction() override;
    void commit()            override;
    void rollback()          override;

    void insert_batch(std::span<const domain::Variant> batch) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vcf::dal