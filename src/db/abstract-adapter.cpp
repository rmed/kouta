#include "kouta/db/abstract-adapter.hpp"

namespace kouta::db
{
    AbstractAdapter::AbstractAdapter()
        : m_client{nullptr}
        , m_backend_error_handler{std::bind_front(&AbstractAdapter::default_backend_error_handler, this)}
    {
    }

    void AbstractAdapter::set_client(Client* client)
    {
        m_client = client;
    }

    void AbstractAdapter::set_backend_error_handler(BackendErrorHandler&& handler)
    {
        if (handler)
        {
            m_backend_error_handler = handler;
        }
        else
        {
            // Use default function
            m_backend_error_handler = std::bind_front(&AbstractAdapter::default_backend_error_handler, this);
        }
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

    std::pair<ResultCode, int> AbstractAdapter::default_backend_error_handler(const soci::soci_error* /*e*/)
    {
        // Defaults to unknown error
        return std::make_pair(ResultCode::UnknownError, 0);
    }
}  // namespace kouta::db
