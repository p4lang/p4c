# SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
# Copyright 2013-present Barefoot Networks, Inc.
#
# SPDX-License-Identifier: Apache-2.0
import os
import shlex
import signal
import subprocess
import sys
import traceback
from pathlib import Path

import p4c_src.util as util


def quote(arg):
    """Quote an argument for shlex parsing."""
    return shlex.quote(str(arg))


class BackendDriver:
    """A class that has a list of passes that need to be run.  Each
    backend configures the commands that wants to be run.

    Backends may instantiate this class and override the processing of
    command line options.

    Each pass builds a command line that is invoked as a separate
    process.  Each pass also allows invoking a pre and post processing
    step to setup and cleanup after each command.

    """

    def __init__(self, target, arch, argParser=None):
        self._target = target
        self._arch = arch
        self._backend = target + "-" + arch
        self._commands = {}
        self._commandsEnabled = []
        self._preCmds = {}
        self._postCmds = {}
        self._argParser = argParser
        self._argGroup = None
        # options
        self._dry_run = False
        self._output_directory = "./"
        self._source_filename = None
        self._source_basename = None
        self._verbose = False
        self._run_preprocessor_only = False
        self._diagnostics = None

    def __str__(self):
        return self._backend

    def exitWithError(self, error_msg):
        """Print an error and exit."""
        if error_msg is not None:
            print(str(error_msg), file=sys.stderr)
        sys.exit(1)

    def add_command(self, cmd_name: str, cmd: str) -> None:
        """Add a command

        If the command was previously set, it is overwritten
        """
        if cmd_name in self._commands:
            print("Warning: overwriting command", cmd_name, file=sys.stderr)
        self._commands[cmd_name] = []
        self._commands[cmd_name].append(cmd)

    def add_command_option(self, cmd_name, option):
        """Add an option to a command"""
        if cmd_name not in self._commands:
            if self._verbose:
                print(
                    "Command",
                    "'" + cmd_name + "'",
                    "was not set for target",
                    self._backend,
                    file=sys.stderr,
                )
            return
        self._commands[cmd_name].append(option)

    def add_command_line_options(self):
        """Method for derived classes to add options to the parser"""
        self._argGroup = self._argParser.add_argument_group(title=self._backend)

    def config_warning_modifiers(self, arguments, option):
        """! Behaviour of warnings emitted by p4c can be modified by two options:
        --Werror which turns all/selected warnings into errors
        --Wdisable which ignores all/selected warnings
        Both accept either no further options or they accept comma separated list of strings
        or they can occur multiple times with a different CSL each time. If argparser is properly configured
        (action="append", nargs="?", default=None, const="", type=str) it will create a list of strings
        (plain or CSLs) or empty string (if no further option was provided).
        You can then pass parsed argument to this function to properly select between everything or something
        and to properly parse CSLs.

        @param arguments Warning arguments
        @param option String value, either "disable" or "error"
        """
        if option != "disable" and option != "error":
            raise Exception(
                "Programmer error - config_warning_modifiers does not support option " + option
            )

        apply_to_all = "" in arguments

        if apply_to_all:
            self.add_command_option('compiler', f'--W{option}')
        else:
            for diag in arguments:
                subdiags = diag.split(',')
                for sd in subdiags:
                    self.add_command_option('compiler', f'--W{option}={quote(sd)}')

    def process_command_line_options(self, opts):
        """Process all command line options"""
        self._diagnostics = getattr(opts, "_diagnostics", None)
        self._dry_run = opts.dry_run
        self._verbose = opts.debug
        self._output_directory = opts.output_directory
        self._source_filename = opts.source_file
        self._source_basename = os.path.splitext(os.path.basename(opts.source_file))[0]
        self._run_preprocessor_only = opts.run_preprocessor_only

        # set preprocessor options
        if "preprocessor" in self._commands:
            for option in opts.preprocessor_options:
                self.add_command_option("preprocessor", option)

        # set compiler options.
        for option in opts.compiler_options:
            self.add_command_option("compiler", option)
        if opts.Wdisable is not None:
            self.config_warning_modifiers(opts.Wdisable, "disable")
        if opts.Werror is not None:
            self.config_warning_modifiers(opts.Werror, "error")

        # set debug info
        if opts.debug_info:
            for c in self._commands:
                if c == "assembler" or c == "compiler" or c == "linker":
                    self.add_command_option(c, "-g")

        # set assembler options
        if "assembler" in self._commands:
            for option in opts.assembler_options:
                self.add_command_option("assembler", option)

        # set linker options
        if "linker" in self._commands:
            for option in opts.linker_options:
                self.add_command_option("linker", option)

        # append to the list of defines
        for d in opts.preprocessor_defines:
            self.add_command_option("preprocessor", "-D" + quote(d))
            self.add_command_option("compiler", "-D" + quote(d))
        for u in opts.preprocessor_undefines:
            self.add_command_option("preprocessor", "-U" + quote(u))
            self.add_command_option("compiler", "-U" + quote(u))

        # Preserve comments: -C
        # Unix and std C keywords should be allowed in P4 (-undef and -nostdinc)
        # Allow using ' for constants rather than delimiters for strings (-x assembler-with-cpp)
        self.add_command_option("preprocessor", "-C -undef -nostdinc -x assembler-with-cpp")

        # default search path
        if opts.language == "p4-16":
            self.add_command_option(
                "preprocessor", f"-I {quote(os.environ['P4C_16_INCLUDE_PATH'])}"
            )
            self.add_command_option("compiler", f"-I {quote(os.environ['P4C_16_INCLUDE_PATH'])}")
        else:
            self.add_command_option(
                "preprocessor", f"-I {quote(os.environ['P4C_14_INCLUDE_PATH'])}"
            )
            self.add_command_option("compiler", f"-I {quote(os.environ['P4C_14_INCLUDE_PATH'])}")

        # append search path
        for path in opts.search_path:
            self.add_command_option("preprocessor", "-I")
            self.add_command_option("preprocessor", quote(path))
            self.add_command_option("compiler", "-I")
            self.add_command_option("compiler", quote(path))

        # set p4 version
        if opts.language == "p4-16":
            self.add_command_option("compiler", "--p4v=16")
        else:
            self.add_command_option("compiler", "--p4v=14")

        # P4Runtime options
        if opts.p4runtime_file:
            print(
                "'--p4runtime-file' and '--p4runtime-format'",
                "are deprecated, consider using '--p4runtime-files'",
                file=sys.stderr,
            )
            self.add_command_option("compiler", f"--p4runtime-file {quote(opts.p4runtime_file)}")
            self.add_command_option(
                "compiler", f"--p4runtime-format {quote(opts.p4runtime_format)}"
            )

        if opts.p4runtime_files:
            self.add_command_option("compiler", f"--p4runtime-files {quote(opts.p4runtime_files)}")

        if opts.p4runtime_entries_file:
            print(
                "'--p4runtime-entries-file' and '--p4runtime-entries-format'",
                "are deprecated, consider using '--p4runtime-entries-files'",
                file=sys.stderr,
            )
            self.add_command_option(
                "compiler", f"--p4runtime-entries-file {quote(opts.p4runtime_entries_file)}"
            )

        if opts.p4runtime_entries_files:
            self.add_command_option(
                "compiler", f"--p4runtime-entries-files {quote(opts.p4runtime_entries_files)}"
            )
        # disable annotations
        if opts.disabled_annos is not None:
            self.add_command_option(
                "compiler", f"--disable-annotations={quote(opts.disabled_annos)}"
            )

        # enable parser inlining optimization
        if opts.optimizeParserInlining:
            self.add_command_option("compiler", "--parser-inline-opt")

        # set developer options
        if os.environ["P4C_BUILD_TYPE"] == "DEVELOPER":
            for option in opts.log_levels:
                self.add_command_option("compiler", f"-T{quote(option)}")
            if opts.passes:
                self.add_command_option("compiler", f"--top4 {quote(','.join(opts.passes))}")
            if opts.debug:
                self.add_command_option("compiler", "-vvv")
            if opts.dump_dir:
                self.add_command_option("compiler", f"--dump {quote(opts.dump_dir)}")
            if opts.json:
                self.add_command_option("compiler", f"--toJSON {quote(opts.json)}")
            if opts.json_source:
                self.add_command_option("compiler", f"--fromJSON {quote(opts.json_source)}")
            if opts.pretty_print:
                self.add_command_option("compiler", f"--pp {quote(opts.pretty_print)}")
            if opts.ndebug_mode:
                self.add_command_option("compiler", "--ndebug")
            # Make sure we don't have conflicting debugger options.
            if sum(int(x) for x in [opts.gdb, opts.cgdb, opts.lldb]) > 1:
                self.exitWithError("Cannot use more than one debugger at a time.")
            if opts.gdb or opts.cgdb or opts.lldb:
                # XXX breaks abstraction
                old_command = self._commands['compiler']
                if opts.lldb:
                    self.add_command('compiler', 'lldb')
                    self.add_command_option('compiler', '--')
                else:
                    self.add_command('compiler', 'gdb' if opts.gdb else 'cgdb')
                    self.add_command_option('compiler', '--args')
                for arg in old_command:
                    self.add_command_option('compiler', arg)

        if (
            (os.environ["P4C_BUILD_TYPE"] == "DEVELOPER")
            and "assembler" in self._commands
            and opts.debug
        ):
            self.add_command_option("assembler", "-vvv")

        # handle mode flags
        if opts.run_preprocessor_only:
            self.enable_commands(["preprocessor"])
        elif opts.skip_preprocessor:
            self.disable_commands(["preprocessor"])
        elif opts.run_till_assembler:
            self.enable_commands(["preprocessor", "compiler"])
        elif opts.run_all:
            # this is the default, each backend driver is supposed to enable all
            # its commands and the order in which they execute
            pass

        if opts.inputMetrics is not None:
            self.add_command_option("compiler", f"--metrics={quote(opts.inputMetrics)}")

    def should_not_check_input(self, opts):
        """
        Custom backends can use this function to implement their own --help* options
        which don't require input file to be specified. In such cases, this function
        should be overloaded and return true whenever such option has been specified by
        the user.
        As a result, dummy.p4 will be used as a source file to prevent sanity checking
        from failing.
        """
        return False

    def enable_commands(self, cmdsEnabled):
        """
        Defines the order in which the steps are executed and which commands
        are going to run
        """
        newCmds = [c for c in cmdsEnabled if c in self._commands]
        if len(newCmds) > 0:
            self._commandsEnabled = newCmds

    def disable_commands(self, cmdsDisabled):
        """
        Disables the commands in cmdsDisabled
        """
        for c in cmdsDisabled:
            if c in self._commandsEnabled:
                self._commandsEnabled.remove(c)

    def runCmd(self, step, cmd):
        """
        Run a command, capture its output and print it
        Also exit with the command error code if failed
        """
        if self._dry_run:
            print(f"{step}:\n{' '.join(cmd)}")
            return 0

        args = shlex.split(" ".join(cmd))
        if self._diagnostics is not None and step in ("preprocessor", "compiler"):
            return self._diagnostics.run(step, args, self._run_command)
        return self._run_command(args, display=cmd)

    def _run_command(self, args, stderr=None, display=None):
        if display is None:
            display = args
        try:
            p = subprocess.Popen(args, stderr=stderr)
        except Exception:
            print(f"error invoking {' '.join(display)}", file=sys.stderr)
            print(traceback.format_exc(), file=sys.stderr)
            return 1

        if self._verbose:
            print(f"running {' '.join(display)}")
        # Wait for the process, if we get CTRL+C during that time, forward it
        # to the process and continue waiting (leave the program to resolve
        # it), if we get other error kill the process:
        # - prevents unnecessary bactraces in case CTRL+C is pressed
        # - prevents leaving the child process running of communicate error
        # - it allows running e.g. debugger from the driver, which is useful
        #   for development
        try:
            while True:
                try:
                    p.communicate()
                    break  # done waiting, process ended
                except KeyboardInterrupt:
                    p.send_signal(signal.SIGINT)
        except Exception:
            p.terminate()  # don't leave process possibly running
            try:
                p.communicate(timeout=0.1)
            except Exception:  # on timeout or other error
                p.kill()
            print(f"error running {' '.join(display)}", file=sys.stderr)
            print(traceback.format_exc(), file=sys.stderr)
            return 1

        return p.returncode

    def preRun(self, cmd_name):
        """
        Preamble to a command to setup anything needed
        """
        if cmd_name not in self._preCmds:
            return  # nothing to do

        cmds = self._preCmds[cmd_name]
        for c in cmds:
            rc = self.runCmd(cmd_name, c)
            if rc != 0:
                sys.exit(rc)

    def postRun(self, cmd_name):
        """
        Postamble to a command to cleanup
        """
        if cmd_name not in self._postCmds:
            return  # nothing to do

        cmds = self._postCmds[cmd_name]
        for c in cmds:
            self.runCmd(cmd_name, c)

    def run(self):
        """
        Run the set of commands required by this driver
        """

        # set output directory
        if not os.path.exists(self._output_directory) and not self._run_preprocessor_only:
            os.makedirs(self._output_directory)

        for c in self._commandsEnabled:
            # run the setup for the command
            self.preRun(c)

            # run the command
            cmd = self._commands[c]
            # A bare name carries no directory part, so it has to come from PATH.
            if Path(cmd[0]).name == cmd[0] and util.find_bin(cmd[0]) is None:
                print(f"{cmd[0]}: command not found", file=sys.stderr)
                sys.exit(1)

            rc = self.runCmd(c, cmd)

            # run the cleanup whether the command succeeded or failed
            self.postRun(c)

            # if the main command failed, stop and return its error code so that
            # backends that override run can chose what to do on error
            if rc != 0:
                return rc

        return 0
