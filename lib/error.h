/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/* -*-C++-*- */

#ifndef LIB_ERROR_H_
#define LIB_ERROR_H_

#include <type_traits>

#include "config.h"
#include "lib/compile_context.h"
#include "lib/cstring.h"
#include "lib/error_reporter.h"

#if !HAVE_LIBGC
namespace P4::IR {
template <class T>
class shared_ptr;
}
#endif /* !HAVE_LIBGC */

// This should eventually be turned to 0 when all the code is converted
#define LEGACY 1

namespace P4 {

/// @return the number of errors encountered so far in the current compilation context.
inline unsigned errorCount() { return BaseCompileContext::get().errorReporter().getErrorCount(); }

/// @return the number of warnings encountered so far in the current compilation context.
inline unsigned warningCount() {
    return BaseCompileContext::get().errorReporter().getWarningCount();
}

/// @return the number of infos encountered so far in the current compilation context.
inline unsigned infoCount() { return BaseCompileContext::get().errorReporter().getInfoCount(); }

/// @return the number of diagnostics (either errors, warnings or infos) encountered so far in the
/// current compilation context.
inline unsigned diagnosticCount() {
    return BaseCompileContext::get().errorReporter().getDiagnosticCount();
}

// Errors, warnings, and infos support boost-style placeholders (%1%, %2%, ...)
// and printf/absl::StrFormat-style placeholders (%s, %d, ...).

/// Report an error with the given message.
// LEGACY: once we transition to error types, this should be deprecated
#if LEGACY
template <typename... Args>
inline void error(const char *format, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultErrorDiagnosticAction();
    context.errorReporter().diagnose(action, nullptr, format, "", std::forward<Args>(args)...);
}
#endif

/// Report errors of type kind. Requires that the node argument have source info.
/// The message format is declared in the error catalog.
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T>>, class... Args>
void error(const int kind, const char *format, const T *node, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultErrorDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", node, std::forward<Args>(args)...);
}

/// This is similar to the above method, but also has a suffix
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T>>, class... Args>
void errorWithSuffix(const int kind, const char *format, const char *suffix, const T *node,
                     Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultErrorDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, suffix, node,
                                     std::forward<Args>(args)...);
}

/// The const ref variant of the above
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T> && !std::is_pointer_v<T>>,
          class... Args>
void error(const int kind, const char *format, const T &node, Args &&...args) {
    error(kind, format, &node, std::forward<Args>(args)...);
}

#if !HAVE_LIBGC
template <class T, class... Args>
void error(const int kind, const char *format, IR::shared_ptr<T> node, Args &&...args) {
    error(kind, format, node.get(), std::forward<Args>(args)...);
}

template <class T, class... Args>
void error(const int kind, const char *format, const char *suffix, IR::shared_ptr<T> node,
           Args &&...args) {
    error(kind, format, suffix, node.get(), std::forward<Args>(args)...);
}
#endif

#if LEGACY
/// Convert errors that have a first argument as a node with source info to errors with kind
/// This allows incremental migration toward minimizing the number of errors and warnings
/// reported when passes are repeated, as typed errors are filtered.
// LEGACY: once we transition to error types, this should be deprecated
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T>>, class... Args>
void error(const char *format, const T *node, Args &&...args) {
    error(ErrorType::LEGACY_ERROR, format, node, std::forward<Args>(args)...);
}

/// The const ref variant of the above
// LEGACY: once we transition to error types, this should be deprecated
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T> && !std::is_pointer_v<T>>,
          class... Args>
void error(const char *format, const T &node, Args &&...args) {
    error(ErrorType::LEGACY_ERROR, format, node, std::forward<Args>(args)...);
}
#endif

/// Report errors of type kind for messages that do not have a node.
/// These will not be filtered
template <typename... Args>
void error(const int kind, const char *format, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultErrorDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", std::forward<Args>(args)...);
}

/// Report an error if condition e is false.
#define ERROR_CHECK(e, ...)                 \
    do {                                    \
        if (!(e)) ::P4::error(__VA_ARGS__); \
    } while (0)

#if LEGACY
/// Report a warning with the given message.
template <typename... Args>
inline void warning(const char *format, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultWarningDiagnosticAction();
    context.errorReporter().diagnose(action, nullptr, format, "", std::forward<Args>(args)...);
}
#endif

/// Report warnings of type kind. Requires that the node argument have source info.
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T>>, class... Args>
void warning(const int kind, const char *format, const T *node, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultWarningDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", node, std::forward<Args>(args)...);
}

/// The const ref variant of the above
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T> && !std::is_pointer_v<T>>,
          class... Args>
void warning(const int kind, const char *format, const T &node, Args &&...args) {
    ::P4::warning(kind, format, &node, std::forward<Args>(args)...);
}

/// Report warnings of type kind, for messages that do not have a node.
/// These will not be filtered
template <typename... Args>
void warning(const int kind, const char *format, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultWarningDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", std::forward<Args>(args)...);
}

#if !HAVE_LIBGC
template <class T, class... Args>
void warning(const int kind, const char *format, IR::shared_ptr<T> node, Args &&...args) {
    warning(kind, format, node.get(), std::forward<Args>(args)...);
}
#endif

/// Report a warning if condition e is false.
#define WARN_CHECK(e, ...)                    \
    do {                                      \
        if (!(e)) ::P4::warning(__VA_ARGS__); \
    } while (0)

/// Report info messages of type kind. Requires that the node argument have source info.
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T>>, class... Args>
void info(const int kind, const char *format, const T *node, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultInfoDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", node, std::forward<Args>(args)...);
}

/// The const ref variant of the above
template <class T, typename = std::enable_if_t<Util::has_SourceInfo_v<T> && !std::is_pointer_v<T>>,
          class... Args>
void info(const int kind, const char *format, const T &node, Args &&...args) {
    ::P4::info(kind, format, &node, std::forward<Args>(args)...);
}

/// Report info messages of type kind, for messages that do not have a node.
/// These will not be filtered
template <typename... Args>
void info(const int kind, const char *format, Args &&...args) {
    auto &context = BaseCompileContext::get();
    auto action = context.getDefaultInfoDiagnosticAction();
    context.errorReporter().diagnose(action, kind, format, "", std::forward<Args>(args)...);
}

#if !HAVE_LIBGC
template <class T, class... Args>
void info(const int kind, const char *format, IR::shared_ptr<T> node, Args &&...args) {
    info(kind, format, node.get(), std::forward<Args>(args)...);
}
#endif

}  // namespace P4

#endif /* LIB_ERROR_H_ */
