#pragma once
// caramel/precognition/validation_handler.hpp — Validation without side effects.
//
// ValidationHandler wraps a callable so that only the validation step runs:
//
//   auto handler = [](Request& req) {
//       req.validate({{"name", {"required", "max:255"}}});
//       send_email(req.input("email")); // ← side effect, skipped on precognition
//   };
//
// The middleware calls next(), which will trigger the user's route handler.
// Because next() throws ValidationException on failure, any code after the
// validate() call is never reached.  On success the middleware replaces the
// response with 204 before it is returned to the client.
//
// For handlers that need to explicitly guard side-effects, provide a helper:
//
//   if (!caramel::precognition::is_precognitive(req)) {
//       send_email(req.input("email"));
//   }

#include <caramel/http.hpp>
#include <string>

namespace caramel::precognition {

// ---------------------------------------------------------------------------
// is_precognitive — check whether a request is a precognitive validation probe
// ---------------------------------------------------------------------------
inline bool is_precognitive(const Request& req) {
    return req.header("precognition") == "true";
}

// ---------------------------------------------------------------------------
// validate_only_fields — parse the Precognition-Validate-Only header
//   "name,email,age" → {"name", "email", "age"}
// ---------------------------------------------------------------------------
inline std::vector<std::string> validate_only_fields(const Request& req) {
    std::vector<std::string> fields;
    std::string header = req.header("precognition-validate-only");
    if (header.empty()) return fields;

    std::istringstream ss(header);
    std::string field;
    while (std::getline(ss, field, ',')) {
        // Trim whitespace.
        auto start = field.find_first_not_of(" \t");
        auto end   = field.find_last_not_of(" \t");
        if (start != std::string::npos)
            fields.push_back(field.substr(start, end - start + 1));
    }
    return fields;
}

} // namespace caramel::precognition
