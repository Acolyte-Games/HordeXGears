# Player movement tuning

Where every player movement, camera, input and animation value lives, and what it does.
Test map: `Content/Developers/Nick/Lvl_NickMovementTest` (Play to try changes).

**How to tune**
- **Data assets** (`Content/Mechanics/Data/`): open, change, save. Values are read every frame, so most changes show up even while playing.
- **Anim Blueprint** (`Content/Mechanics/Animation/ABP_CoralisPlayer`): open, **Class Defaults** button in the toolbar, change, **Compile**, save.
- **Input keys** (`Content/Mechanics/Input/IMC_Coralis_KBM`, `IMC_Coralis_Gamepad`): open the mapping context, change the key next to an action, save.

---

## Tune list (things to revisit)

Keep this list up to date: add a line whenever something feels off, and note what was tried.

| What | Where | Setting(s) | Now | Notes |
|---|---|---|---|---|
| Mouse sensitivity | DA_PlayerInput | Mouse Degrees Per Unit | 1.5 | Was 2.5. Gamepad: Gamepad Yaw Rate / Pitch Rate. |
| Mouse invert (test key Y) | DA_PlayerInput | Invert Mouse Y / Invert Gamepad Y | off | Y flips mouse look while playing until the options menu exists. |
| Start-up weight (peek spam) | DA_PlayerMovement > Weight | Startup Curve, Acceleration | keys 0→0.32, 0.053→0.749, 0.622→0.958, 1→1 (Nick, 2026-11-22); 700 | Slow first step, then a quick rise to ~75% acceleration. Lower the left end for a heavier first step. |
| A/D reversal | DA_PlayerMovement > Weight | Reverse Deceleration | 900 | Lower = spamming A/D gets you nowhere. |
| Turn weight | DA_PlayerMovement > Weight | Turn Acceleration | 1000 | Lower = wider, heavier direction changes. |
| Stop slide | DA_PlayerMovement > Ground | Braking Deceleration, Braking Friction | 1100, 2 | Lower = longer slide when letting go. |
| Roll distance / time | DA_PlayerMovement > Dodge | Dodge Distance, Dodge Duration | 600 cm, 1 s | Placeholder dash animation is stretched to the duration. |
| Roadie run lean | ABP_CoralisPlayer Class Defaults > Coralis\|Sprint | Sprint Lean In Time, Sprint Lean Out Time, Sprint Lean Degrees Per Bone | 0.5 s, 0.3 s, 15° (Nick, 2026-11-22) | Applied to spine_01..03 (3 bones = 45° total). |
| Walk → sprint camera | DA_PlayerCamera > State Profiles > Sprinting | Blend Speed | 2.5 | Lower = slower camera change into the sprint view. |
| Sprint camera steering | DA_PlayerCamera > State Profiles > Sprinting | Heading Follow Speed | 5 | How strongly the camera swings with the run. 0 = free camera. |
| Mouse vs. sprint steering | DA_PlayerCamera | Heading Follow Look Pause, Heading Follow Resume Time | 0.5 s, 0.4 s | Follow pauses while you move the mouse, then fades back in. |
| Sprint look sensitivity | DA_PlayerCamera > State Profiles > Sprinting | Look Sensitivity Scale | 0.5 | Half-speed look while sprinting. |
| Jog clip switches (back ↔ side ↔ forward) | ABP_CoralisPlayer AnimGraph | Blend Time on the three "Blend Poses by bool" jog switches | 0.25 s | Cross-fade between the four jog clips. Longer = softer pivot. |
| Hips swinging the wrong way around backpedal switches | ABP_CoralisPlayer Class Defaults > Coralis\|Locomotion | Max Back Clip Warp Angle | 20° | Lower = less wrong-way swing, a bit more foot slide on back diagonals. |
| How far each jog clip turns its legs | ABP_CoralisPlayer Class Defaults > Coralis\|Locomotion | Max Clip Warp Angle | 50° | Forward and side clips. |
| Leg turn speed | ABP_CoralisPlayer Class Defaults > Coralis\|Locomotion | Warp Turn Rate | 360°/s | How fast the legs follow a direction change. |
| Standing: torso turn before the legs follow | DA_PlayerMovement > Ground | Idle Torso Turn Limit, Idle Catch Up Rate, Idle Catch Up Stop Angle | 70°, 400°/s, 5° | Feet stay planted until the camera is past the limit, then the legs turn to face it. A turn-in-place step animation would make the catch-up look better (not needed for it to work). |
| Torso twist | ABP_CoralisPlayer Class Defaults > Coralis\|Aim | Torso Twist Limit, Torso Twist Rate | 90°, 720°/s | How far and how fast the upper body twists toward the camera. |
| Sprint + back | DA_PlayerMovement > Sprint | Sprint Cancel Input Angle | 150° | Sprint can't start (and stops) with the stick this far from the facing, so sprint + back just walks back. |
| Held A / D while sprinting | DA_PlayerMovement > Sprint | Sprint Live Steer Angle | 100° | A and D keep turning the run for as long as they are held. How fast depends on Sprint Turn and Heading Follow Speed. |
| Aim / crouch speed | DA_PlayerMovement | Aim Speed, Crouch Speed | 150, 200 (Nick, 2026-11-22) | Was 250 / 220. |
| Weapon sound mix | DA_RifleSounds | Rules, listener groups | see Weapon sounds | First pass. Check by ear: loudness between sounds, own vs. other players vs. enemies, the heating layer and the cooling tail. |
| Muzzle flash | DA_RifleVisual > Muzzle Flash | Flash Intensity | 0 (off) | Set above 0 for a light flash on each shot. |
| Vent animation | ABP_CoralisPlayer | none yet | | Venting keeps the normal hold. |

---

## DA_PlayerMovement (`Content/Mechanics/Data/DA_PlayerMovement`)

**Ground**
| Setting | Now | What it does |
|---|---|---|
| Jog Speed | 300 | Full-stick speed. Keep on 300: the jog animations are made for it (foot sliding otherwise). |
| Min Analog Speed | 40 | Speed at the lightest stick push. |
| Acceleration | 700 | Pick-up at full pace (the Startup Curve scales it down at low speed). |
| Braking Deceleration | 1100 | Slow-down when letting go. |
| Ground Friction | 6 | Direction change while sprinting (and jogging if Weighted Movement is off). |
| Braking Friction | 2 | Extra slow-down when letting go. |
| Lock Facing To Camera | on | Locked view: the character faces where the camera looks (except while sprinting or rolling). |
| Lock Catch Up Angle / Rate | 30°, 1080°/s | After a sprint or roll, how the facing swings back to the camera. |
| Idle Torso Turn Limit | 70° | Standing: the feet stay planted until the camera turns past this; the torso twists meanwhile. |
| Idle Catch Up Rate / Stop Angle | 400°/s, 5° | Standing: how the legs turn to catch up with the camera, and when they stop. |
| Jog Turn | 600/120/45 | Facing turn toward the move direction when the view is not locked. |

**Weight**
| Setting | Now | What it does |
|---|---|---|
| Weighted Movement | on | Off = the old snappy movement (handy for comparing). |
| Startup Curve | 0→0.32, 0.053→0.749, 0.622→0.958, 1→1 (cubic) | X = speed as a fraction of full pace, Y = how much of Acceleration you get. |
| Reverse Deceleration | 900 | Braking when pushing against your current motion (A ↔ D). |
| Turn Acceleration | 1000 | How fast velocity bends sideways toward a new direction. |

**Aim / Crouch / Sprint**
| Setting | Now | What it does |
|---|---|---|
| Aim Speed | 150 | Move speed while aiming. |
| Aim Turn | 900/240/20 | Facing turn while aiming, when the view is not locked. |
| Crouch Speed | 200 | Move speed crouched. |
| Crouched Half Height | 60 | Capsule height crouched. |
| Crouched Eye Height | 32 cm | Eye height above the capsule's middle while crouched. Used for sight checks, by enemies too (`DA_EnemyMovement`). |
| Sprint Speed | 600 | Roadie run speed. Keep on 600: the run animation is made for it. |
| Sprint Acceleration | 1000 | Pick-up into the sprint. |
| Sprint Turn | 140/60/30 | Facing turn while sprinting; low = wide, committed turns. |
| Sprint Cancel Input Angle | 150° | With the stick further than this from the facing the sprint stops or won't start (sprint + back walks back). |
| Sprint Live Steer Angle | 100° | Stick up to this far from forward steers from the live camera, so a held A or D keeps turning while the camera follows (needs Heading Follow Speed above 0). Further back, the run keeps the camera direction from when the stick was pulled back, turned only by look input. Keep below 135 or a held back diagonal circles. |

