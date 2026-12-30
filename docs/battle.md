# Animation and battle objects

The [address book](../config/battle.csv) targets the supplied Japanese 1.10a executable.
`function` entries include the bytes of the complete VC8 SP1 code section for each
method. The comparator reports compiler-generated deletion helpers and checked
library templates separately. A `reference` resolves a call or data operand
without claiming the target has been reconstructed.

```sh
python tools/match.py --module battle --verbose
python tools/test_cpp.py --module battle
```

## Object layout and playback

RTTI at the `AnimationObject` vtable (`00857a94`) places `AnimationObjectBase` at
offset `04` and the empty `Environment` base at `130`. The first member of the
`12c`-byte animation base is a `CEffectSprite` occupying `e8` bytes. Background
arrays at `0046fe40` and `00471c50` establish that stride with the vtable at
`00857770`. The remaining `44` bytes hold motion, color and transform state.
The `CSelectObject` hierarchy (`00857ad4`) adds
`CObjectBase` at `158`. The character hierarchy (`0085a45c`) uses the same offset
for the first data member of `AttackObject`. Size and offset checks in the headers
keep these views consistent.

- Ordinary effect frames have a stride of `1c`. Character frames have a stride of
  `a8`. Each pattern contains the frame vector and two links. The character
  vector starts at offset zero, while the effect vector follows a vtable pointer.
- Both playback paths use the same operations on their respective frame types.
  The short helpers in [playback_frames.cpp](../src/battle/playback_frames.cpp) use
  `__forceinline` where VC8 would otherwise emit an extra call on one path.
  Action lookup uses a checked VC8 map iterator. Callers supply an existing action,
  valid sequence links and a nonempty frame vector.
- At `00438c60` each tick increments both clocks before comparing the frame clock
  with the duration. A duration of zero still consumes a tick. The last frame
  wraps to frame zero before a nonlooping sequence follows its next link. This
  can install two frames in one tick. The result indicates that the new sequence
  has no predecessor. A loop within the same sequence keeps its running clock.
- Frame loading installs the texture rectangle and commits the frame's own
  transform. A styled frame owns its style. Tests attach one after populating
  the vector to avoid duplicating ownership.

## Effect lifetime

[CEffectManager](../src/battle/effect_manager.h) manages the four effect classes
used by selection, battles, the HUD and weather. Each manager embeds a pool at
offset `08`, an active list at `58`, and texture and pattern storage starting
at `64`. The secondary virtual table at `04` belongs to `TObjectManagerBase`.
Several instantiations have identical machine code and share an address.

- [Allocation](../src/core/handle_manager_ex_impl.h) returns an index and generation.
  The counter advances on both new and recycled slots, skipping zero on wrap.
  Freeing checks the generation and destroys the live object without returning
  its memory. The next allocation reuses the most recently freed slot. The
  index must be valid for the pool.
- `AnimationObject` initializes its scalar state and embedded sprite without
  allocation. The nonthrowing constructor declaration lets VC8 omit the
  construction cleanup path on the two implicitly constructed effect types.
- The [pattern constructor](../src/battle/effect_object.cpp) at `00423c20`
  clears the frame vector. The loader fills in the loop flag and the links
  between sequences before playback.
- `Reserve` acquires enough objects to reach its target and then releases the
  entire list. `Create` installs the owner's pointer and the pattern table
  before selecting an action. Only the update pass collects expired objects.
  Layer drawing and detachment leave list membership unchanged.

The pool destructor remains external. At `0045ed10` the original explicitly
destroys a slot. `0047e1d0` returns all live objects this way. The final
destruction loop at `00439a30` then invokes a deleting destructor on every
slot, including those whose lifetime already ended. Tests release the raw
storage of inactive slots with `::operator delete` after checking that the
manager has returned them all.

### Initializing battle effects

The [action switch](../src/battle/effect_setup.cpp) at `006d7400` initializes
the ordinary battle effects. Its two random angle helpers consume the same
number of words but produce different angles. The hits at IDs 53 and 54
use a remainder, while the card effects use `RandomRange`. Effects 112
and 137 use two floats at `170` and `174` as a scale and phase. Card
fragments reuse those fields for fade and rotation speed.

Spending a card through the gauge creates effect 160. Its initializer
immediately adds six fragments in pairs of 162, 163 and 164 and then
one 165. All seven children retain the card as their owner. Their creation
order also determines the random state for the next tick.

The [update switch](../src/battle/effect_update.cpp) at `006d4ea0` includes
the complete 300-byte index table and 63 jump targets. Children appended
to the active list during an update also run in that tick. Most animations
retire when their pattern wraps. Action 300 advances continuously and
unhandled IDs leave their clocks unchanged. Some fades decrease lifetime
and still advance the final frame. Others return on the first failed
alpha check. The per-case calls to `AdvanceOnce` preserve these boundaries
and the original compiler's shared branch targets.

Weather particles 200 and 201 change the clock only once they have passed
tick 60 and no longer have 15 alpha units. They add 40 or 5 to clear
weather, capped at 999, and otherwise remove that amount down to a
minimum of one. Colliding with the ground while falling resets the clock
of the individual particle to 60.

## System effects

[System effects](../src/battle/system_effect.cpp) display a single texture.
Their [manager](../src/battle/system_effect_manager.cpp) installs the sprite
at the requested position and invokes the initialization slot at `+08`.
The update slot at `+04` advances one of three fades. IDs 0 and 2 add three
alpha units per tick. The hold timer starts only when the next increment
would exceed 255. Holding lasts until the timer reaches 120 or 180.
ID 1 drifts right by 0.2 each tick and fades at different rates.
After the last decrement reaches zero there is one more update before
collection and texture release.

The HUD uses its own effect manager. At `006dce20` the round intro writes
the battle manager's `fight_ready` flag at offset `08`. Action 15 signals
the transition at tick 30. The standard and story battle managers both
check that flag before advancing to phase 2.

## Camera

`Camera::Initialize` borrows four position coordinates. Keep both fighters
alive while the camera tracks them. `BindFighters` at `00428e00` replaces
only those four pointers, preserving the current position, locks and shake.
`Track` at `00428e20` computes a target
using at least 640 horizontal units and 1.5 times the vertical separation.
At scale 0.5 the whole stage fits and vertical tracking drops to zero.
`Snap` recomputes the target after applying its new zoom.

`Update` at `00429040` approaches the target independently on each axis.
Zooming out is faster than zooming in. The world bounds include a decaying
shake with horizontal and vertical phases advancing by 83 and 107 degrees
per tick respectively.

Camera parallax at `00429440` takes two independent factors. With both set
to zero the camera uses a fixed point at (320, 420) divided by its scale.
Setting a nonzero factor also applies the corresponding position and shake.

## Stage and weather

