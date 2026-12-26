#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

import sys
import unittest
from pathlib import Path

import grpc
from google.rpc import code_pb2, status_pb2
from p4.v1 import p4runtime_pb2

sys.path.insert(0, str(Path(__file__).resolve().parent))

from base_test import (  # noqa: E402
    P4RuntimeTest,
    P4RuntimeWriteException,
    _AssertP4RuntimeErrorContext,
)


class _FakeRpcError:
    def __init__(self, canonical_code, message):
        status = status_pb2.Status()
        p4_error = p4runtime_pb2.Error()
        p4_error.canonical_code = canonical_code
        p4_error.message = message
        status.details.add().Pack(p4_error)
        self._metadata = [("grpc-status-details-bin", status.SerializeToString())]

    def code(self):
        return grpc.StatusCode.UNKNOWN

    def trailing_metadata(self):
        return self._metadata


class _CustomFailureCase:
    failureException = RuntimeError


class TestAssertP4RuntimeError(unittest.TestCase):
    def _raise_write_error(self, canonical_code, message):
        raise P4RuntimeWriteException(_FakeRpcError(canonical_code, message))

    def test_not_raised(self):
        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self):
                pass
        self.assertEqual(str(cm.exception), "P4RuntimeWriteException not raised")

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self, code_pb2.INVALID_ARGUMENT):
                pass
        self.assertEqual(str(cm.exception), "P4RuntimeWriteException not raised")

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self, msg_regexp="bad entry"):
                pass
        self.assertEqual(str(cm.exception), "P4RuntimeWriteException not raised")

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(
                self, code_pb2.INVALID_ARGUMENT, msg_regexp="bad entry"
            ):
                pass
        self.assertEqual(str(cm.exception), "P4RuntimeWriteException not raised")

    def test_any_write_error(self):
        with P4RuntimeTest.assertP4RuntimeError(self) as ctx:
            self._raise_write_error(code_pb2.INVALID_ARGUMENT, "any error")
        self.assertIsInstance(ctx.exception, P4RuntimeWriteException)

    def test_error_code_only(self):
        with P4RuntimeTest.assertP4RuntimeError(self, code_pb2.INVALID_ARGUMENT) as ctx:
            self._raise_write_error(code_pb2.INVALID_ARGUMENT, "invalid field")
        self.assertIsInstance(ctx.exception, P4RuntimeWriteException)

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self, code_pb2.ALREADY_EXISTS):
                self._raise_write_error(code_pb2.INVALID_ARGUMENT, "invalid field")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error code: expected ALREADY_EXISTS but got INVALID_ARGUMENT",
        )

        # code_pb2.OK is 0 (falsy), so it must still be validated rather than treated as None.
        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self, code_pb2.OK):
                self._raise_write_error(code_pb2.INVALID_ARGUMENT, "invalid field")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error code: expected OK but got INVALID_ARGUMENT",
        )

    def test_msg_regexp_only(self):
        with P4RuntimeTest.assertP4RuntimeError(self, msg_regexp=r"bad entry \d+") as ctx:
            self._raise_write_error(code_pb2.INVALID_ARGUMENT, "this is bad entry 42")
        self.assertIsInstance(ctx.exception, P4RuntimeWriteException)

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(self, msg_regexp="bad entry"):
                self._raise_write_error(code_pb2.INVALID_ARGUMENT, "different error")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error msg: 'bad entry' does not match 'different error'",
        )

    def test_direct_context_with_string_msg_regexp(self):
        with self.assertRaises(AssertionError) as cm:
            with _AssertP4RuntimeErrorContext(self, msg_regexp="bad entry"):
                self._raise_write_error(code_pb2.INVALID_ARGUMENT, "different error")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error msg: 'bad entry' does not match 'different error'",
        )

    def test_code_and_msg_regexp(self):
        with P4RuntimeTest.assertP4RuntimeError(
            self, code_pb2.ALREADY_EXISTS, msg_regexp="duplicate"
        ):
            self._raise_write_error(code_pb2.ALREADY_EXISTS, "duplicate table entry")

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(
                self, code_pb2.ALREADY_EXISTS, msg_regexp="duplicate"
            ):
                self._raise_write_error(code_pb2.INVALID_ARGUMENT, "duplicate table entry")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error code: expected ALREADY_EXISTS but got INVALID_ARGUMENT",
        )

        with self.assertRaises(AssertionError) as cm:
            with P4RuntimeTest.assertP4RuntimeError(
                self, code_pb2.ALREADY_EXISTS, msg_regexp="duplicate"
            ):
                self._raise_write_error(code_pb2.ALREADY_EXISTS, "other message")
        self.assertEqual(
            str(cm.exception),
            "Invalid P4Runtime error msg: 'duplicate' does not match 'other message'",
        )

    def test_unexpected_exception_propagates(self):
        with self.assertRaises(ValueError):
            with P4RuntimeTest.assertP4RuntimeError(self):
                raise ValueError("unexpected")

    def test_custom_failure_exception(self):
        with self.assertRaises(RuntimeError) as cm:
            with _AssertP4RuntimeErrorContext(_CustomFailureCase()):
                pass
        self.assertEqual(str(cm.exception), "P4RuntimeWriteException not raised")


if __name__ == "__main__":
    unittest.main()
