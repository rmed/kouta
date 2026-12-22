#pragma once

#include <utility>

#include <soci/error.h>

#include <kouta/db/result-code.hpp>
#include <kouta/utils/logger-aware.hpp>

namespace kouta::db::error
{
    /// @brief Base class for backend-specific error handlers.
    ///
    /// @details
    /// Backend error handlers translate exceptions raised by a database backend into a kouta::db @ref ResultCode and
    /// a backend-specific detail value. Handlers are registered on an @ref AbstractAdapter via
    /// @ref AbstractAdapter::set_backend_error_handler().
    ///
    /// Handlers derive from @ref kouta::utils::LoggerAware, so implementations can emit messages directly from
    /// @ref handle() using the protected `log_debug()`, `log_info()`, `log_warning()`, `log_error()`, and
    /// `log_critical()` methods. Configure the logger with `set_logger()`; the logger pointer is not owned and must
    /// remain valid during the lifetime of the handler.
    ///
    /// Instances may be shared between adapters and may be invoked concurrently from different threads. Implementations
    /// should therefore be thread-safe. Logger configuration is per handler; sharing a handler between adapters with
    /// different logger requirements is the caller's responsibility.
    class BackendErrorHandler : public kouta::utils::LoggerAware
    {
    public:
        /// @brief Default constructor.
        BackendErrorHandler() = default;

        BackendErrorHandler(const BackendErrorHandler&) = default;
        BackendErrorHandler& operator=(const BackendErrorHandler&) = default;

        BackendErrorHandler(BackendErrorHandler&&) = default;
        BackendErrorHandler& operator=(BackendErrorHandler&&) = default;

        virtual ~BackendErrorHandler() = default;

        /// @brief Handle a backend-specific SOCI error.
        ///
        /// @details
        /// This method is invoked for SOCI exceptions whose category is `soci::soci_error::unknown`, which may
        /// indicate a backend-specific error. Implementations should inspect the exception, including
        /// backend-specific subclasses when supported by the SOCI version, and translate it into a @ref ResultCode
        /// and a backend-specific detail value.
        ///
        /// The returned pair is used by the adapter when building a @ref Result object.
        ///
        /// @param[in] e            Caught exception. May be `nullptr`.
        ///
        /// @returns Pair containing the translated result code and backend-specific error detail.
        virtual std::pair<ResultCode, int> handle(const soci::soci_error* e) const = 0;
    };
}  // namespace kouta::db::error
