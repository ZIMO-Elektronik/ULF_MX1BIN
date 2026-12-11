// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// MX1Bin 2 Message
///
/// \file   ulf/mx1bin/mx1bin2message.hpp
/// \author Jonas Gahlert
/// \date   16/07/2025

#pragma once

#include <dcc/dcc.hpp>
#include <expected>
#include <optional>
#include <span>
#include <system_error>
#include "bitfields.hpp"
#include "commands.hpp"
#include "decoder.hpp"
#include "frame.hpp"
#include "message.hpp"

namespace ulf::mx1bin {

/// MX1Bin 2 DCC
///
/// \param bytes  MX1Bin frame
///
/// \return       DCC Packet
///
/// \warning
/// Currently only handles short primary MX1 messages, with the exception of
/// `Command 19 / 20 L2Ack`
constexpr std::expected<std::optional<Message>, std::errc>
mx1bin_2message(std::span<uint8_t const> bytes) {
  auto res{detail::verify(bytes)};
  if (!res) return std::unexpected(res.error());
  if (!*res) return std::nullopt;

  auto frame{**res};

  StreamDecoder d{frame};
  d.strip(); // Remove SOF

  // Try to decode the head
  if (auto const head{try_decode<detail::Head>(d)}; !head)
    return std::unexpected(std::errc::invalid_argument);

  else {
    switch (head->info.messageType) {
      case MessageType::Primary:
        switch (head->code) {
          case Command::Reset: return strip_and_decode<Reset>(frame);
          case Command::TrackControl:
            return strip_and_decode<TrackControl>(frame);
          case Command::LocoControl:
            return strip_and_decode<LocoControl>(frame);
          case Command::InvertFunctionBits:
            return strip_and_decode<InvertFunctionBits>(frame);
          case Command::Acceleration:
            return strip_and_decode<Acceleration>(frame);
          case Command::ShuttleTrain:
            return strip_and_decode<ShuttleTrain>(frame);
          case Command::AccessoryControl:
            return strip_and_decode<AccessoryControl>(frame);
          case Command::LocoMemoryQuery:
            return strip_and_decode<LocoMemoryQuery>(frame);
          case Command::AccessoryMemoryQuery:
            return strip_and_decode<AccessoryMemoryQuery>(frame);
          case Command::AddressControl:
            return strip_and_decode<AddressControl>(frame);
          case Command::CommandStationIOQuery:
            return strip_and_decode<CommandStationIOQuery>(frame);
          case Command::CommandStationCvManip:
            return strip_and_decode<CommandStationCvManip>(frame);
          case Command::CommandStationEquipmentQuery:
            return strip_and_decode<CommandStationEquipmentQuery>(frame);
          case Command::SerialInfo: return strip_and_decode<SerialInfo>(frame);
          case Command::DecoderCvManip:
            return strip_and_decode<DecoderCvManip>(frame);
          case Command::DecoderMultiCvManip:
            return strip_and_decode<DecoderMultiCvManip>(frame);
          default: return std::unexpected(std::errc::invalid_argument);
        }
      case MessageType::L1Ack:
        switch (head->code) {
          case Command::DecoderCvManip: [[fallthrough]];
          case Command::DecoderMultiCvManip:
            return strip_and_decode<Ack>(frame);
          default: return std::unexpected(std::errc::invalid_argument);
        }
      default: return std::unexpected(std::errc::broken_pipe);
    }
  }

  return std::unexpected(std::errc::broken_pipe);
}

} // namespace ulf::mx1bin
