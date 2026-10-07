#include "kouta/db/migration/abstract-version.hpp"

namespace kouta::db::migration
{
    bool AbstractVersion::upgrade(soci::session& session)
    {
        // Default implementation does nothing
        return true;
    }

    bool AbstractVersion::downgrade(soci::session& session)
    {
        // Default implementation does nothing
        return true;
    }
}  // namespace kouta::db::migration
