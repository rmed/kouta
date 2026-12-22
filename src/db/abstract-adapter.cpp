#include "kouta/db/abstract-adapter.hpp"

#include <utility>

namespace kouta::db
{
    AbstractAdapter::AbstractAdapter()
        : m_client{nullptr}
        , m_backend_error_handler{}
    {
    }

    void AbstractAdapter::set_client(Client* client)
    {
        m_client = client;
    }

    void AbstractAdapter::set_backend_error_handler(BackendErrorHandlerPtr handler)
    {
        m_backend_error_handler = std::move(handler);
    }

    Client* AbstractAdapter::client()
    {
        return m_client;
    }

    AbstractAdapter::Pool* AbstractAdapter::pool()
    {
        if (m_client == nullptr)
        {
            return nullptr;
        }

        return m_client->pool();
    }
}  // namespace kouta::db
