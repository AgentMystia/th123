# Input, profiles and menus

[Input symbols](../config/input.csv) use virtual addresses from Japanese 1.10a.
`function` and `public` describe game code, including functions generated with link-time
optimization. The comparator also checks vtables, RTTI and literals. A `reference` only
resolves an address. For example, the input module references the DirectInput data
formats `c_dfDIMouse2` and `c_dfDIKeyboard` at `00867254` and `0086745c`.

```sh
python tools/match.py --module input --module framework
python tools/match.py --module script
python tools/match.py --module text
python tools/test_cpp.py --module input
python tools/test_cpp.py --module framework --test application_test
python tools/test_cpp.py --module script
python tools/test_cpp.py --module text
python tools/test_cpp.py --module io --retail
```

The input tests use the same x86 objects as the comparison.

- [input_test](../tests/input/input_test.cpp) exercises counters, every 16-bit input word,
  device ownership, navigation, screen fade limits, the menu stack and font gradients.
- [Fighter input](fighter_input.md) follows a motion through the playback controller,
  command decoder and character-specific action selection.
- [Text rasterization](text.md) covers GDI masks, layout, inline tags and the outline pass.
- [gamepad_test](../tests/input/gamepad_test.cpp) supplies DirectInput devices to
  check retry behavior and shutdown order without hardware.
- [file_list_test](../tests/input/file_list_test.cpp) enumerates files in a disposable
  directory and checks filtering, folder navigation, name trimming and replay labels.
- [profile_controls_test](../tests/input/profile_controls_test.cpp) exercises menu setup,
  gear animation, key capture, dialogs and
  [profile changes](../tests/input/profile_select_checks.h), including character selection.
  Synthetic layouts, textures, card data and callbacks let the test check ownership and
  cleanup without creating a graphics device. [Reward checks](../tests/input/reward_checks.h)
  use the production card catalog lookup, seeded random draws and a small table of
  test cards. They check the cutoffs for each rarity and count the draws consumed.
  [Deck checks](../tests/input/deck_checks.h) run the editor from entry to dismissal
  and inspect both the temporary counts and the profile decks after save or discard.
  A [Direct3D call log](../tests/graphics/device_log.h) records card positions, texture
  changes and scale. The test skips the untextured layout anchors, checks the count
  tiles separately and verifies a matching release for every texture.
  [Replay menu checks](../tests/input/replay_menu_checks.h) use a temporary replay
  directory for folder changes, playback requests and deletion confirmation.
  [Battle menu checks](../tests/input/result_checks.h) exercise all three pause layouts,
  replay prompts, a declined continue, a successful restart after fade-out and the result
  paths with and without a battle manager. They run the game mode and replay-save wrapper
  with stand-ins for replay naming and file output.
  [Profile manager checks](../tests/input/profile_menu_checks.h) drive all seven commands
  against disposable files. [IME checks](../tests/input/ime_checks.h) supply Japanese
  input through a stand-in for the ANSI composition API. They check insertion, clipping,
  character deletion, message handling, texture lifetime and tile columns.

The separate retail I/O test round-trips the user-supplied `profile1p.pf` fixture.

## From the hardware to a frame

`0043e500` updates the watched keys, keyboard manager, each pad manager and finally the
menu input cluster. It then advances the screen fade and calls the menu stack. Landing
exactly on opacity zero or one leaves the speed intact. Crossing an endpoint clamps
opacity and resets the speed.

- `008a0198` holds the DirectInput state. The 256 keyboard bytes start at `+20`. A scan
  code is down when bit 7 is set. The `DIJOYSTATE` array has stride `50` and a button
  array at `+30`. Any nonzero pad button value counts as pressed.
- [Gamepad enumeration](../src/framework/gamepad_enumeration.cpp) and
  [IME placement](../src/framework/ime_setup.cpp) compile with the framework's
  application startup. VC8 uses the caller's stack alignment in both routines.
  The gamepad callback reserves a slot before each creation attempt. A failed
  creation drops that slot and stops enumeration. Successful devices supply
  their button counts and use the shared range callback for each axis.
  The byte-sized count determines how many zeroed state records to allocate.
  The vector insertion at `0040e510` copies 80-byte records. It uses
  `0040e830` to move records during growth and `0040e8c0` to shift an
  existing suffix backwards.
  [Startup checks](../tests/framework/input_startup_checks.h) simulate two
  accepted gamepads and one failed creation, then verify the candidate rectangle
  against the desktop window used by the test.
- [Global initialization and teardown](../src/input/direct_input_lifetime.cpp)
  at `0040d4d0` and `0040d570` belong to this single instance. Shutdown at
  `0040d6c0` unacquires and releases the mouse, keyboard and each non-null pad
  in that order, then clears all three vectors and releases DirectInput.
  It leaves the old pad count in place. Repeating shutdown is safe because
  cleanup walks the pointer vector, independent of the count.
- `0040de10` sets an enumerated pad axis to the range −1000 through 1000 using
  `DIPH_BYID`. Values from −500 through 500 inclusive are neutral. `0040d9a0` skips
  null devices. If `Poll` fails it calls `Acquire` once and still asks for the state
  when reacquisition fails.
- `0040a910` resets all 256 key counters, the modifier flags and the watch list.
  `0040aac0` adds scan codes in registration order and ignores duplicates, so
  `0040a950` counts each held key once per frame. The [keyboard tests](../tests/input/input_test.cpp)
  register all 256 codes twice, clear them, and watch Escape alone.
  The [application checks](../tests/framework/application_test.cpp) exercise
  the insertion at `0040aca0` in the combined framework object. They verify
  that two resets preserve the vector capacity and that the next registration
  starts a fresh watch list.
- The watch list is independent of player bindings. `0040aa60` accepts a key on
  frame one. Each requested modifier can be held on either side and extra
  modifiers are allowed.
- `0040a160` copies a binding map. A pad index beyond the enumerated devices resets
  the map and selects `kNoDevice` (−2). `kKeyboardDevice` (−1) selects the keyboard.

| Class | Size | Vtable | State offsets |
| --- | --- | --- | --- |
| `CInputManager` | `60` | `00858c20` | `04` bindings, `38` counters |
| `CInputManagerEx` | `68` | `0085844c` | `60` input, `62` output, `64` playback |
| `CInputManagerCluster` | `78` | `008579ec` | `60` source deque, `74` active device |

