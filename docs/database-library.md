# Database library {#docs-db}

The database library provides a thin SOCI-based layer for applications that need relational storage. It includes:

- a connection-pool `Client`,
- result and error types,
- an `AbstractAdapter` base class for table/query-specific code,
- a SQL `QueryBuilder`,
- a pagination helper,
- a schema `MigrationManager`.

All database types live in `kouta::db`, with query utilities in `kouta::db::query` and migrations in `kouta::db::migration`.

## Dependencies and CMake

The library requires SOCI (`soci_core` / `SOCI::Core`) `>= 4.0.3`. The `kouta::db` target only depends on SOCI core and does not require the SQLite backend at compile time, even though this revision provides a SQLite convenience connection method. To use `connect_sqlite()` at runtime, the SQLite backend must be available; SOCI can load it dynamically when supported. Linking the backend directly is only necessary when the application uses backend-specific SOCI APIs directly.

The SQLite backend error handler is provided in a separate `kouta::db::sqlite` target (`kouta_db_sqlite`). This separation exists for compatibility with both SOCI 4.0.x and 4.1.x:

- SOCI 4.1.1 introduced backend-agnostic error accessors on `soci::soci_error`. On these versions the handler only uses SOCI core and does not require the SQLite backend.
- SOCI 4.0.x does not provide those accessors. On these versions the handler must inspect `soci::sqlite3_soci_error`, so `kouta_db_sqlite` is linked against the SOCI SQLite backend (`SOCI::SQLite3` or `soci_sqlite3`).

Keeping the handler in a separate library means applications that do not use it do not inherit the SQLite backend runtime dependency on SOCI 4.0.x.

The `kouta::db` and `kouta::db::sqlite` targets are only created when CMake finds SOCI or when `KOUTA_IGNORE_SOCI_CMAKE` is enabled. Database classes and backend error handlers also derive from `kouta::utils::LoggerAware`, so applications should link the utils target as well:

```cmake
target_link_libraries(my_app
    PRIVATE
        kouta::db
        kouta::utils
)
```

When using the SQLite error handler, also link `kouta::db::sqlite`:

```cmake
target_link_libraries(my_app
    PRIVATE
        kouta::db
        kouta::db::sqlite
        kouta::utils
)
```

If the system does not provide SOCI's CMake helpers, the equivalent core library name is usually `soci_core`, and the SQLite backend is usually `soci_sqlite3`. A backend is only needed directly when the application uses that backend's SOCI APIs directly.

## Results and result codes

Implemented in `kouta/db/result.hpp` and `kouta/db/result-code.hpp`.

`Result<TData>` is a small aggregate used by adapters and queries:

```cpp
template<class TData = bool>
struct Result
{
    ResultCode code;
    int error_detail;
    std::optional<TData> data;
};
```

- `code` describes the outcome.
- `error_detail` is backend- or adapter-specific and may be zero when not needed.
- `data` is only meaningful when the operation returns data and `code == ResultCode::Ok`.

`ResultCode` values:

| Value | Meaning |
| --- | --- |
| `Ok` | Operation succeeded. |
| `PermissionError` | The connection/user lacks permission. |
| `ConstraintViolation` | A database constraint was violated. |
| `InvalidStatement` | The SQL statement was invalid. |
| `NotFound` | The query returned no data. |
| `AdapterError` | Adapter-specific error; `error_detail` should be used. |
| `TransactionError` | Invalid transaction state. |
| `ConnectionError` | Connection or pool problem. |
| `DatabaseBackendError` | Backend-specific error; `error_detail` should be used. |
| `SystemError` | System-level error reported by the backend. |
| `UnknownError` | Unclassified error. |

Example:

```cpp
kouta::db::Result<int> count_result{kouta::db::ResultCode::Ok, 0, 42};

if (count_result.code == kouta::db::ResultCode::Ok && count_result.data.has_value())
{
    int count{count_result.data.value()};
    // ...
}
```

## Client

Implemented in `kouta/db/client.hpp` as `kouta::db::Client`.

The client owns a SOCI connection pool and is agnostic of the application's tables. It is responsible for:

- opening connections,
- leasing sessions to threads,
- tracking thread-local leases,
- cleaning up expired leases,
- disconnecting.

### Constructing and connecting

