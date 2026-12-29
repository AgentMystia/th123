# Fighter input

The virtual method at vtable offset `0x50` chooses the next action. Its caller
has already [sampled the controller](../src/battle/controller.cpp) and
[decoded the commands](../src/battle/commands.cpp). This separation lets the
same decision code handle a live match, a replay and scripted commands.

## Priority

The [shared helpers](../src/fighters/input_actions.h) preserve the first
successful choice. Each character lists its moves in priority order.

1. A fresh A+B can cycle the hand even on a frame that forbids attacks.
2. A regular cancel or a jump cancel permits movement. Some fighters also
   accept a story action between 700 and 799 at this point.
3. A regular cancel is required for everything below. The grayscale timer
   suppresses all attacks. The timer at `Character+0x524` suppresses cards and
   command skills while leaving ordinary attacks available.
4. B+C checks the first card and its cost. Grounded system cards get the first
   chance. Skill cards can interrupt a move whose lock is at most 50. Spell
   cards accept up to 100 and require a neutral horizontal axis.
5. Command skills need at least 200 spirit. Each motion has one column. Skills
   in the same column share a chain flag even when they take different
   actions. An unused column can bypass a move lock during actions 500–599.
   [Character state](../src/battle/character_state.cpp) controls when these
   flags become available. A skill marks its column and increments the chain
   count only on the first use.
6. Ordinary attacks check A, then B, then C. A short release, the second
   frame of a hold and a buffered press can all qualify. A successful normal
   clears the buffer. Skill and spell startup reset the command history.

The command names follow numeric keypad notation relative to the facing.
`236C` means down, down-forward, forward and C. The last two inputs can
share a frame. `2N2` requires a neutral sample between the down inputs.

## Character-specific evidence

| Fighter | Method | 236C with starting skills | A switches to the far attack above | First sequence allowing a repeat back air dash |
| --- | --- | ---: | ---: | ---: |
| [Reimu](../src/fighters/input_reimu.cpp) | `004ae670` | 501 | 120 | 2 |
| [Marisa](../src/fighters/input_marisa.cpp) | `004d2800` | 561 | 90 | 2 |
| [Sakuya](../src/fighters/input_sakuya.cpp) | `004ff570` | 541 | 90 | 2 |
| [Alice](../src/fighters/input_alice.cpp) | `005248e0` | 501 | 140 | 2 |
| [Patchouli](../src/fighters/input_patchouli.cpp) | `00556440` | 501 | 120 | 2 |
| [Youmu](../src/fighters/input_youmu.cpp) | `0057af50` | 500 | 90 | 2 |
| [Remilia](../src/fighters/input_remilia.cpp) | `0059c010` | 501 | 90 | 2 |
| [Yuyuko](../src/fighters/input_yuyuko.cpp) | `005b97e0` | 521 | 180 | 1 |
| [Yukari](../src/fighters/input_yukari.cpp) | `005dee20` | 501 | 120 | 2 |
| [Suika](../src/fighters/input_suika.cpp) | `00609dc0` | 501 | 160 | 2 |
| [Udonge](../src/fighters/input_udonge.cpp) | `00633f10` | 501 | 90 | 2 |
| [Aya](../src/fighters/input_aya.cpp) | `0067d860` | 500 | 90 | 2 |
| [Komachi](../src/fighters/input_komachi.cpp) | `00658140` | 501 | 140 | 2 |
| [Iku](../src/fighters/input_iku.cpp) | `0069c5b0` | 501 | 120 | 2 |
| [Tenshi](../src/fighters/input_tenshi.cpp) | `006c13b0` | 541 | 140 | 2 |
| [Sanae](../src/fighters/input_sanae.cpp) | `0074cae0` | 501 | 120 | 2 |
| [Chirno](../src/fighters/input_chirno.cpp) | `006fb8b0` | 501 | 60 | 2 |
| [Meirin](../src/fighters/input_meirin.cpp) | `0072e4f0` | 561 | 110 | 2 |
| [Utsuho](../src/fighters/input_utsuho.cpp) | `007b79c0` | 521 | 180 | 2 |
| [Suwako](../src/fighters/input_suwako.cpp) | `00784210` | 541 in stance 1 | 90 | 2 |
| [Namazu](../src/fighters/input_namazu.cpp) | `007ec540` | 521 | 180 | 1 |