`0040a1a0` records signed durations for axes and unsigned durations for eight buttons.
Reversing direction immediately starts the new direction at magnitude one. Left and
up win when both directions are held. A negative button binding leaves that counter
unchanged. A missing member of a keyboard direction pair leaves the whole axis unchanged.

`0040a370` encodes up, down, left and right in bits 0 through 3 and buttons in bits 4
through 11. Live input emits a single direction per axis. Playback applies the same
precedence to counters and returns the original 16 bits, including contradictory
directions and the high nibble. Read `output` only after calling `Update`.

`0040a4f0` merges already-updated sources. Each axis or button takes the largest duration
by magnitude. Ties retain the first source. The last strict improvement determines the
active device, which persists across idle frames. `0043e6a0` uses that ID to assign an
unbound player. Exclusive assignment rejects a conflict. Otherwise the requesting
player takes the device from the other player.

## Profiles

The two profiles at `00898868` each occupy `7ec` bytes. The constructor at `0042f880`
points the controller at the embedded input manager. `0042f940` destroys the array of
decks. The checks in [profile.h](../src/input/profile.h) cover the offsets below.

| Offset | Contents |
| --- | --- |
| `00`, `04` | Name texture and sprite |
| `98`, `b4` | File name and display name |
| `d0` | `CInputManagerEx` |
| `138`, `13c` | Manager pointer and control option read by the character |
| `140`, `174`, `1a8` | Keyboard map, gamepad map and selected device |
| `1ac` | 20 characters × 4 decks, each a VC8 deque of signed 16-bit card IDs |

`004358c0` clears all decks before loading their defaults. The default keyboard uses the
arrow keys and Z, X, C, A, S, D, Q. Pads use buttons 0 through 6. Both maps leave the
eighth action at zero. `004356a0` returns a pointer to the stored deck, optionally copying
its contents to a caller-owned deque.

`00434e90` removes the three-byte suffix and keeps complete Shift JIS characters through
byte 24. A double-byte character starting at byte 24 extends the result to byte 25.
`00434c80` reduces the name font height for long names and increases the upper margin by
the same amount. `00411840` computes an integer RGB gradient between the first and last
rows. Different end colors require a height of at least two. Source strings stay in
UTF-8 and the build stages Japanese literals in CP932 for VC8.

## Profiles and replay files

`0043d320` preserves the Win32 search order. A flat search skips directories and returns
before rebuilding labels when the search fails. `00434c30` requests the default profiles
if `profile/*.pf` produced no names and then scans once more. `0043caa0` uses the same
complete-character rule as the player profile. Labels use a 24-byte limit for profiles
and a 36-byte limit for replays.

A replay search lists subdirectories first, excluding `.` and `..`, and then `*.rep`
files. `0042c700` marks directories green and incompatible files gray. The version check
uses all 32 bits in standalone mode and only the low 16 bits otherwise. Control tags
do not count toward the label width.

`0043d760` releases old textures even when the refreshed list is empty. It builds one
texture per 16 names and one tile per texture. Each row occupies 16 pixels and each
page is 256 pixels high. Width is seven pixels times the longest display length in
bytes on that page, plus four pixels. The final partial page gets its own width.

`00443ea0` binds the cursor to a 16-row window. `004449e0` gives horizontal page changes
priority over vertical movement and processes confirmation on that same frame. It keeps
both the file name with the extension and the trimmed display name.

## Profile manager and name entry

[CProfileMenu](../src/input/profile_menu.h) uses vtable `00859bd0`. It holds a temporary
profile at `+04`. Deck and key editing use that profile and return to the file list.
The destructor at `004531e0` releases the resources and reloads both player profiles.
[The command handlers](../src/input/profile_actions.cpp) distinguish selecting a file,
entering a name, asking for confirmation and displaying a result. Creation returns to
the command list after a result. Copy, delete and rename return to file selection.

The [file operations](../src/input/profile_files.cpp) preserve several unusual behaviors.

- Creation and renaming reject both slash directions using the CRT multibyte search.
  The existence check at `0043c9a0` ignores case. Overwrite prompts initially select No.
- `00452190` appends underscores until a copy succeeds or the destination reaches
  `MAX_PATH`. It retries every copy error, including errors unrelated to a name clash.
- **Use an isolated working directory.** At `00452743` the original deletes the bare
  source filename in the working directory before moving the file under `profile/`.
  This can remove an unrelated file with the same name. A preexisting destination
  under `profile/` still prevents the move. Tests use a fresh temporary directory.

The [IME state](../src/input/ime.h) at `008a02f0` tracks the caret in bytes. It stores
1024 bytes of committed text, 256 bytes of composition and 256 attribute bytes.
[The text field](../src/input/text_field.cpp) binds to a 24-byte limit in the profile
manager. Enter only takes effect after pending text and composition edits have been
read. The main texture refreshes every editing frame. Composition refreshes when the
IME reports a change. Acceptance releases both textures and disables input.

[Window messages](../src/input/ime_messages.h) reach the field through the
[application handler](../src/framework/message_dispatch.cpp). The two routines share
a translation unit so VC8 can pass the window and key in registers. Left, right and
backspace step across Shift JIS characters. Printable `WM_CHAR` messages and Enter
continue to window processing even after updating the field. `WM_KEYDOWN` consumes
Enter. A composition update only reads the IME string when `GCS_COMPSTR` is set.

[The draw loop](../src/input/text_field_draw.cpp) uses half the font height per byte.
During conversion, composition tiles cover the corresponding columns of the main text.
Attributes choose an underline or a filled rectangle. The caret is visible for the
first 30 frames of each 60-frame period.

When committing a composition, `0040ead0` checks the last byte that fits in
the field. A byte from `81–9F` or `E0–FE` gets replaced with NUL, and the next
byte is always cleared. The [IME tests](../tests/input/ime_checks.h) cover both
ends of these ranges and their neighboring values.

[Profile creation](../src/input/profile_actions.cpp) at `00452890` returns to the
command list on empty input or cancellation. Both hide the name box, but only
cancellation plays the cancel sound. Returning directly from that branch lets
VC8 share the 464-byte function's epilogue across the dialog states.

## Replay browser

[CMenuReplay](../src/input/menu_replay.h) uses vtable `008596f4`. Its constructor
opens `replay` and sets the active menu to 3. Playback and deletion both operate on
a 12-row window. [Refresh](../src/input/menu_replay_list.cpp) first searches for the
last replay filename, ignoring case. A previous cursor index still within the new
list takes priority and becomes both the current row and the top of the window.
Entering a directory saves the parent index on a stack. Back restores that index,
or returns to the three commands if the list is already at the root.

