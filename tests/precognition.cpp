#include <caramel/precognition/precognition.hpp>
#include <iostream>
#include <string>
#include <vector>

using namespace caramel;
using namespace caramel::precognition;

static int passed = 0;
static int failed = 0;

static void require(bool cond, const char* msg) {
    if (cond) { ++passed; std::cout << "  PASS: " << msg << "\n"; }
    else       { ++failed; std::cerr << "  FAIL: " << msg << "\n"; }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Build a minimal request with given headers and body.
static Request make_req(
    const std::string& method = "POST",
    const std::string& body   = "name=Alice&email=alice%40example.com",
    std::map<std::string, std::string, std::less<>> headers = {})
{
    Request req;
    req.method = method;
    req.path   = "/register";
    req.body   = body;
    req.headers = std::move(headers);
    if (!req.headers.count("content-type"))
        req.headers["content-type"] = "application/x-www-form-urlencoded";
    return req;
}

// Middleware that always passes validation (returns a 200 response).
static Application::Next make_success_handler() {
    return []() -> Response {
        return Response::ok("created");
    };
}

// Middleware that always fails validation.
static Application::Next make_validation_fail_handler(
    std::string field = "name", std::string rule = "required")
{
    return [field, rule]() -> Response {
        ValidationErrors errs;
        errs.add(field, field + " is required.");
        throw ValidationException(std::move(errs));
    };
}

// Middleware that fails validation for multiple fields.
static Application::Next make_multi_fail_handler() {
    return []() -> Response {
        ValidationErrors errs;
        errs.add("name",  "The name field is required.");
        errs.add("email", "The email must be a valid email address.");
        throw ValidationException(std::move(errs));
    };
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

void test_non_precognitive_request_passes_through() {
    std::cout << "\n[Non-precognitive passthrough]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req();
    // No Precognition header → next() is called and its response is returned.
    auto resp = mw(req, make_success_handler());
    require(resp.status == 200, "status is 200 for non-precognitive request");
    require(resp.body == "created", "body is passed through unchanged");
}

void test_precognitive_success_returns_204() {
    std::cout << "\n[Precognitive success → 204]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req("POST", "", {{"precognition", "true"}});
    auto resp = mw(req, make_success_handler());
    require(resp.status == 204, "status is 204 on validation success");
    require(resp.headers.count("Precognition") &&
            resp.headers.at("Precognition") == "true",
            "Precognition: true response header present");
    require(resp.headers.count("Vary") &&
            resp.headers.at("Vary") == "Precognition",
            "Vary: Precognition response header present");
    require(resp.headers.count("Precognition-Success") &&
            resp.headers.at("Precognition-Success") == "true",
            "Precognition-Success: true header present");
}

void test_precognitive_failure_returns_422() {
    std::cout << "\n[Precognitive failure → 422]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req("POST", "", {{"precognition", "true"}});
    auto resp = mw(req, make_validation_fail_handler());
    require(resp.status == 422, "status is 422 on validation failure");
    require(resp.content_type.find("application/json") != std::string::npos,
            "content-type is application/json");
    require(resp.body.find("\"errors\"") != std::string::npos,
            "body contains 'errors' key");
    require(resp.body.find("\"name\"") != std::string::npos,
            "body contains field name");
    require(resp.headers.count("Precognition") &&
            resp.headers.at("Precognition") == "true",
            "Precognition: true header present on 422");
    require(resp.headers.count("Vary"),
            "Vary header present on 422");
}

void test_validate_only_filters_errors() {
    std::cout << "\n[Precognition-Validate-Only filtering]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req("POST", "", {
        {"precognition",              "true"},
        {"precognition-validate-only", "name"}
    });
    // Handler fails on both name and email.
    auto resp = mw(req, make_multi_fail_handler());
    require(resp.status == 422, "status is 422");
    require(resp.body.find("\"name\"") != std::string::npos,
            "name errors are present");
    require(resp.body.find("\"email\"") == std::string::npos,
            "email errors are excluded (not in validate-only list)");
}

