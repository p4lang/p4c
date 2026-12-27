// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "lib/error_reporter.h"

#include <iostream>

namespace P4 {

ErrorReporter::ErrorReporter()
    : infoCount(0),
      warningCount(0),
      errorCount(0),
      maxErrorCount(20),
      outputstream(&std::cerr),
      defaultInfoDiagnosticAction(DiagnosticAction::Info),
      defaultWarningDiagnosticAction(DiagnosticAction::Warn) {
    ErrorCatalog::getCatalog().initReporter(*this);
}

void ErrorReporter::emit_message(const ErrorMessage &msg) {
    *outputstream << msg.toString();
    outputstream->flush();
}

void ErrorReporter::emit_message(const ParserErrorMessage &msg) {
    *outputstream << msg.toString();
    outputstream->flush();
}

bool ErrorReporter::error_reported(int err, const Util::SourceInfo source) {
    if (!source.isValid()) return false;
    auto p = errorTracker.emplace(err, source);
    return !p.second;  // if insertion took place, then we have not seen the error.
}

cstring ErrorReporter::get_error_name(int errorCode) {
    return ErrorCatalog::getCatalog().getName(errorCode);
}

DiagnosticAction ErrorReporter::count_diagnostic(DiagnosticAction action) {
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

DiagnosticAction ErrorReporter::prepare_diagnostic(DiagnosticAction action, int errorCode,
                                                   const Util::SourceInfo *source, cstring &name) {
    if (source && error_reported(errorCode, *source)) return DiagnosticAction::Ignore;
    name = get_error_name(errorCode);
    if (name) action = getDiagnosticAction(errorCode, name, action);
    return count_diagnostic(action);
}

void ErrorReporter::report_message(DiagnosticAction action, const ErrorMessage &msg) {
    if (action == DiagnosticAction::Ignore) return;
    emit_message(msg);
    if (errorCount >= maxErrorCount)
        FATAL_ERROR("Number of errors exceeded set maximum of %1%", maxErrorCount);
}

void ErrorReporter::begin_parser_error() { errorCount++; }

void ErrorReporter::report_parser_message(const ParserErrorMessage &msg) { emit_message(msg); }

DiagnosticAction ErrorReporter::getDiagnosticAction(int errorCode, cstring diagnostic,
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

void ErrorReporter::setDiagnosticAction(std::string_view diagnostic, DiagnosticAction action) {
    diagnosticActions[cstring(diagnostic)] = action;
}

}  // namespace P4