The [playback handler](../src/input/menu_replay_actions.cpp) gives a horizontal page
step priority over a vertical step. A successful load requests menu 6. Deletion
allows a vertical step on the same frame as a page change. Selecting a file in that
mode opens a confirmation with No selected. A successful deletion refreshes the
directory. Both success and failure show a message. The original text display
strips the seven-byte `replay/` prefix, and the game expects the full path to fit
a `MAX_PATH` buffer.

## Connection menu

[CMenuConnect](../src/input/menu_connect.cpp) at vtable `00859300` owns the
command labels, digit sheet and eight guides. The [editor](../src/input/connect_editor.cpp)
moves across five port digits or seventeen address and port digits. Horizontal
movement takes priority over changing a digit, which takes priority over
accepting the dialog. Each digit wraps independently.

[History](../src/input/connect_history.cpp) comes from the current configuration.
[Favorites](../src/input/connect_favorites.cpp) reads up to sixteen lines from
`address.txt`, skipping empty lines. As in retail, a nonempty file containing
only line breaks leaves its read buffer allocated. A host without a port uses
10800. These routines assume well-formed entries.

The [dialogs](../src/input/connect_dialogs.cpp) track hosting, playing and
watching. The [menu tests](../tests/input/menu_connect_checks.h) simulate
session status and responses, and exercise the editors, list limit, profile
selection, drawing and scene transitions. The [address handlers](../src/game/connect_choices.cpp)
update the settings after manual entry and prepare the wide string used by
the dialog. They share a private formatter in the game LTCG group.
[Successful connections](../src/input/connect_recent.cpp) move a matching
entry to the front of the history, keeping up to five recent hosts.

[Session setup](../src/input/connect_start.cpp) closes the old session
before selecting a host or client. The [host name](../src/game/network_name.cpp)
comes from the first profile. A client opens the configured local port
(or zero), selects version IDs according to standalone mode and prepares
a 40-byte request. A player supplies a name and length. A spectator sets
the length to zero. Only the fields in use are initialized. The tests
substitute local session, settings and version providers and check those
fields without sending data.

[Command selection](../src/input/connect_commands.cpp) processes cursor
movement before confirmation. Clipboard input searches for four decimal
groups of up to three digits followed by a colon and a port of up to five
digits. This step checks the format only. The [capture adapter](../src/input/connection_capture.cpp)
reads the whole match from slot two, after the suffix and prefix.
The [dialog formatter](../src/game/connect_choices.cpp) at `00445e00`
writes the selected label to the menu's wide text buffer. The local
fixture checks that replacing a longer label leaves no old suffix.

[SearchRange](../src/input/connection_matcher.cpp) at `00448670` rejects
expressions marked as failed before creating a matcher. Its stack frame
holds 50 saved matches. Initialization at `00844110` chooses Perl or POSIX
matching from the caller's flags and the compiled expression. POSIX mode
keeps a separate result while trying alternatives.

[Resetting the capture array](../src/input/connection_ranges.cpp) at
`00841e50` reserves two slots for the suffix and prefix. Each range starts
at the end of the input, except the prefix which starts at the beginning.
`Length` measures the range even before a match has succeeded. `Text`
checks its match flag. Copying a capture leaves the three padding bytes
after the flag untouched.

[FindNext](../src/input/connection_pattern.cpp) at `00849110` shares the
compiled name table with the result and starts a fresh stack for each
search. When a match is empty, the next search steps past it while
keeping the old end as the prefix start. The [start method](../src/input/connection_search.cpp)
uses the program's byte map, word boundaries, line breaks or the buffer
start to select candidates. Continuous mode tries just the current position.

[Capture updates](../src/input/connection_result.cpp) distinguish a
partial match from a completed one. The partial match reaches the end of
the input but keeps the matched flag clear. On failure the
[unwind methods](../src/input/connection_unwind.cpp) restore saved positions,
capture ranges, assertion state and repeat counters. Older stack blocks
return to the pool as the search unwinds.

[MatchStates](../src/input/connection_pattern.cpp) at `008482b0` pushes a
stop marker, dispatches each state and checks the step budget when a
transition fails. The sixteen-entry unwind table at `008706c8` handles
failed transitions and releases records after a successful match.
[Greedy repeats](../src/input/connection_repeat.cpp) step backward to the
next possible branch. Lazy repeats consume more input until the following
branch can start. At the end of the input they check the branch's
nullable mask instead of reading another character. A saved return
[restores captures](../src/input/connection_stack.cpp) on failure.

[Branch selection](../src/input/connection_fork.cpp) tests each arm
against the next input byte, or against the empty-string mask at the
end of the input. When both arms of an alternation are possible it
[saves the second arm](../src/input/connection_push.cpp) and tries the
first. A repeat that comes back to the same input position after a
nonzero count advances to its maximum, so an empty iteration cannot
keep the loop running. Recursive calls save the continuation and
capture ranges in one of the matcher's fifty slots.

The [state table](../src/input/connection_dispatch.cpp) at `00870720`
holds thirty member-function pointers. [Repeated literals and sets](../src/input/connection_runs.cpp)
limit the lookahead to the remaining input. A greedy repeat records
where to shorten the match. A lazy repeat stops at its minimum, saves
the position for a later extension and tests the following branch.
A dot that can consume any byte advances in one operation. Restrictions
on NULs or line separators select the [per-byte loop](../src/input/connection_dot.cpp).

The [text states](../src/input/connection_text.cpp) consume literal runs,
single-byte sets and dot matches. The line anchors keep a CR/LF pair
together. [Word boundaries](../src/input/connection_search.cpp) compare
the character classes on each side of the cursor. A
[backreference](../src/input/connection_reference.cpp) compares the
current text to a captured range, translating both sides if case folding
is active. [Grapheme matching](../src/input/connection_grapheme.cpp) in
this narrow string specialization consumes a single byte.

[Group states](../src/input/connection_groups.cpp) save captures on entry,
restore the caller at the end of a recursive subpattern, and delimit the
nested searches for assertions and atomic groups. Conditional alternatives
test a [capture or recursion index](../src/input/connection_condition.cpp),
including a name resolved through the expression's group table. A terminal
state checks the empty-match and whole-buffer flags before it publishes
the completed range. In POSIX mode it asks the result to compare candidates
and keeps searching unless the caller accepts the first match.

