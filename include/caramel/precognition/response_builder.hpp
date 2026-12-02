#pragma once
// caramel/precognition/response_builder.hpp — Build precognition protocol responses.
//
// Two outcomes for a precognitive request:
//   • Validation fails  → 422 Unprocessable Entity with JSON error body
//   • Validation passes → 204 No Content
//
// Both responses include the standard Precognition headers.

#include <caramel/http.hpp>
#include <caramel/validation/validator.hpp>
#include <sstream>
#include <string>
#include <vector>

namespace caramel::precognition {

// ---------------------------------------------------------------------------
// ResponseBuilder
// ---------------------------------------------------------------------------
class ResponseBuilder {
  public:
    // Build a 422 response from a ValidationErrors object.
    // If `only_fields` is non-empty, only errors for those fields are included.
    static Response validation_error(
            const ValidationErrors& errors,
            const std::vector<std::string>& only_fields = {})
    {
        auto err_map = errors.all();

        // Build a simple JSON object for the errors.
        std::ostringstream json;
        json << R"({"message":"The given data was invalid.","errors":{)";
        bool first_field = true;
        for (const auto& [field, messages] : err_map) {
            // If only_fields is specified, skip fields not in the list.
            if (!only_fields.empty()) {
                bool found = false;
                for (const auto& f : only_fields) {
                    if (f == field) { found = true; break; }
                }
                if (!found) continue;
            }
            if (!first_field) json << ',';
            first_field = false;
            json << '"' << json_escape(field) << R"(":[)";
            bool first_msg = true;
            for (const auto& msg : messages) {
                if (!first_msg) json << ',';
                first_msg = false;
                json << '"' << json_escape(msg) << '"';
            }
            json << ']';
        }
        json << "}}";

        Response resp = Response::json(json.str(), 422);
        apply_headers(resp);
        return resp;
    }

    // Build a 204 No Content success response.
    static Response success() {
        Response resp = Response::no_content();
        apply_headers(resp);
        resp.headers["Precognition-Success"] = "true";
        return resp;
    }

  private:
    static void apply_headers(Response& resp) {
        resp.headers["Precognition"] = "true";
        resp.headers["Vary"]         = "Precognition";
    }

    // Minimal JSON string escaping.
    static std::string json_escape(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (unsigned char c : s) {
            switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
            }
        }
        return out;
    }
};

} // namespace caramel::precognition