```cpp
#include <iostream>

#include <kouta/db/client.hpp>

int main()
{
    // Pool with up to 4 connections
    kouta::db::Client client{4};

    if (!client.connect_sqlite(":memory:"))
    {
        std::cerr << "Could not open the database" << std::endl;
        return 1;
    }

    if (!client.initialized() || client.backend() != kouta::db::Client::Backend::Sqlite)
    {
        std::cerr << "Unexpected client state" << std::endl;
        return 1;
    }

    client.disconnect();

    return 0;
}
```

`Client()` defaults to a pool size of 1. A pool size of 0 is normalized to 1.

`set_connection_pool_size()` may only be used before a connection has been established:

```cpp
kouta::db::Client client{};

client.set_connection_pool_size(8);

if (!client.connect_sqlite("application.db"))
{
    // Handle connection failure
}
```

`connect_sqlite()` returns `false` if the client is already connected or if opening a session fails. It also supports connection parameters:

```cpp
#include <optional>

#include <kouta/db/params/sqlite-params.hpp>

kouta::db::params::SqliteParams params{
    .timeout = 5,
    .readonly = false,
    .synchronous = "NORMAL",
    .vfs = std::nullopt};

if (!client.connect_sqlite("application.db", params))
{
    // Handle failure
}
```

`SqliteParams` fields:

| Field | Meaning |
| --- | --- |
| `timeout` | SQLite busy timeout in seconds. |
| `readonly` | Open the database read-only. The file must already exist. |
| `synchronous` | SQLite synchronous pragma: `"OFF"`, `"NORMAL"`, `"FULL"`, or `"EXTRA"`. |
| `vfs` | VFS name to use as the OS interface. It must be registered before connecting. |

The client also adds `shared_cache=true` to the connection string.

The current client provides `connect_sqlite()` only. The `Backend` enum also declares `MySql`, `Postgres`, and `Oracle` for future/custom integrations.

### Session leases

`lease_session()` returns a `std::shared_ptr<soci::session>`:

```cpp
kouta::db::Client::SessionLease lease{client.lease_session()};

if (!lease)
{
    // The pool has not been initialized
}

// Use *lease as a soci::session&
```

The lease mechanism is re-entrant per thread. If a thread already has a live lease, another `lease_session()` call from the same thread returns a shared pointer to the same session. This is what allows nested `AbstractAdapter::session_run()` calls to reuse a session without deadlocking the pool.

A session returns to the pool when the last `SessionLease` for that thread is destroyed. The client tracks leases with weak pointers keyed by `std::thread::id`.

Consequences:

- A lease can block until a session is available if the pool is exhausted.
- Different threads use different sessions.
- A session should not be shared across threads.
- If an application creates threads dynamically, call `clean_leases()` periodically to remove expired entries from the internal map.

```cpp
client.clean_leases();
```

`disconnect()` closes the pool. It does not verify whether sessions are still in use, so disconnect only after all leases have been released.

## AbstractAdapter

Implemented in `kouta/db/abstract-adapter.hpp` as `kouta::db::AbstractAdapter`.

An adapter is the recommended place for table-specific SQL. It provides:

- `set_client()` to attach a client,
- `set_backend_error_handler()` for backend-specific error translation using a handler object,
- `session_run()` to lease a session, run a functor, and convert SOCI exceptions into `ResultCode`s,
- logger integration through `LoggerAware`.

A typical adapter exposes application-specific methods publicly and keeps `session_run()` protected:

```cpp
#include <string>
#include <utility>

#include <soci/soci.h>

#include <kouta/db/abstract-adapter.hpp>
#include <kouta/db/client.hpp>

class UserAdapter : public kouta::db::AbstractAdapter
{
public:
    kouta::db::Result<> create_table()
    {
        return session_run(
            [](soci::session& sql) -> kouta::db::Result<>
            {
                soci::ddl_type ddl = sql.create_table("users");
                ddl.column("id", soci::dt_integer);
                ddl.column("name", soci::dt_string);
                ddl.primary_key("users_pk", "id");

                return {kouta::db::ResultCode::Ok};
            });
    }

    kouta::db::Result<> insert(int id, std::string name)
    {
        return session_run(
            [id, name = std::move(name)](soci::session& sql) -> kouta::db::Result<>
            {
                sql << "INSERT INTO users(id, name) VALUES(:id, :name)", soci::use(id), soci::use(name);
                return {kouta::db::ResultCode::Ok};
            });
    }

    kouta::db::Result<int> count()
    {
        return session_run(
            [](soci::session& sql) -> kouta::db::Result<int>
            {
                int result{};
                sql << "SELECT COUNT(*) FROM users", soci::into(result);
                return {kouta::db::ResultCode::Ok, 0, result};
            });
    }
};
```