[Candidate selection](../src/input/connection_best.cpp) at `00841fe0`
compares the full match first, then numbered captures in order. An earlier
start wins. When the starts agree, the longer of two participating ranges
wins. An empty capture at the end of the input has the same bounds as a
missing capture, so the participation flag breaks that tie. Copying the
winning ranges also updates the prefix and suffix. When a lower-numbered
capture wins on participation, a longer later capture cannot reverse the
decision. The checked iterator operations `operator->` and `operator*`
share 37 bytes at `00838740`.

The [character set builder](../src/input/connection_tokens.cpp) stores
individual entries, range endpoints and equivalents in separate vectors.
An entry with a nonzero second byte also goes into the individual list
when used in a range or equivalence class. The compiler records the start
and end offsets of captures in a vector of unsigned pairs at program
offset `0x14c`. [Token tests](../tests/input/connection_tokens_test.cpp)
cover single and paired entries, endpoint order and capture vector growth.

[Expression compilation](../src/input/connection_pattern.cpp) at
`0084a120` builds a temporary program. Its [first construction](../src/input/connection_program.cpp)
requests character tables for the default user locale. Subsequent builds
share the previous traits. The new program replaces the old one only
after parsing returns. A thrown error leaves the old expression intact.

[Shared counts](../src/pattern/shared.h) manage the program, traits
and character tables independently. The last strong reference disposes
of the object before releasing the control block's implicit weak reference.
If allocating the [owner](../src/input/connection_owner.cpp) throws, the
constructor deletes the incoming object and propagates the exception.
[Menu tests](../tests/input/connect_command_checks.h) use counted character
tables and verify their release after a successful search and a failed parse.
The [pattern types](../src/pattern/types.h) keep short local names for
the Boost specializations identified by RTTI. These are the Win32
character traits for `char`, the compiled expression and its named
groups, and the shared owners. The catalogs check nine type descriptors
(833 bytes) from `00895c74` through the catalog owner at `00896590`,
along with the base-class offsets, hierarchies and complete object
locators. The menu and locale tests downcast through the name table and
control blocks to verify that each owner retains the correct object.

The [name table](../src/pattern/names.cpp) at the start of the compiled
expression maps keys to capture indices. Keys below 10000 are reserved.
Group names use signed character values and a 32-bit accumulator. A
binary search returns the first entry with the requested key, or `-1`
when no entry matches. [Registration](../src/pattern/group_sort.cpp)
inserts each new name ahead of existing entries with an equal key, so a
repeated name resolves to the most recently registered capture.

The [compiler](../src/pattern/compiler.cpp) stores states in a
[byte buffer](../src/pattern/storage.cpp) that starts at 1024 bytes
and doubles on demand. It aligns each state to four bytes and combines
adjacent literals into one run. To begin an alternative it appends a
jump and inserts a split before the preceding branch. The pending jumps
are offsets so they survive reallocation. [Compiler tests](../tests/pattern/compiler_test.cpp)
exercise growth during both operations, case translation, empty branches
and numeric input in bases 8, 10 and 16.

The [class lookup](../src/pattern/class_lookup.cpp) first tries
locale-specific names and then searches the 21 [built-in names](../src/pattern/class_names.cpp).
When neither matches, it translates each byte through the locale's
lowercase table and repeats both lookups. Short names such as `d`, `w`
and `s` share their masks with `digit`, `word` and `space`. The compiler
tests cover every name, partial matches, custom aliases and non-ASCII input.

[Collating names](../src/pattern/collating_lookup.cpp) first consult the
locale-specific map. The [built-in tables](../src/pattern/collating_names.cpp)
contain 128 ASCII names and 21 two-letter names. A table index gives the
single byte for an ASCII name, including zero for `NUL`. A digraph keeps
both of its bytes. Other one-byte names stand for the byte itself.

[Sort keys](../src/pattern/sort_key.cpp) use the Windows locale associated
with the character tables. The compiler removes all trailing zero bytes.
[Primary keys](../src/pattern/primary.cpp) either fold case before mapping
or keep only the configured prefix of a complete key. The prefix ends at
a fixed length or at the first occurrence of a delimiter. An empty
primary key becomes a single zero byte.

The [parser entry](../src/pattern/parser_entry.cpp) resets the state
buffer and [loads five character classes](../src/pattern/parser_state.cpp)
from the active locale. The [parser](../src/pattern/parser.cpp) selects
a token reader from the low two syntax bits. Only the default syntax
emits a start marker for group zero. At the end of a branch the parser
resolves pending jumps in reverse order, stopping at the enclosing
branch's offset. It restores the original flags and case mode before
reporting a failed token or finalizing a valid program.

The [basic and Perl readers](../src/pattern/syntax.cpp) dispatch on the
locale's syntax byte. The basic reader accepts a leading asterisk as a
literal. The Perl reader reports error 13 for a leading quantifier and
distinguishes line anchors from whole-buffer anchors. Its comment mode
skips text through a newline, carriage return or form feed. The
[dot reader](../src/pattern/dot.cpp) stores the selected newline mask.

A [quantifier](../src/pattern/quantifier.cpp) splits the last character
from a literal run or starts at the previous group's offset. It inserts
a loop before that atom and appends a jump back to the loop. A possessive
suffix surrounds both states with an independent group, index `-3`.
Interval bounds accept spaces, a missing upper limit and an escaped
closing brace. The tests inspect the actual state offsets, repetition
limits and syntax errors. They use fixtures for escape dispatch and set emission.

The [group reader](../src/pattern/parse_group.cpp) saves its enclosing
branch, capture base and case settings while recursively parsing nested
groups. The low 31 bits of `closed_groups` record which numbered groups
have closed. Flag `0x800000` stores the offsets of both parentheses in
capture order. Flag `0x400000` suppresses capture numbering and offsets.
The [option reader](../src/pattern/options.cpp) accepts a sequence of
positive modifiers and at most one negative modifier after a minus sign.

The [extension reader](../src/pattern/extensions.cpp) handles named and
noncapturing groups, assertions, option changes, recursion and conditions.
In a branch reset group, `(?|...)`, each alternative starts numbering at
the same capture base. Later captures resume after the highest number in
any alternative. A bare `(?i)` enables case folding for the rest of the
enclosing group, while `(?i:...)` restores the previous mode at its end.
A condition without an explicit else branch gets a jump to the closing
marker. The `DEFINE` condition uses index 9999 and rejects an else branch.

