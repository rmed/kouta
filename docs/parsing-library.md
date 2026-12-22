# Parsing library {#docs-parsing}

The parsing library provides two complementary classes for working with binary data:

- `kouta::parsing::Parser` reads values from an existing byte sequence without owning it.
- `kouta::parsing::Packer` owns a byte container and appends values to it.

Both classes support integer values of several widths, floating-point values, strings, and raw bytes. Multi-byte values are endian-aware and use `std::endian`. Conversion is implemented directly with standard C++20 facilities; no third-party dependency is required.

The generic `extract<T, NBytes>()` and `append<T, NBytes>()` methods accept the byte count as a template argument. For integers, `NBytes` may be smaller than `sizeof(T)`: extraction zero-extends unsigned values and sign-extends signed values, while appending writes the low `NBytes` bytes. For floating-point values, `NBytes` must equal `sizeof(T)` and the host representation must be IEEE 754 (`float`/`double`). Mixed-endian hosts are not supported.

## Parser

Implemented in `kouta/parsing/parser.hpp` as `kouta::parsing::Parser`.

`Parser` is backed by `std::span<const std::uint8_t>`, so it does not own or copy the data it reads. It is cheap to construct and copy, but it is not thread-safe if the underlying data is modified concurrently.

### API

| Method | Description |
| --- | --- |
| `Parser(const View& view)` | Construct from a span-like byte sequence. |
| `view()` | Return the underlying `std::span<const std::uint8_t>`. |
| `size()` | Return the number of bytes in the view. |
| `extract<T, NBytes = sizeof(T)>(order, offset)` | Extract `NBytes` bytes as a native `T`. |
| `extract_uint8(offset)` / `extract_int8(offset)` | Read one byte. |
| `extract_uint16(order, offset)` / `extract_int16(order, offset)` | Read 2 bytes. |
| `extract_uint24(order, offset)` / `extract_int24(order, offset)` | Read 3 bytes into a 32-bit value. |
| `extract_uint32(order, offset)` / `extract_int32(order, offset)` | Read 4 bytes. |
| `extract_uint40(order, offset)` / `extract_int40(order, offset)` | Read 5 bytes into a 64-bit value. |
| `extract_uint48(order, offset)` / `extract_int48(order, offset)` | Read 6 bytes into a 64-bit value. |
| `extract_uint56(order, offset)` / `extract_int56(order, offset)` | Read 7 bytes into a 64-bit value. |
| `extract_uint64(order, offset)` / `extract_int64(order, offset)` | Read 8 bytes. |
| `extract_float(order, offset)` / `extract_double(order, offset)` | Read a floating-point value. |
| `extract_string(offset, count)` | Read `count` bytes as a string. |

The named `extract_*()` methods are convenience wrappers around `extract<T, NBytes>()`.

All extraction methods throw `std::out_of_range` when the requested range is outside the view. Check `size()` or catch the exception at the framing layer.

`extract_string()` is virtual, so a subclass can implement custom behaviour, such as stopping at a null character.

### Example

```cpp
#include <bit>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include <kouta/parsing/parser.hpp>

int main()
{
    std::vector<std::uint8_t> buffer{
        // uint16: 7465
        0x1D, 0x29,
        // uint32: 3685852310
        0xDB, 0xB1, 0xA4, 0x96,
        // string: "Hello"
        0x48, 0x65, 0x6C, 0x6C, 0x6F};

    kouta::parsing::Parser parser{buffer};

    if (parser.size() < 11)
    {
        std::cerr << "Not enough data" << std::endl;
        return 1;
    }

    auto first{parser.extract_uint16(std::endian::big, 0)};
    auto second{parser.extract_uint32(std::endian::big, 2)};
    std::string text{parser.extract_string(6, 5)};

    std::cout << first << ", " << second << ", " << text << std::endl;

    // A read-only view of the original bytes
    kouta::parsing::Parser::View view{parser.view()};

    return 0;
}
```

The same parser can be reused for a different byte order:

```cpp
auto value_be{parser.extract_uint32(std::endian::big, 0)};
auto value_le{parser.extract_uint32(std::endian::little, 0)};

// Select the host order explicitly when the protocol uses native endianness
auto native_order{std::endian::native == std::endian::little ? std::endian::little : std::endian::big};
auto native_value{parser.extract_uint32(native_order, 0)};
```

The generic API allows any supported width to be specified at compile time:

```cpp
// Read a 24-bit signed value and sign-extend it to std::int32_t
auto i24{parser.extract<std::int32_t, 3>(std::endian::big, 6)};

// Read a 16-bit unsigned value
auto u16{parser.extract<std::uint16_t>(std::endian::little, 10)};
```

