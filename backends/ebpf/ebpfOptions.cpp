// Copyright 2022 VMware Inc.
// SPDX-FileCopyrightText: 2022 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "ebpfOptions.h"

#include <cerrno>
#include <limits>

#include "lib/error.h"
#include "midend.h"

namespace P4 {

EbpfOptions::EbpfOptions() {
    langVersion = CompilerOptions::FrontendVersion::P4_16;
    registerOption(
        "-o", "outfile",
        [this](const char *arg) {
            outputFile = arg;
            return true;
        },
        "Write output to outfile");
    registerOption(
        "--listMidendPasses", nullptr,
        [this](const char *) {
            loadIRFromJson = false;
            listMidendPasses = true;
            EBPF::MidEnd midend;
            midend.run(*this, nullptr, outStream);
            exit(0);
            return false;
        },
        "[ebpf back-end] Lists exact name of all midend passes.\n");
    registerOption(
        "--fromJSON", "file",
        [this](const char *arg) {
            loadIRFromJson = true;
            file = arg;
            return true;
        },
        "Use IR representation from JsonFile dumped previously, "
        "the compilation starts with reduced midEnd.");
    registerOption(
        "--emit-externs", nullptr,
        [this](const char *) {
            emitExterns = true;
            return true;
        },
        "[ebpf back-end] Allow for user-provided implementation of extern functions.");
    registerOption(
        "--trace", nullptr,
        [this](const char *) {
            emitTraceMessages = true;
            return true;
        },
        "Generate tracing messages of packet processing");
    registerOption(
        "--max-ternary-masks", "MAX_TERNARY_MASKS",
        [this](const char *arg) {
            char *end = nullptr;
            errno = 0;
            long parsed_val = std::strtol(arg, &end, 0);
            if (end == arg || *end != '\0' || errno == ERANGE || parsed_val < 0 ||
                parsed_val > std::numeric_limits<unsigned int>::max()) {
                ::P4::error(ErrorType::ERR_INVALID,
                            "--max-ternary-masks expects a non-negative integer, got '%1%'", arg);
                return false;
            }
            if (parsed_val >= 2) this->maxTernaryMasks = static_cast<unsigned int>(parsed_val);
            return true;
        },
        "Set number of maximum possible masks for a ternary key"
        " in a single table");
    registerOption(
        "--xdp2tc", "MODE",
        [this](const char *arg) {
            if (!strcmp(arg, "meta")) {
                xdp2tcMode = XDP2TC_META;
            } else if (!strcmp(arg, "head")) {
                xdp2tcMode = XDP2TC_HEAD;
            } else if (!strcmp(arg, "cpumap")) {
                xdp2tcMode = XDP2TC_CPUMAP;
            } else {
                ::P4::error(ErrorType::ERR_INVALID,
                            "Unknown --xdp2tc mode '%1%'; expected one of: meta, head, cpumap",
                            arg);
                return false;
            }
            return true;
        },
        "[psa only] Select the mode used to pass metadata from XDP to TC "
        "(possible values: meta, head, cpumap).");
    registerOption(
        "--table-caching", nullptr,
        [this](const char *) {
            enableTableCache = true;
            return true;
        },
        "[psa only] Enable caching entries for tables with lpm or ternary key");
    registerOption(
        "--xdp", nullptr,
        [this](const char *) {
            generateToXDP = true;
            return true;
        },
        "[psa only] Compile and generate the P4 prog for XDP hook");
}

}  // namespace P4