The [escape reader](../src/pattern/escape_char.cpp) accepts at most two
hexadecimal digits without braces. Braces restrict the result to 0 through
127. An octal character consumes up to four digits including a required
leading zero. Numbered backreferences can use only groups that have
already closed. The [quoted reader](../src/pattern/quoted.cpp) appends
every character up to `\E` literally. A final unpaired backslash reports
error 5.

The [basic grammar](../src/pattern/basic_escape.cpp) treats backslash
parentheses as group delimiters. Flag `0x1000` also enables word boundaries,
word classes and [Emacs syntax classes](../src/pattern/set_reader.cpp).
In Perl mode, `\p` and `\P` accept a single class letter or a braced name.
The `\g` form checks absolute, relative and named references against the
closed groups. The `\K` start marker uses index −5. For `\R` the parser
reads a temporary atomic group so that CRLF forms a single line break,
then restores all three input pointers.

The [set reader](../src/pattern/set_reader.cpp) treats a leading caret as
negation. A closing bracket immediately after the opening bracket or that
caret counts as a literal member. [Ranges](../src/pattern/set_range.cpp)
allow a final hyphen and reject a second interval after the upper endpoint.
The [element reader](../src/pattern/set_character.cpp) accepts a collating
name containing one or two bytes. [Nested groups](../src/pattern/set_group.cpp)
add named classes and equivalence entries. The two complete forms
`[[:<:]]` and `[[:>:]]` instead emit word start and word end states.

The [small-set compiler](../src/pattern/small_set.cpp) builds a 256-byte
membership table. It combines literal bytes, inclusive ranges, classes,
negated classes and equivalence entries before applying a leading caret.
The case-insensitive flag `0x100000` expands a lower or upper class to
the alphabetic class. A descending range fails compilation.

Sets with two-byte elements use a [variable-length record](../src/pattern/long_set.cpp).
Its header counts singletons, ranges and equivalence entries. The payload
stores these in order, with a separate terminator for each endpoint of a
range. The compiler keeps the header's offset while it appends these keys.
If the state buffer grows, it recovers the header at the new address.

The [long-set matcher](../src/pattern/test_long.cpp) reads the zero-terminated
members following the state header. A match on a two-byte member consumes
both bytes. Ranges use the full sort key when flag `0x200000` is set.
Equivalence entries use the primary key. A class mask accepts members,
an exclusion mask accepts nonmembers and negation reverses the combined
result. Empty input always returns the original position. [Tests](../tests/pattern/compiler_test.cpp)
exercise both raw pointers used for start maps and checked string
iterators used during a search. The separate menu fixture replaces the
iterator specialization to inject an exception and check stack cleanup.

Each [locale](../src/pattern/locale_cache.cpp) has a shared set of
[byte tables](../src/pattern/byte_tables.cpp). The syntax table first
assigns [explicit labels](../src/pattern/syntax_labels.cpp), then fills
unassigned letters with the lower or upper class escape. Win32 supplies
the lowercase conversion and the classification of each byte. A nonempty
[catalog path](../src/pattern/catalog.cpp) selects resource strings for
syntax IDs 1–59, error IDs 200–220 and class aliases 300–313. The default
path is empty. [Sort format detection](../src/pattern/sort_format.cpp)
compares the keys for `a`, `A` and `;` to identify a separator or fixed
prefix length for primary comparisons.

The [locale cache](../src/pattern/locale_storage.cpp) indexes a list by
locale ID. A hit moves its entry to the back. Inserting a sixth entry
starts a search at the front for entries held only by the cache. The
original decrements the iterator if an entry still has another owner.
With a live oldest entry this can cross the beginning of the list.
The [offline tests](../tests/pattern/locale_test.cpp) observe eviction
through weak references, check promotion on a hit and exercise a catalog
deleter with a local fixture. They use the default empty path.

[Finalization](../src/pattern/finalize.cpp) appends an accept state and
a terminated copy of the expression. The [offset pass](../src/pattern/relocate.cpp)
now converts all state links to pointers, numbers loops and clears branch
maps. [Recursive calls](../src/pattern/recursion.cpp) resolve a group
number or name to its opening state. An unknown destination reports
error 2.

The [optimizer](../src/pattern/optimize.cpp) checks that lookbehind
assertions have [fixed width](../src/pattern/width.cpp). It then processes
the pending branches in reverse order with the case mode saved at each
branch. A [start map](../src/pattern/build_map.cpp) marks possible initial
bytes with bit 0 for the first branch and bit 1 for the alternative.
Bit 2 in entry zero marks a computed map. A separate mask records which
branches can accept an empty string. A [single-atom loop](../src/pattern/classify.cpp)
can switch to one of four specialized repeat instructions. The final
[restart strategy](../src/pattern/restart.cpp) distinguishes word, line
and buffer starts and the end of the previous match.

The [diagnostic path](../src/pattern/diagnostics.cpp) records the
first error code and moves the cursor to the end of the expression.
It checks the traits' message map before consulting the
[default messages](../src/pattern/error.cpp). Flag `0x40000` suppresses
the exception. Otherwise `boost::regex_error` carries the text, code
and position. The [exception templates](../src/pattern/exception.h)
attach a reference-counted context to this type and the
[standard exceptions](../src/pattern/throw_standard.cpp) used by the
matcher. Tests catch the original type, clone the exception, rethrow it
and check the diagnostic context after the first exception has expired.

The [matcher stack pool](../src/pattern/stack_pool.cpp) reuses up to
16 blocks of 4096 bytes in last-in, first-out order. A
[lock](../src/pattern/stack_lock.cpp) protects the free list. Its
destructor releases the lock on the normal and exceptional paths.
[Flag validation](../src/pattern/validation.cpp) rejects simultaneous
POSIX matching and capture history before dispatching a search.

The [step limit](../src/input/connection_match_limit.cpp) at `00839d50`
uses at least one character for both input length `n` and expression
length `m`. It takes the greater of `100000 + n*m*m` and
`min(100000 + n*n, 100000000)`. Overflow sets the limit to `2^64 - 3`.

[Command tests](../tests/input/connect_command_checks.h) supply text and
the state dispatcher in memory. They cover individual text states, both
matching modes, candidate selection, empty and partial matches, capture
restoration, step limits and cleanup after an exception. Compiling
expressions, dispatching states and starting a host or client still call
external routines.

## Music room

[MusicList](../src/input/music_list.cpp) at vtable `0085955c` reads the standalone
or linked CSV table. It keeps a path for every row. The label shows the title
only if [the saved progress](../src/input/track_query.cpp) contains its resource
key. Selection checks that key again before requesting playback.

