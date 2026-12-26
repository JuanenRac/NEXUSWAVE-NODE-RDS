# RDS settings and groups

The coder follows the field layout of IEC 62106 (EN 50067). It is the RDS engine of NEXUSWAVE-AUDIO-DSP, kept here as a locked copy in `core/dsp/` (change it there, then run `python tools/sync_audio_dsp.py`). The node produces groups only; AUDIO-DSP modulates the same groups into the composite, tried there in simulation. Nothing here generates RF, and no receiver has decoded them. No conformity is claimed. It is tried with host tests (`tests/test_rds_full.cpp`).

## What is sent

| Group | Content |
|---|---|
| 0A | PI, PTY, TP, TA, music/speech, decoder identification, alternative frequencies (method A), programme service name |
| 1A | Extended country code and language identification code |
| 2A | RadioText, up to 64 characters, with the text A/B flag |
| 3A, 11A | RadioText Plus: the title and the artist of what plays |
| 10A | Programme type name, with its A/B flag |
| 15A | Long programme name, up to 32 bytes of UTF-8 |
| 4A | Date and time in UTC with the local offset |
| 14A | Another network: name, alternative frequencies (variant 4), mapped frequencies (5 to 8), PTY and TA (13) |
| 14B | The announcement of another network starts or ends |

Not sent: method B of the alternative frequencies, LF and MF frequencies, PIN, other open data applications than RadioText Plus, TMC and UECP.

The profile chooses: basic sends 0A; advanced adds 2A; full adds 1A, 3A, 4A, 10A, 11A, 14A, 14B and 15A.

## Order

`RdsScheduler` rotates 0A, 2A, 0A and a fourth slot that takes in turn what there is to say among 14A (RadioText again when there is no other network), 10A, 1A, 15A and 11A (with a 3A before every eighth); a slot with nothing to say becomes 0A. With none of the settings of 10A, 1A, 15A and 11A the order is 0A, 2A, 0A, 14A. A `sequence` in the settings replaces that order. A 4A group goes first when a new minute begins (only if the time is given to `next`). When TA of another network changes, four 14B groups go first. Nothing is sent until valid settings are accepted, and invalid settings never replace the ones in use.

## Settings

A text of `key=value` lines in UTF-8, at most 8192 bytes, that begins with `nexuswave-rds=1`. The editor of NEXUSWAVE-STUDIO writes and reads it. An example is in `tests/vectors/station.rds`. An unknown or repeated key, or a value that cannot be read, refuses the whole text.

| Key | Value | Default |
|---|---|---|
| `pi` | four hexadecimal digits in capitals, the first not 0 | none, required |
| `ps` | up to 8 characters | empty |
| `ps_mode` | `static`, `scroll` or `frames` | `static` |
| `ps_frame` | `REPEAT:TEXT`, one line for each name of the list: 2 to 99 complete transmissions and up to 8 characters; at most 40 lines, used with `frames` | none |
| `scroll_text` | up to 64 characters, required when scrolling | empty |
| `scroll_step` | 1 to 8 characters | 1 |
| `scroll_repeat` | 2 to 16 transmissions of each frame | 2 |
| `radiotext` | up to 64 characters; empty sends none | empty |
| `rt_ab` | `change` flips the A/B flag when the RadioText changes, `keep` does not | `change` |
| `pty` | 0 to 31 | 0 |
| `tp`, `ta` | 0 or 1 | 0 |
| `music`, `stereo` | 0 or 1 | 1 |
| `artificial_head`, `compressed`, `dynamic_pty` | 0 or 1 | 0 |
| `af` | up to 25 frequencies, `87.6` to `107.9`, separated by commas | empty |
| `clock` | 0 or 1 | 0 |
| `clock_offset` | half hours from UTC, -24 to 28 | 0 |
| `eon.pi` | starts another network (up to 8) | |
| `eon.ps`, `eon.tp`, `eon.ta`, `eon.pty`, `eon.af` | as above, of that network | |
| `eon.map` | up to 4 pairs `this>other`, such as `98.7>99.1` | empty |
| `ptyn` | programme type name, up to 8 characters | empty, none sent |
| `ecc` | extended country code, two hexadecimal digits in capitals, such as `E2` | empty, none sent |
| `lic` | language identification code, two hexadecimal digits, `00` to `7F` | empty, none sent |
| `long_ps` | long programme name, up to 32 bytes of UTF-8 | empty, none sent |
| `rtplus_title`, `rtplus_artist` | each a part of `radiotext`; the artist at most 32 characters when there is a title too | empty, no RadioText Plus |
| `sequence` | up to 32 group types of `0A`, `1A`, `2A`, `3A`, `10A`, `11A`, `14A`, `15A`, at least two in five `0A` | empty, the engine chooses |

