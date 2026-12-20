# Kouta

A small C++20 framework with components that can be reused accross different projects.

## Libraries

The following libraries are available:

- Asynchronous library (`kouta::async`): Provides the basic building blocks for an asynchronous application (event loop access and callbacks).
- Database library (`kouta::db`): A database abstraction layer based on SOCI.
- Parsing library (`kouta::parsing`): Binary packing/parsing functionalities.
- Utilities library (`kouta::utils`): Provides useful utilities such as a logger abstraction or an enumeration-supporting bitset.

## Building

Kouta requires the following third-party libraries:

- [Asio](https://think-async.com/Asio) `1.38.2` for `kouta::async` (included in `third-party/` submodule).
- [Boost.Config](https://www.boost.org/doc/libs/latest/libs/config/doc/html/index.html) `1.92.0` for `kouta::parsing` (included in `third-party/` submodule).
- [Boost.Endian](https://www.boost.org/doc/libs/latest/libs/endian/doc/html/endian.html) `1.92.0` for `kouta::parsing` (included in `third-party/` submodule).
- [SOCI](https://github.com/SOCI/soci) >= `4.0.3` for `kouta::db`. The SQLite backend error handler is provided in the separate `kouta::db::sqlite` target for compatibility with both SOCI 4.0.x and 4.1.x. On SOCI 4.1.1 and newer it only uses the SOCI core error interface; on older releases such as 4.0.3 it links the SOCI SQLite backend. Note that, if the OS package does not provide a CMake helper for SOCI, but it does provide the library, CMake can be configured to attempt to link against SOCI library in the system's path via the `KOUTA_IGNORE_SOCI_CMAKE` CMake option.

```
$ mkdir build && cd build
$ cmake ..
$ cmake --build .
```

All libraries are provided as **shared libraries**.

## Documentation

Documentation can be built with [Doxygen](https://www.doxygen.nl/):

```
$ doxygen Doxyfile
```

The resulting HTML documentation can be found in `docs/html`.

## Testing

Tests are implemented using [GoogleTest](https://github.com/google/googletest) and can be compiled after enabling the `KOUTA_BUILD_TESTS` option in CMake

```
$ cmake --build build --target kouta-tests
```

The above command will generate the binary `build/tests/kouta-tests` which can be executed to run all the test cases.
