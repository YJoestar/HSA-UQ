#pragma once

#include "hsa/configuration.hpp"
#include "hsa/pipeline.hpp"
#include "hsa/robustness.hpp"

#include <string>
#include <vector>

namespace hsa {

struct MethodAssessment {
    std::string method;
    PipelineResult pipeline;
};

struct MethodComparison {
    bool available{false};
    double linear_hot_spot_range_mpa{0.0};
    double quadratic_hot_spot_range_mpa{0.0};
    double sigma_difference_mpa{0.0};
    double sigma_relative_difference_percent{0.0};
    double linear_damage{0.0};
    double quadratic_damage{0.0};
    double damage_difference{0.0};
    double damage_relative_difference_percent{0.0};
};

struct AssessmentResult {
    std::string assessment_id;
    AssessmentConfiguration configuration;
    std::string dataset_path;
    std::string configuration_path;
    std::string configuration_sha256;
    std::string dataset_sha256;
    std::size_t sample_count{0};
    std::string primary_method;
    std::vector<MethodAssessment> methods;
    std::vector<RobustnessResult> robustness;
    std::vector<std::string> warnings;
    std::string software_version;
    std::string compiler;
    std::string build_type;

    [[nodiscard]] const MethodAssessment* method(const std::string& id) const;
    [[nodiscard]] const MethodAssessment* primary() const;
    [[nodiscard]] MethodComparison comparison() const;
};

class AssessmentService {
public:
    [[nodiscard]] Result<AssessmentResult> run(const AssessmentConfiguration& configuration,
                                               const StressDataset& dataset) const;

    [[nodiscard]] Result<AssessmentResult> run(const AssessmentConfiguration& configuration,
                                               const StressDataset& dataset,
                                               const std::string& datasetPath,
                                               const std::string& configurationPath,
                                               const std::string& configSha256,
                                               const std::string& datasetSha256) const;
};

} // namespace hsa
