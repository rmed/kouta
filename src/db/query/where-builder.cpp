#include "kouta/db/query/where-builder.hpp"

namespace kouta::db::query
{
    WhereBuilder::WhereBuilder(const WhereBuilder& other)
    {
        m_has_conditions = other.m_has_conditions;
        m_conditions.str("");
        m_conditions << other.m_conditions.str();
    }

    WhereBuilder& WhereBuilder::operator=(const WhereBuilder& other)
    {
        m_has_conditions = other.m_has_conditions;
        m_conditions.str("");
        m_conditions << other.m_conditions.str();

        return *this;
    }

    WhereBuilder::operator bool() const noexcept
    {
        return m_has_conditions;
    }

    std::string WhereBuilder::build() const
    {
        return m_conditions.str();
    }

    WhereBuilder& WhereBuilder::and_(std::function<void(ConditionGroup&)>&& builder)
    {
        ConditionGroup group{};
        builder(group);

        if (m_has_conditions)
        {
            m_conditions << " AND ";
        }

        m_conditions << group.build();
        m_has_conditions = true;

        return *this;
    }

    WhereBuilder& WhereBuilder::or_(std::function<void(ConditionGroup&)>&& builder)
    {
        ConditionGroup group{};
        builder(group);

        if (m_has_conditions)
        {
            m_conditions << " OR ";
        }

        m_conditions << group.build();
        m_has_conditions = true;

        return *this;
    }
}  // namespace kouta::db::query
