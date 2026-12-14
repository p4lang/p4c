/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef LIB_ERROR_REPORTER_H_
#define LIB_ERROR_REPORTER_H_

#include <iostream>
#include <ostream>
#include <set>
#include <type_traits>
#include <unordered_map>
#include <utility>

#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "error_catalog.h"
#include "error_helper.h"
#include "exceptions.h"
#include "lib/format.h"
#include "lib/source_file.h"

namespace P4 {

/// An action to take when a diagnostic message is triggered.
enum class DiagnosticAction {
    Ignore,  /// Take no action and continue compilation.
    Info,    /// Print an info message and continue compilation.
    Warn,    /// Print a warning and continue compilation.
    Error    /// Print an error and signal that compilation should be aborted.
};

// Keeps track of compilation errors.
// Errors are specified using the error() and warning() methods.
// Supported formatting styles are boost-style (%1%, %2%, ...) and
// printf/absl::StrFormat-style (%s, %d, ...).
class ErrorReporter {
 protected:
    unsigned int infoCount;
    unsigned int warningCount;
    unsigned int errorCount;
    unsigned int maxErrorCount;  /// the maximum number of errors that we print before fail

    std::ostream *outputstream;

    /// Track errors or warnings that have already been issued for a particular source location
    std::set<std::pair<int, const Util::SourceInfo>> errorTracker;

    /// Output the message and flush the stream
    virtual void emit_message(const ErrorMessage &msg) {
        *outputstream << msg.toString();
        outputstream->flush();
    }

    virtual void emit_message(const ParserErrorMessage &msg) {
        *outputstream << msg.toString();
        outputstream->flush();
    }

    /// Check whether an error has already been reported, by keeping track of error type
    /// and source info.
    /// If the error has been reported, return true. Otherwise, insert add the error to the
    /// list of seen errors, and return false.
    bool error_reported(int err, const Util::SourceInfo source) {
        if (!source.isValid()) return false;
        auto p = errorTracker.emplace(err, source);
        return !p.second;  // if insertion took place, then we have not seen the error.
    }

    /// retrieve the format from the error catalog
    cstring get_error_name(int errorCode) { return ErrorCatalog::getCatalog().getName(errorCode); }

    /// Suppress or count a diagnostic before formatting, as the original reporting path did.
    DiagnosticAction count_diagnostic(DiagnosticAction action) {
        if (action == DiagnosticAction::Info) {
            if (errorCount > 0) return DiagnosticAction::Ignore;
            infoCount++;
        } else if (action == DiagnosticAction::Warn) {
            if (errorCount > 0) return DiagnosticAction::Ignore;
            warningCount++;
        } else if (action == DiagnosticAction::Error) {
            errorCount++;
        }
        return action;
    }

    /// Apply deduplication and catalog policy before counting a numeric diagnostic.
    DiagnosticAction prepare_diagnostic(DiagnosticAction action, int errorCode,
                                        const Util::SourceInfo *source) {
        if (source && error_reported(errorCode, *source)) return DiagnosticAction::Ignore;
        if (cstring name = get_error_name(errorCode))
            action = getDiagnosticAction(errorCode, name, action);
        return count_diagnostic(action);
    }

    /// Emit and enforce the error limit for a formatted diagnostic.
    void report_message(DiagnosticAction action, const ErrorMessage &msg) {
        if (action == DiagnosticAction::Ignore) return;
        emit_message(msg);
        if (errorCount >= maxErrorCount)
            FATAL_ERROR("Number of errors exceeded set maximum of %1%", maxErrorCount);
    }

    /// Parser errors retain their separate output hook and historical limit behavior.
    void begin_parser_error() { errorCount++; }
    void report_parser_message(const ParserErrorMessage &msg) { emit_message(msg); }

    template <typename... Args>
    void format_and_report(DiagnosticAction action, std::optional<int> errorCode,
                           const char *diagnosticName, const char *format, const char *suffix,
                           Args &&...args) {
        if (action == DiagnosticAction::Ignore) return;
        ErrorMessage::MessageType type = ErrorMessage::MessageType::None;
        if (action == DiagnosticAction::Info)
            type = ErrorMessage::MessageType::Info;
        else if (action == DiagnosticAction::Warn)
            type = ErrorMessage::MessageType::Warning;
        else if (action == DiagnosticAction::Error)
            type = ErrorMessage::MessageType::Error;

        ErrorMessage msg(type, diagnosticName ? diagnosticName : "", suffix);
        msg = ::P4::error_helper(format, std::move(msg), std::forward<Args>(args)...);
        msg.diagnosticCode = errorCode;
        report_message(action, msg);
    }

 public:
    ErrorReporter()
        : infoCount(0),
          warningCount(0),
          errorCount(0),
          maxErrorCount(20),
          outputstream(&std::cerr),
          defaultInfoDiagnosticAction(DiagnosticAction::Info),
          defaultWarningDiagnosticAction(DiagnosticAction::Warn) {
        ErrorCatalog::getCatalog().initReporter(*this);
    }
    virtual ~ErrorReporter() = default;

    // Error message for a bug.
    template <typename... Args>
    std::string bug_message(const char *format, Args &&...args) {
        return createBugMessage(format, args...);
    }

    // Formats a message with a trailing newline and any source locations and excerpts.
    template <typename... Args>
    std::string format_message(const char *format, Args &&...args) {
        return ::P4::error_helper(format, std::forward<Args>(args)...).toString();
    }