void test_validate_only_multiple_fields() {
    std::cout << "\n[Precognition-Validate-Only multiple fields]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req("POST", "", {
        {"precognition",              "true"},
        {"precognition-validate-only", "name, email"}
    });
    auto resp = mw(req, make_multi_fail_handler());
    require(resp.status == 422, "status is 422");
    require(resp.body.find("\"name\"") != std::string::npos,
            "name errors present");
    require(resp.body.find("\"email\"") != std::string::npos,
            "email errors present when both listed");
}

void test_unsupported_method_passes_through() {
    std::cout << "\n[Unsupported method (GET) passes through]\n";
    HandlePrecognitiveRequests mw;
    auto req = make_req("GET", "", {{"precognition", "true"}});
    auto resp = mw(req, make_success_handler());
    require(resp.status == 200, "GET with precognition header still passes through");
}

void test_is_precognitive_helper() {
    std::cout << "\n[is_precognitive() helper]\n";
    Request req_yes = make_req("POST", "", {{"precognition", "true"}});
    Request req_no  = make_req("POST", "", {});
    require(is_precognitive(req_yes), "is_precognitive() returns true when header present");
    require(!is_precognitive(req_no),  "is_precognitive() returns false when header absent");
}

void test_validate_only_fields_parser() {
    std::cout << "\n[validate_only_fields() parser]\n";
    Request req = make_req("POST", "", {
        {"precognition-validate-only", "name, email , age"}
    });
    auto fields = validate_only_fields(req);
    require(fields.size() == 3, "parsed 3 fields");
    require(fields[0] == "name",  "first field is 'name'");
    require(fields[1] == "email", "second field is 'email'");
    require(fields[2] == "age",   "third field is 'age'");

    Request req_empty = make_req();
    auto empty_fields = validate_only_fields(req_empty);
    require(empty_fields.empty(), "empty when header absent");
}

void test_response_builder_success() {
    std::cout << "\n[ResponseBuilder::success()]\n";
    auto resp = ResponseBuilder::success();
    require(resp.status == 204, "success() returns 204");
    require(resp.headers.at("Precognition") == "true", "Precognition header set");
    require(resp.headers.at("Vary") == "Precognition", "Vary header set");
    require(resp.headers.at("Precognition-Success") == "true",
            "Precognition-Success header set");
}

void test_response_builder_validation_error() {
    std::cout << "\n[ResponseBuilder::validation_error()]\n";
    ValidationErrors errs;
    errs.add("email", "The email field is required.");
    errs.add("email", "The email must be a valid email address.");
    auto resp = ResponseBuilder::validation_error(errs);
    require(resp.status == 422, "validation_error() returns 422");
    require(resp.body.find("\"email\"") != std::string::npos,
            "body contains email field");
    require(resp.body.find("\"message\"") != std::string::npos,
            "body contains message key");
    require(resp.headers.at("Precognition") == "true", "Precognition header set");
}

void test_config_defaults() {
    std::cout << "\n[Config defaults]\n";
    Config cfg = default_config();
    require(!cfg.supported_methods.empty(), "supported_methods not empty");
    bool has_post = false;
    for (const auto& m : cfg.supported_methods)
        if (m == "POST") { has_post = true; break; }
    require(has_post, "POST is a supported method");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main() {
    std::cout << "=== Precognition Unit Tests ===\n";

    test_non_precognitive_request_passes_through();
    test_precognitive_success_returns_204();
    test_precognitive_failure_returns_422();
    test_validate_only_filters_errors();
    test_validate_only_multiple_fields();
    test_unsupported_method_passes_through();
    test_is_precognitive_helper();
    test_validate_only_fields_parser();
    test_response_builder_success();
    test_response_builder_validation_error();
    test_config_defaults();

    std::cout << "\n=== Results: " << passed << " passed, " << failed << " failed ===\n";
    return failed > 0 ? 1 : 0;
}