### Error handling

`session_run()` catches `soci::soci_error` and maps common categories:

| SOCI category | `ResultCode` |
| --- | --- |
| `connection_error` | `ConnectionError` |
| `invalid_statement` | `InvalidStatement` |
| `no_privilege` | `PermissionError` |
| `no_data` | `NotFound` |
| `constraint_violation` | `ConstraintViolation` |
| `unknown_transaction_state` | `TransactionError` |
| `system_error` | `SystemError` |
| `unknown` | Backend error handler, or `UnknownError` |

For backend-specific errors, install a handler object derived from `kouta::db::error::BackendErrorHandler` (declared in `kouta/db/error/backend-error-handler.hpp`). The handler is stored as a `std::shared_ptr`, so it can be reused across adapters; passing `nullptr` restores the default behavior that reports unknown errors as `ResultCode::UnknownError` with detail `0`.

`BackendErrorHandler` derives from `kouta::utils::LoggerAware`, so custom handlers can log directly from `handle()` using the protected `log_debug()`, `log_info()`, `log_warning()`, `log_error()`, and `log_critical()` methods. Configure the handler's logger with `set_logger()`; the logger pointer is not owned and must outlive the handler. Logger configuration is per handler and is not forwarded automatically from the adapter.

The SQLite handler is provided in `kouta/db/error/sqlite.hpp`:

```cpp
#include <memory>

#include <kouta/db/error/sqlite.hpp>

auto handler = std::make_shared<kouta::db::error::sqlite::SqliteErrorHandler>();
handler->set_logger(&logger);
adapter.set_backend_error_handler(handler);
```

It translates SQLite constraint violations into `ResultCode::ConstraintViolation` and reports other SQLite errors as `ResultCode::DatabaseBackendError` with the SQLite error code as detail. Null pointers and errors from other backends are reported as `ResultCode::UnknownError` with detail `-1`.

The handler is implemented in `kouta::db::sqlite` so it can support both SOCI 4.0.x and 4.1.x for compatibility. On SOCI 4.1.1 and newer it uses SOCI's backend-agnostic error interface and does not require `<soci/sqlite3/soci-sqlite3.h>` or linking the SQLite backend. On SOCI 4.0.x it uses `soci::sqlite3_soci_error`; the `kouta::db::sqlite` target links the SOCI SQLite backend for that case, so applications still only need to link `kouta::db::sqlite`.

If the client has not been initialized, `session_run()` logs an error and returns `{ResultCode::ConnectionError}` without executing the functor.

## End-to-end example

```cpp
#include <iostream>
#include <memory>
#include <string>

#include <soci/soci.h>

#include <kouta/db/abstract-adapter.hpp>
#include <kouta/db/client.hpp>
#include <kouta/db/error/sqlite.hpp>

class UserAdapter : public kouta::db::AbstractAdapter
{
public:
    kouta::db::Result<> create_table()
    {
        return session_run(
            [](soci::session& sql) -> kouta::db::Result<>
            {
                soci::ddl_type ddl = sql.create_table("users");
                ddl.column("id", soci::dt_integer);
                ddl.column("name", soci::dt_string);
                ddl.primary_key("users_pk", "id");
                return {kouta::db::ResultCode::Ok};
            });
    }

    kouta::db::Result<> insert(int id, std::string name)
    {
        return session_run(
            [id, name = std::move(name)](soci::session& sql) -> kouta::db::Result<>
            {
                sql << "INSERT INTO users(id, name) VALUES(:id, :name)", soci::use(id), soci::use(name);
                return {kouta::db::ResultCode::Ok};
            });
    }

    kouta::db::Result<int> count()
    {
        return session_run(
            [](soci::session& sql) -> kouta::db::Result<int>
            {
                int result{};
                sql << "SELECT COUNT(*) FROM users", soci::into(result);
                return {kouta::db::ResultCode::Ok, 0, result};
            });
    }
};

int main()
{
    kouta::db::Client client{4};

    if (!client.connect_sqlite(":memory:"))
    {
        std::cerr << "Could not connect to SQLite" << std::endl;
        return 1;
    }

    UserAdapter adapter{};
    adapter.set_client(&client);

    auto handler = std::make_shared<kouta::db::error::sqlite::SqliteErrorHandler>();
    adapter.set_backend_error_handler(handler);

    if (adapter.create_table().code != kouta::db::ResultCode::Ok)
    {
        std::cerr << "Could not create table" << std::endl;
        return 1;
    }

    if (adapter.insert(1, "Alice").code != kouta::db::ResultCode::Ok)
    {
        std::cerr << "Could not insert row" << std::endl;
        return 1;
    }

    kouta::db::Result<int> result{adapter.count()};
    if (result.code == kouta::db::ResultCode::Ok && result.data.has_value())
    {
        std::cout << "Rows: " << result.data.value() << std::endl;
    }

    client.disconnect();

    return 0;
}
```

