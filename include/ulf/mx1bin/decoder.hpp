// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// MX1Bin stream 2 frame decoder
///
/// \file   ulf/mx1bin/decoder.hpp
/// \author Jonas Gahlert
/// \date   02/09/2025

#pragma once

#include <cassert>
#include <expected>
#include <span>
#include "concepts.hpp"
#include "members.hpp"
#include "message.hpp"
#include "utility.hpp"

namespace ulf::mx1bin {

template<std::input_iterator I, std::sentinel_for<I> S>
struct StreamDecoder;

/// A Message is decodable if `decode` can be defined for this Message
///
/// \tparam T Type
/// \tparam D Decoder type
template<typename T, typename D = StreamDecoder<char const*, char const*>>
concept DecodableProtocolMessage =
  ProtocolMessage<T> && requires(T t, D d) { decode<T>(d); };

/// StreamDecoder
///
/// \details
/// The StreamDecoder iterates over a given input stream and decodes values from
/// it.
///
/// \tparam I Input iterator
/// \tparam S Sentinel for <I>
template<std::input_iterator I, std::sentinel_for<I> S>
struct StreamDecoder {
  /// Range CTor
  ///
  /// \tparam R Input range type
  ///
  /// \param r Input range
  template<std::ranges::input_range R>
  constexpr StreamDecoder(R const& r)
    : _iter{std::ranges::cbegin(r)}, _end{std::ranges::cend(r)} {}

  /// CTor
  ///
  /// \param i Input iterator
  /// \param s Sentinel
  constexpr StreamDecoder(I i, S s) : _iter{i}, _end{s} {}

  /// Strips SOH and EOH
  ///
  /// \return NewDecoder reference
  constexpr StreamDecoder& strip() {
    assert(_iter != _end);
    while (*_iter == detail::soh) _iter++;
    while (*(_end - 1) == detail::eot) _end--;
    return *this;
  }

  /// Strips CRC
  ///
  /// @tparam type Type of CRC (uint8_t or uint16_t)
  /// @return NewDecoder reference
  template<typename type>
  requires std::same_as<type, uint8_t> || std::same_as<type, uint16_t>
  constexpr StreamDecoder& strip_crc() {
    static_cast<void>(decode_crc<type>());
    return *this;
  }

  /// Decodes and strips CRC from the end of the stream
  ///
  /// @tparam type Type of CRC (uint8_t or uint16_t)
  /// @return Decoded CRC
  template<typename type>
  requires std::same_as<type, uint8_t> || std::same_as<type, uint16_t>
  constexpr type decode_crc() {
    type crc{};
    for (uint8_t i{0u}; i < sizeof(type); i++) {
      assert(_iter != _end);
      auto byte{static_cast<uint8_t>(*(_end - 1))};
      _end--;
      if (_iter != _end && *(_end - 1) == detail::dle) {
        byte ^= detail::cypher;
        _end--;
      }
      crc |= static_cast<type>(byte << (8u * i));
    }
    return crc;
  }

  /// Calculate remaining size
  ///
  /// \return Remaining message size
  constexpr size_t remaining() const {
    auto iter{_iter};
    size_t size{0uz};
    while (iter != _end) {
      if (*iter++ == detail::dle) {
        // Encoded
        if (iter++ == _end) break; // Decode error
      } else {
        // Non-encoded
      }
      size++;
    }
    return size;
  }

  /// Check, if message has at least n byte left
  ///
  /// \param n Minimum size to check
  /// \retval true  At least n bytes left
  /// \retval false Not enough bytes left
  constexpr bool has_at_least(size_t const n) const {
    auto iter{_iter};
    size_t size{0uz};
    while (iter != _end && size < n) {
      if (*iter++ == detail::dle) {
        // Encoded
        if (iter++ == _end) break; // Decode error
      } else {
        // Non-encoded
      }
      size++;
    }
    return size >= n;
  }

  /// -- Required fields --

  /// Decode trivial data
  ///
  /// \tparam T Data type
  ///
  /// \return Decoded value
  template<trivial_data T>
  constexpr T decode() {
    if constexpr (std::same_as<uint8_t, T>) {
      return u8();
    } else if constexpr (std::same_as<uint16_t, T>) {
      return u16();
    } else std::unreachable();
  }