    template <class T, typename = decltype(std::declval<T>()->getSourceInfo()), typename... Args>
    void diagnose(DiagnosticAction action, const int errorCode, const char *format,
                  const char *suffix, T node, Args &&...args) {
        if (!node) return;
        auto source = node->getSourceInfo();
        action = prepare_diagnostic(action, errorCode, &source);
        if (action == DiagnosticAction::Ignore) return;
        cstring name = get_error_name(errorCode);
        format_and_report(action, errorCode, name.c_str(), format, suffix, node,
                          std::forward<Args>(args)...);
    }

    template <typename... Args>
    void diagnose(DiagnosticAction action, const int errorCode, const char *format,
                  const char *suffix, Args &&...args) {
        action = prepare_diagnostic(action, errorCode, nullptr);
        if (action == DiagnosticAction::Ignore) return;
        cstring name = get_error_name(errorCode);
        format_and_report(action, errorCode, name.c_str(), format, suffix,
                          std::forward<Args>(args)...);
    }

    /// Legacy named diagnostic entry point.
    template <typename... Args>
    void diagnose(DiagnosticAction action, const char *diagnosticName, const char *format,
                  const char *suffix, Args &&...args) {
        action = count_diagnostic(action);
        format_and_report(action, std::nullopt, diagnosticName, format, suffix,
                          std::forward<Args>(args)...);
    }

    unsigned getErrorCount() const { return errorCount; }

    unsigned getMaxErrorCount() const { return maxErrorCount; }
    /// set maxErrorCount to a the @newMaxCount threshold and return the previous value
    unsigned setMaxErrorCount(unsigned newMaxCount) {
        auto r = maxErrorCount;
        maxErrorCount = newMaxCount;
        return r;
    }

    unsigned getWarningCount() const { return warningCount; }

    unsigned getInfoCount() const { return infoCount; }

    /// @return the number of diagnostics (warnings and errors) encountered
    /// in the current CompileContext.
    unsigned getDiagnosticCount() const { return errorCount + warningCount + infoCount; }

    void setOutputStream(std::ostream *stream) { outputstream = stream; }

    std::ostream *getOutputStream() const { return outputstream; }

    /// Reports an error @message at @location. This allows us to use the
    /// position information provided by Bison.
    template <typename T>
    void parser_error(const Util::SourceInfo &location, const T &message) {
        begin_parser_error();
        std::stringstream ss;
        ss << message;

        report_parser_message(ParserErrorMessage(location, ss.str()));
    }

    /**
     * Reports an error specified by @fmt and @args at the current position in
     * the input represented by @sources. This is necessary for the IR
     * generator's C-based Bison parser, which doesn't have location information
     * available.
     */
    template <typename... Args>
    void parser_error(const Util::InputSources *sources, const char *fmt, Args &&...args) {
        begin_parser_error();
        Util::SourcePosition position = sources->getCurrentPosition();
        position--;

        // Unfortunately, we cannot go with statically checked format string
        // here as it would require some changes to yyerror
        std::string message;
        if (!absl::FormatUntyped(&message, absl::UntypedFormatSpec(fmt),
                                 {absl::FormatArg(args)...})) {
            BUG("Failed to format string %s", fmt);
        }

        report_parser_message(
            ParserErrorMessage(Util::SourceInfo(sources, position), std::move(message)));
    }

    /// @return the action to take for the given diagnostic, falling back to the
    /// default action if it wasn't overridden via the command line or a pragma.
    DiagnosticAction getDiagnosticAction(int errorCode, cstring diagnostic,
                                         DiagnosticAction defaultAction) {
        // Actions for errors can never be overridden.
        if (ErrorCatalog::getCatalog().isError(errorCode)) return DiagnosticAction::Error;
        auto it = diagnosticActions.find(diagnostic);
        if (it != diagnosticActions.end()) return it->second;
        // if we're dealing with warnings and they have been globally modified
        // (ignored or turned into errors), then return the global default
        if (defaultAction == DiagnosticAction::Warn &&
            defaultWarningDiagnosticAction != DiagnosticAction::Warn)
            return defaultWarningDiagnosticAction;
        return defaultAction;
    }

    /// Set the action to take for the given diagnostic.
    void setDiagnosticAction(std::string_view diagnostic, DiagnosticAction action) {
        diagnosticActions[cstring(diagnostic)] = action;
    }

    /// @return the default diagnostic action for calls to `::P4::warning()`.
    DiagnosticAction getDefaultWarningDiagnosticAction() { return defaultWarningDiagnosticAction; }

    /// set the default diagnostic action for calls to `::P4::warning()`.
    void setDefaultWarningDiagnosticAction(DiagnosticAction action) {
        defaultWarningDiagnosticAction = action;
    }

    /// @return the default diagnostic action for calls to `::P4::info()`.
    DiagnosticAction getDefaultInfoDiagnosticAction() { return defaultInfoDiagnosticAction; }

    /// set the default diagnostic action for calls to `::P4::info()`.
    void setDefaultInfoDiagnosticAction(DiagnosticAction action) {
        defaultInfoDiagnosticAction = action;
    }

 private:
    /// The default diagnostic action for calls to `::P4::info()`.
    DiagnosticAction defaultInfoDiagnosticAction;

    /// The default diagnostic action for calls to `::P4::warning()`.
    DiagnosticAction defaultWarningDiagnosticAction;

    /// allow filtering of diagnostic actions
    std::unordered_map<cstring, DiagnosticAction> diagnosticActions;
};

}  // namespace P4

#endif /* LIB_ERROR_REPORTER_H_ */
