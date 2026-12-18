/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef LIB_ERROR_MESSAGE_H_
#define LIB_ERROR_MESSAGE_H_

#include <cstring>
#include <optional>
#include <vector>

#include "lib/source_file.h"

namespace P4 {

/**
 *  Structure populated via error_helper functions
 *
 *  Typically, calls to ::P4::error/::P4::warning have many parameters, some of them
 *  might have SourceInfo. ::P4::error_helper parses those parameters, formats the
 *  message, and extracts SourceInfo wherever possible.
 *
 *  Populated structure can be serialized to canonical error message with toString() method.
 *
 *  This structure is mainly used inside ErrorReporter, but some uses invoke ::P4::error_helper
 *  directly and those uses need to call toString() on returned object.
 */
struct ErrorMessage {
    enum class MessageType : std::size_t { None, Error, Warning, Info };

    MessageType type = MessageType::None;
    std::string prefix;                            /// Typically error/warning type from catalog
    std::string message;                           /// Particular formatted message
    std::vector<Util::SourceInfo> locations = {};  /// Relevant source locations for this error
    std::string suffix;                            /// Used by errorWithSuffix
    /// Original catalog code, or no value for diagnostics reported only by name.
    /// This extends ErrorMessage's layout; binary backend plugins must be rebuilt.
    std::optional<int> diagnosticCode;

    ErrorMessage() {}
    // Invoked from backwards compatible error_helper
    ErrorMessage(std::string prefix, Util::SourceInfo info, std::string suffix)
        : prefix(std::move(prefix)), locations({info}), suffix(std::move(suffix)) {}
    // Invoked from error_reporter
    ErrorMessage(MessageType type, std::string prefix, std::string suffix)
        : type(type), prefix(std::move(prefix)), suffix(std::move(suffix)) {}
    ErrorMessage(MessageType type, std::string prefix, std::string message,
                 const std::vector<Util::SourceInfo> &locations, std::string suffix)
        : type(type),
          prefix(std::move(prefix)),
          message(std::move(message)),
          locations(locations),
          suffix(std::move(suffix)) {}

    std::string getPrefix() const;
    std::string toString() const;
};

/**
 *  Variation on ErrorMessage, this one is used for errors coming from parser.
 *  This is exclusively used in ErrorReporter
 */
struct ParserErrorMessage {
    Util::SourceInfo location;
    std::string message;

    ParserErrorMessage(Util::SourceInfo loc, std::string msg)
        : location(loc), message(std::move(msg)) {}

    std::string toString() const;
};

}  // namespace P4

#endif /* LIB_ERROR_MESSAGE_H_ */
