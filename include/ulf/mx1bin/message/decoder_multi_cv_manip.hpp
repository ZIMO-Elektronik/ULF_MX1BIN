// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Decoder Multi CV Manip Message
///
/// \file   ulf/mx1bin/message/decoder_multi_cv_manip.hpp
/// \author Jonas Gahlert
/// \date   15/07/2026

#pragma once

#include <cstdint>
#include <ztl/ztl.hpp>
#include "../bitfields.hpp"
#include "../commands.hpp"
#include "../error.hpp"
#include "../members.hpp"
#include "ack.hpp"
#include "message_base.hpp"

namespace ulf::mx1bin {

/// Decoder Multi CV Manipulation messages
///
/// \details
/// This command allows reading or writing up to 4 concurrent CVs with one
/// message. Since this command was made to use DCC XPom, it is usually faster
/// than the regular \ref DecoderCvManip
///
/// Only one query can be active at a time (including \ref DecoderCvManip)
struct DecoderMultiCvManip {
  using Reply = TAck<Command::DecoderMultiCvManip>;

  /// ReplyL2 (Asynchronous)
  ///
  /// \details
  /// This reply is sent by the command station upon successful query
  /// completion. If the query was unsuccessful, an `Error` reply is sent
  /// instead.
  struct ReplyL2 {
    using Head = detail::ReplyHead;
    Head head{.info = bitfields::Info{FrameType::Short,
                                      MessageType::ReplyL2,
                                      detail::defaultSender,
                                      StationType::MX1},
              .code = Command::DecoderMultiCvManip};
    bitfields::DecoderAddress cAdr{};  ///< Address of Decoder
    uint16_t index{};                  ///< CV page index
    uint8_t variable{};                ///< CV address
    uint8_t sequenceID{};              ///< XPom sequence ID
    std::array<uint8_t, 4uz> values{}; ///< Values
    uint8_t cError{};                  ///< Error code (if any)

    using members = member_list<member<&ReplyL2::cAdr>,
                                member<&ReplyL2::index>,
                                member<&ReplyL2::variable>,
                                member<&ReplyL2::sequenceID>,
                                member<&ReplyL2::values>,
                                member<&ReplyL2::cError>>;

    constexpr bool operator==(ReplyL2 const&) const = default;
    constexpr ReplyL2& operator=(ReplyL2 const&) = default;
  };

  /// This reply is sent by the command station in case the query can't be
  /// handled. This usually means, that there currently is another query being
  /// handled.
  struct Busy {
    using Head = detail::ReplyHead;
    Head head{.info = bitfields::Info{FrameType::Short,
                                      MessageType::L1Ack,
                                      detail::defaultSender,
                                      StationType::MX1},
              .code = Command::DecoderMultiCvManip};
    uint8_t const busy{0x04u};        ///< Busy
    bitfields::DecoderAddress cAdr{}; ///< Decoder address
    uint16_t index{};                 ///< CV page index
    uint8_t variable{};               ///< CV index
    uint8_t sequenceID{};             ///< XPom sequence ID
    enum class Error : uint8_t {
      QueueFull = 0u,           ///< Queue is full
      AddressMismatch = 1u,     ///< Address does not match queue
      SequenceIDNotUnique = 2u, ///< SequenceID already occupied in queue
      Undefined = 255u,         ///< Undefined
    } error;                    ///< Error (Rejection reason)

    using members = member_list<member<&Busy::busy>,
                                member<&Busy::cAdr>,
                                member<&Busy::index>,
                                member<&Busy::variable>,
                                member<&Busy::sequenceID>,
                                member<&Busy::error>>;

    constexpr bool operator==(Busy const&) const = default;
    constexpr Busy& operator=(Busy const&) = default;
  };

  /// This reply is sent by the command station in case an error (e.g. timeout)
  /// occurred during query execution.
  struct Error {
    using Head = detail::ReplyHead;
    Head head{.info = bitfields::Info{FrameType::Short,
                                      MessageType::ReplyL2,
                                      detail::defaultSender,
                                      StationType::MX1},
              .code = Command::DecoderMultiCvManip};
    bitfields::DecoderAddress cAdr{}; ///< Active Decoder address
    uint8_t cError{};                 ///< Error

    using members = member_list<member<&Error::cAdr>, member<&Error::cError>>;

    constexpr bool operator==(Error const&) const = default;
    constexpr Error& operator=(Error const&) = default;
  };

  using Head = detail::Head;
  Head head{.info = bitfields::Info{FrameType::Short,
                                    MessageType::Primary,
                                    detail::defaultSender,
                                    StationType::MX1},
            .code = Command::DecoderMultiCvManip};
  bitfields::DecoderAddress cAdr{};           ///< Address of Decoder
  uint16_t index{};                           ///< CV page index
  uint8_t variable{};                         ///< CV address
  uint8_t sequenceID{};                       ///< XPom sequence ID
  ztl::inplace_vector<uint8_t, 4uz> values{}; ///< Values

  using members = member_list<member<&DecoderMultiCvManip::cAdr>,
                              member<&DecoderMultiCvManip::index>,
                              member<&DecoderMultiCvManip::variable>,
                              member<&DecoderMultiCvManip::sequenceID>,
                              member<&DecoderMultiCvManip::values>>;

  constexpr bool operator==(DecoderMultiCvManip const&) const = default;
  constexpr DecoderMultiCvManip&
  operator=(DecoderMultiCvManip const&) = default;
};

} // namespace ulf::mx1bin