  /// Decode strong enum
  ///
  /// \tparam T Enum type
  ///
  /// \return Decoded value
  template<class T>
  requires strong_enum<T, std::uint8_t> || strong_enum<T, std::uint16_t>
  constexpr auto decode() {
    return static_cast<T>(decode<std::underlying_type_t<T>>());
  }

  /// Decode bitfield
  ///
  /// \tparam T Bitfield type
  ///
  /// \return Decoded values
  template<class T>
  requires bitfield<T, std::uint8_t> || bitfield<T, std::uint16_t>
  constexpr auto decode() {
    if constexpr (bitfield<T, std::uint8_t>) return T{decode<uint8_t>()};
    else if constexpr (bitfield<T, std::uint16_t>) return T{decode<uint16_t>()};
    else std::unreachable();
  }

  /// -- Optional fields --

  /// Decode optional trivial data
  ///
  /// \tparam T Optional type
  ///
  /// \return std::nullopt  Out of range
  /// \return T             Decoded value
  template<typename T>
  requires detail::is_optional<T> && optional_trivial_data<T>
  constexpr T decode() {
    if constexpr (std::same_as<detail::remove_optional_t<T>, uint8_t>) {
      return u8_();
    } else if constexpr (std::same_as<detail::remove_optional_t<T>, uint16_t>) {
      return u16_();
    } else std::unreachable();
  }

  /// Decode optional strong enum
  ///
  /// \tparam T Optional type
  ///
  /// \return std::nullopt  Out of range
  /// \return T             Decoded value
  template<typename T>
  requires optional_strong_enum<T, std::uint8_t> ||
           optional_strong_enum<T, std::uint16_t>
  constexpr T decode() {
    if (auto const v{decode<std::optional<
          std::underlying_type_t<detail::remove_optional_t<T>>>>()};
        v)
      return std::make_optional(static_cast<detail::remove_optional_t<T>>(*v));
    return std::nullopt;
  }

  /// Decode optional bitfield
  ///
  /// \tparam T Optional type
  ///
  /// \return std::nullopt  Out of range
  /// \return T             Decoded value
  template<class T>
  requires optional_bitfield<T, uint8_t> || optional_bitfield<T, uint16_t>
  constexpr auto decode() {
    if constexpr (optional_bitfield<T, uint8_t>)
      return T{decode<std::optional<std::uint8_t>>()};
    else if constexpr (optional_bitfield<T, uint16_t>)
      return T{decode<std::optional<std::uint16_t>>()};
    else std::unreachable();
  }

  /// Decode data array
  ///
  /// \tparam A Array type
  ///
  /// \return A Decoded value
  template<data_array A>
  constexpr auto decode() {
    return [this]<std::size_t... Idx>(std::index_sequence<Idx...>) {
      return A{((void)Idx, u8())...};
    }(std::make_index_sequence<std::tuple_size_v<A>>{});
  }

  /// Decode data vector
  ///
  /// \tparam V Vector type
  ///
  /// \return V Decoded value
  template<data_vector V>
  constexpr auto decode() {
    V result{};
    while (result.size() < std::tuple_size_v<V>)
      if (auto const value{u8_()}; value) result.push_back(*value);
      else break;
    return result;
  }

private:
  /// Decode next uint8
  ///
  /// \warning  UB if out of data
  /// \return   Decoded value
  uint8_t u8() {
    if (*_iter == detail::dle) { // Encoded
      _iter++;
      return static_cast<uint8_t>(*_iter++ ^ detail::cypher);
    }
    // Non-encoded
    return static_cast<uint8_t>(*_iter++);
  } // namespace ulf::mx1bin

  /// Decode next uint8 - checked
  ///
  /// \retval std::nullopt  Out of data
  /// \retval uint8_t       Decoded value
  std::optional<uint8_t> u8_() {
    if (_iter == _end) return std::nullopt;
    if (*_iter == detail::dle) {
      // Encoded
      _iter++;
      return _iter != _end ? std::make_optional(
                               static_cast<uint8_t>(*_iter++ ^ detail::cypher))
                           : std::nullopt;
    }
    // Non-encoded
    return static_cast<uint8_t>(*_iter++);
  }