NEXUSWAVE-STUDIO edits all of them. A node with an older engine refuses a text that has the keys from `ptyn` down.

Characters are those of the basic RDS table. `$`, `^`, the grave accent and `~` of ASCII are not at their usual codes there; the dollar and the other table characters are converted, and a character that is not in the table is refused.

## From the server

The settings reach the node as the order `rds.apply` of NEXUSWAVE-SERVER (`POST /api/v1/nodes/{node_id}/rds`, sent from NEXUSWAVE-STUDIO). It is a `node.command` message on `nexuswave/<node_id>/node/command` with `arguments.settings`, the text above. The node answers on `.../node/command/result`:

| Answer | Meaning |
|---|---|
| `nack` `settings_unreadable` | the text cannot be read |
| `nack` and rule codes separated by commas | the rules below that are broken |
| `nack` `unsupported_order` | an order this node does not take |
| `ack`, then `done` | kept and in use |
| `ack`, then `failed` `not_saved` | the text could not be kept; the settings in use do not change |

Refused settings leave the ones in use as they are. The accepted text is kept and is in use again after a restart. An expired order is refused when the node knows the time (`set ntp_server <server>`); without it the time limit is applied by the server only. A retained message is ignored and the session is clean, so an order sent while the node is away is not delivered later.

The firmware subscribes when `mqtt_uri` is set (serial console, `set mqtt_uri mqtts://host:8883`, then `reboot`) and says it is alive every 10 seconds. `node_id` has to be lower case letters, digits and hyphens, or there is no link. Who may publish on these topics is a matter of the broker: turn its anonymous access off and give the node an account (see "Signing in to the broker"). `core/dsp/rds_order.hpp` and `core/rds_link_app.hpp` are tried with host tests (`tests/test_rds_order.cpp`); the MQTT link is the one of the common base (NEXUSWAVE-FIRMWARE, `docs/NODE_BASICS.md`), only built for the chip and never run on a board. The node also takes `identify` and `restart`.

## Signing in to the broker

`mqtt_uri` carries no user or password. They are set on the serial port, are used from the next start and are not listed by `show`:

| Command | Meaning | Default |
|---|---|---|
| `mqtt user <name>` | user of the broker; alone it removes it | none |
| `mqtt password <secret>` | password; needs a user; alone it removes it | none |
| `mqtt ca` | then paste one certificate in PEM (up to 3072 bytes): the only authority trusted for `mqtts://` | the public authorities of ESP-IDF |
| `mqtt ca clear` | goes back to the public authorities | |
| `mqtt plaintext 1` | lets the node use `mqtt://` | 0 |
| `mqtt anonymous 1` | lets the node connect without an account | 0 |
| `mqtt show` | what is set, never the password | |

With `mqtts://` the certificate of the broker is always checked, and its name has to be the one of `mqtt_uri`. Without TLS and an account the node does not connect, unless `mqtt plaintext 1` or `mqtt anonymous 1` lifts the requirement; an authority with `mqtt://` is refused. The password is kept in NVS, which is not encrypted on this board. Not tried on a board.

## Rules

| Code | Rule broken |
|---|---|
| `pi_invalid` | PI missing or with country code 0 |
| `ps_invalid`, `scroll_text_invalid`, `radiotext_invalid` | too long, or a character outside the table |
| `ps_frame_invalid`, `scroll_step_invalid`, `scroll_repeat_invalid`, `pty_invalid`, `clock_offset_invalid` | out of range |
| `af_invalid` | out of range, repeated or more than 25 |
| `ta_without_tp` | TA without TP and no other network with TP |
| `eon_too_many` | more than 8 networks |
| `eon_pi_invalid` | invalid, repeated or equal to the own PI |
| `eon_ps_invalid`, `eon_pty_invalid`, `eon_af_invalid`, `eon_map_invalid` | as above, of another network |
| `eon_ta_without_tp` | TA of another network without its TP |
| `ptyn_invalid`, `ecc_invalid`, `lic_invalid`, `long_ps_invalid` | too long, out of range or not valid text |
| `rtplus_title_invalid`, `rtplus_artist_invalid` | not a part of the RadioText, or too long |
| `sequence_invalid`, `sequence_needs_0a` | unknown type or too long; fewer than two 0A in five |

## Scrolling name