To customise string handling, derive from `Parser` and override the virtual method:

```cpp
#include <string>

#include <kouta/parsing/parser.hpp>

class NullTerminatedParser : public kouta::parsing::Parser
{
public:
    using kouta::parsing::Parser::Parser;

    std::string extract_string(std::size_t offset, std::size_t count) const override
    {
        std::string value{kouta::parsing::Parser::extract_string(offset, count)};

        if (auto pos{value.find('\0')}; pos != std::string::npos)
        {
            value.resize(pos);
        }

        return value;
    }
};
```

## Packer

Implemented in `kouta/parsing/packer.hpp` as `kouta::parsing::Packer`.

`Packer` owns a `std::vector<std::uint8_t>` and appends values to it. Unlike `Parser`, it has no offsets: every operation appends to the end of the current buffer.

### API

| Method | Description |
| --- | --- |
| `Packer()` | Construct with an empty container. |
| `Packer(std::size_t count)` | Pre-allocate `count` bytes. The container can still grow. |
| `data()` | Return a reference to the underlying `std::vector<std::uint8_t>`. |
| `size()` | Return the current number of bytes. |
| `append<T, NBytes = sizeof(T)>(order, value)` | Append `NBytes` bytes representing a `T`. |
| `append_uint8(value)` / `append_int8(value)` | Append one byte. |
| `append_uint16(order, value)` / `append_int16(order, value)` | Append 2 bytes. |
| `append_uint24(order, value)` / `append_int24(order, value)` | Append the low 3 bytes of a 32-bit value. |
| `append_uint32(order, value)` / `append_int32(order, value)` | Append 4 bytes. |
| `append_uint40(order, value)` / `append_int40(order, value)` | Append the low 5 bytes of a 64-bit value. |
| `append_uint48(order, value)` / `append_int48(order, value)` | Append the low 6 bytes of a 64-bit value. |
| `append_uint56(order, value)` / `append_int56(order, value)` | Append the low 7 bytes of a 64-bit value. |
| `append_uint64(order, value)` / `append_int64(order, value)` | Append 8 bytes. |
| `append_float(order, value)` / `append_double(order, value)` | Append a floating-point value. |
| `append_string(value)` | Append all characters of a `std::string`. No terminator is added. |
| `append_byte(value)` | Append one byte; equivalent to `append_uint8()`. |
| `append_bytes(first, last)` | Append an iterator range. |
| `append_bytes(std::initializer_list<std::uint8_t>)` | Append an initializer list. |
| `append_bytes(const std::span<const std::uint8_t>&)` | Append a span. |

The named `append_*()` methods are convenience wrappers around `append<T, NBytes>()`.

### Example

```cpp
#include <bit>
#include <cstdint>
#include <iostream>
#include <vector>

#include <kouta/parsing/packer.hpp>
#include <kouta/parsing/parser.hpp>

int main()
{
    kouta::parsing::Packer packer{};

    packer.append_uint8(0xFE);
    packer.append_uint16(std::endian::big, std::uint16_t{7465});
    packer.append_uint32(std::endian::big, std::uint32_t{3685852310});
    packer.append_string("Hello");
    packer.append_bytes({0xDE, 0xAD, 0xBE, 0xEF});

    // Read the packed data back
    kouta::parsing::Parser parser{packer.data()};

    auto byte{parser.extract_uint8(0)};
    auto number{parser.extract_uint16(std::endian::big, 1)};
    auto large{parser.extract_uint32(std::endian::big, 3)};
    auto text{parser.extract_string(7, 5)};

    std::cout << static_cast<int>(byte) << ", " << number << ", " << large << ", " << text << std::endl;

    return 0;
}
```

## Framing and strings

Neither class imposes a message format. In particular, `append_string()` does not write a length or a null terminator, and `extract_string()` requires the caller to provide the character count. This is intentional: the caller decides how messages are framed.

Common approaches are:

- prefix the string with a length using an integer append/extract call,
- use a fixed-size field,
- read up to a delimiter and use a custom `extract_string()` override.

## Relationship to the old `kouta::io` package

Earlier versions of Kouta exposed these types under `kouta::io` with different method names. The current API is:

- namespace `kouta::parsing`,
- headers `<kouta/parsing/parser.hpp>` and `<kouta/parsing/packer.hpp>`,
- explicit methods such as `extract_uint16()`, `extract_float()`, `append_uint32()`, and `append_string()`,
- generic `extract<T, NBytes>()` and `append<T, NBytes>()` methods for specifying the width directly,
- `std::endian::big` / `std::endian::little` instead of a custom order enum.