The [weather manager](../src/battle/weather_lifetime.cpp) registers itself in
`g_WeatherManager` at the end of its constructor, after building the sky map
and the effect pool. Its destructor releases the containers and leaves that
pointer unchanged. The owner must clear the pointer when the manager goes
away. `Reset` selects the initial sky and neutral lighting.

The [sky loader](../src/battle/weather_resources.cpp) first loads the
weather effect patterns, then the 22 numbered sky images. Each sprite is
anchored at the center of its lower edge. For an odd width the anchor
rounds down. Each row of `data/csv/background/sky.csv` starts with a
stage number followed by a signed image index per weather. A repeated
stage number keeps the first row. The current stage must have a row and
each nonnegative index must be in range.

The load path and `WeatherManager::Reset` both finish with the same
initial weather state. The default sky comes from column 21. `Clear`
removes the stage map, releases every texture, then clears the weather
effects. It leaves the handle and sprite vectors populated. Call it once
per load and avoid rendering with those released handles.

`Environment::ChangeStage` requests the new background and immediately updates
the sky for its stage. The sky table gives a signed sprite index for each
stage and weather pair. Changing to a different sky queues an opaque layer
at the front. Negative indices queue an empty layer. The stage table and
sprite array must remain valid for the lifetime of the queued layers.
After the first stage change, `WeatherManager::Update` leaves the front
layer in place, subtracts 15 from each outgoing alpha and drops layers that
were already at zero. An outgoing sky lasts 17 fade steps and one removal tick.

[Weather reset](../src/battle/weather_reset.cpp) releases the active
weather effects and sets the current sky to `-2` before selecting the
stage again. This reinstalls even a hidden sky (`-1`) as the first layer.
It clears the stage weather clock and tint and restores strength to one.

The visible weather at `008971d0` is independent of `g_WeatherId`, which
affects gameplay. Calling `Environment::SetWeather` twice with the same value
requests the HUD effect twice, but the second call leaves the sky queue intact.
When rendering, an empty first layer leaves the stage untouched. Empty
outgoing layers draw black with their own alpha. Each visible sky uses a
threefold scale and the same camera parallax as the stage. The sampler clamps
vertical coordinates for the sky and returns to wrapping afterwards.

The forecast at `008971c4` is a third weather value. When gameplay weather
is 21, the switch at `00483db0` advances forecasts from 0 through 19 and
wraps to 0. Forecast announcements add four to the HUD effect ID. Activation
at `00439770` optionally changes the sky, announces the effect with an offset of
two and sets gameplay weather. Activating 19 leaves the forecast at 19 while
selecting gameplay weather with `RandomRange(19)`. This normally gives 0 through
18. The unclamped random routine can rarely return 19. Activating 21 skips
the announcement.
The skill modifier at `00483ce0` uses a single-precision 0.9 constant. Truncation
after multiplying 90 gives 80 in the original x87 calculation.

The fade functions update a shared color, alpha and signed speed. Positive
durations preserve alpha. Zero or negative durations set the final alpha and
clear the speed. `IsFadingOut` tests for positive speed, so an immediate fade
to black returns zero.

## Drawing

The common [pose](../src/battle/pose.cpp) starts from the frame's committed
corners. The two float references hold converted frame origins across the
matrix operations. Preserving their lifetime also reproduces VC8's x87 loads.
Facing left mirrors the pivot and the Z rotation. World-space objects negate
Y before camera translation, while screen-space objects keep positive Y.
Selection objects only translate the sprite. Shadows receive the stage's
transform after the shadow offset and before the camera.

A character in hit stop shakes horizontally by two units in alternating
directions during a hit action. Trail samples are taken in world space. Hit
stop and the opponent's time stop freeze the trail. After the trail timer
expires, an ordinary frame adds one image and discards up to two.

The stencil counter advances by two. Above 250, `SpriteMask::Begin` clears the
stencil first. It writes the counter plus two through the mask and then requests
a test against the counter plus one. `AnimationObject::Draw` at `00439040`
dispatches between the ordinary and three shader paths. The checked 332 bytes
include the alignment byte and four jump targets at `0043917c`.

[`AnimationObject::ClearMask`](../src/battle/animation.cpp) at `00558dc0`
deletes the owned mask and clears the pointer. The destructor uses the same
operation. The [playback test](../tests/battle/playback_test.cpp) removes the
mask twice, checks that the next render issues no stencil commands, and
installs a mask again from the same animation.

The trail routines at `004630c0` through `0046352f` retain copies of the last
15 transformed sprites by default. A sampling interval of five draws entries
4, 9 and 14, in that order. Each copy is tinted and moved into camera space
without modifying the stored sample. Alpha uses the zero-based sample index
divided by capacity. The compiler-generated `CSpriteEx` copy constructor and
assignment operator at `00456670` and `00456900` are checked through this code.

## Collision geometry

`PlaceBox` and `PlaceDiagonal` use the float overload of `std::ceil` on world
coordinates. Facing left swaps the X endpoints. Diagonals swap the Y endpoints
as well. At `004643c0`, `RotateBox` chooses opposite vertices by quadrant and
truncates each projected component before addition. Combining the floating point
terms before truncation can shift an edge by one pixel.

The snapshot at `00465e10` has room for five hitboxes and five hurtboxes.
A frame change refreshes the counts and edge pointers. Every tick still recomputes
the coordinates. A precomputed diagonal takes precedence over the frame's rotation
flag. Extra boxes can share one set of edge vectors between the two arrays. For a
shared extra box the number published for both sets comes from the hit count,
although the new hurtbox is stored after the frame's own hurtboxes.

The collision snapshot stores the starting hit limit for each object.
`CopyCollision` at `00465020` transfers the collision state and hit stop
from the source to a root and its children. Each destination subtracts
the source's spent hits from its own starting limit.

[Registering a hit or reflecting](../src/battle/contact.cpp) starts at
the root, even when a descendant requested it. The tail calls in
`RegisterCollision` and `Reflect` compile to loops through the parent
pointers at `00464f70` and `00465100`. The update reaches the root and
its direct children. Registration deducts one hit from each object's
snapshot. Reflection reverses each facing independently, installs the
source's controller and opponent, and keeps the original owner.

[The overlay](../src/battle/draw_collision.cpp) at `0046a780` projects this
snapshot into screen space. On rotated boxes the edges are measured from
the first endpoint of the diagonal. The last two lines reconnect those
corners to the opposite endpoint. Contact or an exhausted hit limit hides
red outlines. A fighter identified by `this == owner` also shows a recovery
bar whose signed width is capped at 300 only when facing right.

## Character pattern files

The [PAT loader](../src/battle/pattern.cpp) at `004679e0` appends the
character's images to an existing texture vector. Local texture indices
start at the old vector length. For Utsuho, the `etc` setting `limit=1`
in `configex123.ini` selects the palette with a trailing `b`. The loader
expects complete game resources, valid counts and terminated names.
File access goes through the public reader interface. A failed open
leaves all three destination containers untouched.