`Result<>` is `Result<bool>`; the data value is not used when only the result code matters.

## QueryBuilder

Implemented in `kouta/db/query/query-builder.hpp` as `kouta::db::query::QueryBuilder`.

The query builder produces SQL strings. It does not execute queries and it does not validate identifiers or values; callers must use placeholders for untrusted input.

### SELECT

```cpp
#include <kouta/db/query/query-builder.hpp>

kouta::db::query::QueryBuilder builder{};

builder.select("users", {"id", "name"})
    .where(
        [](kouta::db::query::WhereBuilder& where)
        {
            where.and_(
                     [](kouta::db::query::ConditionGroup& group)
                     {
                         group.and_("age >= :age");
                     })
                .or_(
                    [](kouta::db::query::ConditionGroup& group)
                    {
                        group.in("role", {":admin", ":moderator"});
                    });
        })
    .order_by({{"name", kouta::db::query::QueryBuilder::Order::Ascending}})
    .limit(10);

std::string sql{builder.query()};
```

The generated query is:

```sql
SELECT id, name FROM users WHERE (age >= :age) OR (role IN (:admin, :moderator)) ORDER BY name ASC LIMIT 10
```

An empty column list selects all columns:

```cpp
builder.select("users", {});
// SELECT * FROM users
```

### INSERT and UPDATE

```cpp
builder.insert("users", {{"id", ""}, {"name", ""}, {"email", ":email"}});
// INSERT INTO users (id, name, email) VALUES (:id, :name, :email)

builder.update("users", {{"name", ""}, {"email", ":email"}});
// UPDATE users SET name = :name, email = :email
```

If the placeholder is empty, the column name is used with a leading `:`. If the placeholder does not start with `:`, one is added. A placeholder is not a literal SQL value; bind it with SOCI when executing the query:

```cpp
sql << builder.query(), soci::use(id, "id"), soci::use(name, "name");
```

### DELETE

```cpp
builder.erase("users")
    .where(
        [](kouta::db::query::WhereBuilder& where)
        {
            where.and_(
                [](kouta::db::query::ConditionGroup& group)
                {
                    group.and_("id = :id");
                });
        });

// DELETE FROM users WHERE (id = :id)
```

### Joins, ordering, and pagination

```cpp
builder.select("users", {})
    .join("orders", "users.id = orders.user_id")
    .order_by(
        {{"users.name", kouta::db::query::QueryBuilder::Order::Ascending},
         {"orders.id", kouta::db::query::QueryBuilder::Order::Descending}})
    .paginate(0, 20);

// SELECT * FROM users JOIN orders ON users.id = orders.user_id
// ORDER BY users.name ASC, orders.id DESC LIMIT 20 OFFSET 0
```

`paginate(page, page_size)` is zero-indexed and produces `LIMIT page_size OFFSET page * page_size`. `limit()` is available when paging metadata is not needed.

### Values and placeholders

Condition groups can accept raw condition strings:

```cpp
group.and_("created_at >= :start");
```

They can also accept an item, a comparison operator, and a value:

```cpp
group.and_("id", "=", 42);          // id = 42
group.and_("name", "=", ":name");   // name = :name
group.or_("status", "<>", "closed");
```

Supported value types are the fixed-width integer types, `double`, and `std::string`. String values are inserted as-is, so use placeholders for values that come from outside the application.

`WhereBuilder::and_()` and `or_()` group conditions and parenthesize each group. `ConditionGroup::in()` and `not_in()` accept either literal values or placeholders.