**Dodge (roll)**
| Setting | Now | What it does |
|---|---|---|
| Dodge Distance | 600 | Ground covered by one roll. |
| Dodge Duration | 1.0 s | Roll time. |
| Dodge Speed Curve | 1.3 → 1.1 → 0.35 | Speed shape over the roll (only the shape matters). |
| Dodge Turn Rate | 1440°/s | How fast the character faces the roll direction. |
| Recovery Duration | 0.3 s | After a roll: no sprint, no new roll, slowed. |
| Recovery Speed Scale | 0.35 | Speed multiplier during recovery. |
| Can Dodge From Crouch | on | Rolling from a crouch stands up. |
| Dodge Animation / Anim Slot / Blend Time | MM_Dash, FullBody, 0.08 | Roll animation (placeholder). |

**Air**: Air Control 0.2 (steering in the air).

---

## DA_PlayerCamera (`Content/Mechanics/Data/DA_PlayerCamera`)

**Default Profile** and each **State Profile** (Aiming, Sprinting, Crouching; the first matching state wins) have:
| Setting | Default / Aim / Sprint / Crouch | What it does |
|---|---|---|
| Arm Length | 170 / 120 / 200 / 160 | Distance behind the character (smaller = closer). |
| Socket Offset | (0,75,55) / (0,70,60) / (0,75,50) / (0,75,35) | Y = right of the character, Z = up. |
| Field Of View | 85 / 60 / 90 / 85 | Zoom. |
| Blend Speed | 8 / 14 / 2.5 / 8 | How fast the camera changes **into** this profile (lower = slower). |
| Position Lag Speed | 12 / 0 / 8 / 12 | Camera trailing the character (0 = locked on). |
| Bob Amplitude / Frequency | sprint only: (2.5, 3.5), 2.6 Hz | Sprint camera shake (side, up). |
| Look Sensitivity Scale | 1 / 0.55 / 0.5 / 1 | Look speed multiplier in this state. |
| Heading Follow Speed | 0 / 0 / 5 / 0 | Camera swings with the character's run direction. |

**Rig settings**
| Setting | Now | What it does |
|---|---|---|
| Heading Follow Look Pause / Resume Time | 0.5 s / 0.4 s | Follow backs off while you move the mouse/stick. |
| Shoulder Swap Speed | 10 | Shoulder swap blend. |
| Start On Right Shoulder | on | |
| Pitch Min / Max | -70° / 60° | Look down / up limits. |
| Probe Size | 12 | Camera collision radius. |
| No Lag Blend Speed | 40 | Internal: keeps the aim camera from popping. Leave as is. |

---

## DA_PlayerInput (`Content/Mechanics/Data/DA_PlayerInput`)

| Setting | Now | What it does |
|---|---|---|
| Mouse Degrees Per Unit | 1.5 | Mouse sensitivity. |
| Gamepad Yaw Rate / Pitch Rate | 220 / 140 °/s | Stick look speed at full tilt. |
| Gamepad Look Exponent | 1.6 | Stick response curve (higher = finer near center). |
| Invert Mouse Y / Invert Gamepad Y | off / off | Look inversion. |
| Evade Hold Threshold | 0.2 s | Space / A: tap = roll, hold longer than this = roadie run. |
| Evade Min Move Input | 0.3 | Minimum stick for a tap to roll (otherwise it rolls forward). |

**Keys** (`IMC_Coralis_KBM` / `IMC_Coralis_Gamepad`): WASD / left stick move, mouse / right stick look,
Space / A evade (tap roll, hold sprint), Left Shift sprint, RMB / LT aim, C / L3 crouch,
Q / R3 shoulder swap (also changes hands), Y invert mouse look (test). Dodge has no dedicated key for now.
Building keys are listed under Building and economy.

## Weapon hand (shoulder swap)

Swapping the camera shoulder also moves the weapon to the other side: the whole armed pose, legs included, is mirrored
(table `Content/Mechanics/Animation/MDT_Mannequin`), and shots start on that side. Left handed, the animation plays the
clip for the mirrored travel direction, so after mirroring the legs still step the way the character moves. The aim bend
and sprint lean are added after the mirror, and rolls are not mirrored. Other players see it too. The rifle model changes
hands with it, and goes back to the right hand for the length of a roll (see Weapon model).

| Setting | Where | Now | What it does |
|---|---|---|---|
| Switch Hands With Shoulder | BP_CoralisPlayer Class Defaults > Coralis\|Stance | on | Off = only the camera changes side. |
| Blend Time (on the Mirror node) | ABP_CoralisPlayer AnimGraph | 0.2 s | Blend between the two stances. |

---

## ABP_CoralisPlayer Class Defaults (`Content/Mechanics/Animation/ABP_CoralisPlayer`)

**Coralis|Locomotion**

Jogging (not aiming, not sprinting) plays four branches: forward, right, back, and left. Left plays the starter-pack
left jog as-is, with no leg turn (placeholder until a proper strafe-left clip is found; swap it on the left
Sequence Player in the AnimGraph). Each branch turns
its own legs toward the travel direction, and the branches cross-fade, so every blend is between two poses that
already line up.

| Setting | Now | What it does |
|---|---|---|
| Max Clip Warp Angle | 50° | How far the forward and side clips turn their legs. |
| Max Back Clip Warp Angle | 20° | How far the backpedal (and the side clips toward the back) turn their legs. Small keeps the hips from swinging the wrong way. |
| Warp Turn Rate | 360°/s | How fast the legs follow a direction change. |
| Cardinal Clip Speed | 290 cm/s | Speed the jog clips are made for; their play rate follows your actual speed. |
| Min / Max Loco Play Rate | 0.35 / 1.5 | Play rate limits for the jog clips. |
| Left Clip Travel Angle / Max Left Clip Warp Angle | -90° / 0° | Left branch: plays its own clip with no leg turn. |
| Use Left / Right Cardinal | on / on | Whether the left/right branches are used. |
| Cardinal Hysteresis | 10° | Keeps a held diagonal on one clip. |
| Side / Back Cardinal Bias | 5° / 0° | Prefer forward/back over a side clip on exact diagonals. |
| Direction Blend Rate | 540°/s | Direction smoothing for the aiming walk blendspace. |
| Move Speed Threshold | 3 | Below this the character counts as standing. |

