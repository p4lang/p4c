<!--
SPDX-FileCopyrightText: 2026 The P4 Language Consortium

SPDX-License-Identifier: Apache-2.0
-->

# CI caches

`setup-p4c-build` caches compiled objects with ccache and downloaded sources
with [CPM](../../docs/CPM.md#share-downloaded-sources). Each build restores the
caches from `main`. Successful builds on `main` save updates to both caches.

PR builds also restore their own ccache files and save up to 200 MB of new
or changed files per job. Only `main` saves dependency sources. Merge queue
builds use both caches without saving changes. Formatting jobs disable caching
with `use-ccache: "false"` and `use-cpm-cache: "false"`.

## Compiled objects

The shared ccache limit is 2 GB. Each static build has a 1 GB limit, and
other compiler caches have a 750 MB limit. Use separate keys for different
compilers and build settings.

`setup-p4c-build` calls `restore-ccache` before the build and `save-ccache`
afterward. The Docker workflow calls these actions around its build and cache export.
The Python helper compares file contents, since ccache changes timestamps on
cache hits. It copies result and manifest files without changing their contents.
If a file is missing after cleanup, ccache can compile it again.

## Daily cleanup

The scheduled `ci-cache-maintenance.yml` workflow uses the shared
[`p4lang/.github` cache retention action](https://github.com/p4lang/.github/tree/main/CI/cache-retention).

- Keep the latest main cache for each build configuration and archive version.
- Keep the latest cache for each open PR and job; remove older copies and closed-PR caches.
- Remove PR caches that have gone unused longest to target 2 GB of PR caches and 9 GB total.
- Leave 1 GB below GitHub's default limit for new uploads between cleanups.
- Only delete caches whose keys start with `ccache-v2-` or `bazel-v2-`.

GitHub automatically evicts CPM source caches. The cleanup workflow skips them.

## Checks

Run the Cache maintenance workflow manually with `dry-run` enabled to preview
cleanup. Scheduled runs apply the policy automatically.

Check compiler cache hits, build times, and saved cache sizes before changing the limits.
