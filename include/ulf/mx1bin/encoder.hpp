// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// MX1Bin frame 2 stream encoder
///
/// \file   ulf/mx1bin/encoder.hpp
/// \author Jonas Gahlert
/// \date   02/09/2025

#pragma once

#include <concepts>
#include <span>
#include <ztl/ztl.hpp>
#include "concepts.hpp"
#include "message.hpp"
#include "utility.hpp"

namespace ulf::mx1bin {

template<std::ranges::output_range<uint8_t> R>
struct StreamEncoder;

/// A Message is encodable if `encode` can be defined for this Message
///
/// \tparam T Type
/// \tparam E Encoder type
template<typename T, typename E = StreamEncoder<std::vector<uint8_t>>>
concept EncodableProtocolMessage =
  ProtocolMessage<T> && requires(T t, E e) { encode(t, e); };

/// StreamEncoder
///
/// \details
/// A StreamEncoder encodes given values to the end of its underlying range.
///
/// Compatible values can be given to its `encode` methods and will be
/// dispatched at compile time
///
/// \tparam R Output range type
template<std::ranges::output_range<uint8_t> R>
struct StreamEncoder {
  /// Range CTor
  ///
  /// \param r  Output range
  constexpr StreamEncoder(R& r) : _iter{std::back_inserter(r)} {}

  /// Adds the start of frame bytes
  ///
  /// \return this
  constexpr StreamEncoder& addSOF() {
    *_iter++ = detail::soh;
    *_iter++ = detail::soh;
    return *this;
  }

  /// Adds the end of transmission bytes
  ///
  /// \return this
  constexpr StreamEncoder& addEOT() {
    *_iter++ = detail::eot;
    return *this;
  }

  /// Encodes an uint8_t
  ///
  /// \param val  Value
  constexpr auto encode(uint8_t val) { encode_impl(val); }

  /// Encodes an uint16_t
  ///
  /// \param val  Value
  constexpr auto encode(uint16_t val) { encode_impl(val); }

  /// Encodes an optional value
  ///
  /// \tparam T   Type within optional
  ///
  /// \param val  Value
  template<class T>
  constexpr auto encode(std::optional<T> const val) {
    if (val) encode(*val);
  }

  /// Encodes a strong enum
  ///
  /// \tparam T Type
  ///
  /// \param val  Value
  template<class T>
  requires strong_enum<T, std::uint8_t> || strong_enum<T, std::uint16_t>
  constexpr auto encode(T val) {
    encode_impl(static_cast<std::underlying_type_t<T>>(val));
  }

  /// Encodes a bitfield
  ///
  /// \tparam T Type
  ///
  /// \param val  Value
  template<class T>
  requires bitfield<T, std::uint8_t> || bitfield<T, std::uint16_t>
  constexpr auto encode(T const& val) {
    if constexpr (bitfield<T, std::uint8_t>)
      encode_impl(static_cast<std::uint8_t>(val));
    else if constexpr (bitfield<T, std::uint16_t>)
      encode_impl(static_cast<std::uint16_t>(val));
    else std::unreachable();
  }

  /// Encodes a data array
  ///
  /// \tparam A Array
  ///
  /// \param val Value
  template<data_array A>
  constexpr auto encode(A const& val) {
    return [this, val]<std::size_t... I>(std::index_sequence<I...>) {
      (encode_impl(val[I]), ...);
    }(std::make_index_sequence<std::tuple_size_v<A>>{});
  }

  /// Encodea a data vector
  ///
  /// \tparam V Vector
  ///
  /// \param val Value
  template<data_vector V>
  constexpr auto encode(V const& val) {
    std::ranges::for_each(val, [this](auto const v) { encode_impl(v); });
  }

  /// Encode a list of values in order
  ///
  /// \tparam Args
  ///
  /// \param args
  template<typename... Args>
  constexpr auto encode(Args... args) {
    return (encode(args), ...);
  }

private:
  /// `uint8_t` Encode implementation
  ///
  /// \param val Value
  ///
  /// \return this
  constexpr StreamEncoder& encode_impl(uint8_t val) {
    auto const v{static_cast<uint8_t>(val)};
    if (detail::is_control_char(v)) {
      *_iter++ = detail::dle;
      *_iter++ = v ^ detail::cypher;
    } else *_iter++ = v;
    return *this;
  }

  /// `uint16_t` Encode implementation
  ///
  /// \param val Value
  ///
  /// \return this
  constexpr StreamEncoder& encode_impl(uint16_t val) {
    auto const v{static_cast<uint16_t>(val)};
    encode_impl(static_cast<uint8_t>(v >> 8u));
    encode_impl(static_cast<uint8_t>(v >> 0u));
    return *this;
  }

  std::back_insert_iterator<R> _iter; ///< Iterator
};

/// Encode using member list
///
/// \tparam T Type
/// \tparam R Range
///
/// \param obj      Encodable object
/// \param encoder  Encoder
template<typename T, std::ranges::output_range<uint8_t> R>
requires detail::has_member_list<T>
constexpr void encode(T const& obj, StreamEncoder<R>& encoder) {
  std::apply([&](auto... member) { (encoder.encode(obj.*member), ...); },
             T::members::members);
}

/// Encode a message
///
/// \tparam T Type
/// \tparam R Range
///
/// \param obj  Encodable message
/// \param r    Output range
template<ProtocolMessage T, std::ranges::output_range<uint8_t> R>
constexpr void encode(T const& obj, R& r) {
  StreamEncoder<R> encoder{r};

  encode(obj.head, encoder);
  encode(obj, encoder);
}

} // namespace ulf::mx1bin
