#pragma once
// caramel/precognition/middleware.hpp — HandlePrecognitiveRequests middleware.
//
// Intercepts HTTP requests that carry the "Precognition: true" header and
// runs the route handler in "validation-only" mode:
//
//   • ValidationException thrown  → 422 JSON response with field errors
//   • No exception                → 204 No Content (validation passed)
//
// If the client sends "Precognition-Validate-Only: field1,field2" only errors
// for those fields are included in the 422 body.
//
// Usage:
//   app.use(caramel::precognition::HandlePrecognitiveRequests{});
//
// Or per-route:
//   router.post("/register", handler).middleware(
//       caramel::precognition::HandlePrecognitiveRequests{});

#include <caramel/http.hpp>
#include <caramel/validation/validator.hpp>
#include <caramel/precognition/config.hpp>
#include <caramel/precognition/response_builder.hpp>
#include <caramel/precognition/validation_handler.hpp>

namespace caramel::precognition {

// ---------------------------------------------------------------------------
// HandlePrecognitiveRequests
// ---------------------------------------------------------------------------
class HandlePrecognitiveRequests {
  public:
    explicit HandlePrecognitiveRequests(Config cfg = {}) : config_(std::move(cfg)) {}

    Response operator()(const Request& req, const Application::Next& next) const {
        // Only intercept if the client sends "Precognition: true".
        if (req.header("precognition") != "true")
            return next();

        // Check whether the HTTP method is supported.
        bool supported = false;
        for (const auto& m : config_.supported_methods) {
            if (m == req.method) { supported = true; break; }
        }
        if (!supported) {
            // Forward non-precognition-eligible methods as-is.
            return next();
        }

        // Parse field filter from optional header.
        const std::vector<std::string> only_fields = validate_only_fields(req);

        // Run the full route handler; catch ValidationException.
        try {
            [[maybe_unused]] auto resp = next();
            // Handler completed without validation failure → validation passed.
            return ResponseBuilder::success();
        } catch (const ValidationException& ex) {
            return ResponseBuilder::validation_error(ex.errors(), only_fields);
        }
        // Any other exception propagates normally.
    }

  private:
    Config config_;
};

} // namespace caramel::precognition