[CMenuMusic](../src/input/menu_music.cpp) uses vtable `00859574`. The first
column holds half the entries rounded up. Both columns scroll together through
a 16-row window. Moving to an odd list's last row forces the cursor into the
first column. The drawing loop visits both columns and relies on
`CFileList::DrawName` to skip the empty cell. Button 2 opens profile management.
Cancel and Escape restore the title track and close the menu.

The [menu tests](../tests/input/menu_music_checks.h) use generated CSV rows,
record playback requests and check the tile coordinates across page boundaries.

## Menus and binding capture

- `0041fbf0` steps at ±1 and repeats at ±36, ±42 and every six frames thereafter.
  `004432d0` and `00443340` maintain the visible window during page jumps.
- `004446e0` waits for confirm, cancel and Escape to clear before popping the top
  menu. Suspending hides the current stack and leaves room for new menus above it.
  `00444620` closes only the visible portion. Stack opacity and guide opacity move by
  15 per frame, taking 17 frames for a full fade.
- `004437d0` gives a horizontal choice change priority over confirm and cancel.
  Confirmation distinguishes Yes and No. A simple message uses `00443960` and
  returns acceptance or cancellation.
- `CProfileKeyConfig` at vtable `00859a3c` opens with its held counter set to one.
  `00451350` scans codes 1 through 254, skipping `DIK_KANJI` and duplicates. The
  counter updates once per frame, so a chord can fill several slots. Moving a stick
  selects a pad and keeps existing direction slots. Selecting a pad with a button
  clears those slots and consumes the first press. Binding resumes with a neutral
  stick and scans the first 16 pad buttons. The menu stops after seven actions or
  the reported button count, whichever comes first.
- `00451670` saves the selected map, device and control option, then transfers or
  exclusively assigns the device according to the player. Escape leaves the old
  settings intact. The destructor at `004517e0` releases both control maps and
  clears the design before the guides are destroyed.

## Menu presentation and profile commands

[Shared menu assets](../src/input/menu_assets.cpp) own the dialog, door,
cursor, reward, profile and gear objects. Their declarations preserve the 14
initializer pointers at `00857334` through `00857368`. The COMDAT subset
also brings in the profile list, so both diagnostic links now select
`_atoi` and `_strtok_s` from the same runtime members.

`00444050` loads the common layouts and finds the upper gears at IDs 100 through 120,
the lower gears at 200 through 217 and the two arms at 300 and 301. `004433b0` advances
the phase by 0.4 degrees. Each pair of meshing gears turns in opposite directions in
inverse proportion to the tooth counts. `00443d10` and `00443de0` slide the doors and
gears with a quadratic easing curve. `00444790` applies the menu opacity to the profile
panel and both names, then draws the top menu. `00444910` releases the shared assets.

`CMenuSelect` at vtable `00859820` alternates between eight commands and the profile list.
A failed load keeps the list active. Success refreshes the player's name texture, claims
a device and saves the selection. Player two requests exclusive ownership. The second
key configuration command passes player index 1 only in mode 3. Other modes pass −1.

`CProfileCharacterSelect` at vtable `00859870` takes the roster in display order from
`GameProgress + 6c`. A three-column grid has a final row for Back. With two characters
on the last character row, moving left from the first wraps to the second and moving
right from the second wraps to the first. A lone character always occupies column zero.
`0044d3e0` releases the previous portrait on each step. Back leaves the texture empty.
The deck editor receives a pointer to the selector's sprite, which stays alive beneath
the editor on the stack.

## Deck editor

[CProfileDeckEdit](../src/input/deck_edit.h) uses vtable `00859980`. Its constructor
at `00450880` receives the profile, character ID and borrowed portrait. It loads the
card catalogs and binds the cost and deck-size readouts to two one-byte fields.
The two size readouts share the same value. One highlights a full 20-card deck.
The destructor at `00450720` releases the menu textures, clears the catalog and
restores the normal system card colors.

The [count conversion](../src/input/deck_counts.cpp) at `0044f630` groups signed
16-bit card IDs into four separate maps, one per slot. A count stops at four.
`0044f820` writes repeated IDs back in ascending ID order. The card list uses a
different order. [Category selection](../src/input/deck_category.cpp) sorts the visible
catalog entries by the signed display-order column at `CardDefinition + 50`.
The current-deck tab skips to Spells or All if the selected deck is empty.

[Ownership](../src/input/deck_selection.cpp) checks the character collection before
falling back to system cards. The display saturates at 999. The
[preview](../src/input/deck_preview.cpp) interprets a skill's cost as the icon slot.
Spell and system cards show a numeric cost instead.

[The draw loop](../src/input/deck_draw.cpp) expands each deck into a ten-column grid
with a maximum of 40 cards. From index 33 onward the alpha falls by 40 per card,
reaching zero on the last slot. The visible list spans 15 rows. Unavailable cards
use the question marks in the digit sheet and suppress the description and preview.
Both the grid and the quantity digit read the same signed byte from the deck map.
The [draw checks](../tests/input/deck_checks.h) exercise zero through four copies,
checking the displayed count and the 36-pixel spacing between repeated thumbnails.

`00450080` handles the [editor input](../src/input/deck_update.cpp).
Above the first row and below the last, vertical input moves focus to the deck selector.
While editing a card, right or up adds a copy and left or down removes one.
An unavailable card left in an imported deck can still be removed. F1 zeroes the
counts in the active slot. The next category change removes zero-count entries.
Accepting a save checks all four deck lengths before writing any of them.

## Progress and rewards

`0043df50` returns the progress object at `00899f60`. [progress.h](../src/input/progress.h)
checks the `2e4`-byte layout. The constructor at `00441070` and destructor at `00440db0`
establish the bounds of the three sets, four selection vectors, card collections and
twenty vectors of story statistics. `00430c60` inserts stage IDs into the set at
offset `50` unless replay mode is 2 or a network session is present.

[ResetDefaults](../src/input/progress_defaults.cpp) at `004329e0` rebuilds card
collections and story statistics for all 20 characters. A default deck grants one
copy per occurrence of each character card. Shared cards in the deck receive at
least four copies. If an ID belongs to both catalogs, the character card wins.
The four difficulty columns of each `story.csv` row contribute IDs below 200.
Each owner and ID pair keeps its first difficulty. The method then reads
linked progress, resets story flags and refreshes unlocks.

