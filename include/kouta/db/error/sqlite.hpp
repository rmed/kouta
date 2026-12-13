#pragma once

#include <utility>

#include <soci/error.h>
#include <soci/version.h>

#include <kouta/db/result-code.hpp>

#if SOCI_VERSION < 400101
#error "kouta::db backend error handlers require SOCI >= 4.1.1"
#endif

namespace kouta::db::error::sqlite
{
    namespace detail
    {
        /// @brief SQLite primary result code for constraint violations (`SQLITE_CONSTRAINT`).
        inline constexpr int SQLITE_BACKEND_CONSTRAINT_ERROR{19};
    }  // namespace detail

    /// @brief Handle SQLite backend errors.
    ///
    /// @details
    /// This function extracts the SQLite-specific error code through SOCI's backend-agnostic error interface, so
    /// that it can be used without linking against the SOCI SQLite backend.
    ///
    /// The pair of values are intended to be used by an adapter when building a @ref Result object.
    ///
    /// @param[in] e            Caught exception.
    ///
    /// @returns Pair of result code and SQLite-specific result code as returned by SOCI.
    inline std::pair<ResultCode, int> handler(const soci::soci_error* e)
    {
        try
        {
            if (e == nullptr || e->get_backend_name() != "sqlite3")
            {
                return std::make_pair(ResultCode::UnknownError, -1);
            }

            // According to the source code of the SQLite backend in SOCI:
            //
            // Primary result is contained in the least significant 8 bits of the
            // SQLite extended result.
            int backend_error{e->get_backend_error_code() & 0xFF};

            switch (backend_error)
            {
            case detail::SQLITE_BACKEND_CONSTRAINT_ERROR:
                return std::make_pair(ResultCode::ConstraintViolation, 0);

            default:
                return std::make_pair(ResultCode::DatabaseBackendError, backend_error);
            }
        }
        catch (...)
        {
            return std::make_pair(ResultCode::UnknownError, -1);
        }
    }
}  // namespace kouta::db::error::sqlite
