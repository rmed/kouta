#include <memory>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <soci/error.h>

#include <kouta/db/error/sqlite.hpp>
#include <kouta/utils/ilogger.hpp>

namespace kouta::tests::db
{
    using namespace kouta::db;

    class LoggerMock : public virtual utils::ILogger
    {
    public:
        MOCK_METHOD(void, debug, (std::string_view msg), (override));
        MOCK_METHOD(void, info, (std::string_view msg), (override));
        MOCK_METHOD(void, warning, (std::string_view msg), (override));
        MOCK_METHOD(void, error, (std::string_view msg), (override));
        MOCK_METHOD(void, critical, (std::string_view msg), (override));
    };

    class LoggingErrorHandler : public error::BackendErrorHandler
    {
    public:
        std::pair<ResultCode, int> handle(const soci::soci_error* /*e*/) const override
        {
            log_error("Custom backend error");
            return std::make_pair(ResultCode::AdapterError, 1);
        }
    };

    /// @brief Test the SQLite error handler with a core SOCI error.
    ///
    /// @details
    /// The test succeeds if generic SOCI errors are not classified as SQLite-specific errors.
    TEST(DbTest, CoreError)
    {
        error::sqlite::SqliteErrorHandler handler{};
        soci::soci_error error{"core error"};

        const std::pair<ResultCode, int> result{handler.handle(&error)};

        ASSERT_EQ(result.first, ResultCode::UnknownError);
        ASSERT_EQ(result.second, -1);
    }

    /// @brief Test the SQLite error handler with a null error pointer.
    ///
    /// @details
    /// The test succeeds if the handler reports an unknown error instead of dereferencing the null pointer.
    TEST(DbTest, NullError)
    {
        error::sqlite::SqliteErrorHandler handler{};

        const std::pair<ResultCode, int> result{handler.handle(nullptr)};

        ASSERT_EQ(result.first, ResultCode::UnknownError);
        ASSERT_EQ(result.second, -1);
    }

    /// @brief Test a backend error handler can log messages through its logger.
    ///
    /// @details
    /// The test succeeds if messages emitted from @ref error::BackendErrorHandler::handle() reach the configured
    /// logger.
    TEST(DbTest, HandlerLogsError)
    {
        LoggerMock logger{};
        LoggingErrorHandler handler{};
        handler.set_logger(&logger);

        EXPECT_CALL(logger, error("Custom backend error")).Times(1);

        const std::pair<ResultCode, int> result{handler.handle(nullptr)};

        ASSERT_EQ(result.first, ResultCode::AdapterError);
        ASSERT_EQ(result.second, 1);
    }

    /// @brief Test a backend error handler without a logger.
    ///
    /// @details
    /// The test succeeds if logging from a handler with no configured logger is safely discarded.
    TEST(DbTest, HandlerWithoutLogger)
    {
        LoggingErrorHandler handler{};

        const std::pair<ResultCode, int> result{handler.handle(nullptr)};

        ASSERT_EQ(result.first, ResultCode::AdapterError);
        ASSERT_EQ(result.second, 1);
    }
}  // namespace kouta::tests::db
