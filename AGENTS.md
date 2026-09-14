# Repository working instructions

- Always commit completed work. Multiple commits for a single user instruction
  are fine; use coherent commits and include all changes made for that work.
- Give every commit a short, descriptive headline followed by a detailed body.
  The body must explain the code changes and their purpose, and describe testing:
  tests added or changed, commands run, results, and any verification limitations.
  Do not claim checks that were not performed.
- Always add useful tests for the work. Cover expected behavior, failure cases,
  and relevant security or policy boundaries. Refactor existing code when needed
  to make behavior testable rather than leaving it untested.
- Run the relevant tests and build checks before committing. Build and verify
  using Conan and CMake (e.g. `conan install . -o with_tests=True --build=missing`
  and running `spiffing-unittests`, along with verifying default builds without
  optional test dependencies).
- Maintain documentation and specifications where appropriate when extending
  policy handling, category encodings, or label parsing.
- Stop and ask questions when requirements or design choices need clarification.
- Do not include text from SDN.801c in code or documentation. Broad paraphrasing 
  is acceptable if absolutely required.

## Project context

This repository provides Spiffing, a policy-driven C++ library for handling
Security Policy Information Files (SPIFs), Security Labels, Clearances, and
Access Control Decisions across formats including X.841, ESS (RFC 2634),
SDN.801c (MISSI), ACP-145, and XML SPIFs.

The project uses CMake and Conan 2 for builds and dependency management, with
ASN.1 types generated via `asn1c`. Unit testing is implemented using GoogleTest
under `tests/` (enabled via the Conan option `with_tests=True` or CMake
`SPIFFING_BUILD_TESTS=ON`), alongside the data-driven test driver `test-spiffing`
(`test.cc` and `test-data/`), `spifflicator`, and `transpifferizer`.
