#pragma once

#include <stdexcept>
#include <string>

namespace vcf {

class VcfImporterError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ParseError : public VcfImporterError {
public:
    using VcfImporterError::VcfImporterError;
};

class DalError : public VcfImporterError {
public:
    using VcfImporterError::VcfImporterError;
};

class ConfigError : public VcfImporterError {
public:
    using VcfImporterError::VcfImporterError;
};

class PipelineError : public VcfImporterError {
public:
    using VcfImporterError::VcfImporterError;
};

}  // namespace vcf