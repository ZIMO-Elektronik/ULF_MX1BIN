// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Concepts
///
/// \file   concepts.hpp
/// \author Jonas Gahlert
/// \date   30/11/2026

#pragma once

#include <array>
#include <concepts>
#include <cstdint>
#include <optional>
#include <ztl/ztl.hpp>

namespace std {
template<typename T, std::size_t N>
struct tuple_size<ztl::inplace_vector<T, N>>
  : integral_constant<std::size_t, N> {};
} // namespace std

namespace ulf::mx1bin {

namespace detail {

/// Checks if a type is an std::optional<T>
///
/// \tparam T Type
template<typename T>
concept is_optional =
  requires { typename T::value_type; } &&
  std::same_as<std::remove_cvref_t<T>,
               std::optional<std::remove_cvref_t<typename T::value_type>>>;

/// Removes the outer optional type
///
/// \tparam T Optional type
template<is_optional T>
using remove_optional_t = std::remove_cvref_t<typename T::value_type>;

/// Checks if a type is an explicitly typed enum
///
/// \tparam T Type
/// \tparam U Underlying type
template<typename T, typename U>
concept typed_enum =
  std::is_enum_v<T> && std::same_as<std::underlying_type_t<T>, U>;

/// Checks if a type is explicitly convertible
///
/// \tparam T   Type
/// \tparam To  Type to convert to
template<typename T, typename To>
concept explicitly_convertible_to = requires(T t) { static_cast<To>(t); };

/// Checks if a type has a valid head definition
///
/// \tparam T Type
template<typename T>
concept has_head = requires { typename T::Head; } && requires(T t) { t.head; };

/// Checks if a type has a memberlist definition
///
/// \tparam T Type
template<typename T>
concept has_member_list = requires { typename T::members; };

} // namespace detail

/// Trivial data is defined as explicitly `uint8_t` or `uint16_t`
///
/// \tparam T Type
template<typename T>
concept trivial_data = (std::same_as<std::remove_cvref_t<T>, std::uint8_t>) ||
                       (std::same_as<std::remove_cvref_t<T>, std::uint16_t>);

/// Optional `trivial_data`
///
/// \tparam T Type
template<typename T>
concept optional_trivial_data =
  (detail::is_optional<T>) && (trivial_data<detail::remove_optional_t<T>>);

/// Bitfields are defined as struct with explicit conversion to a given
/// type, as well as being constructible from the same type.
///
/// \tparam T Type
/// \tparam S Underlying type
template<typename T, typename S>
concept bitfield =
  (!detail::is_optional<T>) && (!trivial_data<T>) &&
  (std::constructible_from<T, S>) && detail::explicitly_convertible_to<T, S>;

/// Optional `bitfield`
///
/// \tparam T Type
/// \tparam S Underlying type
template<typename T, typename S>
concept optional_bitfield =
  (detail::is_optional<T>) && (!optional_trivial_data<T>) &&
  (std::constructible_from<detail::remove_optional_t<T>, S>) &&
  detail::explicitly_convertible_to<detail::remove_optional_t<T>, S>;

/// Strong enums are defined as `enum class`, which deletes the implicit
/// conversions.
///
/// \tparam T Type
/// \tparam S Underlying type
template<typename T, typename S>
concept strong_enum =
  (!detail::is_optional<T>) && (!trivial_data<T>) &&
  (detail::typed_enum<T, S>) && (!std::convertible_to<T, S>);

/// Optional `strong_enum`
///
/// \tparam T Type
/// \tparam S Underlying type
template<typename T, typename S>
concept optional_strong_enum =
  (detail::is_optional<T>) && (!optional_trivial_data<T>) &&
  (detail::typed_enum<detail::remove_optional_t<T>, S>) &&
  (!std::convertible_to<detail::remove_optional_t<T>, S>);

/// A data array is defined as an sized amount of required data. It is
/// only valid if complete.
///
/// \tparam T Type
template<typename T>
concept data_array =
  std::same_as<std::ranges::range_value_t<T>, std::uint8_t> &&
  std::same_as<T, std::array<std::uint8_t, std::tuple_size_v<T>>>;

/// A data vector is defined as a optional data with a maximum size.
///
/// \tparam T Type
template<typename T>
concept data_vector =
  std::same_as<std::ranges::range_value_t<T>, std::uint8_t> &&
  std::same_as<T, ztl::inplace_vector<std::uint8_t, std::tuple_size_v<T>>>;

/// Required parameters are non-optional data fields or arrays
///
/// \tparam T Type
template<typename T>
concept required =
  (trivial_data<T>) || (bitfield<T, std::uint8_t>) ||
  (bitfield<T, std::uint16_t>) || (strong_enum<T, std::uint8_t>) ||
  (strong_enum<T, std::uint16_t>) || (data_array<T>);

/// Optional parameters optionals or data vectors
///
/// \tparam T Type
template<typename T>
concept optional =
  (optional_trivial_data<T>) || (optional_bitfield<T, std::uint8_t>) ||
  (optional_bitfield<T, std::uint16_t>) ||
  (optional_strong_enum<T, std::uint8_t>) ||
  (optional_strong_enum<T, std::uint16_t>) || (data_vector<T>);

} // namespace ulf::mx1bin
