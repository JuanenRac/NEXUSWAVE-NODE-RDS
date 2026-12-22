# Changelog

## [Unreleased]

- RDS block coding in the portable core (`core/rds_group.hpp`): the 10-bit checkword with its offset words, block validation by syndrome and group 0A (programme service name, two characters per group, traffic and music flags, decoder identification bit per segment). Simulated only: the bit stream has not been checked against a real receiver.
- A programme name sequencer that cycles the four segments and applies a change of name only at the start of the next cycle, so two names are never mixed in one cycle.
- Host tests of the new code (`tests/test_group.cpp`): pinned block values, validity only at the right position, every single-bit error and every burst of up to ten bits detected, the fields of block B, padding of short names, the 104-bit stream and the sequencer.

- The project manifest states its level of evidence (`evidence`: `none`, nothing has been shown to work on a bench or in use) and whether the repository depends on hardware (`hardware_bound`: `true`).

### Changed

- The banner has the same composition as in the sister ecosystem: the emblem on the left, the name, the group and the technologies.
- The name and e-mail of the author are now in the file headers and in an author section of the README in the eight languages.
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Standalone or embedded RDS generation node: first minimal structure with its tests.
