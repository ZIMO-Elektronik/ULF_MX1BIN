// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Message structs
///
/// \file   ulf/mx1bin/message.hpp
/// \author Jonas Gahlert
/// \date   16/07/2025

#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <ranges>
#include <span>
#include <system_error>
#include <variant>
#include <vector>
#include <ztl/inplace_vector.hpp>
#include "bitfields.hpp"
#include "commands.hpp"
#include "concepts.hpp"
#include "utility.hpp"

#include "message/acceleration.hpp"
#include "message/accessory_control.hpp"
#include "message/accessory_memory_query.hpp"
#include "message/ack.hpp"
#include "message/address_control.hpp"
#include "message/command_station_cv_manip.hpp"
#include "message/command_station_equipment_query.hpp"
#include "message/command_station_io_query.hpp"
#include "message/decoder_cv_manip.hpp"
#include "message/decoder_multi_cv_manip.hpp"
#include "message/invert_function_bits.hpp"
#include "message/loco_control.hpp"
#include "message/loco_memory_query.hpp"
#include "message/message_base.hpp"
#include "message/nak.hpp"
#include "message/reset.hpp"
#include "message/serial_info.hpp"
#include "message/shuttle_train.hpp"
#include "message/track_control.hpp"

namespace ulf::mx1bin {

namespace detail {

/// This concept explicitly states types that are Short messages even if the
/// definition says otherwise
///
/// \tparam T Message
template<class T>
concept ShortMessageException = false;

/// This concept explicitly states types that are Long messages even if the
/// definition says otherwise
///
/// \tparam T Message
template<class T>
concept LongMessageException = false;

} // namespace detail

/// Protocol message concept
///
/// \details
/// Many mechanisms used in this library need a definition for a message head
/// and their respective member lists
///
/// \tparam T Message
template<typename T>
concept ProtocolMessage = detail::has_member_list<T> && detail::has_head<T> &&
                          detail::has_member_list<typename T::Head>;

/// Protocol head concept
///
/// \tparam T Message head
template<typename T>
concept ProtocolHead = detail::has_member_list<T> && !detail::has_head<T>;

/// Long frame message concept
///
/// \details
/// Unless an exception says otherwise, a message is long when its stream size
/// exceeds 14 bytes total.
///
/// \tparam T Message
template<class T>
concept LongMessage =
  detail::LongMessageException<T> ||
  (!detail::ShortMessageException<T> && ProtocolMessage<T> && requires {
    requires T::members::stream_size + T::Head::members::stream_size > 15uz;
  });

/// Short frame message concept
///
/// \details
/// Unless an exception says otherwise, a message is short when its stream size
/// does NOT exceed 14 bytes.
///
/// \tparam T Message
template<class T>
concept ShortMessage =
  detail::ShortMessageException<T> ||
  (!detail::LongMessageException<T> && ProtocolMessage<T> && !LongMessage<T>);

/// Message
using Message = std::variant<Ack,
                             Nak,
                             Reset,
                             TrackControl,
                             TrackControl::Reply,
                             LocoControl,
                             LocoControl::Reply,
                             InvertFunctionBits,
                             InvertFunctionBits::Reply,
                             Acceleration,
                             Acceleration::Reply,
                             ShuttleTrain,
                             ShuttleTrain::Reply,
                             AccessoryControl,
                             AccessoryControl::Reply,
                             LocoMemoryQuery,
                             LocoMemoryQuery::Reply,
                             AccessoryMemoryQuery,
                             AccessoryMemoryQuery::Reply,
                             AddressControl,
                             AddressControl::Reply,
                             CommandStationIOQuery,
                             CommandStationIOQuery::Reply,
                             CommandStationCvManip,
                             CommandStationCvManip::Reply,
                             CommandStationEquipmentQuery,
                             CommandStationEquipmentQuery::Reply,
                             SerialInfo,
                             DecoderCvManip,
                             DecoderCvManip::Reply,
                             DecoderCvManip::ReplyL2,
                             DecoderCvManip::Busy,
                             DecoderCvManip::Error,
                             DecoderMultiCvManip,
                             DecoderMultiCvManip::Reply,
                             DecoderMultiCvManip::ReplyL2,
                             DecoderMultiCvManip::Busy,
                             DecoderMultiCvManip::Error>;

namespace detail {

/// Total stream size of a given message
///
/// \tparam M Message
template<ProtocolMessage M>
constexpr auto message_stream_size = [] {
  using head_t = typename M::Head;
  using head_members_t = typename head_t::members;
  using message_t = M;
  using message_members_t = typename message_t::members;

  return head_members_t::stream_size + message_members_t::stream_size;
}();

/// Required stream size of a given message excluding optionals
///
/// \tparam M Message
template<ProtocolMessage M>
constexpr auto required_message_stream_size = [] {
  using head_t = typename M::Head;
  using head_members_t = typename head_t::members;
  using message_t = M;
  using message_members_t = typename message_t::members;
  return head_members_t::required_stream_size +
         message_members_t::required_stream_size;
}();

/// CRC stream size of a given message
///
/// \tparam M Message
template<ProtocolMessage M>
constexpr auto crc_stream_size = ShortMessage<M>  ? 1u
                                 : LongMessage<M> ? 2u
                                                  : 0u;

/// Maximum stream size of all defined messages
constexpr auto max_message_stream_size =
  []<std::size_t... I>(std::index_sequence<I...>) consteval {
    return std::max(
      {(crc_stream_size<std::variant_alternative_t<I, Message>> +
        message_stream_size<std::variant_alternative_t<I, Message>>)...});
  }(std::make_index_sequence<std::variant_size_v<Message>>{});

} // namespace detail

/// Packet
using Packet =
  ztl::inplace_vector<uint8_t,
                      2u                                       // SOF
                        + detail::max_message_stream_size * 2u // Message
                        + 1u                                   // EOT
                      >;

} // namespace ulf::mx1bin