The builder assumes generic SQL. Derive from `QueryBuilder`, `WhereBuilder`, or `ConditionGroup` and override the virtual methods when a backend needs different syntax.

## Page

Implemented in `kouta/db/page.hpp` as `kouta::db::Page<TData>`.

`Page` is a container and pagination helper. It does not execute queries by itself; the adapter is responsible for counting and fetching the rows.

```cpp
#include <kouta/db/page.hpp>

kouta::db::Page<User> page{};
page.set_page(0);
page.compute_pages(total_count, 20);
page.items() = std::move(users);

if (page.has_next_page())
{
    std::size_t next{page.next_page()};
    // Fetch the next page with QueryBuilder::paginate(next, 20)
}
```

Useful members:

| Member | Description |
| --- | --- |
| `page()` | Current page index (zero-based). |
| `pages()` | Total number of pages. |
| `total_items()` | Total number of rows across all pages. |
| `items()` | `std::vector<TData>` with the rows of this page. |
| `has_prev_page()` / `has_next_page()` | Whether a page exists before/after this one. |
| `prev_page()` / `next_page()` | Neighbouring page index, or the current one if there is none. |
| `set_page()`, `set_pages()`, `set_total_items()` | Update metadata. |
| `compute_pages(count, page_size)` | Set total items and derive the number of pages. |

## Migrations

Implemented in `kouta/db/migration/abstract-version.hpp` and `kouta/db/migration/migration-manager.hpp`.

A migration version contains an `upgrade()` and a `downgrade()` method that modify the schema:

```cpp
#include <soci/soci.h>

#include <kouta/db/migration/abstract-version.hpp>

class CreateUsers : public kouta::db::migration::AbstractVersion
{
public:
    bool upgrade(soci::session& session) override
    {
        try
        {
            session << "CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT NOT NULL)";
            return true;
        }
        catch (const soci::soci_error&)
        {
            return false;
        }
    }

    bool downgrade(soci::session& session) override
    {
        try
        {
            session << "DROP TABLE users";
            return true;
        }
        catch (const soci::soci_error&)
        {
            return false;
        }
    }
};
```

The manager invokes the registered versions in order. Versions are identified by their position in the list, starting at 0:

```cpp
#include <kouta/db/migration/migration-manager.hpp>

CreateUsers create_users{};
AddUserEmail add_user_email{};

kouta::db::migration::MigrationManager manager{};
manager.set_pool(client.pool());
manager.add_versions({&create_users, &add_user_email});

if (!manager.upgrade())
{
    // Migration failed
}
```

- `upgrade()` upgrades to the latest registered version.
- `upgrade(id)` upgrades to the version at position `id`.
- `downgrade(id)` downgrades from the installed version down to and including position `id`.
- `add_version()` appends one version; `add_versions()` appends several.
- The manager uses `_schema_versions_` by default. Pass a different table name to the constructor if needed:

```cpp
kouta::db::migration::MigrationManager manager{"my_schema_versions"};
```

The manager needs a configured connection pool (`set_pool(client.pool())`) and at least one registered version before `upgrade()` is called.

`retrieve_installed_version(session)` returns the installed version number, `-1` when no version is installed, or `std::nullopt` when the schema table does not exist or the query fails.

Migrations are normally a startup operation. Treat a manager as single-threaded configuration and do not run it concurrently with application queries that depend on the schema being changed.

## Logging

`Client`, `AbstractAdapter`, `MigrationManager`, and `error::BackendErrorHandler` derive from `kouta::utils::LoggerAware`. Install an application logger with `set_logger()`:

```cpp
MyLogger logger{};

client.set_logger(&logger);
adapter.set_logger(&logger);
manager.set_logger(&logger);

auto handler = std::make_shared<kouta::db::error::sqlite::SqliteErrorHandler>();
handler->set_logger(&logger);
adapter.set_backend_error_handler(handler);
```

The logger pointer is not owned; it must outlive the objects that use it. See @ref docs-utils "Utils library" for the `ILogger` interface.

## Threading summary

- The client pool is shared between threads; each thread receives its own leased session.
- Nested `session_run()` calls from the same thread reuse the same session.
- Do not use a leased session from multiple threads at the same time.
- Call `clean_leases()` periodically when threads are created dynamically.
- `disconnect()` after all leases have been released.
- Treat migrations as a single-threaded startup step.
