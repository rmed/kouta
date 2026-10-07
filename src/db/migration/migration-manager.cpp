#include "kouta/db/migration/migration-manager.hpp"

namespace kouta::db::migration
{
    MigrationManager::MigrationManager()
        : MigrationManager{DEFAULT_SCHEMA_VERSION_TABLE}
    {
    }

    MigrationManager::MigrationManager(std::string_view table)
        : kouta::utils::LoggerAware{}
        , m_pool{nullptr}
        , m_versions{}
        , m_table{table}
    {
    }

    const MigrationManager::VersionContainer& MigrationManager::versions() const
    {
        return m_versions;
    }

    MigrationManager::VersionContainer& MigrationManager::versions()
    {
        return m_versions;
    }

    void MigrationManager::set_pool(Pool* pool)
    {
        m_pool = pool;
    }

    void MigrationManager::add_version(AbstractVersion* version)
    {
        m_versions.emplace_back(version);
    }

    void MigrationManager::add_versions(std::initializer_list<AbstractVersion*> versions)
    {
        m_versions.insert(m_versions.end(), versions);
    }

    std::optional<int> MigrationManager::retrieve_installed_version(soci::session& session)
    {
        try
        {
            int result{};
            session << std::format(migration_manager_detail::QUERY_GET_VERSION, m_table), soci::into(result);

            if (session.got_data())
            {
                return std::make_optional(result);
            }

            return std::make_optional(-1);
        }
        catch (const soci::soci_error& e)
        {
            log_error(std::format("Failed to retrieve version: {}", e.what()));
            return std::nullopt;
        }
    }

    bool MigrationManager::upgrade()
    {
        return upgrade(m_versions.size() - 1);
    }

    bool MigrationManager::upgrade(std::size_t id)
    {
        log_info(std::format("Requested upgrade to version {}", id));

        if (id >= m_versions.size())
        {
            log_critical(std::format("There are only {} versions in the list", m_versions.size()));
            return false;
        }

        if (m_pool == nullptr)
        {
            log_critical("Connection pool has not been configured");
            return false;
        }

        soci::session session{*m_pool};

        // Check installed version
        log_info(std::format("Retrieving installed version from {}", m_table));

        std::optional<int> installed{retrieve_installed_version(session)};
        int start_id{};

        if (!installed.has_value())
        {
            // Failed to retrieve version, attempt to create table
            log_info(std::format("Creating schema table {}", m_table));

            if (!create_schema_table(session))
            {
                return false;
            }

            log_info("Table created successfully");

            start_id = 0;
        }
        else if (installed.value() >= 0)
        {
            log_info(std::format("Installed version: {}", installed.value()));

            // Check if already in a recent version
            if (installed >= id)
            {
                log_info("Installed version is higher or equal than requested version. Nothing to do");
                return true;
            }

            start_id = installed.value() + 1;
        }

        auto installed_it{m_versions.begin()};
        std::advance(installed_it, start_id);

        auto end_it{m_versions.begin()};
        std::advance(end_it, id);

        while (installed_it <= end_it)
        {
            int to_install = std::distance(m_versions.begin(), installed_it);
            log_info(std::format("Installing version {}", to_install));

            if (!(*installed_it)->upgrade(session))
            {
                log_critical("Failed to install version");
                return false;
            }

            if (!delete_installed_version(session))
            {
                log_critical("Failed to delete installed version");
                return false;
            }

            if (!add_installed_version(session, to_install))
            {
                log_critical("Failed to mark version as installed");
                return false;
            }

            log_info("Version installed");

            ++installed_it;
        }

        return true;
    }

    bool MigrationManager::downgrade(std::size_t id)
    {
        log_info(std::format("Requested downgrade of version {}", id));

        if (id >= m_versions.size())
        {
            log_critical(std::format("There are only {} versions in the list", m_versions.size()));
            return false;
        }

        if (m_pool == nullptr)
        {
            log_critical("Connection pool has not been configured");
            return false;
        }

        soci::session session{*m_pool};

        // Check installed version
        log_info(std::format("Retrieving installed version from {}", m_table));

        std::optional<int> installed{retrieve_installed_version(session)};

        if (!installed.has_value())
        {
            return false;
        }

        log_info(std::format("Installed version: {}", installed.value()));

        // Check if version is not installed
        if (id > installed)
        {
            log_info("Installed version is lower than requested downgrade. Nothing to do");
            return true;
        }

        auto installed_it{m_versions.begin()};
        std::advance(installed_it, installed.value());

        auto end_it{m_versions.begin()};
        std::advance(end_it, id);

        while (installed_it >= end_it)
        {
            int to_remove = std::distance(m_versions.begin(), installed_it);
            log_info(std::format("Downgrading version {}", to_remove));

            if (!(*installed_it)->downgrade(session))
            {
                log_critical("Failed to downgrade version");
                return false;
            }

            if (!delete_installed_version(session))
            {
                log_critical("Failed to delete installed version");
                return false;
            }

            if (to_remove > 0 && !add_installed_version(session, to_remove - 1))
            {
                log_critical("Failed to mark version as removed");
                return false;
            }

            log_info("Version downgraded");

            --installed_it;
        }

        return true;
    }

    bool MigrationManager::create_schema_table(soci::session& session)
    {
        try
        {
            {
                soci::ddl_type ddl = session.create_table(m_table);
                ddl.column("version", soci::dt_integer);
            }
        }
        catch (const soci::soci_error& e)
        {
            log_error(std::format("Creation error: {}", e.what()));
            return false;
        }

        return true;
    }

    bool MigrationManager::delete_installed_version(soci::session& session)
    {
        try
        {
            session << std::format(migration_manager_detail::QUERY_DELETE_VERSION, m_table);
        }
        catch (const soci::soci_error& e)
        {
            log_error(std::format("Failed to delete version: {}", e.what()));
            return false;
        }

        return true;
    }

    bool MigrationManager::add_installed_version(soci::session& session, int id)
    {
        try
        {
            session << std::format(migration_manager_detail::QUERY_INSERT_VERSION, m_table), soci::use(id, "id");
        }
        catch (const soci::soci_error& e)
        {
            log_error(std::format("Failed to insert version: {}", e.what()));
            return false;
        }

        return true;
    }
}  // namespace kouta::db::migration
