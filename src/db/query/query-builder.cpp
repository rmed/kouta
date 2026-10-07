#include "kouta/db/query/query-builder.hpp"

namespace kouta::db::query
{
    QueryBuilder::QueryBuilder(const QueryBuilder& other)
    {
        m_query.str("");
        m_query << other.m_query.str();
    }

    QueryBuilder& QueryBuilder::operator=(const QueryBuilder& other)
    {
        m_query.str("");
        m_query << other.m_query.str();

        return *this;
    }

    std::string QueryBuilder::query() const
    {
        std::string query{m_query.str()};

        // Trim trailing whitespaces
        query.erase(
            std::find_if(
                query.rbegin(),
                query.rend(),
                [](unsigned char c)
                {
                    return !std::isspace(c);
                })
                .base(),
            query.end());

        return query;
    }

    QueryBuilder& QueryBuilder::select(std::string_view table, std::initializer_list<std::string_view> columns)
    {
        return select(table, std::vector<std::string_view>{columns});
    }

    QueryBuilder& QueryBuilder::select(std::string_view table, const std::vector<std::string_view>& columns)
    {
        m_query = std::ostringstream{};

        m_query << "SELECT ";

        if (columns.empty())
        {
            m_query << "*";
        }
        else
        {
            std::size_t last_index{columns.size() - 1};

            for (std::size_t i{}; i < columns.size(); ++i)
            {
                m_query << columns[i];

                // Add comma to all except last
                if (i < last_index)
                {
                    m_query << ", ";
                }
            }
        }

        m_query << " FROM " << table;

        return *this;
    }

    QueryBuilder& QueryBuilder::insert(std::string_view table, std::initializer_list<ColumnPair> columns)
    {
        return insert(table, std::vector<ColumnPair>{columns});
    }

    QueryBuilder& QueryBuilder::insert(std::string_view table, const std::vector<ColumnPair>& columns)
    {
        m_query = std::ostringstream{};

        m_query << "INSERT INTO " << table << " (";

        // Columns
        std::size_t last_index{columns.size() - 1};

        for (std::size_t i{}; i < columns.size(); ++i)
        {
            m_query << columns[i].first;

            // Add comma to all except last
            if (i < last_index)
            {
                m_query << ", ";
            }
        }

        m_query << ") VALUES (";

        // Placeholders
        for (std::size_t i{}; i < columns.size(); ++i)
        {
            if (columns[i].second.empty())
            {
                // Use column name for placeholder
                m_query << ":" << columns[i].first;
            }
            else if (!columns[i].second.starts_with(":"))
            {
                // User forgot placeholder mark
                m_query << ":" << columns[i].second;
            }
            else
            {
                m_query << columns[i].second;
            }

            // Add comma to all except last
            if (i < last_index)
            {
                m_query << ", ";
            }
        }

        m_query << ") ";

        return *this;
    }

    QueryBuilder& QueryBuilder::update(std::string_view table, std::initializer_list<ColumnPair> columns)
    {
        return update(table, std::vector<ColumnPair>{columns});
    }

    QueryBuilder& QueryBuilder::update(std::string_view table, const std::vector<ColumnPair>& columns)
    {
        m_query = std::ostringstream{};

        m_query << "UPDATE " << table << " SET ";

        std::size_t last_index{columns.size() - 1};

        for (std::size_t i{}; i < columns.size(); ++i)
        {
            m_query << columns[i].first << " = ";

            if (columns[i].second.empty())
            {
                // Use column name for placeholder
                m_query << ":" << columns[i].first;
            }
            else if (!columns[i].second.starts_with(":"))
            {
                // User forgot placeholder mark
                m_query << ":" << columns[i].second;
            }
            else
            {
                m_query << columns[i].second;
            }

            // Add comma to all except last
            if (i < last_index)
            {
                m_query << ", ";
            }
        }

        return *this;
    }

    QueryBuilder& QueryBuilder::erase(std::string_view table)
    {
        m_query = std::ostringstream{};
        m_query << "DELETE FROM " << table;
        return *this;
    }

    QueryBuilder& QueryBuilder::where(std::function<void(WhereBuilder&)>&& builder)
    {
        WhereBuilder whereBuilder{};
        builder(whereBuilder);

        m_query << " WHERE " << whereBuilder.build();
        return *this;
    }

    QueryBuilder& QueryBuilder::join(std::string_view table, std::string_view condition)
    {
        m_query << " JOIN " << table;

        if (!condition.empty())
        {
            m_query << " ON " << condition;
        }

        return *this;
    }

    QueryBuilder& QueryBuilder::order_by(std::initializer_list<std::pair<std::string_view, Order>> ordering)
    {
        return order_by(std::vector<std::pair<std::string_view, Order>>{ordering});
    }

    QueryBuilder& QueryBuilder::order_by(const std::vector<std::pair<std::string_view, Order>>& ordering)
    {
        if (ordering.empty())
        {
            return *this;
        }

        m_query << " ORDER BY ";

        std::size_t last_index{ordering.size() - 1};

        for (std::size_t i{}; i < ordering.size(); ++i)
        {
            m_query << ordering[i].first << " " << ((ordering[i].second == Order::Descending) ? "DESC" : "ASC");

            // Add comma to all except last
            if (i < last_index)
            {
                m_query << ", ";
            }
        }

        return *this;
    }

    QueryBuilder& QueryBuilder::limit(std::size_t max_rows)
    {
        m_query << " LIMIT " << std::to_string(max_rows);
        return *this;
    }

    QueryBuilder& QueryBuilder::paginate(std::size_t page, std::size_t page_size)
    {
        m_query << " LIMIT " << std::to_string(page_size) << " OFFSET " << std::to_string(page * page_size);
        return *this;
    }
}  // namespace kouta::db::query
