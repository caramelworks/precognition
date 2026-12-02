# Caramel Precognition

Live validation for Caramel HTTP requests — C++ port of [Laravel Precognition](https://laravel.com/docs/precognition).

Clients send requests with the `Precognition: true` header and receive validation results without triggering side effects:
- **422** — validation failed, JSON error body with field messages
- **204** — validation passed

## Install

```bash
caramel install precognition
```

## Quick Start

### 1. Register middleware globally or per-route

```cpp
#include <caramel/precognition/precognition.hpp>

// Global — applies to all routes
app.use(caramel::precognition::HandlePrecognitiveRequests{});

// Or per-route (register with router)
router.post("/register", handler)
      .middleware(caramel::precognition::HandlePrecognitiveRequests{});
```

### 2. Write handlers normally — validation is intercepted automatically

```cpp
router.post("/register", [](Request& req, Response& res) {
    // Validation runs; on precognitive requests it short-circuits here.
    auto data = req.validate({
        {"name",  {"required", "max:255"}},
        {"email", {"required", "email"}},
    });

    // Side effects are skipped on precognitive requests because
    // next() already returned 204 or 422 to the client.
    User::create(data);
    res.json({{"message", "Registered!"}});
});
```

### 3. Guard explicit side effects

```cpp
#include <caramel/precognition/validation_handler.hpp>

router.post("/contact", [](Request& req, Response& res) {
    auto data = req.validate({{"message", {"required"}}});

    // Only run side effects for real (non-precognitive) requests.
    if (!caramel::precognition::is_precognitive(req)) {
        Mailer::send(data["message"]);
    }

    res.json({{"sent", true}});
});
```

## Protocol

| Header | Description |
|--------|-------------|
| `Precognition: true` (request) | Marks request as a validation probe |
| `Precognition-Validate-Only: field1,field2` (request) | Only return errors for listed fields |
| `Precognition: true` (response) | Confirms server handled precognition |
| `Precognition-Success: true` (response) | Present on 204 success response |
| `Vary: Precognition` (response) | Cache directive |

## Components

| File | Purpose |
|------|---------|
| `middleware.hpp` | `HandlePrecognitiveRequests` — intercepts probes |
| `validation_handler.hpp` | `is_precognitive()`, `validate_only_fields()` helpers |
| `response_builder.hpp` | `ResponseBuilder::success()` / `validation_error()` |
| `config.hpp` | `Config` — supported HTTP methods |
| `service_provider.hpp` | `PrecognitionServiceProvider` |
| `precognition.hpp` | Aggregate include |
