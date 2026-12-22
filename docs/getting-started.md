# Getting started {#docs-getting-started}

This page shows how to add Kouta to an application and how to build a small asynchronous program with the component tree.

## Project layout

The examples assume that Kouta is available in a directory named `kouta` inside the application, for example as a Git submodule:

```text
my-app/
├── CMakeLists.txt
├── main.cpp
└── kouta/
    ├── CMakeLists.txt
    └── include/kouta/...
```

Kouta can also be added with `add_subdirectory()` pointing to any other location. The project does not currently define install/export rules, so `add_subdirectory()` (or a package manager that does the equivalent) is the supported integration path.

## CMake integration

Only the targets that the application actually uses need to be linked. Include directories are propagated by the targets.

```cmake
cmake_minimum_required(VERSION 3.18)

project(my_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add Kouta as part of the build
add_subdirectory(kouta)

add_executable(my_app main.cpp)

# Pick the libraries used by the application
target_link_libraries(my_app
    PRIVATE
        kouta::async
)
```

Available targets:

| Target | Use when |
| --- | --- |
| `kouta::async` | Using components, roots, branches, timers, or deferred callbacks. It also links the callback library. |
| `kouta::callback` | Only using the callback wrappers (header-only). |
| `kouta::parsing` | Using `Parser`/`Packer`. |
| `kouta::utils` | Using `EnumSet` or the logger interfaces directly. |
| `kouta::db` | Using the database library. SOCI `>= 4.0.3` must be available, and the target is only defined when SOCI is found or `KOUTA_IGNORE_SOCI_CMAKE` is enabled. |
| `kouta::db::sqlite` | Using the SQLite backend error handler (`SqliteErrorHandler`). This target is defined together with `kouta::db`. |

For the database library, also link `kouta::utils` because the database classes and backend error handlers derive from `kouta::utils::LoggerAware`:

```cmake
target_link_libraries(my_app
    PRIVATE
        kouta::db
        kouta::utils
)
```

If the application uses the SQLite error handler, link `kouta::db::sqlite` as well:

```cmake
target_link_libraries(my_app
    PRIVATE
        kouta::db
        kouta::db::sqlite
        kouta::utils
)
```

The separate target exists for compatibility with SOCI 4.0.x and 4.1.x. On SOCI 4.1.1 and newer the handler uses SOCI's backend-agnostic error interface and only needs SOCI core. On SOCI 4.0.x it uses `soci::sqlite3_soci_error`, so `kouta::db::sqlite` links the SOCI SQLite backend internally; applications that do not link this target avoid that runtime dependency.

Link a SOCI backend (for example `SOCI::SQLite3`) directly only when the application uses backend-specific SOCI APIs directly. `Client::connect_sqlite()` can load the backend at runtime when SOCI provides dynamic backend loading.

## Minimal application

The following program creates a `Root` component that owns the event loop, starts a one-shot `Timer`, and stops the event loop when the timer expires.

```cpp
#include <chrono>
#include <functional>
#include <iostream>

#include <kouta/async/root.hpp>
#include <kouta/async/timer.hpp>

class Application : public kouta::async::Root
{
public:
    Application()
        : kouta::async::Root{}
        , m_timer{this, std::chrono::milliseconds{500}, std::bind_front(&Application::on_timeout, this)}
    {
    }

    void run() override
    {
        // Schedule a no-argument callable for deferred execution
        post(
            []()
            {
                std::cout << "Event loop started" << std::endl;
            });

        // Arm the timer. Its callback runs in this object's event loop.
        m_timer.start();

        // Blocks until stop() is called
        kouta::async::Root::run();
    }

private:
    void on_timeout(kouta::async::Timer&)
    {
        std::cout << "Timer expired, stopping" << std::endl;
        stop();
    }

    kouta::async::Timer m_timer;
};

int main()
{
    Application app{};
    app.run();

    return 0;
}
```

Build and run it with:

```sh
cmake -S . -B build
cmake --build build
./build/my_app
```

Expected output:

```text
Event loop started
Timer expired, stopping
```

### What just happened?

- `Application` derives from `kouta::async::Root`, which owns the Asio I/O context and therefore the event loop.
- `Timer` is a child of `Application`. It shares the same event loop and runs its callback in that loop's thread.
- `post()` defers a callable. The callable is not executed immediately; it runs once control returns to the event loop inside `Root::run()`.
- `Root::run()` blocks the calling thread. `stop()` causes the loop to exit and `run()` to return.
- All components in this tree share one thread. Use `kouta::async::Branch` when a separate event loop/thread is needed.

## Adding child components

Components can be nested as deeply as needed. A component receives its parent in the constructor and registers itself with that parent automatically.

```cpp
#include <iostream>

#include <kouta/async/component.hpp>
#include <kouta/async/root.hpp>

class Printer : public kouta::async::Component
{
public:
    explicit Printer(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void print(int value)
    {
        std::cout << "Value: " << value << std::endl;
    }
};

class Application : public kouta::async::Root
{
public:
    Application()
        : kouta::async::Root{}
        , m_printer{this}
    {
    }

    void run() override
    {
        // Deferred call to a child method
        m_printer.post(&Printer::print, 42);

        // Stop the event loop after the previous event has been handled
        post(
            [this]()
            {
                stop();
            });

        kouta::async::Root::run();
    }

private:
    Printer m_printer;
};

int main()
{
    Application app{};
    app.run();

    return 0;
}
```

Both calls are queued on the same single-threaded event loop. The printer is queued first, so it runs before the stop request.

## Integrating other libraries

- For binary formats, link `kouta::parsing` and see @ref docs-parsing "Parsing library".
- For callbacks that defer execution across components, see @ref docs-callback "Callback library".
- For database access, link `kouta::db` and `kouta::utils` (plus `kouta::db::sqlite` when using the SQLite error handler), then see @ref docs-db "Database library".
- For logger integration and bit sets, see @ref docs-utils "Utils library".

## Next steps

- Read @ref docs-async "Async library" for ownership, branching, threading, and timer details.
- Read @ref docs-callback "Callback library" before storing callbacks or passing arguments to deferred calls.
- Read @ref docs-db "Database library" for the SOCI integration, query builder, and migrations.
