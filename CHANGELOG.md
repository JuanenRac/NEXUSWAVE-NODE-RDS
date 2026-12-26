# Changelog

## [Unreleased]

- Project manifest: maturity `functional`, shown by the README files and the banner. Tried with automated tests and simulation, not on real hardware.

## [0.0.8] - RadioText test off air, lists in the JSON field and wider blocked words

- `src test` on the serial port reads the RadioText source once and says what it gave, what would be shown and why not, without putting anything on air.
- The `field` of a JSON answer may go through lists by the number of the item (`0.now.song`), and an answer that is a list is no longer put on air as if it were a text.
- The `upper` and `title` letter cases and the blocked words also work with the letters of Latin Extended-A (Czech, Polish, Hungarian and others).
- Shared project tool: `ctest` runs with `--no-tests=error`, so a test build that registers no test fails instead of passing.
- The changelog is no longer merged with `merge=union`, which left entries repeated or in the wrong section.
- RadioText from a source outside the node: an HTTP address (text or JSON), the metadata of an ICY stream, a TCP server, or a file on a PC. Off from the factory, set and kept from the serial port (`src`, `src set <key> [value]`), and on air only while the station also has `now_playing=1`. Local network number addresses only, bounded size and time, no redirection. See `docs/RDS.md`.
- Filters and template for that source: blocked words, words removed or replaced, brackets taken out, letter case, minimum length, and `{artist}`, `{title}`, `{text}`, `{name}`, `{time}`, `{date}`, `{weekday}`, `{wd}` and `{daymonth}`.
- Names of days and months of those templates in 24 European languages of the Latin alphabet.
- Additional carriers at 66.5, 71.25 and 76 kHz in simulation: levels and total deviation budget, generation and coherent reception, and a file in groups of this project's own format (not IEC 62106 RDS2 file transfer). Off at every start; `rds2` on the serial port. Nothing is generated on the chip.
- README (eight languages) and number of automated tests. Tried with host tests only, not on a board nor with a receiver.

## [0.0.7] - Programme data editing on the panel, serial commands and emergency warning alarm

- Common base copied from NEXUSWAVE-FIRMWARE: the node has the setting `audio_link_align` of the IP audio node and the panel names, in eight languages, of the new readings and controls. Host tests only.
- Web panel of the node: the types of the next 16 groups the settings would send (`0A 2A 0A 14A ...`), taken from a copy of the scheduler so that looking does not move it. Host tests only.
- Web panel of the node: who changed the RDS settings last (server, panel, serial port or the ones kept at start) and, when a change was refused, why.
- Web panel of the node: the programme type (PTY), its name, the music or speech flag and the alternative frequencies are edited too, with the rules of an order of the server.
- Serial port: `rds` lists what the node holds and `rds set <key> [value]` changes one setting of the station, so that the node is set up with no server (`rds set pi XXXX` first). A warning cannot be started there. Host tests only.
- An emergency warning or its test held by the node is now the alarm `rds_emergency_warning` of the node (critical or warning), cleared when it ends. The subcarrier is not generated, so nothing is on air.

- Simulation on the panel and the serial port (`sim off|normal|traffic`), as the other nodes have: a made-up station, marked as simulated, with the groups it makes. Off at every start; the settings of the node are not touched and nothing is on air.
- Common base copied from NEXUSWAVE-FIRMWARE: with `update_github` on, a button of the web panel looks for a newer release on GitHub at once and says how it went, in eight languages. Host tests only.
- No update and no roll back starts while the node says that a restart would cut something.
- Web panel of the node: every password field has a button that shows what is typed and hides it again.

- Common base copied from NEXUSWAVE-FIRMWARE: the node has the settings `power_fallback` and `power_fallback_delay_s` (used by a node that controls a transmitter) and the web panel has their texts in eight languages. Host tests only.
- The locked copy of the RDS engine is refreshed: its TCP inputs refuse a socket that `select()` cannot watch.

## [0.0.6] - Traffic messages, emergency warnings and a fuller node panel

- The locked copy of the RDS engine is refreshed: `rds.apply` takes `ews_max_min`, the time after which an emergency alarm or test ends by itself (30 minutes as delivered, 0 sets no limit). The time runs with the RDS on air, which the chip does not generate yet.

- Traffic messages (TMC) and emergency warnings (EWS): the locked copy of the RDS engine is refreshed, so `rds.apply` takes their keys; both off as delivered. The web panel switches them and starts or ends a warning after a confirmation. Tried on a PC only, with no receiver.

- Web panel: switches for the timetable, "now playing", UECP, traffic programme and announcement and clock time, the rotation of the station name, and fields for the name and the RadioText, used at once; the next order of the server replaces them. Tried on a PC, not on a board.
- Common base copied from NEXUSWAVE-FIRMWARE: the settings of the web panel are grouped by area, with names in eight languages and lists for what is on or off.

