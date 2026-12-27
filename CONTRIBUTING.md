<!--!
\page contribute Contribute to the P4 Compiler Project                                                                      
-->
<!-- 
Documentation Inclusion:
This README is integrated as a standalone page in the P4 compiler documentation.

Refer to the full page here: [Contribute to the P4 Compiler Project](https://p4lang.github.io/p4c/contribute.html)
-->
<!--!
\internal
-->
# Contribute to the P4 Compiler Project
<!--!
\endinternal
-->
<!--!
[TOC]
-->
Thank you for considering contributing to the P4 Compiler Project (P4C)! Your contributions are valuable and help improve the project for everyone. Before getting started, please take a moment to review the following guidelines.

## Contributing License
The P4 organizations uses [DCO](https://en.wikipedia.org/wiki/Developer_Certificate_of_Origin) for contributions. Please take a look at our [guidelines](https://github.com/p4lang/governance/wiki/P4-DCO-Guidelines).

To sign off the last commit quickly use the `git commit --amend --signoff` command. The failing check will also include instructions on how to sign off all commits in two steps (using `git rebase HEAD~$NUM_COMMITS --signoff`). The [Developer Community DCO guide](https://github.com/src-d/guide/blob/master/developer-community/fix-DCO.md#dco-is-missing) also provides helpful tips on fixing DCO inconveniences. Setting up a commit hook in the P4C repository will automate adding the DCO signoff.

## Coding Standard Philosophy

Please note that this project adheres to the [P4 Coding Standard Philosophy](docs/CodingStandardPhilosophy.md). By participating, you are expected to uphold this code. 

## How to Contribute
We welcome and appreciate new contributions. Check out [git usage](docs/README.md#git-usage) to get started.

### Guidelines 

* Writing unit test code [Guidelines](docs/README.md#adding-new-test-data).
* Write documentation [Guidelines](docs/README.md#writing-documentation).
* [Coding conventions](docs/README.md#coding-conventions).
* Opening pull requests and writing commit messages [Guidelines](docs/CodingStandardPhilosophy.md#git-commits-and-pull-requests).
* Code has to be reviewed before it is merged.
* Make sure all tests pass when you send a pull request.
* Participate in the code review process and address any feedback or comments.
* Make sure `cmake --build . --target clang-format cpplint black isort
` produces no errors.

### Measuring compiler performance

Choose inputs that exercise your change. For frontend and midend changes,
try `build/p4test` on these programs. For backend changes, use the target compiler.

* `testdata/core/switch_p4_16.p4`
* `testdata/bmv2/v1model/pins/pins_fabric.p4`
* `testdata/bmv2/v1model/dash/dash-pipeline.p4`
* `testdata/tofino/tofino1_only/switch_tofino_x1.p4`
* `testdata/tofino/tofino2_only/switch_tofino2_y2.p4`

Compare Release builds on the same machine with identical flags. Warm up both,
then alternate runs. Report commands and run count. For each program, compare
the median and range of wall times before and after the change.

* `-Tvisitor:1` prints each pass's elapsed time on completion. Sum its
  invocations per compilation. Indented passes precede their parent, whose
  time already includes them.
* `-Tlog:2` adds timestamps to enabled logs. Use the difference between
  timestamps to time a sequence of passes or code outside visitors.

### Finding a Task
- Check out the issues that have specifically been [marked as being friendly to new contributors](https://github.com/p4lang/p4c/issues?q=is%3Aopen+is%3Aissue+label%3Agood-first-issue)
- Have a look at this README. Can it be improved? Do you see typos? You can open a PR.

## Reporting Issues
If you encounter any issues or have suggestions for improvement, please [open an issue](https://github.com/p4lang/p4c/issues) with a clear description and, if possible, steps to reproduce.

## Feature Requests
We welcome feature requests! Please open an issue and provide as much detail as possible about the requested feature and its use case.

Happy coding!

<!--! 
\include{doc} "../docs/CodingStandardPhilosophy.md" 
-->
