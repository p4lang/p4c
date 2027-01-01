/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */

/* P4TC dialect extension: keyed access to a table entry.
 *
 * Not part of PNA.  Include after the PNA header:
 *
 *     #include <core.p4>
 *     #include <tc/pna.p4>
 *     #include <tc/pna_ext_keyed_entry.p4>
 *
 * These externs act on an entry named by a key rather than the entry the packet
 * matched.  Other targets must refuse them.
 *
 * Each operation names one entry by its key, which is defined for an
 * exact-match table only; a program that uses them on another match kind
 * is refused at compile time.
 *
 * The keyed expiry updates and write_entry_by_key() require the table's
 * @tc_acl to grant the data-update permission; entries inherit the table's
 * permissions.
 *
 * If PNA adopts equivalents, this header can be removed without changing
 * program text.
 */

// Status of read_entry_by_key().  ACTION_MISMATCH means the entry exists but
// carries another action (or no action).
typedef bit<8> ReadEntryStatus_t;
const ReadEntryStatus_t READ_ENTRY_SUCCESS = 0;
const ReadEntryStatus_t READ_ENTRY_NOT_FOUND = 1;
const ReadEntryStatus_t READ_ENTRY_ACTION_MISMATCH = 2;

// Status of the keyed expiry updates.  NOT_DYNAMIC means the entry has no
// aging to move; SKIPPED is returned when the conditional form's condition is
// false.
typedef bit<8> SetEntryExpireStatus_t;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_SUCCESS = 0;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_NOT_FOUND = 1;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_NOT_DYNAMIC = 2;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_NOT_PERMITTED = 3;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_SKIPPED = 4;
const SetEntryExpireStatus_t SET_ENTRY_EXPIRE_ERROR = 5;

// Targets may define additional non-zero status values.
//
// read_entry_by_key() reports action_name's parameters for the entry named by
// key without running the action or marking the entry used.  T matches the
// enclosing table's key structurally (member order, names, types and encoding
// annotations); A's members must match action_name's parameters by name, in the
// same order, and with the same types.
// key and action_name resolve in the enclosing table; an absent entry reports
// READ_ENTRY_NOT_FOUND, not a default action's parameters.
extern ReadEntryStatus_t read_entry_by_key<T, A>(
    in T key,
    string action_name,
    out A action_params);

// Moves the entry named by key to another expire-time profile.  An absent
// entry changes nothing; the read/write pair is not atomic.
extern SetEntryExpireStatus_t set_entry_expire_time_by_key<T>(
    in T key,
    in ExpireTimeProfileId_t expire_time_profile_id);

// Conditional form: when condition is false the entry is not examined.
extern SetEntryExpireStatus_t set_entry_expire_time_if_by_key<T>(
    in bool condition,
    in T key,
    in ExpireTimeProfileId_t expire_time_profile_id);

// Status of write_entry_by_key().  NO_INSTANCE means the action pool is full.
typedef bit<8> WriteEntryStatus_t;
const WriteEntryStatus_t WRITE_ENTRY_SUCCESS = 0;
const WriteEntryStatus_t WRITE_ENTRY_NOT_FOUND = 1;
const WriteEntryStatus_t WRITE_ENTRY_NOT_PERMITTED = 2;
const WriteEntryStatus_t WRITE_ENTRY_NO_INSTANCE = 3;
const WriteEntryStatus_t WRITE_ENTRY_ERROR = 4;

// Sets the value of the entry named by key: action_name, its parameters in A,
// and expire_time_profile_id.  The entry must exist; its action need not match
// action_name, and every write re-arms the entry.  T and A are as for
// read_entry_by_key().
extern WriteEntryStatus_t write_entry_by_key<T, A>(
    in T key,
    string action_name,
    in A action_params,
    in ExpireTimeProfileId_t expire_time_profile_id);