## [0.0.5] - Scheduled RDS and free groups

- README (eight languages): the UECP, now playing and timetable inputs, the free groups and the number of automated tests.
- RDS inputs on the node, all off by default and switched by keys of the settings text: UECP and "now playing" over TCP and a timetable of programmes; also free format groups and open data announcements. They are held by the node like the rest of the settings: the subcarrier is still not generated on the chip. Tried with host tests over the loopback of a PC only; not run on a board.
- Web panel: says whether the RDS output, UECP, "now playing" and the timetable are on.
- Web panel: shows the list of programme service names (PS frames) received, with how often each one is sent and whether the list is in use, the long name and the RadioText. Texts of a station are shown as received. Tried on a PC, not on a board.
- README (eight languages): the sections on what the repository does today and the number of automated tests are up to date.
- CI: a push starts the workflows only on `main`, so a pull request is no longer checked twice.
- The locked copy of the RDS engine is refreshed: the node takes a list of programme service names (`ps_mode=frames`, `ps_frame`) and `rt_ab=keep`. The server and NEXUSWAVE-STUDIO use them for names that change and for the timetable.
- The web panel shows the RDS settings the node holds (PI, station name, RadioText, programme type, traffic flags, stereo), or that there are none. The subcarrier is still not generated on the chip. Host tests; not run on a board.
- Common base copied from NEXUSWAVE-FIRMWARE: the web panel has a section with the readings and a new look in white, silver and blue.
- `docs/RDS.md`: NEXUSWAVE-STUDIO edits the newer keys too.

## [0.0.4] - RDS data from the server

- The locked copy of the RDS engine is refreshed, so the node takes and sends the programme type name, the country and language codes, the long programme name, RadioText Plus and a sequence of groups (keys `ptyn`, `ecc`, `lic`, `long_ps`, `rtplus_title`, `rtplus_artist`, `sequence`, `docs/RDS.md`). Settings without them behave as before. Host tests only.
- The locked copy of the RDS engine is refreshed: without other networks to announce, their slot carries RadioText too, so it goes in one group of every two.

- The node uses the RDS engine of NEXUSWAVE-AUDIO-DSP, the same that modulates the composite, as a locked copy in `core/dsp/` (`audio_dsp.lock`, `tools/sync_audio_dsp.py`); its own copy of the coder is gone. The groups sent and the order `rds.apply` behave as before, and the node's tests pass unchanged. The node itself still does not generate the subcarrier.
- Fixed: a programme name changed and changed back before its cycle began could still go on air; turning the clock time off and on again could send it in the middle of a minute.
- Common base copied from NEXUSWAVE-FIRMWARE: the MQTT link can publish the readings of a node, off by default (`mqtt readings <ms>` on the serial port). This node measures nothing on the chip yet, so it publishes no reading.
- Common base copied from NEXUSWAVE-FIRMWARE: a package sent to the node arrives through the web panel (HTTPS, signed in) and the plain HTTP port 80 is gone; the address of the broker (`mqtt_uri`) is changed on the serial port only.
- Common base copied from NEXUSWAVE-FIRMWARE: a web panel over HTTPS, off by default, with a password set on the serial port and no factory password (status, settings, pin map, restart, eight languages), and the pin map of the board with every pin marked as not confirmed. Compiled, not run on a board.
- MQTT link of the common base (copied from NEXUSWAVE-FIRMWARE): capabilities, heartbeat and health reports, and orders checked (topic, envelope, destination, time limit), carried out once and answered with `ack`, `nack`, `done` or `failed`. TLS and an account are required unless `mqtt plaintext 1` or `mqtt anonymous 1` (serial port). New setting `ntp_server`, empty by default. The ESP32 client has not run on a board.
- `rds.apply` travels over this link; an expired order is refused when the node knows the time. A link without an account, which worked before, now needs `mqtt anonymous 1`, and `mqtt://` needs `mqtt plaintext 1`.
- CodeQL workflow: newer pinned version of the CodeQL action.
- Common base of the nodes, copied from NEXUSWAVE-FIRMWARE: a node can add its own commands to the serial console.
- MQTT: user, password, an authority of its own and TLS for the link with the broker, set on the serial port (`mqtt ...`, `docs/RDS.md`) and not listed by `show`. A password does not travel over `mqtt://` unless `mqtt plaintext 1`; a link without a user works as before. Host tests only, not run against a broker nor on a board.
- The project manifest and the texts of the README files (eight languages) describe what the repository does today in place of calling it a skeleton.

### Changed

- Project manifest: `evidence` is now `simulator`, from `tests/test_rds_order.cpp` (an order applied on a simulated node, `ctest`). The maturity does not change; nothing has run on hardware.

## [0.0.3] - RDS data from the server