Reimu tests `skill_106_active` at `+0x8ba` in both ground and air paths.
Card 106 sets it before the card is consumed. Its 421B and 421C command
versions set it after starting actions 545 and 546. The
[round reset](../src/fighters/reimu.cpp) at `004ac600` clears it.
The ground spell branch also resets input history when the spell ID has no
matching case. The air spell branch leaves history alone in that situation.

Marisa tests two counters for the charged shot. B begins the ordinary shot
before checking the counters. C checks them first. The test counts the
animation transitions and checks that the first counter reaching 50
suppresses the extra action.

Alice's 2N2B and 2N2C use different stock thresholds for skill 107. With
two dolls the B version selects 568. With three it selects 566. The C
version can select 565 with just one doll.

Sakuya's 623C tests the lock for action 510. With skill 108 learned,
the short at `+0x89a` selects 511 when positive and 510 otherwise.
Patchouli uses five columns. Her 421C tries actions 591, 585 and 581
in that order. Back+B selects separate actions 407 and 409 on the
ground and in the air.

Youmu can repeat 214B during action 540 or 541 even with no spirit left.
Sequence 0 accepts it from frame 7, and sequence 1 from frame 6. At skill
level 2, the C command takes the longer route to sequence 6. Youmu, Reimu
and Yukari share the [B and C checks](../src/fighters/input_locked_shots.h)
that test a dash shot's target lock before starting the action.

Remilia's 321 to 322 link needs frame 8 or later. A repeated neutral air
strike can go from 306 to 325. Her B and C paths omit both dash shots.

Yukari's 421B with skill 111 compares the current count against a cap of
one, two or three at levels 1, 2 and 4 respectively. Its C counterpart
requires an existing object. The check for skill 106 allows up to one
existing object, both on the ground and in the air.

Yuyuko checks action 570's lock before starting 571. The air versions of
421B and 421C likewise check the ground actions 540 and 541 before starting
542 and 543. Keeping the checked ID separate from the chosen ID makes those
exceptions visible.

Suika stores whether the stick points back into `action_data[0]`. The ground
neutral C move records it after setting action 410. The air version records
it before setting action 414. A downward air shot can also choose 414
through a separate path that leaves this flag alone.

Tenshi's 2N2C with skill 105 can use action 527 when the short at `+0x91a`
is positive. A lock on that action still permits a second attempt with
525 before the default 521. Chirno's airborne spell 203 starts the
ground action 603 and changes its animation sequence to 2. Meirin can
follow 321 with 324 on a down input, 323 on forward or 322 otherwise.
Those branches run after checks for ordinary directional attacks.

Aya's airborne 421B with skill 107 checks `skill_used[2]` for permission
to cancel another skill, then records use in `skill_used[3]`. The test
also checks the height boundary of 480 for her airborne 2N2C.

Sanae checks two independent assist cooldowns. A busy assistant can
redirect the corresponding C shot to the neutral action. Her command
skills need the associated cooldown to be exactly zero.

Iku can spend one card to interrupt a guard with action 608. The ground
path accepts up to guard action 157 and selects sequence 3. The air path
also accepts action 158 and selects sequence 4. Outside of guard, a valid
but unsupported air spell still takes priority over a simultaneous motion.
Releasing the card buttons lets that motion through on the next update.

Udonge creates object 848 for the last two links of the A chain. The
object receives her current frame number and a value of 1 or 2. The test
checks the copied parameters in the real character object pool.
Air 236B and 236C check the second column for a chain cancel. They only
mark that column if the first is free.

Suwako reads the stance from the first short at frame offset `+0xa0`.
Her 623C starts action 520 while standing, action 522 with sequence 6 in
stance 1, and action 522 with its default sequence on the leaf. The leaf
jump starts at sequence 4. With skill 104 active, 214B gives 505 while
standing and 507 on the leaf. Both forward C and neutral C on the leaf
select 412. While dashing forward, sequence 1 can take priority and choose
305, 408 or 418 for A, B or C. The test repeats C on sequence 2 and gets
the ordinary leaf shot. The nested checks keep the direction and sequence
tests separate from each action's lock lookup. With a single condition VC8
changes the register allocation for the stance tests that follow.

## Verification

The [x86 test](../tests/fighters/fighter_input_test.cpp) feeds three frames
through `CInputManagerEx` in playback mode and calls `Character::UpdateInput`
before `HandleInput`. It also checks simultaneous commands, contact and spirit
limits, card consumption, skill chaining, reach boundaries and air movement.
Each row above runs through the same dash, motion, strike and shot checks.
The fixture replaces the animation transition so it can inspect the chosen
action without loading character assets.
