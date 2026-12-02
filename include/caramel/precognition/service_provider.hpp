#pragma once
// caramel/precognition/service_provider.hpp — Precognition service provider.
//
// Auto-registered via caramel install precognition.
// Binds the default configuration and optionally registers the middleware.

#include <caramel/service_provider.hpp>
#include <caramel/precognition/config.hpp>
#include <caramel/precognition/middleware.hpp>
#include <memory>

namespace caramel::precognition {

class PrecognitionServiceProvider : public ServiceProvider {
  public:
    void register_services(Container& container) override {
        container.singleton<Config>([](Container&) {
            return std::make_shared<Config>(default_config());
        });
    }

    void boot(Application& /*app*/) override {
        // Middleware is applied per-route or globally by the user:
        //   app.use(caramel::precognition::HandlePrecognitiveRequests{});
    }
};

} // namespace caramel::precognition