The standard defines the programme service name as a fixed name of the station, not as a place for messages: receivers may show a scrolling name badly and some regulators do not allow it. It is off unless chosen; RadioText is the place for messages.

## What changes while on air

Over the settings, three inputs can change what the node holds. All are **off** until the settings switch them on: a timetable (`schedule=1` and `slot.*`), "now playing" lines over TCP (`now_playing=1`, port 5402) and UECP over TCP (`uecp=1`, port 5401). Free groups (`free_group`) and open data announcements (`oda`) are settings too. The keys, the rules and the part of UECP that is read are in `docs/LIVE.md` of NEXUSWAVE-AUDIO-DSP.

The protocols have no password: set `uecp_allow` and `now_playing_allow` or keep the node inside a trusted network. The timetable needs the time (`ntp_server`) and does not apply summer time by itself. The engine's own file reading is a function of its PC program only, not of the node. The inputs have been tried on a PC over the loopback (`tests/test_rds_inputs.cpp`), not on a board.

## RadioText from a source outside the node

The node can read the RadioText by itself, with no server. It is **off from the factory**, is set on the serial port and is kept across restarts. What it reads enters the engine as a "now playing" item, so nothing changes on air unless the settings of the station also have `now_playing=1`; while they do not, the source is not even read. That switch also opens the TCP input of "now playing" (port 5402): set `now_playing_allow` or keep the node inside a trusted network.

| `type` | `address` | Reads |
|---|---|---|
| `http` | `http://a.b.c.d[:port]/path` | status 200 only: a JSON object (`artist`, `title`, `text`, or the member named by `field`, such as `now.title`, or `0.now.song` through a list by the number of its item) or else the first line |
| `icy` | `http://a.b.c.d[:port]/path` | the `StreamTitle` of an Icecast or Shoutcast stream |
| `tcp` | `a.b.c.d:port` | the node connects and reads one line: `artist<TAB>title`, `artist - title` or a text |
| `file` | a relative name | only in a program on a PC that gives the reader a folder; the node has no files and answers `file_unsupported` |

Addresses are numbers of a local network (10/8, 172.16/12, 192.168/16, 169.254/16, 127/8): no names, no TLS, no password, no redirection. An answer is limited to 16 KiB (a stream to 80 KiB, a TCP line to 512 bytes), with 3 seconds to connect and 5 in all. Put a gateway of your own in front of a source on the Internet.

| `src set <key> [value]` | Meaning | Default |
|---|---|---|
| `type` | `off`, `http`, `icy`, `tcp` or `file` | `off` |
| `address`, `field` | as above | empty |
| `every_s` | seconds between two readings, 5 to 3600 | 15 |
| `hold_s` | with no answer for this long, the text is taken away; 0 keeps it | 120 |
| `template` | empty: the artist and the title go to `now_playing_format` of the station, with RadioText Plus if it is on. Otherwise a text with the placeholders below | empty |
| `language` | of the names of days and months: `en`, `es`, `de`, `fr`, `it`, `pt-PT`, `ca`, `eu`, `gl`, `nl`, `da`, `sv`, `nb`, `fi`, `et`, `lv`, `lt`, `pl`, `cs`, `sk`, `sl`, `hr`, `hu`, `ro` | `en` |
| `case` | `keep`, `upper` or `title` (ASCII, Latin-1 and Latin Extended-A letters) | `keep` |
| `strip_brackets` | 1 takes out what is between `()` or `[]` | 0 |
| `min_chars` | a shorter item is not shown, 0 to 64 | 0 |
| `block` | up to 8 words separated by commas: an item with one of them is not shown, in capitals or not | empty |
| `remove` | up to 8 words taken out of the texts, as written | empty |
| `replace` | `find=>with` adds one rule (up to 8); without a value removes them all | empty |

Placeholders: `{artist}`, `{title}`, `{text}`, `{name}` (of the station), `{time}` or `{hhmm}`, `{date}`, `{weekday}`, `{wd}` (short) and `{daymonth}`. The time is that of the node (`ntp_server`) with `clock_offset`; while it is not known, a template that names it gives nothing. A template that names the source gives nothing when the source gave nothing.

A text is cleaned before the filters: control characters become blanks, a text that is not UTF-8 is read as Latin-1, typographic quotes and dashes are replaced, and the engine cuts at 64 characters and writes `?` for what RDS does not have. No source changes PI, TA, TP or PTY.

