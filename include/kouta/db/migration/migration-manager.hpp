#pragma once

#include <format>

#include <soci/connection-pool.h>

#include <kouta/utils/logger-aware.hpp>

#include "abstract-version.hpp"

namespace kouta::db::migration
{
    namespace migration_manager_detail
    {
        /// @brief Query used to retrieve the installed version.
        constexpr std::string_view QUERY_GET_VERSION("SELECT version FROM {}");

        /// @brief Query used to remove versions.
        constexpr std::string_view QUERY_DELETE_VERSION{"DELETE FROM {}"};

        /// @brief Query used to insert a new version.
        constexpr std::string_view QUERY_INSERT_VERSION{"INSERT INTO {} VALUES (:id)"};
    }  // namespace migration_manager_detail

    /// @brief Default database table in which to store currently installed schema.
    constexpr std::string_view DEFAULT_SCHEMA_VERSION_TABLE{"_schema_versions_"};

    /// @brief Simple database schema migration manager.
    ///
    /// @details
    /// This class orchestrates an ordered list of @ref AbstractVersion pointers that are invoked in order to upgrade or
    /// downgrade the database schema. Note that the order in which versions are registered matters, as their version
    /// identifier will be computed based on their position in the list.
    ///
    /// Versions may be registered via the @ref versions() method, or @ref add_version() and @ref add_versions().
    class MigrationManager : public kouta::utils::LoggerAware
    {
    public:
        /// @brief Database connection pool type.
        using Pool = soci::connection_pool;

        /// @brief Container for the versions.
        using VersionContainer = std::vector<AbstractVersion*>;

        /// @brief Default constructor.
        ///
        /// @details
        /// Uses @ref DEFAULT_SCHEMA_VERSION_TABLE as the name of the table used to store installed version.
        MigrationManager();

        /// @brief Constructor specifying table to use.
        ///
        /// @param[in] table            Name of the table to use.
        explicit MigrationManager(std::string_view table);

        // Copyable
        MigrationManager(const MigrationManager&) = default;
        MigrationManager& operator=(const MigrationManager&) = default;

        // Movable
        MigrationManager(MigrationManager&&) = default;
        MigrationManager& operator=(MigrationManager&&) = default;

        virtual ~MigrationManager() = default;

        /// @brief Obtain a reference to the version container.
        /// @{
        const VersionContainer& versions() const;
        VersionContainer& versions();
        /// @}

        /// @brief Set the internal pointer to the connection pool.
        ///
        /// @param[in] pool             Pointer to the connection pool. Set to `nullptr` to disable manager.
        void set_pool(Pool* pool);

        /// @brief Add a new version at the end of the list.
        ///
        /// @param[in] version          Pointer to the version to add.
        void add_version(AbstractVersion* version);

        /// @brief Add a set of versions at the end of the list.
        ///
        /// @param[in] version          Pointer to the version to add.
        void add_versions(std::initializer_list<AbstractVersion*> versions);

        /// @brief Retrieve currently installed version.
        ///
        /// @note This should be overriden to account for specific database behaviour.
        ///
        /// @param[in] session          Database session.
        ///
        /// @returns Currently installed version, or -1 if no version is installed. std::nullopt is returned if the
        /// table does not exist (or an error was encountered).
        virtual std::optional<int> retrieve_installed_version(soci::session& session);

        /// @brief Upgrade to the latest version registered.
        ///
        /// @returns true if the upgrade process succeeded, otherwise false.
        bool upgrade();

        /// @brief Upgrade to a specific version number.
        ///
        /// @details
        /// The version will be translated to the position of the @ref AbstractVersion pointer in the internal list.
        /// This method will:
        ///
        /// 1. Check the identifier of the currently installed version (if table is found).
        /// 2. Install versions until the one requested is successfully installed.
        ///
        /// @note The pool must have been configured beforehand.
        ///
        /// @param[in] id               Identifier of the version to install.
        ///
        /// @returns true if the upgrade process succeeded, otherwise false.
        bool upgrade(std::size_t id);

        /// @brief Downgrade a specific version number.
        ///
        /// @details
        /// The version will be translated to the position of the @ref AbstractVersion pointer in the internal list.
        /// This method will:
        ///
        /// 1. Check the identifier of the currently installed version (if table is found).
        /// 2. Downgrade all versions in order, including the one specified in @p id.
        ///
        /// @note The pool must have been configured beforehand.
        ///
        /// @param[in] id               Identifier of the version to downgrade.
        ///
        /// @returns true if the downgrade process succeeded, otherwise false.
        bool downgrade(std::size_t id);

    protected:
        /// @brief Create the schema table.
        ///
        /// @note This should be overriden to account for specific database behaviour.
        ///
        /// @param[in] session          Database session.
        ///
        /// @returns true if the creation succeeded, otherwise false.
        virtual bool create_schema_table(soci::session& session);

        /// @brief Delete currently installed version.
        ///
        /// @note This should be overriden to account for specific database behaviour.
        ///
        /// @param[in] session          Database session.
        ///
        /// @returns Whether the operation was successful.
        virtual bool delete_installed_version(soci::session& session);

        /// @brief Set the currently installed version.
        ///
        /// @note This should be overriden to account for specific database behaviour.
        ///
        /// @param[in] session          Database session.
        /// @param[in] id               ID of the version to add.
        ///
        /// @returns Whether the operation was successful.
        virtual bool add_installed_version(soci::session& session, int id);

    private:
        /// @brief Pointer to the connection pool used.
        Pool* m_pool;

        /// @brief Ordered list of versions to manage.
        VersionContainer m_versions;

        /// @brief Name of the table to use in order to store schema versions.
        std::string m_table;
    };
}  // namespace kouta::db::migration