A new action installs its first sequence in the map and replaces any
previous entry with that number. Each sequence resides in the caller's
deque. A continuation record (`-2`) links the last sequence to a new
one, which wraps to the first. The initial sequence has no predecessor.
Alias records (`-1`) resolve from last to first after the sequences are
loaded. A missing target is skipped and an existing key keeps its value.

The default constructor at `004673b0` sets the two locks to zero. The
empty pattern is copied into the deque before the loader fills the loop
flag and both links. Its copy constructor transfers those three fields
as object representations so no flag or pointer value is needed early.
The byte layout and the block reads rely on the VC8 32-bit ABI. Frame
copies at `00466a50` and `00466bf0` copy each pointer directly. Copy
empty frames only, before assigning the owning style and box pointers.

Styled frames store their channels in alpha, red, green, blue order.
Before version 5 a single percentage sets both scales. Version 4 added
six coordinates and a six-byte block after the collision boxes. The
byte at `49` is first read with `48` and then overwritten by a separate
read. The hit and guard paths at `0047aa50` and `0047bf90` distinguish
the hit stop, card gain and reaction fields. The attacker supplies stagger
damage at `26`. The defender scales it by `538` before adding it to
`stagger` at `4bc`. The counter decays by one on each active timer tick.
When the total reaches 100 the hit triggers a reaction and clears the counter.
Full armor prevents that increase and half armor halves it unless the attack
ignores armor.

The meaning of frame bit `40` depends on the target. A character with
this bit set can receive a counter hit. On a spawned object the bit
marks it as destructible. Full armor (`80`) and half armor (`100`)
are independent of the attack flag that ignores armor. The counter
damage multiplier at `198` and the forced-counter count at `1a2` are
part of the attack object. The outgoing limit multiplier at `53c` and
weather modifiers at `56c` through `56f` belong to the fighter.

The damage accumulator at `188` and current HP at `184` can diverge.
The multiplier at `55c` scales the contribution to the accumulator
before truncation. The HP subtraction uses the original damage. The three
preceding floats at `550` through `558` govern life drain, card drain and
damage reflection. The byte at `574` also carries KO states 2 and 3.
Contact checks take a copy at `575` before processing any hits.

[Common pattern lifetime](../src/battle/common_patterns.cpp) begins at
`004689e0` with the same loader. The release path at `00468a00` returns
the textures before clearing sequence storage and the action map.

## Character resources

[Construction](../src/battle/character_resources.cpp) at `0046c330` copies the
shared pattern map and texture vector, initializes 256 sound handles and
copies the selected deck. The owning and controlling characters initially
point to the fighter itself. A controller forces manual mode. Otherwise the
mode comes from `PlayerInfo`. Concrete fighters populate the object manager
pointer at `6f8` before use.

The destructor at `0046c570` releases only the texture entries appended after
the common prefix. Keep the shared texture vector at its original length until
the fighters are gone. Auxiliary textures, the portrait and the sound array
belong to the fighter. Pattern map entries point to externally owned patterns
or to elements of the fighter's own deque at `6fc`. The deque releases each
frame vector through `CharacterPatternData` at `00467420`.

[Character setup](../src/battle/character_setup.cpp) replaces loaded sound
handles before requesting 256 numbered paths. The playback wrapper accepts
IDs 0 through 255. When both character background timers are zero, selecting a
spell background installs the same texture in both stage slots. While either
timer is active, selection changes only the caller's slot. Offset `740` holds
the timer and `742` selects a texture from the auxiliary deque. Replacing
a previously assigned opponent updates existing objects first.

[Round setup](../src/battle/round_reset.cpp) at `0046b9a0` clears held and released
inputs, seeds the history and resets positions to 480 and 800. It restores
the ordinary HP and spirit gauges, locks all skills and requests the idle
action. The object manager and any attached controller must be ready before this call.
The knockout state at `574` and round readiness at `577` both start clear.
The common wake-up path clears the former and sets the latter when the
fighter can resume the round.

Mode 2 selects the story opponent. `0046c0b0` selects `storySpell.csv` for
that mode. The deck is drawn in its original order, with one card per phase.
At least one valid definition is required. The first definition's cost field
becomes the starting and maximum HP. The previous HP stays at 10,000.
Only phase IDs below 200 use the duration at definition offset `3c`.
The opponent then requests action 700. Other modes reset a competitive
deck and leave the hand empty.

[Story card handling](../src/battle/story_card_actions.cpp) starts the banner, records
an attempt and starts a cut-in for nonzero display durations. The active story
clock lives at `6ec`, with -1 for an untimed or inactive phase. On a transition,
the capture flag at `6f5` and an ID below 200 are both required to report a
capture. The next phase uses the next definition's HP and optional duration.
Both round setup and phase transitions read the front card through
[`CurrentPhase`](../src/battle/story_phase.h). Explicit inlining preserves
the checked deck access and the separate definition lookup at each use.

The `7d0`-byte character layout expands to `890` in `CharacterEx`. The last
two short coordinates at `88c` and `88e` feed the established sprite center.
The shared round reset at `0048b000` clears these fields and four initial
skill slots after the base reset. Offset-qualified fields in the header mark
state whose storage and reset width are known but whose gameplay role remains
unconfirmed.

## CPU opponents

The [ordinary CPU](../src/fighters/cpu.cpp) at `006bacc0` is shared by
Sakuya, Patchouli, Youmu, Remilia, Yuyuko, Yukari, Suika, Udonge, Komachi,
Iku and Tenshi. `Character::UpdateInput` calls this virtual method before
applying its difficulty filter. Each actor has a separate method and
vtable entry. Their code folds to the same address. Aya's version at
`00677a70` makes two extra [skill checks](../src/fighters/cpu_attack.h)
beyond 320 units. The target's height selects the skill and the roll
threshold.

The six shorts starting at `+0x818` store an attack roll, a movement choice,
a countdown, the last movement draw, an attack choice and a spirit check.
Each frame clears the buttons and command masks, decrements the countdown
and computes absolute distances by first truncating the coordinate
differences to integers. A hit reaction clears the first five counters and
can start recovery before the check for a defeated opponent.

The [movement decisions](../src/fighters/cpu_movement.h) use separate
ranges depending on which fighters are airborne. A zero movement slot
selects a plan, and the next call starts holding that direction. A dash or
flight ends early when its action no longer applies. Jump completion
always consumes a roll against 100 before drawing a new delay. This
seemingly redundant roll affects all later decisions.

The cancel windows include both endpoints, so a failed spirit check can
pass the same roll to the next candidate. Some spell card cases fall
through to a less restrictive rule. In `SelectAttack`, the return after
the first grounded B input keeps VC8's shared button writes in their
original positions. Changing that return into an `else` changes which
copies of those writes the compiler keeps.

