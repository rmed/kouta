# Utils library {#docs-utils}

The utils library contains small utilities shared by the rest of Kouta and available to applications.

All types live in the `kouta::utils` namespace.

## EnumSet

Implemented in `kouta/utils/enum-set.hpp` as `kouta::utils::EnumSet<TEnum>`.

`EnumSet` is a specialization of `std::bitset` that allows enumeration values to be used as bit indices. It keeps the `std::bitset` API (`count()`, `size()`, `all()`, `any()`, `none()`, `flip()`, `reset()`, etc.) while adding enum-based indexing.

### Enumeration requirements

The enumeration must:

- derive from `std::size_t`,
- not assign explicit values to its labels (optionally, the first label may be `0`),
- end with a `_Total` label.

`_Total` determines the number of bits in the set.

```cpp
#include <iostream>

#include <kouta/utils/enum-set.hpp>

enum class Permission : std::size_t
{
    Read,
    Write,
    Execute,

    _Total
};

int main()
{
    kouta::utils::EnumSet<Permission> permissions{Permission::Read, Permission::Execute};

    // Query by enum value
    if (permissions.test(Permission::Read))
    {
        std::cout << "Read is allowed" << std::endl;
    }

    // Set and clear by enum value
    permissions.set(Permission::Write);
    permissions[Permission::Execute] = false;

    // Raw indices also work
    permissions.set(2);

    std::cout << permissions.count() << " permissions enabled" << std::endl;

    return 0;
}
```

`set()` returns a reference to the set, so calls can be chained:

```cpp
permissions.set(Permission::Read).set(Permission::Write);
```

`operator[]` and `test()` do not validate that the enum value is one of the declared labels. `test()` and `set()` throw `std::out_of_range` if the index is outside the bitset, just like `std::bitset`.

## Logger integration

Implemented in `kouta/utils/ilogger.hpp` and `kouta/utils/logger-aware.hpp`.

Kouta does not depend on a specific logging library. Instead:

- `kouta::utils::ILogger` is the interface that an application implements.
- `kouta::utils::LoggerAware` is a base class that library classes derive from to emit messages through an `ILogger`.

This keeps the library independent from spdlog, Boost.Log, or any other logging framework.

### ILogger

`ILogger` declares five pure virtual methods:

```cpp
class ILogger
{
public:
    virtual void debug(std::string_view msg) = 0;
    virtual void info(std::string_view msg) = 0;
    virtual void warning(std::string_view msg) = 0;
    virtual void error(std::string_view msg) = 0;
    virtual void critical(std::string_view msg) = 0;
};
```

An adapter for spdlog could look like this:

```cpp
#include <string_view>

#include <spdlog/spdlog.h>

#include <kouta/utils/ilogger.hpp>

class SpdlogLogger final : public kouta::utils::ILogger
{
public:
    void debug(std::string_view msg) override
    {
        spdlog::debug("{}", msg);
    }

    void info(std::string_view msg) override
    {
        spdlog::info("{}", msg);
    }

    void warning(std::string_view msg) override
    {
        spdlog::warn("{}", msg);
    }

    void error(std::string_view msg) override
    {
        spdlog::error("{}", msg);
    }

    void critical(std::string_view msg) override
    {
        spdlog::critical("{}", msg);
    }
};
```

### LoggerAware

`LoggerAware` stores an `ILogger*` and exposes protected logging helpers:

| Method | Level |
| --- | --- |
| `log_debug(msg)` | Debug |
| `log_info(msg)` | Info |
| `log_warning(msg)` | Warning |
| `log_error(msg)` | Error |
| `log_critical(msg)` | Critical |

If no logger has been configured, messages are discarded. The logger pointer is not owned, so the logger must outlive every `LoggerAware` object that uses it.

```cpp
#include <format>
#include <string_view>

#include <kouta/utils/logger-aware.hpp>

class MyService : public kouta::utils::LoggerAware
{
public:
    MyService() = default;

    void start()
    {
        log_info("Starting service");
    }

    void process(int value)
    {
        log_debug(std::format("Processing value {}", value));

        if (value < 0)
        {
            log_error("Negative values are not supported");
        }
    }
};

int main()
{
    SpdlogLogger logger{};
    MyService service{};

    // Messages are discarded until a logger is set
    service.start();

    service.set_logger(&logger);
    service.start();
    service.process(42);

    // Disable logging again
    service.set_logger(nullptr);
    service.process(-1);

    return 0;
}
```

Because `LoggerAware` exposes its constructor as protected, it is intended to be used as a base class. Library classes such as `kouta::db::Client`, `kouta::db::AbstractAdapter`, `kouta::db::migration::MigrationManager`, and `kouta::db::error::BackendErrorHandler` already derive from it, so applications only need to provide and install an `ILogger` implementation.
