#include "kouta/db/query/condition-group.hpp"

namespace kouta::db::query
{
    ConditionGroup::ConditionGroup(const ConditionGroup& other)
    {
        m_has_conditions = other.m_has_conditions;
        m_conditions.str("");
        m_conditions << other.m_conditions.str();
    }

    ConditionGroup& ConditionGroup::operator=(const ConditionGroup& other)
    {
        m_has_conditions = other.m_has_conditions;
        m_conditions.str("");
        m_conditions << other.m_conditions.str();

        return *this;
    }

    ConditionGroup::operator bool() const noexcept
    {
        return m_has_conditions;
    }

    std::string ConditionGroup::build() const
    {
        return std::format("({})", m_conditions.str());
    }

    ConditionGroup& ConditionGroup::and_(std::string_view condition)
    {
        if (m_has_conditions)
        {
            m_conditions << " AND ";
        }

        m_conditions << condition;
        m_has_conditions = true;

        return *this;
    }

    ConditionGroup& ConditionGroup::and_(std::string_view item, std::string_view condition, const ValueType& value)
    {
        if (m_has_conditions)
        {
            m_conditions << " AND ";
        }

        m_conditions << item << " " << condition << " " << parse_value_type(value);
        m_has_conditions = true;

        return *this;
    }

    ConditionGroup& ConditionGroup::or_(std::string_view condition)
    {
        if (m_has_conditions)
        {
            m_conditions << " OR ";
        }

        m_conditions << condition;
        m_has_conditions = true;

        return *this;
    }

    ConditionGroup& ConditionGroup::or_(std::string_view item, std::string_view condition, const ValueType& value)
    {
        if (m_has_conditions)
        {
            m_conditions << " OR ";
        }

        m_conditions << item << " " << condition << " " << parse_value_type(value);
        m_has_conditions = true;

        return *this;
    }

    ConditionGroup& ConditionGroup::in(std::string_view column, std::initializer_list<ValueType> values)
    {
        return in(column, std::vector<ValueType>{values});
    }

    ConditionGroup& ConditionGroup::in(std::string_view column, const std::vector<ValueType>& values)
    {
        if (m_has_conditions)
        {
            m_conditions << " AND ";
        }

        m_has_conditions = true;

        m_conditions << column << " IN (";

        std::size_t last_index = values.size() - 1;

        for (std::size_t i{}; i < values.size(); ++i)
        {
            m_conditions << parse_value_type(values[i]);

            if (i < last_index)
            {
                // Add comma to all except last
                m_conditions << ", ";
            }
        }

        m_conditions << ")";
        return *this;
    }

    ConditionGroup& ConditionGroup::not_in(std::string_view column, std::initializer_list<ValueType> values)
    {
        return not_in(column, std::vector<ValueType>{values});
    }

    ConditionGroup& ConditionGroup::not_in(std::string_view column, const std::vector<ValueType>& values)
    {
        if (m_has_conditions)
        {
            m_conditions << " AND ";
        }

        m_has_conditions = true;

        m_conditions << column << " NOT IN (";

        std::size_t last_index = values.size() - 1;

        for (std::size_t i{}; i < values.size(); ++i)
        {
            m_conditions << parse_value_type(values[i]);

            if (i < last_index)
            {
                // Add comma to all except last
                m_conditions << ", ";
            }
        }

        m_conditions << ")";
        return *this;
    }

    std::string ConditionGroup::parse_value_type(const ValueType& value)
    {
        return std::visit(
            [](auto&& arg)
            {
                using T = std::decay_t<decltype(arg)>;

                if constexpr (std::is_integral_v<T> || std::is_floating_point_v<T>)
                {
                    // Numeric value
                    return std::to_string(arg);
                }
                else
                {
                    // String value
                    return arg;
                }
            },
            value);
    }
}  // namespace kouta::db::query
