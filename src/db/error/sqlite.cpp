#include <kouta/db/error/sqlite.hpp>

#include <soci/version.h>

// SOCI 4.1.1 introduced the backend-agnostic error accessors on soci::soci_error. Older releases, such as the
// SOCI 4.0.x series packaged by Debian, only expose the SQLite error code through soci::sqlite3_soci_error, which
// requires including the SQLite backend header.
#if SOCI_VERSION < 400101
#include <soci/sqlite3/soci-sqlite3.h>
#endif

namespace kouta::db::error::sqlite
{
    namespace
    {
        /// @brief SQLite primary result code for constraint violations (`SQLITE_CONSTRAINT`).
        constexpr int SQLITE_BACKEND_CONSTRAINT_ERROR{19};

        /// @brief Translate a SQLite primary result code into a Kouta result code.
        ///
        /// @param[in] backend_error            SQLite primary result code.
        ///
        /// @returns Pair containing the translated result code and error detail.
        std::pair<ResultCode, int> classify_error(int backend_error)
        {
            switch (backend_error)
            {
            case SQLITE_BACKEND_CONSTRAINT_ERROR:
                return std::make_pair(ResultCode::ConstraintViolation, 0);

            default:
                return std::make_pair(ResultCode::DatabaseBackendError, backend_error);
            }
        }
    }  // namespace

    std::pair<ResultCode, int> SqliteErrorHandler::handle(const soci::soci_error* e) const
    {
        try
        {
#if SOCI_VERSION >= 400101
            if (e == nullptr || e->get_backend_name() != "sqlite3")
            {
                return std::make_pair(ResultCode::UnknownError, -1);
            }

            // According to the source code of the SQLite backend in SOCI:
            //
            // Primary result is contained in the least significant 8 bits of the
            // SQLite extended result.
            int backend_error{e->get_backend_error_code() & 0xFF};

            return classify_error(backend_error);
#else
            if (e == nullptr)
            {
                return std::make_pair(ResultCode::UnknownError, -1);
            }

            const soci::sqlite3_soci_error* specialized{dynamic_cast<const soci::sqlite3_soci_error*>(e)};
            if (specialized == nullptr)
            {
                return std::make_pair(ResultCode::UnknownError, -1);
            }

            return classify_error(specialized->result());
#endif
        }
        catch (...)
        {
            return std::make_pair(ResultCode::UnknownError, -1);
        }
    }
}  // namespace kouta::db::error::sqlite