  /// Decode next uint16
  ///
  /// \warning  UB if out of data
  /// \return   Decoded value
  uint16_t u16() {
    return static_cast<uint16_t>(static_cast<uint32_t>(u8()) << 8u |
                                 static_cast<uint32_t>(u8()) << 0u);
  }

  /// Decode next uint16 - checked
  ///
  /// \retval std::nullopt  Out of data
  /// \retval uint16        Decoded value
  std::optional<uint16_t> u16_() {
    if (auto const hi{u8_()})
      if (auto const lo{u8_()})
        return static_cast<uint16_t>(static_cast<uint32_t>(*hi) << 8u |
                                     static_cast<uint32_t>(*lo) << 0u);
    return std::nullopt;
  }

  I _iter; ///< Iterator
  S _end;  ///< End
};

/// Range deduction guide
///
/// \tparam R Input range
template<std::ranges::input_range R>
StreamDecoder(R const&)
  -> StreamDecoder<decltype(std::declval<R const&>().cbegin()),
                   decltype(std::declval<R const&>().cend())>;

/// Decode message head
///
/// \warning Available data unchecked
///
/// \tparam Head    Head type
/// \tparam I       Input iterator
/// \tparam S       Sentinel for I
///
/// \param decoder  Decoder
///
/// \return Head        Decoded message head
template<ProtocolHead Head, typename I, typename S>
constexpr Head decode(StreamDecoder<I, S>& decoder) {
  using head_t = Head;
  using head_members_t = typename head_t::members;

  return std::apply(
    [&](auto&&... args) {
      return Head{decoder.template decode<member_type_t<decltype(args)>>()...};
    },
    head_members_t::members);
}

/// Decode message head
///
/// \tparam Head    Head type
/// \tparam I       Input iterator
/// \tparam S       Sentinel for I
///
/// \param decoder  Decoder
///
/// \return std::errc   Not enough bytes
/// \return Head        Decoded message head
template<ProtocolHead Head, typename I, typename S>
constexpr std::expected<Head, std::errc>
try_decode(StreamDecoder<I, S>& decoder) {
  using head_t = Head;
  using head_members_t = typename head_t::members;
  if (!decoder.has_at_least(head_members_t::required_stream_size))
    return std::unexpected(std::errc::invalid_argument);
  return decode<Head>(decoder);
}

/// Decode Message
///
/// \tparam Message Message type
/// \tparam I       Input iterator
/// \tparam S       Sentinel for I
///
/// \param decoder  Message decoder
///
/// \return std::errc   Not enough bytes
/// \return Message     Decoded message
template<ProtocolMessage Message, typename I, typename S>
constexpr std::expected<Message, std::errc>
decode(StreamDecoder<I, S>& decoder) {
  using message_t = Message;
  using message_members_t = typename message_t::members;
  using message_head_t = typename Message::Head;

  if (!decoder.has_at_least(detail::required_message_stream_size<Message>))
    return std::unexpected(std::errc::invalid_argument);

  return std::apply(
    [&](auto&&... args) {
      return Message{
        decode<message_head_t>(decoder),
        decoder.template decode<member_type_t<decltype(args)>>()...};
    },
    message_members_t::members);
}

/// Decode Message
///
/// \tparam Message Message type
/// \tparam R       Input range type
///
/// \param r  Range to decode from
///
/// \return std::errc   Insufficient data
/// \return Message     Decoded message
template<class Message, std::ranges::input_range R>
constexpr auto decode(R const& r) {
  StreamDecoder decoder{r};
  return decode<Message>(decoder);
}

/// Strip stream and decode Message
///
/// Strips `SOF`, `EOT` and `CRC` (dependent)
///
/// \tparam Message Message type
/// \tparam R       Input range type
///
/// \param r  Range to decode from
///
/// \return std::errc   Insufficient data
/// \return Message     Decoded message
template<class Message, std::ranges::input_range R>
constexpr auto strip_and_decode(R const& r) {
  StreamDecoder decoder{r};

  decoder.strip();
  if constexpr (LongMessage<Message>) decoder.template strip_crc<uint16_t>();
  else if constexpr (ShortMessage<Message>)
    decoder.template strip_crc<uint8_t>();
  else std::unreachable();

  return decode<Message>(decoder);
}

} // namespace ulf::mx1bin