[Initialization checks](../tests/input/progress_defaults_checks.h) supply synthetic
catalogs, decks and story rows. They follow two owners of the same card ID through
attempts, captures and replay suppression. The linked-progress stub verifies the
import order and the preservation of existing shared card counts.

[Save](../src/input/progress_save.cpp) at `0042fa10` writes `score123.dat` only
after initialization. The payload starts with the version and 64 bytes of
difficulty and character flags. Track and stage sets, system cards and a roster
count follow. Each roster entry holds card counts and 24-byte story statistics.
The writer compresses the payload, XORs byte `i` with the low byte of `7 * i`
and stores the bytes in reverse order.

[Load](../src/input/progress_load.cpp) at `00433330` reads the version without
checking it. It replaces the saved collections, keeps the first story record for
each player and card in a given opponent's list, refreshes unlocks and marks the
progress as loaded. Failure to open or decompress the file calls `ResetDefaults`
and returns false. As in the original, both readers assume trusted files with
valid counts and sizes that fit the two 512 KiB buffers.

[ReadLinkedProgress](../src/input/progress_linked.cpp) at `004308b0` looks for
`score.dat` under the `th105path` section's `path` in `configex123.ini`.
It copies the flags, adds tracks and stages and takes the larger count for each
character card already in the local catalog. System cards and story records stay
local. The [file test](../tests/input/progress_file_test.cpp) checks both readers
with synthetic progress, including duplicate cards and unavailable files.

[Story card attempts and captures](../src/input/story_cards.cpp) use 24-byte records
in the vectors at offset `1a4`. The opponent's ID selects the vector. The first entry
matching both the acting character and the card receives the update. A capture also
keeps the greatest remaining time. Both methods skip playback and non-story modes.

[Four methods](../src/input/reward_draw.cpp) queue rewards. They all insert into a
set, so repeated awards of the same card produce one entry.

- `00432130` draws a rarity, then picks among matching system cards and cards from
  the unlocked roster. Rolls 50 and above, 20–49, 6–19, 2–5 and 0–1 select rarities
  1 to 5 respectively. An empty pool ends the attempt.
- `00432470` selects the first system card associated with the specified character.
  It leaves the random stream unchanged.
- `00432580` gives each recognized deck card a one-in-two chance and then checks
  its three possible bonus cards in order. A bonus must have a collection entry
  with zero copies. The first success ends the search for that card. The
  [rarity check](../src/input/reward_roll.cpp) consumes one draw even for an unused
  slot. Rarities 1 through 5 require a roll below 33, 20, 16, 13 and 10 respectively.
- `00432820` uses the number of copies already owned. A deck entry receives a reward
  when `RandomRange(copies + 3)` returns zero. Missing entries consume no draws.

The set at offset `198` stores queued rewards ordered by character in the upper 16 bits
and card ID in the lower 16 bits. `00431e50` loads each character catalog once per group,
looks up definitions and credits the appropriate collection. Character 20 uses the
system collection. Only the first copy of a card in its collection gets the red “new”
mark. Missing definitions still contribute to the returned count. The method consumes
the set, while `0042f740` discards it without awarding any cards.

`00443ef0` creates a 512 × 512 text texture and asks the external save routine to persist
the progress. `00443c80` shows up to 32 rows split into two columns of 16.

[The offline versus test](../tests/input/versus_rewards_test.cpp) loads a profile
for each player, prepares a local match, shuffles each deck and treats the first
ten draws as spent cards. Synthetic CSV rows provide names and disable bonus rolls.
The test checks the next random word, the collection counts and the pixels of the
red first-copy marker across two identical awards. `make test-retail` repeats
the test on the pinned `profile1p.pf` in a temporary directory and compares the
saved profile byte for byte.

## Settings

[CMenuConfig](../src/input/menu_config.cpp) uses vtable `0085918c`. Vertical motion
selects a row and rebinds the horizontal cursor. A held vertical direction suppresses
horizontal edits even between repeat frames. Volume meters initially reflect the
saved percentages. Moving a slider snaps the setting to five-percent steps.
Fullscreen changes send the same window message as Alt+Enter. The highlighted
choice follows the Direct3D presentation mode on the next refresh.

[The settings test](../tests/input/menu_config_checks.h) records slider callbacks,
checks both meter quads, and exercises the Back and Escape save paths. It supplies
a windowless presentation state so it can test a rejected fullscreen request without
changing the desktop.

## Pause, continue and result screens

[The pause menu](../src/input/menu_battle.cpp) uses vtable `00859154`. Its first command
resumes the match. Game modes 0 through 2 expose only the first player's key settings.
Mode 7 also omits the return-to-selection command. Other modes offer all five commands.
When leaving, Update writes 1 to the battle manager's outcome for selection and 2 for
the title screen. Canceling a replay prompt stays in the pause menu. Choosing No leaves
without saving.

The 800-byte constructor at `00444f40` binds the visible rows to sprite IDs 100, 110
and so on in command order. The scenario layout uses `pausePractice.dat`. Practice
mode itself uses the five-row layout in `pause.dat`. The
[sprite lookup](../src/graphics/design.cpp) only searches the existing index and
stores the pointer or null. Its C++03 `throw()` declaration lets VC8 reuse the saved
`this` slot for the sprite ID after the last potentially throwing insertion. The
corresponding cleanup handlers load `this` from `[ebp - 0x18]`. The
[pause menu tests](../tests/input/result_checks.h) check command order, sprite IDs,
visibility and cursor binding for all nine modes.

[The continue and result menus](../src/input/menu_result.cpp) use vtables `008594d8`
and `00859528`. Save settings 0 and 1 save automatically, while 2 and 3 skip saving.
Other settings show a prompt. The pause menu only asks for setting 4. The first continue
prompt defaults to Yes and the result screen defaults to No.

The battle-manager RTTI at vtables `0085b304` and `00858934` identifies
`CBattleManagerBase` and `CBattleManagerStory`. [The current layout](../src/battle/battle_manager.h)
models the common virtual prefix and the fields used by these menus. Accepting a continue
decrements the counter at offset `a0`, sets the flag at `a4` and starts a 60-frame
fade. The restart at `00480730` waits until the fade-out ends. Subsequent defeats skip
replay saving. Declining a continue turns off recording and pushes the result menu.
Mode 7 discards pending rewards before asking about replay saving. A result screen
without a battle manager requests menu 2 directly.

## Scene scripts

