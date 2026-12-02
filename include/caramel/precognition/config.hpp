#pragma once
// caramel/precognition/config.hpp — Default configuration for Precognition.
//
// Precognition enables live validation: clients send requests with the
// "Precognition: true" header and receive validation results (422 on failure,
// 204 on success) without triggering side effects.

#include <string>
#include <vector>

namespace caramel::precognition {

struct Config {
    // HTTP methods that may carry precognitive validation requests.
    // Typically state-changing methods; GET/HEAD are excluded by default.
    std::vector<std::string> supported_methods = {"POST", "PUT", "PATCH", "DELETE"};

    // Header names used by the protocol.
    static constexpr const char* PRECOGNITION_HEADER        = "Precognition";
    static constexpr const char* VALIDATE_ONLY_HEADER       = "Precognition-Validate-Only";
    static constexpr const char* PRECOGNITION_SUCCESS_HEADER = "Precognition-Success";
};

// Default configuration instance.
inline Config default_config() {
    return Config{};
}

} // namespace caramel::precognition
