#pragma once

#include <format>
#include <memory>

#include <soci/connection-pool.h>
#include <soci/error.h>
#include <soci/session.h>

#include <kouta/utils/logger-aware.hpp>

#include "client.hpp"
#include "error/backend-error-handler.hpp"
#include "result.hpp"

namespace kouta::db
{
    /// @brief Abstract database adapter definition.
    ///
    /// @details
    /// Derived classes gain access to the generic database connection pool, and also to automatic handling of general
    /// errors and logging capabilities.
    ///
    /// In the most basic scenario, there is a one-to-one relation between an adapter and a database table.
    class AbstractAdapter : public kouta::utils::LoggerAware
    {
    public:
        /// @brief Database connection pool type.
        using Pool = soci::connection_pool;

        /// @brief Backend-specific error handler pointer type.
        using BackendErrorHandlerPtr = std::shared_ptr<error::BackendErrorHandler>;

        /// @brief Default constructor.
        AbstractAdapter();

        // Copyable
        AbstractAdapter(const AbstractAdapter&) = default;
        AbstractAdapter& operator=(const AbstractAdapter&) = default;

        // Movable
        AbstractAdapter(AbstractAdapter&&) = default;
        AbstractAdapter& operator=(AbstractAdapter&&) = default;

        virtual ~AbstractAdapter() = default;

        /// @brief Set the internal pointer to the client to use in order to connect to the database.
        ///
        /// @warning
        /// It is dangerous to modify the client while the adapter is performing work.
        ///
        /// @param[in] client           Pointer to the client. Set to `nullptr` to disable the adapter.
        void set_client(Client* client);

        /// @brief Set the specialized backend error handler.
        ///
        /// @details
        /// The handler should perform the appropriate conversions in order to obtain the backend-specific error code
        /// from SOCI. See @ref error::BackendErrorHandler for details.
        ///
        /// The handler is shared with the adapter and may be reused across adapters. Passing an empty pointer will
        /// cause the adapter to use the default behavior, reporting unknown errors as @ref ResultCode::UnknownError
        /// with detail `0`.
        ///
        /// @param[in] handler              Handler to use. Set to `nullptr` or an empty pointer to restore the default
        ///                                 handler.
        void set_backend_error_handler(BackendErrorHandlerPtr handler);

    protected:
        /// @brief Obtain a pointer to the client.
        ///
        /// @note The client must have been initialized beforehand via the @ref set_client() method.
        ///
        /// @returns Pointer to the client if initialized, `nullptr` otherwise.
        Client* client();

        /// @brief Obtain a pointer to the connection pool.
        ///
        /// @note The client must have been initialized beforehand via the @ref set_client() method.
        ///
        /// @returns Pointer to the connection pool if initialized, `nullptr` otherwise.
        Pool* pool();

        /// @brief Run a query/statement through the pool.
        ///
        /// @details
        /// This method retrieves a session from the connection pool and passes it as the only argument to the provided
        /// functor. Said functor is expected to return an appropriate @ref Result object.
        ///
        /// In addition, common errors will be transformed into their appropriate @ref ResultCode values, so that
        /// callers need only implement the logic related to the queries themselves. However, more specific cases will
        /// need to be handled via a backend error handler object that should be registered via @ref
        /// set_backend_error_handler.
        ///
        /// This method is re-entrant thanks to the session leasing mechanism implemented by the client, which will
        /// always return the same session when there is an existing lease for the current thread. However, there may be
        /// side effects regarding the state of the session if it is used to perform several queries or transactions in
        /// parallel. It is the responsibility of the developer to make sure that never happens.
        ///
        /// @note If the client has not been initialized, no query will be executed.
        ///
        /// @tparam TFunctor            Functor/Lambda to execute. Must receive a reference to a session as argument.
        ///
        /// @param[in] functor          Functor to invoke with the retrieved session.
        ///
        /// @returns Database @ref Result object.
        template<class TFunctor>
        std::invoke_result_t<TFunctor, soci::session&> session_run(TFunctor&& functor)
        {
            if (m_client == nullptr)
            {
                log_error("Database client was not initialized");
                return {ResultCode::ConnectionError};
            }

            try
            {
                Client::SessionLease session{m_client->lease_session()};

                if (!session)
                {
                    // Could not lease a session
                    log_error("Could not lease session from client");
                    return {ResultCode::ConnectionError};
                }

                return functor(*session);
            }
            catch (const soci::soci_error& e)
            {
                log_error(std::format("Session error: {}", e.what()));

                // Handle common errors
                ResultCode code;
                int error_detail{};

                switch (e.get_error_category())
                {
                case soci::soci_error::connection_error:
                    code = ResultCode::ConnectionError;
                    break;
                case soci::soci_error::invalid_statement:
                    code = ResultCode::InvalidStatement;
                    break;
                case soci::soci_error::no_privilege:
                    code = ResultCode::PermissionError;
                    break;
                case soci::soci_error::no_data:
                    code = ResultCode::NotFound;
                    break;
                case soci::soci_error::constraint_violation:
                    code = ResultCode::ConstraintViolation;
                    break;
                case soci::soci_error::unknown_transaction_state:
                    code = ResultCode::TransactionError;
                    break;
                case soci::soci_error::system_error:
                    code = ResultCode::SystemError;
                    break;
                case soci::soci_error::unknown:
                    // May be a backend-specific error
                    if (m_backend_error_handler)
                    {
                        const std::pair<ResultCode, int> specialized{m_backend_error_handler->handle(&e)};
                        code = specialized.first;
                        error_detail = specialized.second;
                    }
                    else
                    {
                        code = ResultCode::UnknownError;
                    }
                    break;
                default:
                    code = ResultCode::UnknownError;
                    break;
                }

                return {code, error_detail};
            }
            catch (const std::runtime_error& e)
            {
                log_error(std::format("Runtime error encountered: {}", e.what()));

                return {ResultCode::UnknownError};
            }
            catch (const std::exception& e)
            {
                log_error(std::format("Standard exception encountered: {}", e.what()));

                return {ResultCode::UnknownError};
            }
            catch (...)
            {
                log_error("Unknown exception encountered");

                return {ResultCode::UnknownError};
            }
        }

    private:
        /// @brief Pointer to the database client used.
        Client* m_client;

        /// @brief Backend-specific error handler.
        BackendErrorHandlerPtr m_backend_error_handler;
    };
}  // namespace kouta::db