`src test` reads the source once, at once, and answers what it gave (`artist`, `title`, `text`), what would be shown (`would_show`) and the `result`; nothing goes on air, so a source can be tried before `now_playing=1`. `src` shows the configuration, `state` (`off`, `ok`, `nothing`, `now_playing_off`, `no_connection`, `timeout`, `not_ok`, `unreadable`, `too_long`, `file_unsupported` ...) and `on_air`, the last text given to the engine. Host tests only (`tests/test_rds_sources.cpp`, `tests/test_rds_sources_net.cpp`): not run on a board, no real stream and no receiver.

The source is not part of `rds.apply`: NEXUSWAVE-SERVER and NEXUSWAVE-STUDIO neither read nor set it, and the live texts of the server are independent. When the server composes the RadioText of a node that also has a source, the "now playing" item of the source rules over it.

## Additional carriers (simulation)

Evidence: `simulator`. `core/rds2_sim.hpp` generates, in floating point at 228 kHz, up to three carriers beside the 57 kHz one, at 66.5, 71.25 and 76 kHz (where RDS2 places them), each with its own 1187.5 bit/s shaped and differential bit stream, and receives them again with a coherent receiver. It can carry repeated groups or a file of up to 4096 bytes (a station logo) in groups of **this project's own format**, which is not the file transfer of IEC 62106 RDS2. No conformity is claimed, no receiver has tried it and the chip generates nothing.

On the serial port: `rds2` shows the plan, `rds2 on|off` and `rds2 level <1|2|3> <kHz>` (0 leaves a carrier out). Off at every start and not kept. Each additional carrier takes up to 3.5 kHz of peak deviation, and all the RDS carriers together (with 2.0 kHz for the one at 57 kHz) up to 7.5 kHz. These limits are those of the simulation; the deviation allowed on air is set by the rules of each country.

For the server, Studio and AUDIO-DSP, none of which has this yet: a future order would carry the plan as `rds2.on` (0 or 1) and `rds2.level.1` to `rds2.level.3` (kHz, one decimal), with the same limits, refused by a node that does not offer the capability `rds2.apply`. This node does not offer it.

## Web panel

The panel of the node (off by default, `docs/NODE_BASICS.md`) shows the settings it holds: PI, station name, RadioText, programme type and its name, traffic flags and stereo, or that there are none. They are settings, not measurements: the chip does not generate the subcarrier.

Once the node has settings, a signed-in panel also switches the timetable, the "now playing" and UECP inputs, the traffic programme and announcement flags and the clock time, chooses how the station name turns (fixed, scrolling or the list of names) and edits the name and the RadioText. A change follows the same rules as an order of the server, is kept and is used at once; the next order of the server replaces it. A choice whose data the node does not hold (scrolling without a text, a list without names, traffic messages without their location table) is refused. Traffic messages (`tmc`) and emergency warnings (`ews`) are switched there too, both off as delivered (keys and rules: `docs/TMC_EWS.md` of NEXUSWAVE-AUDIO-DSP); the warning itself (`ews_alarm`: off, test or alarm) is a separate choice that asks for a confirmation, shows while it is on and does not come back after a restart. It also ends by itself after `ews_max_min` minutes of RDS on air (30 as delivered, 0 sets no limit); the chip does not generate the subcarrier yet, so on this node the time does not run and the warning is ended by the server or on the panel. The UECP and "now playing" ports have no password: switch them on only inside a trusted network. Tried on a PC, not on a board.

A signed-in panel also shows the types of the next 16 groups (worked out on a copy of the scheduler, which does not move), who changed the settings last (`server`, `panel`, `serial` or `kept`, those found at start) and why the last change was refused, and edits the programme type, its name, the music or speech flag and the alternative frequencies.

## Serial port and alarm

`rds` lists what the node holds. `rds set <key> [value]` changes one setting of the station with the rules of an order of the server, keeps it and uses it at once; a value left out empties a text. It takes the keys of the station that have one line (those of the timetable, of other networks and the repeated lines are changed from the server). With nothing kept, the first one is `rds set pi XXXX`. `ews_alarm` only accepts `off` there: a warning is started on the panel or from the server. The serial port has no password: whoever has the cable has the node.

While an emergency warning or its test is held, the node reports the alarm `rds_emergency_warning` (`critical` or `warning`) and clears it when it ends. It is about the settings: the subcarrier is not generated.

## Trying it without settings

To try the node with no settings and no server, a signed-in panel (or `sim normal` / `sim traffic` on the serial port) shows a made-up station with the groups its own scheduler makes. It is marked as simulated, is off at every start, touches no setting of the node and puts nothing on air.