**Coralis|Aim**
| Setting | Now | What it does |
|---|---|---|
| Torso Twist Limit | 90° | Largest upper-body twist toward the camera. |
| Torso Twist Rate | 720°/s | How fast the twist follows (also smooths it on other players' screens). |

**Coralis|Sprint**
| Setting | Now | What it does |
|---|---|---|
| Sprint Lean In Time | 0.5 s | Lean forward when the roadie run starts. |
| Sprint Lean Out Time | 0.3 s | Straighten up when it ends. |
| Sprint Lean Degrees Per Bone | 15° | Forward bend on each of spine_01..03 (45° total). |

**Coralis|Crouch** (players and enemies share this anim Blueprint)
The legs and hips play `Animation/Crouch/BS_Crouch` (idle and 8 directions); the upper body keeps the rifle pose.
There was no forward-right clip, so `A_Crouch_Walk_Fwd_Right` is forward-left mirrored. `BS_Crouch` samples changed
by script are only used after the asset has been opened in its editor and saved.

| Setting | Now | What it does |
|---|---|---|
| Crouch Blend In Time / Out Time | 0.2 s / 0.2 s | Blend into and out of the crouch pose. |
| Crouch Clip Speed | 210 cm/s | Speed the crouch walks are made for; their play rate follows your actual speed, within Min / Max Loco Play Rate. |
| Crouch Full Walk Speed | 100 cm/s | From this speed up the walk plays fully; below it, it blends with the crouch idle. |
| Crouch Hunch Idle Degrees | 16° | Hunch while still: forward bend on each of spine_01..03 (48° total), so the head stays below cover. 0 = no hunch. |
| Crouch Hunch Walk Degrees | 20° | The same while crouch walking (60° total), which carries the head higher. |
| Crouch Hunch Arm Level | 1 | Share of the bend taken back at the shoulders. 1 = the weapon stays level, 0 = it tips down with the torso. |
| Crouch Hunch Neck Degrees | 15° | Lifts the face back up at a full hunch. More looks further ahead but raises the head. |

The hunch blends with the crouch blend times and moves the bone hit zones with it; the capsule and the shot origin stay
as they are. Built cover is 100 cm tall: with these values the top of the head works out at most about 81 cm above the
feet when still and aiming, 94 cm when still hip-holding, and 97 cm crouch walking. That is calculated from the clips
with a level aim, not measured in game; aiming up lifts the head. The hunch also carries the head forward (up to about 80 cm ahead of the capsule's middle), so right up
against cover it can poke into the barrier. Lower values reduce that and raise the head.

The anim Blueprint also has **Root Motion Mode = Ignore Root Motion** (rolls are driven by code, not the animation). Leave it.

---

# Rifle and heat tuning

Test it in `Lvl_NickMovementTest`: the three target dummies show their health and the last hit.
Console: `Coralis.Weapon.SetHeat 0.65` (0 to 1), `Coralis.Weapon.Fire`, `Coralis.Weapon.Vent`,
`Coralis.Weapon.ShowDebug 1` (heat and sweet spot window on screen).

**Heat rules**
- Each shot adds heat. Passive cooling starts after a short delay.
- Full heat jams the rifle for a fixed time. Vent does nothing during a jam, and the trigger must be pulled again afterwards.
- Vent can be tapped at any heat above zero. A vent always runs down to zero, and the rifle can't fire until it gets
  there. By default the trigger has to be pulled again after a vent.
- Pressing vent while the heat is inside the marked window is a sweet spot: faster cooling and a damage buff. Outside
  the window it is a normal vent. There is one attempt per vent. The buff starts at the press.
- The window lands at a random place between 60% and 96% heat. It moves after every vent and every jam. Cooling on its
  own doesn't move it. The marks are hidden while venting or jammed.
- Cooling must stay ordered, slowest first: jam < passive < vent < sweet spot (data validation on the asset checks
  this, and that the window fits its range).

## DA_PlasmaRifle (`Content/Mechanics/Data/DA_PlasmaRifle`)

| Setting | Now | What it does |
|---|---|---|
| Fire Rate | 7 shots/s | Rate while the trigger is held. |
| Damage | 12 | Damage of a body hit, before zone and buff multipliers. |
| Range | 10000 cm | Longest shot. |
| Trace Channel | GameTraceChannel1 | Collision channel the shots trace on. |
| Friendly Fire | off | Whether shots damage other players. |
| Muzzle Offset | (50, 25, 35) | Shot origin from the character: forward, right, up (right becomes left when the weapon changes hands). Cover between it and the aim point blocks the shot. |
| Max Heat / Heat Per Shot | 100 / 4 | 25 shots from cold to a jam. |
| Passive Cool Delay / Rate | 0.2 s / 35 per s | Cooling when left alone. |
| Jam Duration | 4 s | Lockout at full heat (cools 100 in this time, so 25 per s). |
| New Trigger Pull After Jam | on | Off = a held trigger starts firing again when the jam ends. |
| New Trigger Pull After Vent | on | Off = a held trigger starts firing as soon as the vent reaches zero. |
| Vent Cool Rate | 55 per s | Normal vent. |
| Sweet Spot Range Start / End | 0.6 / 0.96 | The window lands at random inside this range (fraction of max heat). 0.96 is the highest heat that doesn't jam at 4 per shot. |
| Sweet Spot Width | 0.2 | Size of the window as a fraction of max heat. 0 = no sweet spot. |
| Sweet Spot Cool Rate | 110 per s | Cooling after a sweet spot. |
| Buff Damage Multiplier / Duration | 1.35 / 5 s | Sweet spot damage buff. |
| Hip Spread / Aim Spread | 2.5° / 0.5° | Half angle of the shot cone. |
| Recoil Pitch / Yaw | 0.3° / 0.15° | Camera kick per shot (yaw is random to either side). |
| Aim Recoil Scale | 0.7 | Recoil multiplier while aiming. |
| Visual | DA_RifleVisual | The model in the hands (see Weapon model). Empty = no model. |
| Sounds | DA_RifleSounds | Every sound the rifle makes (see Weapon sounds). Empty = silent. |
| Tracer Duration / Color | 0.05 s / (80, 220, 255) | Placeholder tracer. |
| Max Aim Origin Distance | 700 cm | Network check: how far from the character a client's shot may start. |
| Client Clock Tolerance | 0.25 s | Network check: allowed drift in the timing of a client's shots and vents. |
| Server Move State Grace | 0.25 s | How long the server waits for a client's movement state (for example sprint ended) before refusing a shot. |

## Weapon model (`Content/Mechanics/Weapons/Rifle/DA_RifleVisual`)

Used by the player rifle and the enemy rifle (the **Visual** setting in each). To give one of them another look, copy
the asset and assign the copy. Changes show at once, also while the game runs. This is looks only: shots still start at
**Muzzle Offset** in the rifle asset and hit by the same rules.

The mesh is `Meshes/SM_PrecisionRifle`: 96.5 cm long, pivot at the pistol grip, barrel along +X, socket `Muzzle` at the
tip (move it in the mesh editor). Another mesh needs the same pivot and barrel direction.

| Group | Setting | Now | What it does |
|---|---|---|---|
| Model | Mesh, Scale, Cast Shadow | SM_PrecisionRifle, 1, on | The model and its size. |
| Right Hand | Right Hand Socket | HandGrip_R | Socket or bone that holds the weapon. |
| Right Hand | Grip Offset | rotation yaw 90° | Move and turn the model in the right hand (use Scale above for size). |
| Left Hand | Left Hand Socket | hand_l | Where it sits after a shoulder swap. The grip is mirrored from the right hand. |
| Left Hand | Left Hand Adjust | none | Extra shift and turn for the left hand only, along the weapon's own axes. |
| Left Hand | Mirror Axis | X | Side to side axis of the character mesh. Matches MDT_Mannequin. |
| Left Hand | Hand Switch Blend Time | 0.2 s | Keep equal to the Mirror node blend in the anim Blueprint. |
| Left Hand | Right Hand While Rolling | on | Rolls are not mirrored. |
| Aim Pose | Ads Pitch Offset | 7° | While aiming down sights: positive raises the arms, rifle and head, negative lowers them (up to 45° each way). At 0 the barrel points about 9° below level when looking straight ahead, so about +9 levels it. |
| Aim Pose | Ads Yaw Offset | 0° | While aiming down sights: positive turns the upper body to the right. Mirrored with the rifle in the left hand. |
| Aim Pose | Hip Pitch Offset, Hip Yaw Offset | 0°, 0° | The same while not aiming down sights. Enemies use this asset too, so these change them as well. Nothing is added while sprinting, rolling or dead. |
| Aim Pose | Aim Pose Blend Time | 0.15 s | Time to blend an offset in or out. |
| Muzzle | Muzzle Socket | Muzzle | Where tracers and the flash start. |
| Muzzle | Tracers From Muzzle | on | Off = tracers start at the gameplay shot origin. |
| Muzzle Flash | Flash Intensity | 1 | Brightness in candelas. 0 = no flash. |
| Muzzle Flash | Flash Color, Radius, Duration, Offset | light blue, 350 cm, 0.05 s, 5 cm ahead | Only used when the flash is on. |

## Weapon sounds (`Content/Mechanics/Audio/Rifle/DA_RifleSounds`)

Used by the player rifle and the enemy rifle (the **Sounds** setting in each). Open the asset: **Rules** is the list of
sounds, and **Own Weapon / Other Players / Enemies** set how each group is heard. Changes apply from the next time a
sound starts; save the asset to keep them. Each machine plays the sounds itself from what it sees the weapon do.
`Coralis.Audio.ShowDebug 1` logs each sound as it plays.

### Where to change each sound

| To change | Rule (in Rules) | Files now (`Audio/Rifle/Waves`) | When it plays |
|---|---|---|---|
| Gunshot | Shot | RifleShot1 to 4 (random, no repeat) | Every shot. Volume 0.9 to 1.0, pitch 0.97 to 1.03. |
| Heating, steady tone | Heating base | HeatingBase | Whenever there is heat, until it reaches zero, a vent or a jam (see **Heating layers** below). |
| Heating, upper layer | Heating extra | HeatingExtra | While firing, from 45% heat. Holds and fades out when the heat stops rising. |
| Heating, kettle whistle | Heating whistle | HeatingWhistle | As Heating extra, on its own volume curve. |
| Heating, sweet spot beeps | Heating beeps | HeatingBeeps | From shortly before the sweet spot to the end of its window. Own weapon only. |
| Heating, old single file | Heating layer (old single file) | Heating1 | Switched off. Kept with its settings. |
| Jam | Jam | WeaponJam | The moment the rifle jams. At most once per 0.3 s. |
| Normal vent / reload | Normal vent | NormalReload | A normal vent starts. |
| Sweet spot vent | Sweet spot vent | SweetSpotReload | A sweet spot vent starts. |
| Cooling | Cooling | WeaponCooling | The rifle starts cooling by itself after firing, at 96% heat or more. Cut when you fire again, vent, or heat reaches zero. Off for enemies. |
| Cooling during a jam | Cooling while jammed (off) | WeaponCooling | While the rifle is jammed. The rule is enabled; "(off)" is only left over in its name. |

### Throttle: a sound tied to the heat bar

With **Position Follows Heat** ticked on a "While" rule (used by the base, extra and whistle heating rules), the whole heat bar is spread
over the file, like a throttle. Rising heat plays it forward, steady heat keeps it going at that spot, and falling heat
plays it backwards. After you stop firing it holds for the rifle's cooling delay, then runs back down as the rifle cools.
A vent, a jam or death cuts it (with **Stop When State Changes** and **Silent While Venting Or Jammed** ticked, as now).
It needs a plain wave file, not a Cue or MetaSound, and **Loop** is not used.

| Setting (Throttle) | Class default | What it does |
|---|---|---|
| Position Follows Heat | off | Switches the throttle on for this rule. |
| Full Heat Time | 0 | Where in the file full heat is, in seconds. 0 = the end of the file. Zero heat is the rule's **Start Offset**. |
| Position Smoothing Time | 0.12 s | How quickly the sound catches up with the heat, which rises in steps with each shot. Higher = smoother but later. |
| Hold Window Time | 0.3 s | While the heat holds still or rises gently, this much of the file around the spot plays on and starts over. Higher = less stutter, but the held sound wanders further from the spot. 0 = repeat the spot itself. |
| Hold Randomness | 1 | 0 = the held stretch repeats evenly (for rhythms such as beeps), 1 = each repeat starts somewhere else (for steady tones). |
| Grain Time (advanced) | 0.08 s | Length of the overlapping pieces the sound is built from. Shorter follows faster, longer keeps low tones cleaner. |
| Grain Align Time (advanced) | 0.012 s | How far a piece may shift to line up with the one before it. About one cycle of the lowest tone in the file. |

### Heating layers

The four heating rules play on top of each other. Each can be switched off, swapped or changed on its own.

| Setting | Heating base | Heating extra | Heating whistle | Heating beeps |
|---|---|---|---|---|
| Plays | up and back down | holds and fades out | holds and fades out | forward, looped, near the sweet spot |
| Heard by | everyone | everyone | everyone | own weapon only |
| Volume | 0.7 | 0.7 | 0.7 | 0.7 |
| Starts at (Min Heat) | 0 | 0.45 | 0.45 | by the sweet spot |
| Volume following heat | 1.0 to 1.2 | curve 0.45: 0, 0.65: 0.8, 1.0: 1.0 | curve 0.45: 0, 0.7: 0.25, 0.85: 0.7, 1.0: 2.0 | 1.0 to 1.2 |
| Pitch following heat | 0.95 to 2.0 | 1.42 to 2.0 | 1.42 to 2.0 | 0.95 to 2.0 |
| Fade In / Fade Out Time | 0.4 / 0.4 s | 0.15 / 0.4 s | 0.15 / 0.4 s | 0 / 0.1 s |
| Hold Fade Time | - | 1.6 s | 1.6 s | - |
| Position Smoothing Time | 0.15 s | 0.15 s | 0.15 s | - |
| Hold Window / Randomness | 0.25 s / 1 | 0.4 s / 1 | 0.4 s / 1 | - |
| Grain / Grain Align Time | 0.118 / 0.03 s | 0.118 / 0.03 s | 0.118 / 0.03 s | - |

Pitch values are on the same line for the first three layers, so they stay in tune with each other. If you change the
base's pitch, set the other two's **Pitch At Min Heat** to the base's pitch at 45% heat.

`HeatingBase` is a placeholder made from Heating1 with HeatingExtra and HeatingWhistle taken out. To use another file,
import it and set it in the rule's **Sounds** list.

**Volume curve (Heat > Volume Over Heat).** Time is heat from 0 to 1, value multiplies the rule's volume. With any key
in it, it replaces **Volume At Min Heat** and **Volume At Max Heat**. **Follow Heat** must be ticked.

**Hold and Fade** (extra and whistle):

| Setting | Class default | What it does |
|---|---|---|
| Hold And Fade | off | The sound only moves forward, and only while the heat goes up. When it stops, or is under Min Heat, the sound stays where it got to and fades out. Firing again brings it back. |
| Hold Fade Time | 1.5 s | How long that fade takes. Longer = it lingers. **Fade In Time** sets how fast it comes back. |
| Rise Grace Time (advanced) | 0.2 s | The heat still counts as going up this long after its last step. Keep it above the time between two shots. |

**Sweet Spot** (beeps). The window lands somewhere else after each vent, and the beeps follow it.

| Setting | Heating beeps | What it does |
|---|---|---|
| Tied To Sweet Spot | on | Times the rule to the window; Min Heat is not used. |
| Sweet Spot Lead Time | 0.2 s | **How long before the window the beeps start**, in seconds of unbroken fire. |
| Sweet Spot File Time | 0.2 s | The moment in the file heard as the heat enters the window. Only used with **Position Follows Heat** on, so not at the moment. |
| Silent Past Sweet Spot | on | Stops once the heat is past the end of the window. Cooling back into the window brings them back. |

The beeps have **Position Follows Heat** off: the file starts 0.1 s (the rule's **Delay**) after the lead point, plays
forward at the pitch that follows the heat, and loops while the heat stays between the lead point and the end of the
window. It does not run backwards. A lead longer than the time it takes to reach the window means they start with the
first shot. With **Position Follows Heat** on they follow the bar both ways instead, and **Sweet Spot File Time** sets
which moment of the file lands on the start of the window.

Death cuts the heating and cooling sounds (and any other "While" or still-delayed sound) with the rule's **Fade Out Time**.
One-off sounds already playing, such as the last shot or a vent, finish unless the rule has **Stop When State Changes**.

### Common changes

| I want to | Do this |
|---|---|
| Swap or add a file | Import the sound into `Content/Mechanics/Audio/`, then set it in the rule's **Sounds** list. Several entries = a random pick each time. Wave, Cue and MetaSound all work. |
| Louder or quieter, higher or lower | The rule's **Volume** and **Pitch** (minimum and maximum, picked on each play). |
| The same for a whole group | **Volume Scale** and **Pitch Scale** of Own Weapon, Other Players or Enemies. |
| Turn a sound off | Untick the rule's **Enabled**, or one of **Own Weapon / Other Players / Enemies** under Played For. A whole group: its own **Enabled**. |
| Change when it plays | **Trigger**. "Moment" triggers play once (shot, jam, jam over, normal vent, sweet spot vent, any vent over, custom). "While" triggers last as long as the state (heat is high, cooling by itself, venting, jammed). |
| Change the heat thresholds | **Min Heat** (start) and **Stop Heat** (end), from 0 to 1. |
| Change how the sound follows heat | **Follow Heat**, then the volume and pitch values at min and max heat. **Silent While Venting Or Jammed** is for the heat trigger. |
| Delay, fades, skip a quiet start | **Delay**, **Fade In Time**, **Fade Out Time**, **Start Offset**. |
| Repeat while the state lasts | **Loop**. |
| Cut a one-off sound when the state changes | **Stop When State Changes**. |
| Stop a sound from retriggering too fast | **Min Interval**. |
| Layer two sounds | Add a second rule with the same trigger. |
| Play a sound from a Blueprint | Add a rule with the custom event trigger and a **Custom Event** name, then call **Play Custom Weapon Sound** on the character's WeaponAudio component. Only the machine that calls it hears it. |
| Sounds for another weapon | Copy DA_RifleSounds, change the copy, assign it in that weapon's **Sounds** setting. |

An empty Sounds list is safe: the rule is silent.

### Who hears what, distance and limits

| Group | Now | Distance (assets in `Audio/Shared`) | At once, per weapon (assets in `Audio/Shared`) |
|---|---|---|---|
| Own Weapon | 2D (no position) | none | SCY_Weapon_Own, 12 |
| Other Players | volume 0.85 | ATT_Weapon_Player: full within 6 m, then fades over 60 m | SCY_Weapon_OtherPlayer, 6 |
| Enemies | volume 0.6, pitch 0.92 | ATT_Weapon_Enemy: full within 5 m, then fades over 50 m | SCY_Weapon_Enemy, 3 |

Change distance in the ATT assets and the limits in the SCY assets (over the limit, the oldest sound stops). A rule can
use its own through **Attenuation Override** and **Concurrency Override**. The heating and cooling rules have **Use Group
Concurrency** off so gunshots can't cut them off. A loop that could not play is tried again after **Loop Retry Time**
(0.25 s, advanced). With heavy packet loss, a few shot sounds of other characters can be missing.

## Footsteps (`Content/Mechanics/Audio/Footsteps/DA_Footsteps`)

Used by the player and the enemy: the **Footsteps** component of `BP_CoralisPlayer` and `BP_CoralisEnemy`, setting
**Settings**. Each machine plays the steps itself from the character it sees. `Coralis.Footsteps.ShowDebug 1` logs
every step.

| To change | Setting | Now |
|---|---|---|
| The sound files | **Step Sounds** (shared list, a random one per step, never the same twice in a row) | Footstep1 to 8 |
| **Cut silence before a step** | each Step Sounds entry > **Start From** (seconds) | 0.05 on files 2, 3, 7 and 8, 0 on the others |
| Other files for one gait | **Walk / Run / Sprint / Crouch > Step Sounds** (empty = the shared list) | empty |
| Turn a gait off | the gait's **Enabled** | all on |
| Where walking becomes running | **Run Speed** | 1000 cm/s, so Walk is used for all upright non-sprint movement |
| Own, other players' or enemy steps as a group | **Own Steps / Other Players / Enemies** (enabled, volume and pitch scale, 2D, distance, limit) | see below |

**Start From** skips the beginning of that one file. It is measured in the file, so pitch doesn't change which part is
cut. A value at or past the end of the file is ignored. Each list entry has its own value, so the same file can be cut
differently in a gait's own list. Where the sound begins in each file now (measured; a little under it is a safe value):

| File | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Sound begins (s) | 0.025 | 0.030 | 0.026 | 0.016 | 0.022 | 0.008 | 0.027 | 0.045 |
| Loudest point (s) | 0.095 | 0.059 | 0.092 | 0.049 | 0.071 | 0.019 | 0.036 | 0.106 |

Some files rise slowly after they begin. A larger Start From, nearer the loudest point, makes the hit sharper.

| Gait | Volume | Pitch | Stride Length |
|---|---|---|---|
| Walk (also slow aim walking) | 0.30 to 0.38 | 0.8 to 1.0 | 90 cm |
| Run | 0.50 to 0.60 | 0.9 to 1.1 | 105 cm |
| Sprint | 0.70 to 0.82 | 1.3 to 1.5 | 50 cm |
| Crouch | 0.2 to 0.3 | 0.7 to 0.8 | 105 cm |

| Group | Now | Distance (in `Audio/Shared`) | At once (in `Audio/Shared`) |
|---|---|---|---|
| Own Steps | volume 0.5 (2D off) | ATT_Footstep_Player | SCY_Footstep_Own, 4 |
| Other Players | volume 1.0 | ATT_Footstep_Player: full within 3 m, then fades over 25 m | SCY_Footstep_OtherPlayer, 4 each |
| Enemies | volume 0.9, pitch 0.88 | ATT_Footstep_Enemy: full within 3 m, then fades over 28 m | SCY_Footstep_Enemy, 8 for all enemies together |

Left/right panning (**Spatialize**) is currently off in ATT_Footstep_Player, for your own and other players' steps alike.

**When a step plays.** A step sounds when a foot comes down in the animation. Each foot is measured against its own
lowest and highest point, because the animations don't lift both feet equally high. A character the machine is not drawing
(behind the camera, for example) gets a step every **Stride Length** of ground covered instead, so stride length only
matters there. No steps while still, in the air, dead or rolling.

| Setting (Detection) | Now | What it does |
|---|---|---|
| Method | Feet Then Stride | **Stride Only** always uses Stride Length, for animations the foot check cannot read. |
| Foot Bones | the two foot bones | Which bones are watched. |
| Swing Rise | 4 cm | A foot must rise this far above its lowest point before it can step again. Missing steps: lower it. Extra steps: raise it. |
| Land Fraction | 0.18 | The step sounds when this share of the lift is left. Higher = earlier. |
| Land Stop Speed | 5 cm/s | A foot that stops going down has landed, even if it stayed higher than before. |
| Min Drop | 1.5 cm | A foot must come down at least this far from its highest point to count. |
| Min Speed | 40 cm/s | Slower than this is silent. |
| Min Time Between Steps | 0.18 s | Per foot, so one foot never silences the other. By stride length: per character. |
| Silent While Rolling | on | No steps during a dodge roll. |
| On Screen Memory | 0.2 s | How long after last being drawn a character still counts as on screen. |
| Max Distance | 4000 cm | Steps further than this from the listener are skipped. |

When you flip between opposite directions several times a second, the legs stutter and one foot can sound twice in a
row.

Another player's gait can change a moment late on your machine, so a few steps around a roll can differ between the two.

## Music (`Content/Mechanics/Audio/Music/DA_Music_CoreLoop`)

`MusicPlayer_CoreLoop` in `Lvl_CoreLoop` starts the track when play begins, on each machine by itself (the two players
are not synced). Change the track or the sound in the asset. The placed actor has **Start On Begin Play**, and
Blueprints can call **Start Music** and **Stop Music** on it. For another map, place a **Coralis Music Player** there and
give it a music asset.

The music we use is licensed, so its file is **not in the repository** (`.gitignore` skips it). The asset has two slots:
**Local Track** plays on a machine that has the file, and **Track** plays everywhere else. **Track** is a silent
placeholder, so without the licensed file the game runs without music and without a missing-file error. To hear music
there, get the file from Nikita and put it in `Content/Mechanics/Audio/Music/Waves/`, or pick another sound as the
**Track** and clear **Local Track**. Keep **Local Track** pointing at the licensed file when saving the asset on a machine
that does not have it.

| Setting | Now | What it does |
|---|---|---|
| Local Track | MagneticStorms (2 min) | Plays where its file exists. Used instead of Track. |
| Track | Music_Placeholder (10 s of silence) | Plays where there is no Local Track. |
| Volume / Pitch | 0.1 / 1.0 | |
| Start Delay | 0 s | Wait after play begins. |
| Fade In Time | 2 s | First start only, not on each loop. |
| Fade Out Time | 5 s | Used by Stop Music. |
| Loop | on | Starts the track again when it ends. Leave looping off on the wave itself. |
| Gap Between Loops | 0 s | Silence before it starts again. The file itself ends with about 4 s of near silence. |
| Play While Paused | on | Keeps playing when the game is paused. |

## DA_HitZones_Humanoid (`Content/Mechanics/Data/DA_HitZones_Humanoid`)

| Zone | Damage multiplier | Bones (and everything below them) |
|---|---|---|
| Head | 2.0 | head, neck_01 |
| Arm | 0.7 | upperarm_l, upperarm_r |
| Leg | 0.7 | thigh_l, thigh_r |
| Body | 1.0 | everything else |

Zones come from the bodies of the character's physics asset.

## Health (Coralis Health component) and target dummy

| Setting | Where | Now |
|---|---|---|
| Max Health | Health component | 100 |
| Hit Zones | Health component | DA_HitZones_Humanoid on the dummy |
| Reset Delay | BP_TargetDummy (`Content/Developers/Nick`) | 2 s until its health refills |

## HUD and crosshair (BP_CoralisPlayer > Weapon HUD component)

The heat bar and label are the ones in `Content/UI/HUD/WBP_WeaponHUD`, fed from code. In that widget the label sits on
its own line above the bar, so the bar keeps its size whatever the text says. Bar height: Height Override on `SizeBox_0`
(27), the box around the bar.

| Setting | Now | What it does |
|---|---|---|
| HUD Widget Class, HUD Z Order | WBP_WeaponHUD, 0 | Which HUD is created for the local player. |
| Heat Bar Name / Heat Label Name | ProgressBar_Heat / Txt_HeatLabel | Names looked up inside that widget. |
| Ready / Venting / Sweet Spot / Jammed Text | HEAT / VENTING / SWEET SPOT / JAMMED | Label text per state. |
| Buff Suffix | "  +DMG {Seconds}s" | Added to the label while the buff runs. |
| Ready / Venting / Sweet Spot / Jammed Color | orange / blue / green / red | Bar color per state. |
| Crosshair Z Order | 10 | Draw order of the crosshair overlay. |

**Crosshair** (same component, `Crosshair` group)

| Setting | Now |
|---|---|
| Line Length, Thickness | 8, 2 |
| Hip Gap / Aim Gap | 14 / 5 |
| Color / Blocked Color (sprinting, rolling, venting, jammed) | white 85% / white 25% |
| Outline Color, Outline Width | black 70%, 1 |
| Hit Marker Duration, Inner, Outer | 0.18 s, 7, 15 |
| Hit / Head Hit / Limb Hit / Depleted Color | white / yellow / pale blue / red |
| Sweet Spot Mark Color, Thickness, Overhang | green, 2, 3 |

**Keys:** fire LMB / RT, aim RMB / LT, vent R / X (`IMC_Coralis_KBM` / `IMC_Coralis_Gamepad`).

---

# Enemies, damage and death

Test map: `Content/Mechanics/Maps/Lvl_CoreLoop`, our copy of Panagiotis's greybox with our own wave director. Open it
and press Play. For two players: Play settings, Number of Players 2, Net Mode Play As Listen Server.

The horde mode (`Content/Mechanics/Core/BP_CoralisHordeBase`) is our copy of Daniel's Blueprint. Waves run from the
`WaveDirector_CoreLoop` actor in the map. Our copy of the spawner (`Content/Mechanics/AI/BP_CoralisEnemySpawner`) is
no longer placed. Daniel's originals are unchanged, so later changes to them don't carry over by themselves.

Console:
- `Coralis.Enemy.ShowDebug 1` (host): each enemy's state, health and fighting distance, where it is heading and its
  line to the target (red = it sees you).
- `Coralis.Enemy.KillAll`: kills every enemy that has arrived (host).
- `Coralis.Wave.Skip` (host): ends the current wave or countdown.
- `Coralis.Wave.Restart` (host): back to wave 1, with every player respawned.
- `Coralis.Health.Damage <amount>`, `Coralis.Health.Kill`: damage or kill your own character.

## Where to change what

| What | Asset |
|---|---|
| How enemies think, move, shoot and react | `Content/Mechanics/Data/DA_EnemyBehavior_Soldier` |
| **Run or rush**, dashing, grouping up | `DA_EnemyBehavior_Soldier`, groups **Rush**, **Dash**, **Group Up** |
| **Being shot at**, breaking contact, what to do in cover | `DA_EnemyBehavior_Soldier`, groups **Hit Reaction**, **Cover**, **In Cover** |
| Whether enemies go for turrets and decoys | `DA_EnemyBehavior_Soldier` > Targeting > Targets Buildables; how much each piece draws them is set on the piece |
| **Enemy health** | `BP_CoralisEnemy` > Health component > Max Health (150) |
| How far and fast a dash goes (enemies) | `DA_EnemyMovement` > Dodge |
| Enemies arriving in groups | `DA_Waves_CoreLoop`, group **Groups** |
| Enemy rifle (damage, fire rate, heat, spread, tracer) | `Content/Mechanics/Data/DA_EnemyRifle` (same settings as DA_PlasmaRifle) |
| Enemy speeds and movement feel | `Content/Mechanics/Data/DA_EnemyMovement` (same settings as DA_PlayerMovement) |
| Enemy health, body, behaviour asset, corpse time | `Content/Mechanics/AI/BP_CoralisEnemy` |
| Enemy colors | `MI_Enemy_HeadLegs`, `MI_Enemy_Torso` in `Content/Mechanics/AI` |
| Player health, regeneration, respawn | `BP_CoralisPlayer` (Health component and Class Defaults) |
| Health bar | `BP_CoralisPlayer` > Health HUD component |
| Wave sizes, timing, spawn places, restart rule | `Content/Mechanics/Data/DA_Waves_CoreLoop` |
| Which wave asset runs, start on its own, centre of the spawn area | `WaveDirector_CoreLoop` actor in `Lvl_CoreLoop` |
| Wave panel | `BP_CoralisPlayer` > Wave HUD component |

For another kind of enemy, make a child of `BP_CoralisEnemy` and give it its own copies of the data assets.
Changes to the behaviour asset apply from the next decision, also while playing.

## How an enemy behaves
- **Target:** the nearest living player. A player who just hit it counts as closer.
- **Advance:** moves toward the target in uneven legs, jogging and able to shoot (**running**).
- **Rush:** every so often it may sprint at the target instead, without shooting. The chance depends on the distance.
- **Engage:** holds a fighting distance, strafes, shoots in bursts, vents when hot and now and then pushes closer.
- **Dash:** the same roll the players have. Forward while running or rushing, sideways while fighting, and along its
  way while heading to cover or fleeing. It only dashes where there is walkable ground for the whole roll.
- **Group Up:** an enemy on its own may join a friendly nearby. The two wait for each other, then go in together as a
  squad: same target, staying close, and rushing when the leader decides to.
- **Shot at:** a hit, or a shot passing close by, may make it **break contact** (**Move To Cover**): it walks to a spot
  the target can't see and shoots back on the way, from the hip with looser aim. With no such spot it backs off, still
  shooting. A hit that doesn't send it to cover may make it side roll. When badly hurt it may **Flee** instead: it
  sprints away without shooting.
- **In Cover:** it settles for a moment, then picks one: attack again, go and join friendlies, or wait there
  (5-10 s, then attack or join friendlies). It doesn't shoot from cover. Peeking comes with the cover system.
- **Crouch:** enemies crouch in cover, sometimes while waiting for a friendly, and sometimes while fighting, only if
  they can still see the target from the lower height. Any change of behaviour stands them up first.
- A rushing enemy ignores near misses, and so does an enemy in cover that can't see its target.
- Cover is a placeholder until there is a cover system: any reachable spot hidden from the target.

## DA_EnemyBehavior_Soldier

Distances in cm.

| Group | Setting | Now | What it does |
|---|---|---|---|
| Targeting | Decision Interval | 0.2 s | Time between decisions. Aim updates every frame. |
| Targeting | Switch Distance Advantage | 300 | How much closer another player must be before the enemy turns to them. |
| Targeting | Attacker Priority Distance / Attacker Memory | 800 / 4 s | Whoever hit it counts as this much closer, for this long. |
| Targeting | Targets Buildables | on | Goes for turrets and decoys as well as players. |
| Targeting | Sight Channel | Visibility | What blocks sight, also used to judge cover. |
| Advancing | Preferred Range Min / Max | 700 / 1400 | Each approach picks a fighting distance in this range. |
| Advancing | Advance Leg Length / Advance Side Offset | 600 / 450 | Length of one step of the approach and how far it wanders sideways. |
| Advancing | Chase Range Factor | 1.25 | How far past the fighting distance the target may drift before the enemy follows. |
| Advancing | Lost Sight Delay | 0.8 s | Time without sight before it moves to get it back. |
| Advancing | Push Interval / Push Distance / Min Push Range | 4 s / 200 / 450 | While fighting, how often and how far it pushes closer, and the limit. Interval 0 = never. |
| Advancing | Acceptance Radius | 60 | How close counts as arrived. |
| Rush | **Rush Chance By Distance** | 0 → 0, 1200 → 0.2, 2200 → 0.7, 3500 → 0.9 | **Run or rush.** A list of distance bands (From Distance, Chance). The band the enemy is in gives the chance to start a rush at each decision. Add, remove or edit bands. Empty = never rushes. |
| Rush | Rush Decision Interval | 2 s | Time between two decisions. Shorter = rushes more often at the same chance. |
| Rush | Rush End Distance | 800 | A rush ends once the target is in sight and this close. None starts closer than this. |
| Rush | Rush Max Duration | 6 s | A rush that gets nowhere is dropped after this long. |
| Dash | Dash Decision Interval / Dash Cooldown | 1 s / 3 s | How often it considers a dash, and the least time between two. |
| Dash | Advance / Rush Dash Chance | 0.1 / 0.25 | Chance per decision of a forward dash while running closer / rushing. |
| Dash | Fight Dash Chance | 0.12 | Chance of a side dash while fighting. |
| Dash | Break Contact / Escape Dash Chance | 0.1 / 0.3 | Chance of a dash while breaking contact / fleeing. All dash chances 0 = only the dash from being hit (Hit Reaction > Dodge Chance). |
| Group Up | Can Group Up | on | Off = never goes looking for friendlies. |
| Group Up | Group Up Decision Interval / **Group Up Chance** | 3 s / 0.4 | How often an enemy on its own looks, and the chance it joins when there is an opportunity. |
| Group Up | Group Up Search Radius / Max Path Factor | 2000 / 1.5 | **Opportunity:** a friendly this near, with a walk of at most radius x factor... |
| Group Up | Group Up Max Backtrack | 600 | ...who is at most this much further from the player than the one joining. Fleeing and idle friendlies and full squads don't count. |
| Group Up | Squad Max Size | 4 | |
| Group Up | Gather Distance / Gather Timeout | 450 / 6 s | Gathered when everyone coming is this close to the leader; stops waiting after the timeout. |
| Group Up | Sprint To Group Up | on | |
| Group Up | Rush After Gather Chance | 0.6 | Chance the squad rushes as soon as it has gathered. |
| Group Up | Squad Cohesion Distance | 800 | A member further than this from the leader moves back to them while closing in. |
| Group Up | Squad Shares Target | on | The squad goes for the leader's target. |
| Strafing | Strafe Interval Min / Max | 0.8 / 2 s | Time between sideways moves. |
| Strafing | Strafe Distance Min / Max | 200 / 500 | Length of a sideways move. |
| Shooting | Can Shoot | on | Off = enemies only move. |
| Shooting | Fire Range | 6000 | Longest distance it shoots from. |
| Shooting | Reaction Time | 0.6 s | Target in sight this long before the first burst. |
| Shooting | Burst Duration Min / Max | 0.4 / 1.1 s | Length of a burst. |
| Shooting | Burst Pause Min / Max | 0.7 / 1.6 s | Pause between bursts. |
| Shooting | Aim When Shooting | off | Aiming stance while standing: tighter spread, slower. |
| Shooting | Aim Height Offset | 20 | Aim point above the middle of the target. |
| Shooting | Aim Error Degrees / Aim Error Interval | 3° / 0.35 s | **Main accuracy setting.** Higher error = more misses. |
| Shooting | Aim Turn Rate | 260°/s | How fast it swings its aim. |
| Shooting | Fire Angle Tolerance | 15° | Only fires once aimed within this angle. |
| Shooting | Vent At Heat | 0.7 | Vents between bursts past this heat. Above 1 = never. |
| Hit Reaction | Reaction Cooldown | 2 s | After a reaction, further hits and near misses are ignored for this long. |
| Hit Reaction | **Take Cover Chance** | 0.7 | Chance a hit makes it break contact. |
| Hit Reaction | **Incoming Fire Radius** | 200 | A player's shot passing this close counts as being shot at. 0 = only hits count. |
| Hit Reaction | **Near Miss Cover Chance** / Near Miss Cooldown | 0.2 / 1 s | Chance a near miss makes it break contact, and the least time between two such chances. |
| Hit Reaction | Near Miss Stops Rush | off | On = near misses can also turn back a rushing enemy. |
| Hit Reaction | Dodge Chance | 0.35 | If a hit doesn't send it to cover: chance of a side dash. |
| Hit Reaction | Flee Health Fraction / Flee Chance | 0.35 / 0.3 | Below this health it may run away, with this chance. |
| Cover | Shoot While Breaking Contact | on | Shoots back from the hip on the way. Needs sight of the target; never while sprinting or dashing. |
| Cover | Return Fire Delay | 0.2 s | How soon the first burst may start after breaking contact. |
| Cover | Break Contact Aim Error Degrees | 5° | Aim error while breaking contact (3° otherwise). |
| Cover | Cover Search Radius / Cover Samples | 1500 / 64 | How far it looks and how many spots it checks. With none found it backs off by Flee Distance. |
| Cover | Cover Hide Height | 100 | A spot counts when the target can't see this height above its floor. |
| Cover | Cover Min Target Distance | 450 | Ignores cover closer to the target than this. |
| Cover | Cover Max Path Factor | 1.6 | Longest walk to cover, times the search radius. |
| Cover | Crouch In Cover / Sprint To Cover | on / off | Sprint on = gets there faster but can't shoot on the way. |
| Cover | Cover Travel Timeout | 10 s | Gives up on reaching cover. |
| In Cover | Cover Settle Min / Max | 0.5 / 1.2 s | Pause before the first choice. |
| In Cover | **Cover Attack / Seek Group / Wait Weight** | 0.4 / 0.3 / 0.3 | How likely each choice is, compared with the others. With no friendly to join it attacks. |
| In Cover | **Cover Wait Min / Max** | 5 / 10 s | Length of a wait. |
| In Cover | Max Cover Waits | 1 | Waits allowed in one stay in cover. 0 = never waits. |
| Crouch | Fight Crouch Chance | 0.3 | While fighting, chance at each side step to crouch. 0 = never. |
| Crouch | Fight Crouch Time Min / Max | 2 / 4 s | How long it stays down. |
| Crouch | Group Wait Crouch Chance | 0.5 | Chance of crouching while waiting for the squad. |
| Flee | Flee Distance / Flee Spread Angle | 1200 / 70° | How far it runs and how far off straight away it may go. |
| Flee | Flee Max Duration | 3.5 s | Longest it keeps running. |
| Flee | Sprint When Fleeing | on | |

## Enemy body, rifle and speeds

| Setting | Where | Now |
|---|---|---|
| Max Health | BP_CoralisEnemy > Health | 150 |
| Hit Zones | BP_CoralisEnemy > Health | DA_HitZones_Humanoid |
| Behavior | BP_CoralisEnemy Class Defaults > Coralis\|AI | DA_EnemyBehavior_Soldier |
| Corpse Life Span | BP_CoralisEnemy Class Defaults > Coralis\|Death | 5 s |
| Fire Rate / Damage / Heat Per Shot | DA_EnemyRifle | 5 per s / 5 / 6 |
| Jog / Aim / Crouch / Sprint Speed | DA_EnemyMovement | 260 / 200 / 200 / 470 |
| Sprint Cancel Input Angle | DA_EnemyMovement | 180° (enemies may sprint in any direction) |
| Dodge Distance / Duration (their dash) | DA_EnemyMovement > Dodge | 600 cm / 1 s |

## Player health and death

| Setting | Where | Now | What it does |
|---|---|---|---|
| Max Health | BP_CoralisPlayer > Health | 100 | |
| Hit Zones | BP_CoralisPlayer > Health | DA_HitZones_Humanoid | Same zones as on enemies. |
| Regen Rate / Regen Delay | BP_CoralisPlayer > Health > Regeneration | 20 per s / 5 s | Health comes back this long after the last hit. Rate 0 = off. |
| Invulnerable | BP_CoralisPlayer > Health | off | For testing. |
| Ragdoll On Death / Ragdoll Profile Name | Class Defaults > Coralis\|Death | on / Ragdoll | |
| Corpse Life Span | Class Defaults > Coralis\|Death | 0 | 0 = the body stays. |
| Respawn Delay | Class Defaults > Coralis\|Death | 6 s | **Placeholder.** 0 = stays dead. The wave director cancels it while Respawn Dead At Wave End is on, and during a restart. |

A dead character can't move, fire or vent, and enemies stop targeting it.

## Health bar (BP_CoralisPlayer > Health HUD component)

A placeholder at the bottom left, separate from the weapon HUD.

| Setting | Now |
|---|---|
| Show Health Bar, Z Order | on, 5 |
| Style > Margin, Size, Border | (40, 40), 320 x 22, 2 |
| Style > Back / Fill / Low Color | black 65% / green / red |
| Style > Low Fraction | 0.35 |
| Style > Flash Color, Flash Duration | white, 0.15 s |
| Style > Screen Flash Color, Screen Flash Duration | dark red 18%, 0.35 s |
| Style > Font, Text Color | Bold 12, white |
| Style > Dead Text | YOU DIED |

---

# Building and economy

Between waves, players place pieces inside a build area. Pieces cost credits and stay until destroyed. Nothing can be sold.
The host decides every placement and every payment. A run that starts again removes all pieces and resets the credits.

## Controls (build mode)

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Enter or leave build mode | B | D-pad Up |
| Pick a piece | 1 / 2 / 3 | D-pad Left / Right |
| Turn the piece | Mouse wheel | LB / RB |
| Place | LMB | RT |
| Leave | RMB or B | LT or D-pad Up |

The preview is green where the piece can go and red where it can't; the panel says why. There is no shooting or aiming
in build mode. The input actions are `IA_Coralis_Build*`, mapped in both `IMC_Coralis` assets and assigned in
`DA_PlayerInput` > Actions > Building.

## Where to change what

| What | Asset |
|---|---|
| A piece's cost, health, size, limit, looks, how enemies treat it | `Content/Mechanics/Building/DA_Build_Cover`, `DA_Build_Turret`, `DA_Build_Decoy` |
| The turret's aim and gun | `DA_Build_Turret`; `Building/Turret/DA_TurretGun` (same settings as DA_PlasmaRifle) |
| Which pieces exist and the rules for placing them | `Content/Mechanics/Building/DA_BuildSettings` |
| Starting credits and everything that pays | `Content/Mechanics/Building/DA_Economy` |
| Where players may build | `BuildArea_CoreLoop` actor in `Lvl_CoreLoop` (move it or change the Area box extent; add more actors for more areas) |
| Which settings and economy assets a map uses | `BuildManager_CoreLoop` actor in `Lvl_CoreLoop` |
| Panel and the bars over pieces | `BP_CoralisPlayer` > Build HUD component > Style |

## Pieces

| Setting | Cover | Turret | Decoy |
|---|---|---|---|
| Cost | 50 | 150 | 40 |
| Max Count (whole squad; Max Count Per Player = off) | 12 | 4 | 3 |
| Size, depth x width x height (cm) | 100 x 300 x 100 | 150 x 150 x 175 | 50 x 70 x 180 |
| Max Health | 300 | 300 | 200 |
| Health Bar | once damaged | always | once damaged |
| Health Bar Offset (cm above the top) | 30 | 30 | 30 |
| Enemy Interest | Ignored | Target | Decoy |
| Enemy Interest Range (cm) | not used | 4000 | 5000 |

All pieces: Blocks Enemy Paths on, Blocks Camera off, Damageable By Players on, Damageable By Enemies on,
Duration 0 (stays until destroyed), View Height Share 0.85. Parts holds the meshes (none = a box of Size in Box Material).
Enemy Distance Offset (Target, now 0) makes enemies prefer players (positive) or the piece (negative).
**Decoy:** enemies in range shoot it unless a player is closer to them than it is; Decoy Switch Margin (50 cm) stops flickering.

## Turret (`DA_Build_Turret`)

| Setting | Now | What it does |
|---|---|---|
| Range | 2500 cm | |
| Turn Rate | 140°/s | |
| Min / Max Pitch | -25° / 40° | |
| Fire Angle Tolerance | 4° | Fires only while pointing this close to the target. |
| Aim Height Offset | 15 cm | |
| Retarget Interval / Switch Distance Advantage | 0.2 s / 300 cm | |
| Reaction Time | 0.4 s | From picking up a target to the first shot. |
| Sight Channel | Visibility | |
| Vent At Heat | 0.85 | Above 1 = never vents. |
| Yaw Pivot / Pitch Pivot / Muzzle | fitted to the model | Change only with a new model. |
| `DA_TurretGun` Damage / Fire Rate / Heat Per Shot | 3 / 5 per s / 6 | |
| `DA_TurretGun` Max Heat / Passive Cool Delay and Rate / Vent Cool Rate | 100 / 1 s, 35 per s / 55 per s | |
| `DA_TurretGun` Hip Spread / Range | 1.2° / 10000 cm | |

The turret never hurts players.

## Placing rules (`DA_BuildSettings`)

| Setting | Now | What it does |
|---|---|---|
| Pieces | cover, turret, decoy | Build menu order. The keys 1-3 pick the first three. |
| Only Between Waves / Only In Build Areas | on / on | Off = build during waves / anywhere. |
| Max Place Distance / Server Distance Tolerance | 800 / 200 cm | |
| Rotation Step | 15° | |
| Max Ground Slope / Max Ground Step | 20° / 20 cm | |
| Ground Search Height / Overlap Ground Clearance | 200 / 22 cm | |
| No Build Tag | NoBuild | Actors with this tag can't be built on. |
| Ground Channel | Visibility | |
| Place Cooldown | 0.3 s | |
| Ghost Material, Ghost Color Parameter, Valid / Invalid Color | M_BuildGhost, Color, green / red | The preview. |

**Build area:** the band players see in build mode follows the ground; Outline Height (30 cm) is set on the actor, colour
and line thickness on its Outline component. The box must reach down to the walkable ground inside the area.
**On the player:** Build component > Result Show Time (2 s) is how long the answer to a placement stays on the panel.
**Paths:** the map's navigation mesh updates at runtime (dynamic modifiers), so enemies walk round new pieces.
After moving level geometry, rebuild paths in the editor and save.

## Economy (`DA_Economy`)

| Setting | Now | What it does |
|---|---|---|
| Shared Credits | off | Off = each player earns and spends their own. On = one pot for the squad. |
| Starting Credits | 300 | |
| Kill Reward | 20 | |
| Kill Rewards By Enemy | empty | Other rewards for given enemy classes. The first entry that fits wins. |
| Headshot Multiplier | 1.5 | A kill whose last hit was to the head: 30 instead of 20. |
| Turret Kill Multiplier | 1.0 | A turret's kill pays its owner. 0 = pays nothing. |
| Turret Headshots Pay Extra | off | |
| Wave Reward / Wave Reward Increase | 100 / 0 | To every player when a wave is cleared (once into a shared pot). |

## Build panel (BP_CoralisPlayer > Build HUD component)

A placeholder at the bottom right: credits, recent gain, the pieces with cost and count, key hints and why the preview is red.

| Setting | Now |
|---|---|
| Show Build HUD | on |
| Style > Margin, Padding, Width | (40, 40), 12, 450 |
| Style > Gain Time | 1.5 s |
| Style > Colors | Back, Credits, Text, Selected, Selected Back, Unavailable, Problem, Gain |
| Style > Piece Bars | Width 80, Height 5, Max Distance 4000 cm, back / normal / low colour, Low Share 0.35 |
| Style > Text | fonts, credits and piece line formats, key hints, the reason texts |

---

# Waves

A placeholder for the game's wave flow, run by the **wave director** actor in the map. The host decides everything.
A countdown leads into wave 1. A wave's enemies arrive at random moments over the round, alone or as a group, at random
places away from the players. When all of them are dead, a countdown leads to the next wave. When the run is lost, it
starts again from wave 1 with every player respawned.

## DA_Waves_CoreLoop (`Content/Mechanics/Data/DA_Waves_CoreLoop`)

Edits apply from the next wave.

| Group | Setting | Now | What it does |
|---|---|---|---|
| Enemies | Enemy Class | BP_CoralisEnemy | What spawns. |
| Wave Size | First Wave Enemies | 5 | |
| Wave Size | First Wave Increase / Increase Growth | 2 / 1 | Wave 2 adds this many, and each later step adds that much more: 5, 7, 10, 14, 19. Growth 0 = same step every wave. |
| Wave Size | Max Enemies Per Wave | 30 | |
| Wave Size | Fixed Wave Counts | empty | If filled, used for the first waves in order; the formula takes over after them. |
| Timing | First Wave Delay | 5 s | Countdown before wave 1, also after a restart. |
| Timing | Time Between Waves | 15 s | Countdown after the last enemy dies. With building only between waves, this is the build time. |
| Timing | Round Duration | 60 s | **The game round:** a wave's arrivals are spread over this time, one at a random moment in each equal slice. |
| Timing | Max First Spawn Delay | 3 s | The first enemy arrives within this time. |
| Timing | Min Time Between Spawns | 1 s | |
| Timing | Max Empty Time | 1 s | With nobody left to fight and more to come, the next arrives within this time. 0 = keep the schedule. |
| Spawn Location | **Min Distance From Players** | 2000 cm | No enemy appears closer than this to a living player. |
| Spawn Location | Max Distance From Players | 0 | Furthest from the nearest living player. 0 = no limit. |
| Spawn Location | Spawn Radius | 6000 cm | Area around the director actor. Only places that can be walked to from it are used. |
| Spawn Location | Prefer Out Of Sight | on | Avoids places a player can see, if another one turns up. |
| Spawn Location | Min Distance From Other Enemies | 300 cm | |
| Spawn Location | Spawn Attempts / Spawn Retry Delay | 48 / 1 s | Places tried per enemy, and the wait if none fits. The distance rules are never relaxed. |
| Groups | **Group Chance** | 0.35 | Chance that an arrival is a group. 0 = always alone, 1 = always groups. |
| Groups | **Group Size Min / Max** | 2 / 4 | Enemies in a group. The last group of a wave may be smaller. |
| Groups | Group Spawn Radius / Group Member Spacing | 600 / 150 | How tightly a group appears. The distance-from-players rule holds for every member. |
| Groups | Groups Fight As Squad | on | The group shares a target, moves together and rushes together. Squad Max Size doesn't cap a spawned group. |
| Death | Restart Rule | Whole Squad Down | When the run goes back to wave 1. Whole Squad Down (alone: when you die), Any Player Dies, or Never. |
| Death | Restart Delay | 5 s | Time from the losing death to the restart. |
| Death | Respawn Dead At Wave End | on | A dead player waits until the wave is cleared. Off = the player's own Respawn Delay. |

**Wave director actor:** Settings (which wave asset), Start Automatically (on). The spawn area is centred on the actor,
so keep it on walkable ground. The map needs a navigation mesh over the whole area.

## Wave panel (BP_CoralisPlayer > Wave HUD component)

A placeholder at the top left: wave number, enemies remaining (including those still to arrive), the countdown to the
next wave or restart, and a note for a player waiting to return.

| Setting | Now |
|---|---|
| Show Wave Panel, Z Order | on, 5 |
| Style > Margin, Padding, Width | (40, 40), 12, 340 |
| Style > Back / Title / Text Color | black 55% / white / light grey |
| Style > Title Font, Font | Bold 18, Regular 13 |
| Style > Title / Remaining Text | WAVE {0} / Enemies remaining: {0} |
| Style > First Wave / Next Wave Text | First wave in {0} / Wave cleared. Next wave in {0} |
| Style > Restart / Waiting Text | Run lost. Restarting in {0} / You return when the wave is cleared |

## Menus (`Content/Mechanics/DA_Menus`)

The main menu and pause menu widgets are `WBP_MainMenu` and `WBP_PauseMenu` in `Content/UI`, used as they are. Our code
shows them, finds their buttons **by name** and takes those buttons over: whatever the widget itself does on a click of
a taken-over button is removed. Renaming one of these buttons breaks its link (a warning goes to the log); change the
name in `DA_Menus` to match. Options, Settings and Controls are not hooked up to anything of ours.

- The game starts in `Content/Mechanics/Maps/Lvl_CoralisMainMenu` (Project Settings > Maps & Modes > Game Default Map).
  The **MainMenu** actor in that map shows the menu.
- A map gets the pause menu from a **Coralis Pause Menu** actor with `DA_Menus` in its Settings. `Lvl_CoreLoop` has one
  (**PauseMenu_CoreLoop**).
- Keys: `Content/Mechanics/Input/IMC_Coralis_Menu` (P, Escape, gamepad Menu/Start). In the editor, Escape stops the play
  session, so test with P. `IA_Coralis_Pause` needs **Trigger When Paused** on.
- Alone, the game pauses while the menu is open. With two or more players nothing pauses: the player with the menu open
  stands still, can still be hurt, and the others play on. If someone joins a paused game, it should resume.
- Opening the menu lets go of held fire, aim, sprint and build mode.
- There is no menu for hosting or joining a game. If the host goes to the main menu, connected players are sent to the
  main menu too.

| Setting | Now | What it does |
|---|---|---|
| Pause Menu Class / Main Menu Class | WBP_PauseMenu / WBP_MainMenu | The widgets shown. |
| Pause Action, Pause Mapping Context, Priority | IA_Coralis_Pause, IMC_Coralis_Menu, 10 | What opens and closes the pause menu. |
| Continue / Main Menu Button Name | Btn_Continue / Btn_MainMenu | Pause menu buttons. Continue also gets the keyboard and gamepad focus. |
| Play / Quit Button Name | Btn_Play / Btn_Quit | Main menu buttons. |
| Play Level / Main Menu Level | Lvl_CoreLoop / Lvl_CoralisMainMenu | Where Play and Main Menu go. |
| Pause When Alone | on | Off = the game never pauses. |
| Pause Menu Z Order / Main Menu Z Order | 100 / 0 | Higher is drawn on top. |