[CScript](../src/script/script.cpp) keeps separate collections of factories and
parsed commands. The factory registered under the empty string handles unknown
keywords and lines without a colon. A space before the colon terminates the
keyword, while the argument string begins immediately after the colon. The
loader splits on either CR or LF and ignores lines beginning with `#`. A failed
resource request leaves the previous command sequence and cursor intact.
`ClearCommands` deletes the previous commands in reverse order. `Clear` also
deletes the factories and the fallback.

[Script checks](../tests/script/script_test.cpp) use writable strings to exercise
tokenization, replacement, iteration, typed argument conversion and object
lifetime. [The script manifest](../config/script.csv) tracks the loader, registry
cleanup and command templates. `CScript::ParseLine` at `00405930` matches all
399 bytes, including the calls to the factory lookup and the command deque.
`Next` advances the cursor after fetching its current command. Its private
static helper `CurrentCommand` contains the 73-byte checked deque dereference
at `00405c20`. The script test verifies the provider in the link map.
The 8-byte alignment of the resource in `Load` lets VC8 pass the map in EDI
to `find` and the deque in ESI to `push_back`. The single-node erase template
at `004060e0` also matches all 756 bytes. Its rightmost-node update calls
the separate 28-byte `_Max` specialization at `004064e0`.

A command registration creates a temporary pair with a mutable string key.
The factory map stores a pair with a const key. VC8 emits separate cleanup
calls for the two types. The script manifest retains the public convention
for the map element destructor at `00401e00`, so the optimizer emits the same
38-byte body as the scenario and opening command objects. The temporary
pair destructor has the same body at `00456a90`. The [application link](startup.md)
keeps that copy in a separate subsection shared with the locale table entry
destructor. The map element has its original address. The other copy still
needs its final placement.

The parser fixture checks empty arguments, repeated colons, long prefixes,
spaces and tabs with and without a fallback handler. It also parses 128
commands in order across deque growth, then replaces them with a single
command and checks that the previous objects were destroyed.

[Opening commands](../src/script/opening_commands.cpp) share their argument
types with the [timeline loader](../src/input/opening_load.cpp). Pictures and
rectangles append frames to a layer selected by ID. Insertion order controls
drawing, and a separate map provides stable lookup for motion and color
commands. A tempo change closes the previous segment in integer milliseconds.
Motion and color start times allow fractional beats. The multiset orders cues
by start time and preserves multiple commands at the same time.

Each [update](../src/input/opening_update.cpp) clears the notification flag.
The first frame starts at zero. Subsequent frames average the clock with the
previous elapsed time plus 16 milliseconds. A completed cue writes both the
current value and the initial value of the next interpolation. The renderer
skips transparent layers and restores point filtering, wrap addressing and
alpha blending. [Opening checks](../tests/input/opening_checks.h) exercise the
scene at vtable `008577dc` with synthetic frames, two tempo segments, timed
notifications, texture release and an explicit skip. Track requests go to a
test counter.

## Title and character selection

[CTitle](../src/input/title_update.cpp) starts the opening when entered from
the logo. After the ending it waits up to 300 frames before opening the final
result menu. The twelve commands use a vertical cursor and a 16-frame slide.
The third command sets mode 2 for a CPU opponent, the fourth sets mode 3
for two human players, and Practice sets mode 8. [The title test](../tests/input/title_checks.h)
covers keyboard navigation, all label rows, background wrapping, menu
suspension and the replay and ending transitions.

[CSelectScenario](../src/input/scenario_select.cpp), vtable `00857de0`, handles
Story and Arcade. Story always offers Sanae and conditionally adds Chirno and
Meirin. Arcade enumerates the seen flags in character ID order. Entering the
scene restores the difficulty and deck cursors. The profile menu takes over
input until its visible stack empties. Leaving the scene closes that stack.
A second confirmation prepares the match and requests the loading scene.

[Story completion](../src/input/complete_story.cpp) sets the difficulty bit
both globally and for the selected character. Replay playback and an active
network session skip the update. A successful completion refreshes unlocks
before saving. [Scenario checks](../tests/input/scenario_checks.h) exercise
the two rosters, portrait replacement, a wrapped deck selection, the clear
mark and both match preparation branches.

## Local versus selection

[Scene setup](../src/input/select_setup.cpp) chooses one of two sets of
[roster tables](../src/input/select_roster.cpp). The eight arrays and three
alignment slots occupy all 508 bytes starting at `008821c8`. The full roster
contains 20 characters and the standalone roster contains nine. Random is
the last entry in each character strip. Stage and track lists put Random first.
The second pass appends alternate tracks. It tests availability in the filtered
list, then reads the original table with the filtered index. The checked code
preserves this distinction even if some stages are locked. Track 34 additionally
requires a cleared difficulty during local play.

[Controller assignment](../src/input/select_enter.cpp) lets one device select
both sides against the CPU. A separate second device can join in local versus
mode. [Selection](../src/input/select_update.cpp) progresses through character,
deck and optional directional choices before the player locks in. The fifth
deck entry first rolls a slot, then accepts a directional override. If the two
players choose the same character, changing the palette skips the other
player's current color. Once both players confirm, stage opacity starts at
`-900` and increases by 15 per tick. The stage screen accepts confirmation on
tick 60. Moving stage and confirming on one tick only changes the stage.

[CSelect](../src/input/select_choices.cpp) resolves characters, decks and
stage selections for the two-player screen. The random entries occupy index
zero of the stage and track lists. Two random choices use the selected stage's
default or alternate track. A specified stage with a random track draws from
the full selectable track list instead. If both characters and palettes match,
the first player switches to palette 1 only when that player alone chose a
random character. Otherwise the second player's palette becomes 1.

[Versus checks](../tests/input/versus_checks.h) exercise both editions, controller
handoff, palette conflicts, the four directional icons, the confirmation delay
and the complete random draw order for 32 seeds. [Synthetic stand patterns](../tests/input/stand_fixture.h)
use the real selection effects, animation playback, transforms and sprite drawing.
The fixture supplies panel dimensions explicitly before scrolling their UVs.
The constructor loads the two panel textures without assigning the corresponding
sprites in the recovered code.

The seven-row stage draw and the character draw match, including the extra
pass for wheel shadows and the vertical sweep of deck icon 2.
[RefreshStand](../src/input/select_stand.cpp) at `0041fe60` leaves the random
slot untouched. A palette change restores the current animation frame and
elapsed time after loading the new stand. A character change reloads the
circle texture and starts the stand animation at frame zero.
