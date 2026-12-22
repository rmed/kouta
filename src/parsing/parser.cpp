#include "kouta/parsing/parser.hpp"

#include <stdexcept>

namespace kouta::parsing
{
    Parser::Parser(const View& view)
        : m_view{view}
    {
    }

    const Parser::View& Parser::view() const
    {
        return m_view;
    }

    std::size_t Parser::size() const
    {
        return m_view.size_bytes();
    }

    std::uint8_t Parser::extract_uint8(std::size_t offset) const
    {
        check_bounds(offset, sizeof(std::uint8_t));
        return m_view[offset];
    }

    std::int8_t Parser::extract_int8(std::size_t offset) const
    {
        check_bounds(offset, sizeof(std::int8_t));
        return static_cast<std::int8_t>(m_view[offset]);
    }

    std::uint16_t Parser::extract_uint16(std::endian order, std::size_t offset) const
    {
        return extract<std::uint16_t>(order, offset);
    }

    std::int16_t Parser::extract_int16(std::endian order, std::size_t offset) const
    {
        return extract<std::int16_t>(order, offset);
    }

    std::uint32_t Parser::extract_uint24(std::endian order, std::size_t offset) const
    {
        return extract<std::uint32_t, 3>(order, offset);
    }

    std::int32_t Parser::extract_int24(std::endian order, std::size_t offset) const
    {
        return extract<std::int32_t, 3>(order, offset);
    }

    std::uint32_t Parser::extract_uint32(std::endian order, std::size_t offset) const
    {
        return extract<std::uint32_t>(order, offset);
    }

    std::int32_t Parser::extract_int32(std::endian order, std::size_t offset) const
    {
        return extract<std::int32_t>(order, offset);
    }

    std::uint64_t Parser::extract_uint40(std::endian order, std::size_t offset) const
    {
        return extract<std::uint64_t, 5>(order, offset);
    }

    std::int64_t Parser::extract_int40(std::endian order, std::size_t offset) const
    {
        return extract<std::int64_t, 5>(order, offset);
    }

    std::uint64_t Parser::extract_uint48(std::endian order, std::size_t offset) const
    {
        return extract<std::uint64_t, 6>(order, offset);
    }

    std::int64_t Parser::extract_int48(std::endian order, std::size_t offset) const
    {
        return extract<std::int64_t, 6>(order, offset);
    }

    std::uint64_t Parser::extract_uint56(std::endian order, std::size_t offset) const
    {
        return extract<std::uint64_t, 7>(order, offset);
    }

    std::int64_t Parser::extract_int56(std::endian order, std::size_t offset) const
    {
        return extract<std::int64_t, 7>(order, offset);
    }

    std::uint64_t Parser::extract_uint64(std::endian order, std::size_t offset) const
    {
        return extract<std::uint64_t>(order, offset);
    }

    std::int64_t Parser::extract_int64(std::endian order, std::size_t offset) const
    {
        return extract<std::int64_t>(order, offset);
    }

    float Parser::extract_float(std::endian order, std::size_t offset) const
    {
        return extract<float>(order, offset);
    }

    double Parser::extract_double(std::endian order, std::size_t offset) const
    {
        return extract<double>(order, offset);
    }

    std::string Parser::extract_string(std::size_t offset, std::size_t count) const
    {
        check_bounds(offset, count);

        auto src_it{m_view.begin() + offset};

        return std::string{src_it, src_it + count};
    }

    void Parser::check_bounds(std::size_t offset, std::size_t count) const
    {
        if ((offset + count) > size())
        {
            throw std::out_of_range("not enough bytes to extract");
        }
    }
}  // namespace kouta::parsing
