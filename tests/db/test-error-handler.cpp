#include <gtest/gtest.h>

#include <soci/error.h>

#include <kouta/db/error/sqlite.hpp>

namespace kouta::tests::db
{
    using namespace kouta::db;

    /// @brief Test the SQLite error handler with a core SOCI error.
    ///
    /// @details
    /// The test succeeds if generic SOCI errors are not classified as SQLite-specific errors.
    TEST(DbTest, CoreError)
    {
        soci::soci_error error{"core error"};

        const std::pair<ResultCode, int> result{error::sqlite::handler(&error)};

        ASSERT_EQ(result.first, ResultCode::UnknownError);
        ASSERT_EQ(result.second, -1);
    }

    /// @brief Test the SQLite error handler with a null error pointer.
    ///
    /// @details
    /// The test succeeds if the handler reports an unknown error instead of dereferencing the null pointer.
    TEST(DbTest, NullError)
    {
        const std::pair<ResultCode, int> result{error::sqlite::handler(nullptr)};

        ASSERT_EQ(result.first, ResultCode::UnknownError);
        ASSERT_EQ(result.second, -1);
    }
}  // namespace kouta::tests::db