- README in eight languages (generated from NEXUSWAVE-DOCS): the RDS settings that travel from the server to the RDS node.

- The RDS settings can come from the server: the node takes the order `rds.apply`, applies every rule, keeps the accepted text and answers `ack`, `nack`, `done` or `failed` (`core/rds_order.hpp`, host tests on a simulated node). The firmware listens on MQTT when `mqtt_uri` is set, sends a heartbeat and keeps the settings in NVS (`docs/RDS.md`). The subcarrier is still not generated on the chip; not run on a board.

- README in eight languages brought up to date with what is on `main`, generated from NEXUSWAVE-DOCS.

- README (eight languages): describe its own coder, the scheduler and the settings that NEXUSWAVE-STUDIO edits; the coder is not on the chip. The repository structure figure is up to date.

### Added

- RDS settings with strict validation and their text form (`core/rds_config.hpp`, `docs/RDS.md`): PI, static or scrolling programme name, RadioText, alternative frequencies, clock time, TA, TP, PTY, music/speech, decoder identification and other networks, with the basic RDS character table (`core/rds_charset.hpp`).
- Groups 2A, 4A, 14A and 14B and alternative frequencies of method A in 0A (`core/rds_encoder.hpp`), and a scheduler that keeps the last valid settings, rotates the groups by profile and sends nothing without settings (`core/rds_scheduler.hpp`). The full profile now includes group 14. Host tests compare the information words with the field layout of the standard (`tests/test_rds_full.cpp`). Not decoded by any receiver.
- The common base of the nodes, copied from NEXUSWAVE-FIRMWARE: settings that are kept, identity and status, signed updates by direct package or from GitHub (both off by default) and rollback, with tests on a simulated node (`docs/NODE_BASICS.md`). Nothing has been tried on hardware.
- Build workflow that packs the ESP32-P4 images unsigned, one per chip revision family (not run on a board).
- Waveshare ESP32-P4-ETH: Ethernet through its IP101 PHY with DHCP or a fixed address, settings changed on the serial port, a self-test that needs the PHY to answer, and the two ways of updating wired in (both off by default). Steps to write the board in `docs/FLASHING.md`. Not tried on the board.

### Fixed

- The stereo bit of the decoder identification travels with segment 3 (bit d0), as the standard says. It was sent with segment 0, which receivers read as "dynamic programme type". A fixed `RdsStation::di` is used as before.

## [0.0.2] - First release

- README (eight languages) and `docs/RDS_PROFILES.md`: state the node's own group 0A coder and programme name sequencer, not yet run over the AUDIO-DSP engine and not decoded by any receiver.
- RDS block coding in the portable core (`core/rds_group.hpp`): the 10-bit checkword with its offset words, block validation by syndrome and group 0A (programme service name, two characters per group, traffic and music flags, decoder identification bit per segment). Simulated only: the bit stream has not been checked against a real receiver.
- A programme name sequencer that cycles the four segments and applies a change of name only at the start of the next cycle, so two names are never mixed in one cycle.
- Host tests of the new code (`tests/test_group.cpp`): pinned block values, validity only at the right position, every single-bit error and every burst of up to ten bits detected, the fields of block B, padding of short names, the 104-bit stream and the sequencer.
- More edge-case host tests: the length rules of the programme name, every profile against every group type and unknown types, remainder edges, zero-information blocks, a default station, all flags set, programme type masked to five bits, the decoder bit per segment, negative segment numbers, non-ASCII bytes, and sequencer changes of name or identification only at the start of a cycle.
- A second round of host tests (`tests/test_edges.cpp`): the checkword of every information word against an independent shift register, block B for every programme type and flag combination, the decoder identification rebuilt from the four groups for every value, every byte value in every position of the name, line breaks and zero bytes in the name, a very long name, segment numbers at the limits of the integer range, the bit stream of every segment decoded back to valid blocks, profiles out of range, and name or flag changes made at the last segment of a cycle.

- The decoder identification is derived from the signal: unless the operator fixes `RdsStation::di`, the stereo bit (the first of the four, sent with segment 0) is 1 for a stereo MPX signal (`RdsStation::stereo`, on by default) and 0 for mono; a value fixed by the operator is used as given. The traffic announcement bit is encoded as given even when the traffic programme bit is 0, now also checked over a whole sequencer cycle. Host tests only (`tests/test_group.cpp`); not checked against a real receiver.
- The project manifest states its level of evidence (`evidence`: `none`, nothing has been shown to work on a bench or in use) and whether the repository depends on hardware (`hardware_bound`: `true`).

### Changed

- The banner has the same composition as in the sister ecosystem: the emblem on the left, the name, the group and the technologies.
- The name and e-mail of the author are now in the file headers and in an author section of the README in the eight languages.
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Standalone or embedded RDS generation node: first minimal structure with its tests.
