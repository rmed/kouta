#include "kouta/parsing/packer.hpp"

namespace kouta::parsing
{
    Packer::Packer(std::size_t count)
        : m_data{}
    {
        m_data.reserve(count);
    }

    const Packer::Container& Packer::data() const
    {
        return m_data;
    }

    Packer::Container& Packer::data()
    {
        return m_data;
    }

    std::size_t Packer::size() const
    {
        return m_data.size();
    }

    void Packer::append_uint8(std::uint8_t value)
    {
        m_data.emplace_back(value);
    }

    void Packer::append_int8(std::int8_t value)
    {
        m_data.emplace_back(static_cast<std::uint8_t>(value));
    }

    void Packer::append_uint16(std::endian order, std::uint16_t value)
    {
        append<std::uint16_t>(order, value);
    }

    void Packer::append_int16(std::endian order, std::int16_t value)
    {
        append<std::int16_t>(order, value);
    }

    void Packer::append_uint24(std::endian order, std::uint32_t value)
    {
        append<std::uint32_t, 3>(order, value);
    }

    void Packer::append_int24(std::endian order, std::int32_t value)
    {
        append<std::int32_t, 3>(order, value);
    }

    void Packer::append_uint32(std::endian order, std::uint32_t value)
    {
        append<std::uint32_t>(order, value);
    }

    void Packer::append_int32(std::endian order, std::int32_t value)
    {
        append<std::int32_t>(order, value);
    }

    void Packer::append_uint40(std::endian order, std::uint64_t value)
    {
        append<std::uint64_t, 5>(order, value);
    }

    void Packer::append_int40(std::endian order, std::int64_t value)
    {
        append<std::int64_t, 5>(order, value);
    }

    void Packer::append_uint48(std::endian order, std::uint64_t value)
    {
        append<std::uint64_t, 6>(order, value);
    }

    void Packer::append_int48(std::endian order, std::int64_t value)
    {
        append<std::int64_t, 6>(order, value);
    }

    void Packer::append_uint56(std::endian order, std::uint64_t value)
    {
        append<std::uint64_t, 7>(order, value);
    }

    void Packer::append_int56(std::endian order, std::int64_t value)
    {
        append<std::int64_t, 7>(order, value);
    }

    void Packer::append_uint64(std::endian order, std::uint64_t value)
    {
        append<std::uint64_t>(order, value);
    }

    void Packer::append_int64(std::endian order, std::int64_t value)
    {
        append<std::int64_t>(order, value);
    }

    void Packer::append_float(std::endian order, float value)
    {
        append<float>(order, value);
    }

    void Packer::append_double(std::endian order, double value)
    {
        append<double>(order, value);
    }

    void Packer::append_string(const std::string& value)
    {
        m_data.insert(m_data.end(), value.cbegin(), value.cend());
    }

    void Packer::append_byte(std::uint8_t value)
    {
        m_data.emplace_back(value);
    }

    void Packer::append_bytes(std::initializer_list<std::uint8_t> bytes)
    {
        m_data.insert(m_data.end(), bytes);
    }

    void Packer::append_bytes(const std::span<const std::uint8_t>& view)
    {
        m_data.insert(m_data.end(), view.begin(), view.end());
    }
}  // namespace kouta::parsing
