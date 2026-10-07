#pragma once

#include <format>
#include <sstream>
#include <string_view>
#include <variant>
#include <vector>

namespace kouta::db::query
{
    /// @brief SQL condition grouping.
    ///
    /// @details
    /// This class is used to group together a set of SQL conditions to provide to a WHERE clause. Usually, this is not
    /// used directly, but rather via the @ref QueryBuilder class.
    ///
    /// The conditions are provided as-is to the query, so placeholders must be explicitly specified by the user.
    ///
    /// This class assumes generic SQL, but it may be derived from in order to override the methods to account for
    /// backend-specific behaviour.
    ///
    /// @note This class follows the builder pattern.
    class ConditionGroup
    {
    public:
        /// @brief Value types that may be provided to condition functions.
        ///
        /// @details
        /// All of the values provided must be convertible to a string. Note that the values are converted as-is. In the
        /// case of string values, these may be actual values or placeholders to set later on.
        using ValueType = std::variant<
            std::uint8_t,
            std::int8_t,
            std::uint16_t,
            std::int16_t,
            std::uint32_t,
            std::int32_t,
            std::uint64_t,
            std::int64_t,
            double,
            std::string>;

        /// @brief Default constructor
        ConditionGroup() = default;

        // Copyable
        ConditionGroup(const ConditionGroup& other);
        ConditionGroup& operator=(const ConditionGroup& other);

        // Movable
        ConditionGroup(ConditionGroup&&) = default;
        ConditionGroup& operator=(ConditionGroup&&) = default;

        /// @brief Determine whether the builder has any conditions
        explicit operator bool() const noexcept;

        virtual ~ConditionGroup() = default;

        /// @brief Build the final SQL condition group for the query.
        std::string build() const;

        /// @brief Add an AND condition.
        ///
        /// @param[in] condition            Condition to add.
        virtual ConditionGroup& and_(std::string_view condition);

        /// @brief Add a parameterized AND condition.
        ///
        /// @param[in] item             Item that must meet the condition.
        /// @param[in] condition        Condition that must be met.
        /// @param[in] value            Value related to the condition.
        virtual ConditionGroup& and_(std::string_view item, std::string_view condition, const ValueType& value);

        /// @brief Add an OR condition.
        ///
        /// @param[in] condition            Condition to add.
        virtual ConditionGroup& or_(std::string_view condition);

        /// @brief Add a parameterized OR condition.
        ///
        /// @param[in] item             Item that must meet the condition.
        /// @param[in] condition        Condition that must be met.
        /// @param[in] value            Value related to the condition.
        virtual ConditionGroup& or_(std::string_view item, std::string_view condition, const ValueType& value);

        /// @brief Add an IN condition.
        ///
        /// @param[in] column           Column whose value should be in the set of values.
        /// @param[in] values           Values that should contain the column. May be raw values, or placeholders.
        /// @{
        ConditionGroup& in(std::string_view column, std::initializer_list<ValueType> values);
        ConditionGroup& in(std::string_view column, const std::vector<ValueType>& values);
        /// @}

        /// @brief Add a NOT IN condition.
        ///
        /// @param[in] column           Column whose value should be in the set of values.
        /// @param[in] values           Values that should contain the column. May be raw values, or placeholders.
        /// @{
        ConditionGroup& not_in(std::string_view column, std::initializer_list<ValueType> values);
        ConditionGroup& not_in(std::string_view column, const std::vector<ValueType>& values);
        /// @}

    private:
        /// @brief Parse a value type into a string.
        ///
        /// @param[in] value        Value to parse.
        ///
        /// @returns String representation. String values are returned as-is.
        std::string parse_value_type(const ValueType& value);

        bool m_has_conditions;
        std::ostringstream m_conditions;
    };
}  // namespace kouta::db::query
