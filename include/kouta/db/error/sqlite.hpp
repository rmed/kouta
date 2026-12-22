#pragma once

#include <utility>

#include <kouta/db/error/backend-error-handler.hpp>

namespace kouta::db::error::sqlite
{
    /// @brief Backend error handler for SOCI's SQLite3 backend.
    ///
    /// @details
    /// This handler translates SQLite-specific errors into kouta::db @ref ResultCode values. SQLite constraint
    /// violations (`SQLITE_CONSTRAINT`) are reported as @ref ResultCode::ConstraintViolation. Any other SQLite error
    /// is reported as @ref ResultCode::DatabaseBackendError with the SQLite error code as detail. A `nullptr` error or
    /// an error from another backend is reported as @ref ResultCode::UnknownError with detail `-1`.
    ///
    /// The handler is provided in the separate `kouta::db::sqlite` library (`kouta_db_sqlite`) for compatibility with
    /// both SOCI 4.0.x and SOCI 4.1.x. Starting with SOCI 4.1.1, SOCI exposes the backend name and error code through
    /// its backend-agnostic error interface. Older releases such as SOCI 4.0.3 do not provide this interface,
    /// so the handler has to inspect `soci::sqlite3_soci_error` directly. In that case `kouta_db_sqlite` must be built
    /// and linked against the SOCI SQLite backend. Applications do not need to include
    /// `<soci/sqlite3/soci-sqlite3.h>` or link the SQLite backend directly; linking `kouta::db::sqlite` is enough.
    ///
    /// Like all backend error handlers, this class derives from @ref kouta::utils::LoggerAware and can be configured
    /// with `set_logger()` independently of the adapter.
    ///
    /// Register the handler on an adapter via @ref AbstractAdapter::set_backend_error_handler():
    ///
    /// @code{.cpp}
    /// auto handler = std::make_shared<kouta::db::error::sqlite::SqliteErrorHandler>();
    /// handler->set_logger(&logger);
    /// adapter.set_backend_error_handler(handler);
    /// @endcode
    class SqliteErrorHandler : public BackendErrorHandler
    {
    public:
        /// @brief Default constructor.
        SqliteErrorHandler() = default;

        /// @brief Handle a SQLite backend error.
        ///
        /// @details
        /// On SOCI 4.1.1 and newer, the error is inspected through SOCI's backend-agnostic error interface. On older
        /// SOCI releases, the error is cast to `soci::sqlite3_soci_error` to retrieve the SQLite result code.
        ///
        /// @param[in] e            Caught exception. May be `nullptr`.
        ///
        /// @returns Pair containing the translated result code and SQLite error code as detail. Returns
        ///          @ref ResultCode::UnknownError and `-1` if the error is not a SQLite error or cannot be inspected.
        std::pair<ResultCode, int> handle(const soci::soci_error* e) const override;
    };
}  // namespace kouta::db::error::sqlite