The [CPU checks](../tests/fighters/cpu_checks.h) exercise attack cancels,
card selection, interrupted movement and recovery with fixed seeds.
They also check both of Aya's skills and the next random value after a jump.

[Reimu](../src/fighters/cpu_reimu.cpp) at `004a7e20` has a separate
cancel table. For action 302, a confirmed hit near a wall can select
skill 512 before the usual follow-up. The facing-dependent thresholds
are strict. The rows for cards 204 and 209 share a target in the
executable, and the failure path for 206 continues through 209.
Listing each card separately retains the 15-entry jump table.

[Marisa's plan](../src/fighters/cpu_marisa.cpp) at `006f5a10` is shared
with Chirno, Meirin, Sanae, Suwako and Utsuho. These six use different
spacing and accept movement IDs 101 and 102 in addition to 100.
During a forward dash they can use B or C at a distance below 320,
whereas A needs a distance below 220. The three overlapping distance
checks that start a running attack all request ID 100. Each includes
its own random draw. The two dispatchers share the movement routines
but keep their separate 101- and 103-entry tables.

[Alice](../src/fighters/cpu_alice.cpp) at `0051e730` completes the
21 CPU input handlers. She uses a 200-way follow-up roll on actions
301 and 304. Several other actions wait for a chosen number of hits.
The card tests depend on the action and type of contact. For instance,
302 rejects card 200 on a clean hit and 305 requires a clean hit for
card 202. Keeping separate cases for 202 and 205 preserves the tail
shared with the distance tests in the later card tables.

The shared [movement planner](../src/fighters/cpu_movement.h) uses
three sets of distance bands. Alice's ground plan has its own jump
and dash ranges. At a horizontal distance of 540 under an airborne
opponent, a roll of 71 selects a forward dash lasting 20 to 49 frames.
Airborne movement still uses the same decision tree as the other
fighters with wider distance bands for Alice.

## Story opponent decisions

`Character::UpdateInput` selects `StoryInput` for control mode 2. The
[story routines](../src/fighters/story_ai.cpp) clear stick and button
inputs and inspect the first phase card when one is present. IDs
248 through 255 restore ordinary idle from action 700 before delegating
to the normal CPU routine. Other IDs address fighter-specific patterns
in groups of four. A decision step at `81e` survives a move and is
cleared by a hit reaction.

For example, Youmu's first four cards start action 770, jump with
action 701, then switch to 710 on returning to idle. The jump uses
`story_jump_speed` and `story_jump_gravity` only on entering sequence
1. If the opponent has already lost all HP, step 2 resets to step 1
without starting the attack. Remilia's second group cycles between
actions 720 and 721.

Namazu uses the truncated horizontal distance for cards 8 to 11. At 400
units the story routine draws a random number to select 730 or 731. At
401 it starts 730 directly without consuming that number.

Namazu's ordinary CPU routine preserves the stick and clears all six
buttons. During a hit reaction, a remainder from 0 through 10 out of
100 also triggers the first button and selects a new horizontal input.
A final random draw in the nominal range 0 through 999 occurs every tick.

The [shared decisions](../src/fighters/story_input.h) retain separate
checks for the opening animation and the later attacks. Reimu and Utsuho
both bias their jumps toward the center. Their random horizontal ranges
differ, which can change the selected action at the same position.

The [movement routines](../src/fighters/story_movement.cpp) also distinguish
the endpoints of random ranges. With Sanae, a roll of exactly 50 selects
step 2 for cards 0 through 3 and step 1 for cards 4 through 7. While
waiting at step 2 in the first group, the timer gets an initial draw
even when the fighter cannot act. On a legal attack a second draw sets
the difficulty-specific delay.

Sakuya and Komachi both [walk between attacks](../src/fighters/story_actions.cpp).
When facing right at x below 180 or facing left above 1100, each fighter
steps forward. The boundary values themselves use the random choice.
A roll of 50 selects a backward walk. Sakuya's walking speed has magnitude
6. Komachi uses 5 at the edge and 4 in the interior. The
[decision tests](../tests/fighters/story_input_checks.h) cover the boundary
coordinates and the distinction between 50 and 51.

[Marisa](../src/fighters/story_flight.cpp) alternates attacks with
jumps toward center. For cards 4 to 7, a distance of exactly 300 still
allows a roll for action 721. Farther away she skips that roll and
goes straight to the choice between 720 and 721. Preserving this order
also preserves the random stream for subsequent actions.

[Yuyuko and Udonge](../src/fighters/story_patterns.cpp) create objects
during the decision itself. Once Yuyuko's timer reaches zero she sends
twelve objects at 30-degree intervals, with one shared origin and one
shared random parameter. Every 30 frames she repeats or resets the
timer to 180. The four difficulties allow 1, 3, 4 and 6 rings.

The original switch assigns a limit only for difficulties 0 through 3.
The story and configuration menus enforce that range. A replay must
also supply a valid difficulty. The debug assertion records this
precondition, and the tests cover all four settings. Practice input
uses a separate control mode.

Udonge's cards 4 to 7 count frames once the opening action has ended.
Every third tick she creates one object on a circle around a point
100 units above her opponent, drawing the angle and radius separately.
The walk that follows has different speeds along the two edges.

[Suwako and Patchouli](../src/fighters/story_final_phase.cpp) both
create object 941 below the opponent when their HP reaches 75% or
less. Suwako additionally requires a live owner and a positive counter
at offset `888`. Difficulty selects a delay of 600, 360, 270 or 180
frames. At half HP they multiply that count by 0.66, and at quarter
HP by 0.33 instead. Both factors are single-precision constants and
the conversion to a signed frame count truncates the result.

For cards 12 to 15 Patchouli alternates values 1 and 2. She exposes
each value in `action_data[0]` for 60 ticks, then clears that slot
but keeps the previous value in `action_data[1]`. The full period
ranges from 420 frames on Easy to 300 on Lunatic.

Alice shares Patchouli's alternating cycle on cards 12 through 15.
She opens it with 771. For cards 4 to 7, a separate count at offset
`89a` controls whether she uses action 720 or schedules a jump. At
equality she schedules the jump. As with Yuyuko, the limit is only
defined on the four story difficulties.

[Meirin](../src/fighters/story_meirin.cpp) truncates horizontal
distance before testing the 300 and 600 unit thresholds. A previously
chosen attack loses ten points on its next roll. Each option draws a
fresh random number. The final long-range option starts in the same
tick, while the other choices record the next step for a later tick.

[Iku](../src/fighters/story_iku.cpp) rolls for a jump before applying
the difficulty override. Her tracking jump subtracts 3 from an
unsigned roll. Values below 3 therefore reach the positive speed cap.
The final pattern uses a counter for periodic rings and a separate
four-frame cadence for the offset objects. On Lunatic a second ring
fills the angular gaps in the first.

[Tenshi](../src/fighters/story_tenshi.cpp) drops object 920 every
120, 80, 60 or 50 ticks depending on difficulty. Action 750 checks
three HP thresholds in order. A single tick can start several phases
and spawn one object 940 for each. At exactly 2500 HP the final phase
starts, but the timer still selects the same pattern as at 2501 HP.
Only below 2500 HP does the short final cycle take over.

[Suika](../src/fighters/story_suika.cpp) turns before picking the
direction of each jump and returns to step 2 after sequences 7 and 9.
When choosing between these sequences, she takes the absolute value
of the comparison result. The horizontal test is therefore asymmetric.
An opponent 500 units to the right passes the distance test, but one
351 units to the left does not. The x86 fixture exercises both cases.

[Aya](../src/fighters/story_aya.cpp) jumps backward for cards 0 to 3. The
next group may start action 721 and force a jump on the next decision.
The horizontal component then carries her to the opponent's current x
coordinate in 80 frames. For cards 16 to 19 she requests skill 750
until the corresponding action starts.

[Yukari](../src/fighters/story_yukari.cpp) alternates walking and jumping
while the next pattern counts down. If her jump starts at the center
of the screen, the edge-directed branch faces right. Action 750 creates
a ring every 300 ticks in sequence 2. The four story difficulties
produce 6, 6, 8 or 10 entries, then a closing object at the same angle
as the last entry. Ring size and scatter spacing assume the story
difficulty lies between 0 and 3.

[Chirno](../src/fighters/story_chirno.cpp) opens cards 0 to 3 with
action 770 and a 600-frame timer, then alternates backward jump 715
(updating only the horizontal jump speed), attack 710, a center-facing
jump 702 (facing right at `x <= 640`, left at `x > 640`), and step-4
attack 711. Hit recovery randomizes steps 1 to 3 and resets the timer
to 600. Cards 4 to 7 open with 770, start action 725 with a 60-frame
timer, and transition to 721 once the timer expires; hit recovery
resets to step 1 with a 180-frame timer. Cards 8 to 11 omit `flag_868`
checks, open with 770, jump back with 703 (`y = 12`, `gravity = 0.5`),
choose 730 or 732 with equal probability on steps 2 and 4, and use a
narrower horizontal roll (`RandomRange(5) + 5.0f`) on the center-facing
702 jump.

The story routines for Yukari, Iku, Yuyuko, Patchouli and Tenshi
require the caller to supply a difficulty in `0..3`. The scenario
selector has four choices and the story records likewise enumerate
these four difficulties. The original code has no default assignment
for some pattern settings. Debug assertions check this precondition,
and the x86 tests cover all four values. The [replay setup](../src/replay/setup.cpp)
copies its difficulty directly. External recordings must be validated
before handing their setup to the story battle manager. The matched
routines themselves do not validate a recording.

## Practice controls

[Practice settings](../src/battle/practice.h) contain a recorded input
deque at `18`. The playback cursor wraps at the element count read from
`28`. The practice menu indexes the following eight options by row,
starting with weather at `2c`. The character input and guard routines
address stance, position, guard style and air recovery by name.

[Reset](../src/battle/practice_reset.cpp) at `0042a2d0` turns recording
off and rewinds the cursor. The saved inputs remain in the deque. It
selects full spirit, neutral stance, no guard and no air recovery, and
keeps the current position. Two byte flags at `48` and `4a` are cleared
individually. The adjacent bytes retain their values.

## Character tick

Basic attacks call [CheckAttackTransition](../src/battle/movement.cpp) after
checking the ledge. Both argument values return false in 1.10a. The call is
still present in the fighter updates. Its original purpose is unknown.

In skill-chain weather (ID 3), a column used during actions 500
through 599 stays marked until the chain ends. Leaving that action
range resets all five columns. Other weather or active weather
immunity keeps all columns marked and resets the chain count.
Weather 10 also scales horizontal movement by 1.4.

| Region | Behavior |
| --- | --- |
| `004393b0`, `004393f0`, `004397f0`, `00439850` | Walls, steps and floor contact |
| `00463530–004639fe` | Movement, stopping, ground actions, air recovery and health reset |
| `00463a00–00463d75` | Broken spirit orbs, regeneration and action dispatch |
| `00463d90–004640a5`, `00464a80`, `00464ab0` | Live and snapshot damage, including chip damage |
| `00468b00`, `00468b50` | Card meter and effective skill levels |
| `00469e80–00469f6b` | Facing and action range tests |
| `00469f70–0046a1f1` | Guard height, air guard and CPU guard selection |
| `0046a200–0046a505` | Air hit state, per-frame resets, timers and card draw requests |
| `0046c8e0–0046caf8` | Controller sampling and clearing the input buffer |
| `0046cb00`, `0046cc90`, `0046d5d0`, `0046d950` | Practice input, command scan and input history |
| `0046eb80–0046ee1f` | Spell portrait loading, entry, fade, drawing and release |
| `00483f40–00486f9a` | Shared action update, including the two action tables and item dispatch |
| `00487020` | Movement and skill command masks |
| `00487740–004878f2` | Horizontal speed, aiming, card reward, card switch and skill checks |
| `00487900–00487c16` | Jump and guard escapes, spell and skill starts |
| `00487c20`, `00487ca0`, `00487ea0` | Facing, falling and landing |
| `00487ef0–0048960b` | Per-frame status, story recovery, weather and item effects |
| `0048b210–0048c647` | Shared action setup, including both action tables and the item table |

[Common action setup](../src/battle/common_init.cpp) runs on entry to a
shared action. Jump setup can dispatch a high jump from the movement command
or from a held button and direction. When `preserve_speed` at `+49a` is set, a jump
keeps its current speed and clears vertical gravity. The same flag also
controls stopping on entry to an idle or crouch action.

Hit reactions initialize knockback, rotation and contact effects. Actions
71, 73 and 88 share one spin setup after choosing their launch gravity.
The forward jump in case 71 preserves the placement of that shared tail
in the original switch. Guard actions 150–157 clear the previous push
flag. The second series at 159–166 preserves it. Item activation in action
691 dispatches on the saved card ID. The speed bonus stops increasing at
four, while each activation still creates the visual object.

[Common action updates](../src/battle/common_update.cpp) run after entry.
The input to the switch can change during a virtual action callback.
Directional recovery enters action 199 first, followed by 197 or 198.
A transition inside `Advance` clears the sequence time, frame time and
frame index together. Several actions check all three before spawning
an effect or assigning their launch velocity. Card 2 in action 691 instead
waits for the animation to finish. Action 698 spends 500 points from the
opponent's card gauge once per activation, except against a story opponent.

The shared hit reactions truncate each velocity to a short before scaling
it by 100. A landing in action 71 samples the ground. Action 72 uses zero
for an ordinary landing. A weather bounce in either action shortens the
weather timer, preserves the impact and enters 89 at the ground height.
The two impact values become the launch velocity at a quarter of their
original magnitude, with the vertical direction reversed.

[UpdateState](../src/battle/character_state.cpp) applies status timers and
story recovery before the limit effect and particles. Story recovery below
y = −600 can restart the falling action and skip the rest of the tick.
Ordinary ticks reset the modifiers, apply the current weather and then
apply items. Actions 600–689 set the card gain lock to 120. The current
tick counts toward that duration.

Weather 12 changes the opponent's horizontal recoil. A cross-up subtracts
from the existing recoil. Otherwise the new value replaces it. Weather 14
shares a healing bonus between players and restores health every ten ticks.
When healing starts, multiplying a 300-tick timer by `0.9f` produces a
value just below 270 in the x87 register, which truncates to 269. Weather
17 uses height above y = 100 to scale attack, card gain and damage. This
damage leaves a living player with at least one HP.

The item timers at `+84c`, `+84e` and `+852` correspond to grayscale,
yellow tint and cycling colors. The last continues to grant immunity
during the activation animation, while its countdown pauses.

Damage uses the original owner for skill levels and the current controller for
combo scaling. Reflected attacks can have different owners and controllers.
The live calculation applies the low-health factor last. The collision path
applies it before the skill level and reads the saved HP and attack frame.
Both paths apply each of the five combo flags independently.

The character borrows a `BattleController` from a player profile. Its input copy
keeps two axes and six button counters. The last two can combine adjacent buttons
pressed within one tick. Outside that window a prior pair can remain active. A
dedicated binding can extend the duration. Released buttons report their previous
hold duration for one update.

The command buffer records 90 samples. It starts with the current directions and
four held buttons. Each subsequent tick records all six button *presses*. The
oldest sample is dropped. A separate ten-frame buffer preserves a new press and
its direction through certain actions, counting the triggering frame as one.

The [command scanner](../src/battle/commands.cpp) walks the selected window in
chronological order. A button on the wrong direction restarts a partial match.
The final direction and button may share a tick. Digits use numeric keypad
notation relative to the current facing, while `L` and `R` are absolute. `N` is
neutral, `0` accepts any downward direction and `X` selects the first pressed
button in A/B/C/D order. The two direction tables share one 85-byte literal
section at `00883b0c`. The right-facing table starts at `00883b38` inside it.
The fourteen command strings are also checked against the executable.

A ground or air guard escape requires the double-D command and the matching
guard action. The capacity check uses maximum spirit. Ordinarily an escape
breaks one orb after changing the action. Weather zero bypasses both the
capacity check and the cost. A spell or skill started during an action lock
of at least ten sets the corresponding combo flag.

[Movement cancels](../src/battle/movement_cancel.cpp) compare the current
pattern's move lock at `12` with the destination pattern's action lock at
`10`. The names describe the comparison in the input handlers. At
`004ae670` the frame bits `20` and `200000` control cancellation and
jump cancellation. The second bit can override the lock for a back dash.
Forward dashes still require the lock comparison.

Double taps are absolute, then interpreted relative to the fighter. A wall
back dash may start sequence four. Repeating the same air dash requires
the specified minimum sequence. Air dashes and flight share an allowance
and require nonpositive vertical speed or more than 100 units of height.
The explicit comparison order also preserves x87 behavior for unordered
inputs. Flight uses the second floating-point action parameter to pass a
direction in degrees relative to the fighter.

The stage exposes 1280 height samples. Writes truncate endpoints and clip the
inclusive span. Reads round to the nearest column and extend the boundary heights.
A bounded character keeps a 40-pixel wall margin. A step exactly five pixels
above its current position is permitted. The contact test also runs while the
airborne override suppresses grounding. A drop of five units or less
snaps to the new ground height. Larger drops start distinct falling actions
for hit, story and ordinary states. The final two down actions always snap.

Spirit capacity and charge have separate clocks. Rebuilding an orb consumes 4800
units of progress and can finish while ordinary recharge is delayed. The HUD
receives a break event after capacity falls and a restore event before it rises.
These orderings give the same zero-based orb index on both paths.

## Story events

[CharacterEx::HandleEvent](../src/battle/common_events.cpp) handles the common
script cues before dispatching other IDs to the current fighter. Event 200
waits for action 99, sequence 2. Event 202 accepts either idle action (0 or
700). The reset cues 203 and 206 restore both movement bounds and clear all
six counters after starting those actions. Cues 180–182 always reset the
background offset. Only stage 6 triggers a stage change and a track request.
The [event tests](../tests/battle/event_checks.h) repeat these requests after
the change to verify the stage guard.

The [fighter callbacks](../src/fighters/story_events.cpp) receive numbered
events. A return value of `true` keeps the cue active. An immediate action
returns `false`, and waiting cues test the animation again on each call.
For example, Aya's event 53 releases the wait at sequence 2 or later of
action 791. Suika's event 51 requires exactly sequence 3 of action 797.
Passing an unknown event keeps the wait active.

The [shared camera cues](../src/fighters/story_cues.h) encode two common
openings. One centers the camera immediately. The other starts at height
640, decreases the requested height by five after each sample, and holds
for 60 ticks counting the tick that first reaches zero. Tenshi also uses
a shorter descent from height 180 and snaps the camera at every step.

The input to each callback is an event ID, distinct from the action and
sequence numbers requested inside its cases. The case lists preserve the
differences between fighters, including the order in which they reposition
and start their actions. Reimu's event 400 shakes the camera on each call
and spawns object 951 once per round. Yuyuko and Namazu share a floating
entrance, but only Namazu handles the additional drop at event 400.

[Longer story sequences](../src/fighters/story_sequences.cpp) distinguish two
ways to request a sequence. A two-argument `SetAction` initializes the
desired sequence immediately. `BeginSequence` initializes the default
sequence first, then changes it with a second virtual call. Meirin
uses both orders. Chirno's camera starts at a speed of four units per
tick and subtracts 0.05 after each step. Sanae's event 330 creates
two copies of object 981 at different heights and uses three separate
short fields for launch, camera shake and completion.

The [story fixture](../tests/fighters/story_event_test.cpp) drives production
callbacks on real fighter instances. It records animation requests in place
of the individual action scripts. It also checks camera timing, the visible
weather and HUD effect, and object initialization against a synthetic pattern.

## Shared fighter objects

The [object base](../src/fighters/character_object.h) keeps the spawning fighter at
`364` and the source object at `368`. Several actions follow the source while the
current controller can change. At `0048d000`,
[common action setup](../src/fighters/common_object.cpp) clears five short slots
at `36c` and five floats at `378`. Their meaning changes by action. For example,
action 1016 uses the first float as a rotation increment for sequence 2. Action
1203 uses it as the increment of a scaling effect in sequence 6. The two final
counters in the `398`-byte base count grazes and cancels. A positive limit ends
the corresponding check on reaching the threshold, leaving the collision set.
Zero allows the object to consume successive collisions.

`0048c750` wraps the supplied angle by 360 before entering the same
[hue calculation](../src/battle/hue.h) as the fighter status update. The two
particle helpers at `0048c980` and `0048cb50` use a separate clock and sequence
for the emitter and the particles. An emitter with duration three spawns on
ticks zero and two, then expires on tick three.

[The update at `0048db20`](../src/fighters/common_object_update.cpp) dispatches
by action and sequence, including the compiler's jump tables. Each action
decides whether to advance its animation. For example, the overlay in actions
1250 and 1251 uses the three parameters as fade-in step, hold time and fade-out
step. It starts the hold countdown on the tick when opacity saturates.
VC8 inlines each action helper into the single dispatch. Passing the animated
component and increment by reference preserves the observed x87 operand order.

[Common object tests](../tests/fighters/common_object_test.cpp) link the
reconstructed movement, collision and animation methods. Synthetic actors
record spawn requests, copying the parameter values while the caller's array
is alive. Run them alongside the fighter pool and round tests using
`python tools/test_cpp.py --module fighters`.

## Decks, hands and the HUD

The selected deck in [PlayerInfo](../src/battle/player_info.h) starts at offset
`08`. The profile editor and the battle use the same signed 16-bit card IDs.
Drawing from an empty pile returns -1. The initial deck and draw pile
belong to [BattleDeck](../src/battle/cards.h) at character offset `57c`.

- `00435a50` builds a 32-byte skill table. For skill cards the cost column
  supplies the slot. Later cards replace earlier cards in the same slot.
- `00435d80` restores the initial order. With validation enabled a deck needs
  exactly twenty cards with at most four copies of any id. An invalid deck
  clears the pile. A nonempty pile is shuffled at `00435c70` by moving a
  random card to the front one hundred times.
- `00436620` looks up a character card first, then a system card. `00469990`
  consumes the id and resets the gauge before checking the definition. When a
  definition exists, the card joins the hand. Skill cards always cost one.
- `00468d10` removes the leading hand card. An empty hand leaves the cached
  count untouched. After a removal the count follows the deque size. If the
  new front card has type byte `ff`, its story HP replaces the HP limit.
  Current HP stays unchanged.
- `00468e80` checks a nonnegative index and the discounted cost. Weather 11
  allows a nonempty hand to pay even when it holds fewer cards than the cost.
- `004691f0` ignores story opponents. When the gauge cannot cover the amount,
  it removes the top card if available and credits 500 points before the charge.
  Losing a card in weather 7 reduces the remaining weather time by one quarter.
- `00469b60` moves a copy of the first card to the back after removing
  the original. The hand, including each card's sprite, owns its values.
- `00469c70` charges from the chosen hand index to the right, stopping at the
  end. Only the first id enters the used-card history. A cost override and
  the weather discount apply before the one-card minimum.
- The same call computes the banner address as `HUD + 1d4 + player * 154`.
  The HUD effect manager starts at offset `04`. The banner runs for 80
  ticks plus the requested hold, then fades by five alpha units per tick.
  The name rectangle uses eight pixels per encoded byte up to 272 pixels.
  The right-hand anchor still uses the entire byte count.

The system definitions at `008971b4` and the texture deque at `00897008`
are separate globals. The shared `CardReader` also handles per-character
tables. `LoadSystemCards` loads the banner texture and configures the
outlined gradient font before reading the common spellcard CSV. Release
the set before loading another one.

The [table readers](../src/battle/card_reader.cpp) at `00437460` and
`00437d50` share the same fifteen CSV columns. At offset `1e` the cost
also represents a story card's HP. At `3c` a general parameter also
represents a story time limit. The two aliases preserve the original
memberwise copy at `004367d0`. The optional name position at `5c` only
has a value in records loaded with textures.

Both readers require rows with distinct, increasing IDs. They assign
each name texture by walking back from the largest ID in the map. A page
holds sixteen names at 16-pixel intervals. Filtering a deck collapses
duplicate IDs and retains CSV order. A final filtered-out row can trigger
an empty page after an exactly full one. When the caller omits texture
storage both readers retain every definition regardless of deck selection.
The shared reader is force-inlined because each entry point contains its
own specialized loop.

HUD effects use the common transform followed by a vertical displacement
based on the HUD's slide timer at `494`. In the weather action range,
the final decimal digit selects a layer. The action switch at `006dcb70`
includes the jump targets and the 314-byte index table through `006dcde1`.

The [HUD tick](../src/battle/hud_update.cpp) at `006d8030` contains three
dispatch tables. The round introduction creates effect 20 on its first
tick. At tick 90 the two initial entries expire and effects 15 and 21
start. Effect 15 signals the start of play thirty ticks later. Track
labels slide in over thirty ticks and begin fading after tick 150.

The [weather slots](../src/battle/weather_actions.h) repeat in groups of
ten IDs. Slots 3 and 4 follow the visible weather and forecast. Their
ordinary marks fade permanently after a change. The marks for weather
20 can recover during a fade. Both groups 200 and 270 track weather 16.
Groups 100, 210 and 300 gate their titles on visible weather and game
mode. Their base images can still change when the title is suppressed.

### Learning and using cards

[Skill acquisition](../src/battle/skill_cards.cpp) has two layouts. The
four-column switch at `00489660` covers IDs 100 through 115 and the
five-column switch at `00489ac0` covers 100 through 114. A column groups
the variants of one command. Learning a card locks the other entries
in its column. A level of -1 or 0 becomes 1 and an acquired variant
stops at level 4. Both methods require the first card in the hand to
belong to the selected layout. The compiled comparisons also cover the
16- and 15-entry jump tables.

[System card dispatch](../src/battle/system_card_use.cpp) requires a nonempty
hand and the relevant action patterns. Movement input can start action 690
for a skill card without paying immediately. The remaining cards have
different lock thresholds and payment order. Card 12 is unusual. While
guarding, it spends 200 spirit, applies a push and leaves the hand intact.
Each copy cuts the delay by 20 ticks to a minimum of 80. The one-use flag
resets on guard entry in the action handler at `0048b210`.

[Spirit cost](../src/battle/action_cost.cpp) on actions 500 through 599
falls with the consecutive skill count. The name for the counter at
`4c8` follows the increments at `004ae670` and resets at `00487ef0`.
Charging never shortens an existing recharge delay. After a card payment
weather states 2 and 11 set the weather timer to one, and state 1 retains
three quarters of the timer, truncating toward zero.

### HUD lifetime and layers

The [base HUD](../src/battle/info_manager.h) installs itself at `008985e8`.
It shares the empty `Environment` base with the battle managers. The allocation
sites at `004396c9` and `00438832` reserve `688` bytes for the standard HUD
and `610` for the story HUD. Both store the upper and lower designs at
`98` and `cc`, a shared combo layout at `100` and two combo displays at
`16c`. The first gauge starts at `498`. The second side starts at `590`
and uses a smaller, timer-based gauge in story mode.

The [constructors](../src/battle/hud_lifetime.cpp) load the designs.
`Initialize` borrows the two players, including their decks, portraits and
live values. Replacing a story opponent rebinds the right side. Keep the
players alive while referenced and retire active card effects before releasing
the HUD. The gauges borrow these effect pointers from the pool. A gauge
relinquishes one by decrementing its lifetime. Only the pool update removes it.

- [Player gauges](../src/battle/player_gauge.cpp) advance healing and delayed
  damage by the integer quotient of maximum health and 120 per tick. The
  rebuilding indicator uses the first missing spirit orb. Both gauges and the
  hand draw use five slots. The weather discount can make the lead card
  affordable and activate one effect per paid slot.
- The [story gauge](../src/battle/story_gauge.cpp) displays seconds at 60
  ticks per second. It starts fading in after the first 60 ticks. A negative
  timer fades it out in steps of 15 alpha units. With the same opponent,
  `CInfoManagerStory::BindOpponent` at `00481400` refreshes both HP ranges
  and the clock bindings without restarting the fade or clearing the clock.
- [Combo labels](../src/battle/combo.cpp) are triggered by hit count changes.
  A count of at least two restarts the 180-tick display. Increases in the flag
  byte use the set bits of the arithmetic difference. The drawing pass caps
  hits at 99 and fades during the last 30 ticks. `Initialize` only binds and
  starts the display. `Reset` clears its previous hits and labels.
- The [standard render pass](../src/battle/hud_render.cpp) draws the upper
  design through element 26, draws the name sprites, then resumes the upper
  design after layer 1. Story mode draws that design in one pass. Both modes
  use layers 2, 1 and 0 in descending order.

## Behavioral checks and scope

- [PAT checks](../tests/battle/pattern_test.cpp) write synthetic version
  3, 4 and 5 files, then load them with the loose-file reader. They cover
  the missing file path, nested aliases, action replacement, sequence
  links, texture offsets, palette choice, scaling and box ownership.
- [Card reader tests](../tests/battle/card_reader_test.cpp) pass seventeen
  synthetic rows through the CSV parser and reader, including metadata-only,
  filtered deck and page-boundary cases.
- [Action checks](../tests/battle/action_checks.h) use synthetic
  single-frame sequences to exercise slide thresholds, wall bounces,
  directional wake-up, item activation timing, gauge loss and story entry.
- [State checks](../tests/battle/state_checks.h) exercise status timers,
  weather changes, item effects, particles and both story recovery paths.
  The character suite defines `TH123_TEST_CHARACTER_STATE` to use the
  real update in place of the passive method shared by other fixtures.
- [Effect checks](../tests/battle/system_checks.h) exercise texture lifetime,
  all three fades, generation changes on reuse, action setup and the round
  intro sequence including its signal, the weather HUD and track labels.
  The same checks exercise hit spawning order, clock changes
  from weather particles and owner detachment during the limit animation.
- [Playback tests](../tests/battle/playback_test.cpp) cover clock boundaries, action
  callbacks, texture installation, styles, stencil reuse, layer selection,
  mirrored poses, shadows, camera tracking, shake and zoom. The selection
  manager test covers automatic expiry, generation wrap, stale handles,
  detachment, and the difference between clearing objects and textures.
- [Collision tests](../tests/battle/collision_test.cpp) cover geometry, frame changes,
  facing changes, rotation, edge sharing, ground height clipping and unlinking
  an attack object when either a parent or a child disappears first.
- [Trail tests](../tests/battle/trail_test.cpp) exercise capacity, disabled sampling,
  draw order and alpha.
- [Character tests](../tests/battle/character_test.cpp) use the reconstructed replay
  input manager and check paired buttons, movement, recovery, status durations,
  spirit orbs, card requests and the portrait's full lifetime. Synthetic replay
  frames cover command windows, facing changes, combined buttons, practice
  settings and buffered inputs. Other checks cover guard probability boundaries,
  low-health scaling, combo flags and damage truncation. The deck tests verify
  a complete seeded permutation, a four-copy boundary, the hand limit,
  simultaneous payment and banner display, and the full banner fade.
  Additional checks cover guard escape costs, skill cancellation, landing,
  hit-stop trail behavior, system card lifetime, HUD effects, stage and
  weather changes, sky layers and fades.
- [HUD checks](../tests/battle/hud_checks.h) populate the design index with
  synthetic elements. The real design lookup, value adapters and effect pool
  exercise both gauges, card costs, label timing, render order, weather clocks,
  track labels and replacement of a story opponent.
- [Common action checks](../tests/battle/common_checks.h) cover held and
  latched high jumps, preserved velocity, launch direction, guard push
  state, contact particles and stack limits. The speed item calls the real
  fighter spawn wrapper with a recording object manager.
- [Phase checks](../tests/battle/phase_checks.h) verify shared hit limits,
  sound slot boundaries, spell backgrounds, story progression, card costs
  and a complete forecast cycle. These tests record the calls to the progress
  and sound managers. They also remove cards through `00468d10` and check
  the HP limit for a new story phase, an ordinary spell and an empty hand.

The tests link the same objects used by the comparator and the reconstructed core
math and random routines. [Test doubles](../tests/battle/test_support.h) record
graphics calls, supply missing dependencies and avoid loading game assets.
The card catalogue wrappers select the CSV paths. In the character test two
stand-ins provide small card tables in place of the game asset readers.
[Movement and card checks](../tests/battle/move_checks.h) cover both
skill layouts, guard-card timing, lock overrides, all eight flight
directions and the shared air-move limit. The character test exercises
hand rotation including the original sprite copy operations.
A concrete fighter used only in tests
records requested action IDs. The protected default constructors support
these synthetic fighters. A second fixture exercises the real `PlayerInfo`
constructor and checks resource ownership, both levels of round reset,
manual controller clearing and timed and untimed story phases. A separate [action test](../tests/fighters/action_test.cpp) calls the
[character-specific initializers](actions.md) through the real animation dispatcher.

The supplied character-frame constructor at `00466e20` writes its vtable pointer
at `00466e63`, then clears all `a8` bytes at `00466e91`, including that pointer
and three vector objects. The port leaves both frame constructors declared
and supplies ordinary C++ initializers in tests. It does not reproduce the
destructive memory clear. Resource provider selection, opponent AI
and character-specific rendering remain outside the checked methods
described here.
