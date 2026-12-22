#pragma once

#include <functional>
#include <initializer_list>
#include <sstream>
#include <string_view>
#include <vector>

#include "where-builder.hpp"

namespace kouta::db::query
{
    namespace query_builder_detail
    {
        /// @brief Sorting order.
        enum class Order : std::uint8_t
        {
            Ascending,
            Descending
        };
    }  // namespace query_builder_detail

    class QueryBuilder
    {
    public:
        /// @brief Type used to represent a pair with column and placeholder.
        using ColumnPair = std::pair<std::string_view, std::string_view>;

        /// @brief Sorting order.
        using Order = query_builder_detail::Order;

        // Default constructor
        QueryBuilder() = default;

        // Copyable
        QueryBuilder(const QueryBuilder& other);
        QueryBuilder& operator=(const QueryBuilder& other);

        // Movable
        QueryBuilder(QueryBuilder&&) = default;
        QueryBuilder& operator=(QueryBuilder&&) = default;

        virtual ~QueryBuilder() = default;

        /// @brief Retrieve the SQL query string
        std::string query() const;

        /// @brief Start building a SELECT query.
        ///
        /// @note This will discard any previous query.
        ///
        /// @param[in] table                Table from which to extract data.
        /// @param[in] columns              Set of columns to select. If empty, selects all columns.
        /// @{
        virtual QueryBuilder& select(std::string_view table, std::initializer_list<std::string_view> columns);
        virtual QueryBuilder& select(std::string_view table, const std::vector<std::string_view>& columns);
        /// @}

        /// @brief Start building an INSERT query.
        ///
        /// @details
        /// If the placeholder of a pair in @p columns is omitted/empty, the name of the column will be used by
        /// prepending `:`.
        ///
        /// @note This will discard any previous query.
        ///
        /// @param[in] table                Table in which to insert data.
        /// @param[in] columns              Set of columns to insert.
        /// @{
        virtual QueryBuilder& insert(std::string_view table, std::initializer_list<ColumnPair> columns);
        virtual QueryBuilder& insert(std::string_view table, const std::vector<ColumnPair>& columns);
        /// @}

        /// @brief Start building an UPDATE query.
        ///
        /// @details
        /// If the placeholder of a pair in @p columns is omitted/empty, the name of the column will be used by
        /// prepending `:`.
        ///
        /// @note This will discard any previous query.
        ///
        /// @param[in] table                Table in which to update data.
        /// @param[in] columns              Set of columns to update.
        /// @{
        virtual QueryBuilder& update(std::string_view table, std::initializer_list<ColumnPair> columns);
        virtual QueryBuilder& update(std::string_view table, const std::vector<ColumnPair>& columns);
        /// @}

        /// @brief Start building a DELETE query.
        ///
        /// @note This will discard any previous query.
        ///
        /// @param[in] table                Table in which to delete data.
        virtual QueryBuilder& erase(std::string_view table);

        /// @brief Add a WHERE clause.
        ///
        /// @details
        /// This method expects a @p builder function that will receive a @ref WhereBuilder object that, after the
        /// builder function has been called, will result in the conditional clauses.
        ///
        /// @param[in] builder              Function in which the clause will be built. Receives a @ref WhereBuilder.
        QueryBuilder& where(std::function<void(WhereBuilder&)>&& builder);

        /// @brief Add a simple JOIN clause.
        ///
        /// @param[in] table            Name of the table to join.
        /// @param[in] condition        Joining condition. Set to empty string to have the database figure it out.
        virtual QueryBuilder& join(std::string_view table, std::string_view condition);

        /// @brief Add an ORDER BY clause.
        ///
        /// @param[in] ordering             Pairs of column name and order for the specified column.
        /// @{
        virtual QueryBuilder& order_by(std::initializer_list<std::pair<std::string_view, Order>> ordering);
        virtual QueryBuilder& order_by(const std::vector<std::pair<std::string_view, Order>>& ordering);
        /// @}

        /// @brief Limit the number of results in a query.
        ///
        /// @details
        /// This method assumes that the backend supports LIMIT clauses. However, it might need to be
        /// overriden in order to adapt it to backend-specific behaviour.
        ///
        /// @param[in] max_rows         Maximum number of rows to retrieve.
        virtual QueryBuilder& limit(std::size_t max_rows);

        /// @brief Paginate a query.
        ///
        /// @details
        /// This method assumes that the backend supports LIMIT and OFFSET clauses. However, it might need to be
        /// overriden in order to adapt it to backend-specific behaviour.
        ///
        /// @param[in] page             Page index to fetch (zero-indexed).
        /// @param[in] page_size        Number of items to fit in a page (at most).
        virtual QueryBuilder& paginate(std::size_t page, std::size_t page_size);

    protected:
        /// @brief Built query.
        std::ostringstream m_query;
    };
}  // namespace kouta::db::query
