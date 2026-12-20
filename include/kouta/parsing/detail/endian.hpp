#pragma once

#include <array>
#include <bit>
#include <climits>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

namespace kouta::parsing::detail
{
    static_assert(CHAR_BIT == 8, "kouta::parsing requires 8-bit bytes");

    // Explicit scalar types only; bool has no meaningful byte representation.
    template<class T>
    concept SupportedInteger =
        std::integral<T> && !std::same_as<T, bool> && std::same_as<T, std::remove_cvref_t<T>>;

    // Only full-width IEEE 754 types supported by this implementation.
    template<class T>
    concept SupportedFloating = std::same_as<T, float> || std::same_as<T, double>;

    template<class T>
    concept SupportedScalar = SupportedInteger<T> || SupportedFloating<T>;

    /// @brief Normalize std::endian::native to a concrete byte order.
    inline constexpr std::endian resolve_order(std::endian order) noexcept
    {
        // Reversing bytes relies on the host having a homogeneous byte order.
        static_assert(std::endian::native == std::endian::big || std::endian::native == std::endian::little,
                      "mixed-endian hosts are not supported");

        // Callers only branch on big/little, so map std::endian::native to the
        // concrete host order; explicit big/little values pass through unchanged.
        if (order == std::endian::native)
        {
            return std::endian::native;
        }

        return order;
    }

    /// @brief Load an integer of @p T from @p count bytes in the specified byte order.
    template<SupportedInteger T>
    T load_integer(std::endian order, const std::uint8_t* data, std::size_t count)
    {
        // Assemble in unsigned arithmetic; only convert back to the signed type at the end.
        using U = std::make_unsigned_t<T>;
        using Big = std::uintmax_t;

        U bits{};

        if (resolve_order(order) == std::endian::big)
        {
            // Bytes arrive most-significant first; accumulate by shifting left.
            for (std::size_t i{}; i < count; ++i)
            {
                bits = static_cast<U>((static_cast<Big>(bits) << 8) | data[i]);
            }
        }
        else
        {
            // Bytes arrive least-significant first; place each at its byte offset.
            for (std::size_t i{}; i < count; ++i)
            {
                bits |= static_cast<U>(static_cast<Big>(data[i]) << (8 * i));
            }
        }

        if constexpr (std::signed_integral<T>)
        {
            // Avoid shifting by the full width, which would be undefined.
            if (count < sizeof(T))
            {
                const auto width{static_cast<unsigned>(count * 8)};

                // For signed values narrower than T, propagate the extracted sign bit
                // into the unused upper bits.
                if (((bits >> (width - 1)) & U{1}) != 0)
                {
                    bits |= static_cast<U>(~Big{0} << width);
                }
            }
        }

        return static_cast<T>(bits);
    }

    /// @brief Store an integer of @p T into @p count bytes in the specified byte order.
    template<SupportedInteger T>
    void store_integer(std::endian order, T value, std::uint8_t* data, std::size_t count)
    {
        using U = std::make_unsigned_t<T>;
        using Big = std::uintmax_t;

        // Converting to unsigned preserves the low bytes of negative values
        // (two's complement); truncation happens by emitting only `count` bytes.
        const auto bits{static_cast<U>(value)};

        if (resolve_order(order) == std::endian::big)
        {
            // Big-endian: emit the most-significant byte first.
            for (std::size_t i{}; i < count; ++i)
            {
                data[i] = static_cast<std::uint8_t>(
                    static_cast<Big>(bits) >> (8 * (count - 1 - i)));
            }
        }
        else
        {
            // Little-endian: emit the least-significant byte first.
            for (std::size_t i{}; i < count; ++i)
            {
                data[i] = static_cast<std::uint8_t>(static_cast<Big>(bits) >> (8 * i));
            }
        }
    }

    /// @brief Load a floating-point value from its byte representation in the specified byte order.
    template<SupportedFloating T>
    T load_floating(std::endian order, const std::uint8_t* data)
    {
        static_assert(std::numeric_limits<T>::is_iec559,
                      "only IEEE 754 floating-point values are supported");

        // Work on the raw object representation so floating-point arithmetic
        // never touches the value.
        std::array<std::uint8_t, sizeof(T)> raw{};

        // No reversal is needed when the wire order matches the host layout.
        if (resolve_order(order) == std::endian::native)
        {
            std::memcpy(raw.data(), data, sizeof(T));
        }
        else
        {
            for (std::size_t i{}; i < sizeof(T); ++i)
            {
                raw[sizeof(T) - 1 - i] = data[i];
            }
        }

        // Preserve the exact bit pattern, including signed zero and subnormals.
        T value;
        std::memcpy(&value, raw.data(), sizeof(T));
        return value;
    }

    /// @brief Store a floating-point value as bytes in the specified byte order.
    template<SupportedFloating T>
    void store_floating(std::endian order, T value, std::uint8_t* data)
    {
        static_assert(std::numeric_limits<T>::is_iec559,
                      "only IEEE 754 floating-point values are supported");

        // Capture the host representation, then emit it in the requested order.
        std::array<std::uint8_t, sizeof(T)> raw{};
        std::memcpy(raw.data(), &value, sizeof(T));

        // No reversal is needed when the wire order matches the host layout.
        if (resolve_order(order) == std::endian::native)
        {
            std::memcpy(data, raw.data(), sizeof(T));
        }
        else
        {
            for (std::size_t i{}; i < sizeof(T); ++i)
            {
                data[i] = raw[sizeof(T) - 1 - i];
            }
        }
    }
}  // namespace kouta::parsing::detail
