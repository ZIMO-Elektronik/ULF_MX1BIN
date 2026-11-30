// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Members list
///
/// \file   ulf/mx1bin/members.hpp
/// \author Jonas Gahlert
/// \date   30/11/2026

#pragma once

#include <tuple>
#include "concepts.hpp"
#include "utility.hpp"

namespace ulf::mx1bin {

/// Utility type to get the actual type of a member in a member list
///
/// \tparam Class   Class of member
/// \tparam Member  Member
///
/// \return Member type
template<typename Class, typename Member>
Member member_type_of(Member Class::*);

/// Utility to get the actual type of a member in a member list
///
/// \tparam T Member
///
/// \return Member type
template<typename T>
using member_type_t =
  decltype(member_type_of(std::declval<std::remove_cvref_t<T>>()));

/// Member helper type
///
/// \tparam Member  Member
template<auto Member>
struct member {
  static constexpr auto inner = Member;
};

/// Member list
///
/// \details
/// This forms a static list of member pointers from a list of `member` types.
///
/// \tparam Ts  List of members
template<typename... Ts>
struct member_list {
  /// Member list
  inline static constexpr auto members = std::tuple{Ts::inner...};

  /// Stream size of all members combined (required AND optional)
  inline static constexpr std::size_t stream_size = std::apply(
    []<typename... Members>(Members... members) constexpr {
      return (std::size_t{0} + ... +
              detail::stream_size<member_type_t<decltype(members)>>());
    },
    members);

  /// Stream size of all members combined (ONLY required)
  inline static constexpr std::size_t required_stream_size = std::apply(
    []<typename... Members>(Members... members) constexpr {
      return (std::size_t{0} + ... +
              detail::required_stream_size<member_type_t<decltype(members)>>());
    },
    members);
};

} // namespace ulf::mx1bin
