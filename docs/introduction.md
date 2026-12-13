\mainpage

Kouta is a small C++20 framework made of reusable pieces for building applications. It is not a full application framework: each library can be added to a project on its own, and the libraries are designed to compose without hiding the underlying standard-library and third-party types.

## Design at a glance

The framework is organized around small, composable building blocks:

- **Asynchronous components** form a tree. The root owns the event loop and child components obtain it from their parent.
- **Callbacks** decouple the code that produces an event from the code that handles it. The same callback type can represent direct calls, deferred calls into another event loop, or a list of handlers.
- **Database access** is split between a connection-pool `Client`, table-specific `AbstractAdapter` classes, a SQL `QueryBuilder`, and a `MigrationManager`.
- **Binary parsing** keeps `Parser` (a non-owning view over bytes) separate from `Packer` (an owning byte container).
- **Utilities** provide small helpers such as an enumeration-aware bitset and a logging interface.

## Libraries

| Library | Namespace | CMake target | Format | Headers |
| --- | --- | --- | --- | --- |
| Asynchronous | `kouta::async` | `kouta::async` | Shared | `<kouta/async/...>` |
| Callback | `kouta::callback` | `kouta::callback` | Header-only | `<kouta/callback/...>` |
| Database | `kouta::db` | `kouta::db` | Shared | `<kouta/db/...>` |
| Parsing | `kouta::parsing` | `kouta::parsing` | Shared | `<kouta/parsing/...>` |
| Utilities | `kouta::utils` | `kouta::utils` | Shared | `<kouta/utils/...>` |

Notes:

- `kouta::async` publicly links `kouta::callback`, so applications do not need to link the callback target separately when using async.
- The callback library is header-only, but it has its own interface target so that include paths are propagated consistently.
- Database classes derive from `kouta::utils::LoggerAware`. Applications using `kouta::db` should link `kouta::utils` as well.
- The `kouta::db` target is only defined when SOCI is found or the `KOUTA_IGNORE_SOCI_CMAKE` option is enabled.

## Requirements

| Dependency | Version | Used by | Notes |
| --- | --- | --- | --- |
| C++20 compiler | C++20 | All libraries | Required for concepts, `std::span`, `std::format`, and designated initializers. |
| [Asio](https://think-async.com/Asio) | `1.38.2` | `kouta::async` | Included in the `third-party/` submodule. |
| [Boost.Config](https://www.boost.org/doc/libs/latest/libs/config/doc/html/index.html) | `1.92.0` | `kouta::parsing` | Included in the `third-party/` submodule. |
| [Boost.Endian](https://www.boost.org/doc/libs/latest/libs/endian/doc/html/endian.html) | `1.92.0` | `kouta::parsing` | Included in the `third-party/` submodule. |
| [SOCI](https://github.com/SOCI/soci) | `>= 4.1.1` | `kouta::db` | Must be provided by the system or the application. The SQLite backend is used by the examples. |

Make sure the submodules are initialized before building:

```sh
git submodule update --init --recursive
```

## Building

```sh
mkdir build
cd build
cmake ..
cmake --build .
```

All libraries except the callback library are built as **shared libraries**.

Useful CMake options:

| Option | Default | Description |
| --- | --- | --- |
| `KOUTA_BUILD_TESTS` | `OFF` | Builds the GoogleTest-based test binary. |
| `KOUTA_IGNORE_SOCI_CMAKE` | `ON` | When SOCI's CMake helpers are unavailable, attempts to link the system `soci_core` library directly. |

## Integrating into an application

Kouta does not currently define install/export rules. The supported integration path is to add it as a subdirectory (for example as a Git submodule) and link the targets that the application uses:

```cmake
cmake_minimum_required(VERSION 3.18)

project(my_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(kouta)

add_executable(my_app main.cpp)

target_link_libraries(my_app
    PRIVATE
        kouta::async
)
```

The include directories are propagated by the targets; there is no need to add `include/kouta` manually.

If the application uses the database library, link `kouta::utils` as well:

```cmake
target_link_libraries(my_app
    PRIVATE
        kouta::db
        kouta::utils
)
```

Link the SQLite backend (for example `SOCI::SQLite3`, or `soci_sqlite3` when only the plain SOCI libraries are available) only if the application uses backend-specific SOCI APIs directly. The backend error handlers use SOCI's core error interface, and `Client::connect_sqlite()` can load the backend at runtime when SOCI provides dynamic backend loading.

## Documentation

The API reference and these guides are generated with [Doxygen](https://www.doxygen.nl/):

```sh
doxygen Doxyfile
```

The resulting HTML documentation is written to `docs/html`.

## Testing

Tests use [GoogleTest](https://github.com/google/googletest) and are only compiled when `KOUTA_BUILD_TESTS` is enabled:

```sh
cmake -B build -DKOUTA_BUILD_TESTS=ON
cmake --build build --target kouta-tests
./build/tests/kouta-tests
```

## Where to go next

- @ref docs-getting-started "Getting started" — build a minimal application and add it to CMake.
- @ref docs-async "Async library" — components, roots, branches, and timers.
- @ref docs-callback "Callback library" — direct, deferred, null, and list callbacks.
- @ref docs-db "Database library" — clients, adapters, queries, pagination, and migrations.
- @ref docs-parsing "Parsing library" — reading and writing binary data.
- @ref docs-utils "Utils library" — `EnumSet` and logger integration.
