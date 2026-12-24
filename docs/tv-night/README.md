# TV Night

## Optional Knob packs

**Whatever You Do, Don’t Ping** takes 1–5 phones. **Three Moves to Scrap** takes 1–4, with computer pilots filling empty places. Both packs live outside the default distribution. The Node previews below are separate. Installed packs run on the Knob.

From the repository root with the usual pack build tools and npm dependencies installed, run

```sh
docs/tv-night/packs/build
docs/tv-night/packs/check
docs/tv-night/packs/check --play
```

The checks need `build/packs/console.pack`. Run `tools/pack console` first if it is missing. The last command starts a simulator with a separate card. Open the [dial](http://localhost:8754/dial), [TV](http://localhost:8754/?big-screen) and [player](http://localhost:8754/) in separate browser profiles. Use a fresh profile per player.

To try either pack on hardware, follow the [SDK installation instructions](../game-sdk.md#install-a-pack) with `build/tv-night/ping.pack` or `build/tv-night/scrap.pack`. Open the Knob address with `/?big-screen` on the TV and tap to enable sound. Join on each phone using the table code, then join the crew or draw a droid. Start on the Knob or use the marshal controls.

The simulator currently keeps the game clock running while the Knob hold menu is open. Verify pause behaviour and loading times on hardware before wider release.

## Three Moves to Scrap

![Jackknife flips Shredder in the Foundry](poster.jpg)

**One to four players.** The best moment is the second after you press Lock in. You see where the Bailiff is heading. You remember what you put in slot three. You have just enough time to say “Oh, no.”

## Play the draft

From the repository root, run `node docs/tv-night/server.mjs --lan` on the Mac. Node 22 or later is sufficient. No install or build step. Omit `--lan` to play on the Mac alone. Use a trusted home network. Anyone who can reach the server can take a free seat. Stop it with Ctrl-C.

1. Open [the host](http://127.0.0.1:8731) on the Mac. Mirror it to the TV or open the printed network address without `/play` in a TV browser.
2. On each phone on the same Wi-Fi, open the address ending in `/play` shown in the lobby. Tap **Draw a droid**. Leave the Mac unseated for private play. The Mac starts and resets the match.
3. Start the fight. Spare seats get computer drivers. **Play solo** gives you one random droid and shows controls beside the arena.
4. Queue three actions. Undo removes the last. Lock in to commit. Your phone holds the sequence until you lock. The TV only shows who is ready. After 90 seconds in the first round and 45 seconds thereafter the computer programmes any missing sequences for that round.

The **Other games** button opens the three illustrated pitches below. The arena and submarine are playable. The railway and kitchen are design sketches. It runs separately from the Knob firmware and serves one in-memory match per game. Run `node docs/tv-night/test.mjs` to check the rules.

## The Foundry

Each command slot previews where you’ll finish and which way you’ll face if rivals hold still. In solo play the arena also marks those stops in gold and the latest weapon’s reach in turquoise. With phones the forecast stays private. Red numbers on the arena mark the Bailiff’s actual route. Turn left or right to pivot in place, reverse to back up one square without turning, or boost up to two squares ahead. A boost can still fall into a pit on the first square. After lock-in, watch the NEXT labels on the TV.


Each droid starts with eight hit points. Look at the **TV** for the board, your facing arrow and the Bailiff’s numbered route. A direction turns you and moves you one square. You can turn against a wall or another droid. A square occupied at the start of a beat stays blocked for movement. Two players trying for the same square both stop.

Every beat resolves movement, then weapons, then the house machine. First strike rotates through the roster each beat. A shove can spoil an attack. Pits swallow a droid immediately. Brace blocks player attacks for one beat and cuts a house hit from four damage to one. After round five the furnace takes one hit point from everyone at the end of each round. The last surviving player wins. If everyone goes at once the match is a draw.

| Droid | Weapon | A move worth trying |
| --- | --- | --- |
| Jackknife | Flip the droid ahead up to two squares, dealing two damage. | Sit beside a pit lane. Let someone turn into it, then launch them. |
| Bulwark | Plough one square for two damage. The front plate reduces a head-on hit to one. | Face down the torch and push its owner into a marked red square. |
| Spitfire | Weld the first machine in a straight line up to three squares away for three damage. | Fire across a pit. A steel plate can stop you, an empty hole can’t. |
| Shredder | Spin for two damage to all eight neighbours. | Slip between two rivals while they aim at each other. |
| The Bailiff | Indestructible house machine. Crush and swap places with whoever is still standing in its way. | The target is chosen before anyone moves. Make sure somebody else is there when it arrives. |

For example, line up Jackknife on the left of a rival with a pit beyond it. Queue **East → Flip → Brace**. The occupied square stops the move but lines up the wedge. If your neighbour stays put they go down the hole. If they dodge, the wedge catches air. If they braced, you’ve both just wasted a beat.

![The express, the salvage sub and the Paris kitchen](ideas.jpg)

## Wrong Side of the Tracks · 2–6

A runaway wedding express is crossing the Alps. The TV tracks the whole train through a clockwork model railway. Each phone controls one colour of points, a crossing gate or a drawbridge. Nobody has a private map.

**First minute.** The engine clears the fork. The green player changes the points before the last coach passes. The camera pulls back. The bride is hurtling towards the church, the groom towards a sawmill. Can you bring the two tracks back together? Score one bell for each carriage delivered before noon. The wedding couple have to arrive on the same train.

## Whatever You Do, Don’t Ping · 2–5

A salvage sub descends into a wreck. The entire television is its porthole. The phones run the rudder, ballast, propeller, claw and sonar, combining jobs for smaller crews. The Knob could be the sonar button in a hardware version.

**First dive.** Ping once. For three seconds you see a ship’s bell, a gap in the hull and a tentacle. Now it’s black. The helmsman remembers the angle. The ballast operator remembers the depth. The claw operator is absolutely certain they can hear the bell. A second ping will settle the argument and bring the squid closer. Surface with three treasures. A fourth doubles the haul if you get home.

## Crêpe Expectations · 3–8

A Paris kitchen spans the television. The batter station, pans, toppings and pass form a relay. Hold to build throwing power, release to lob, tap to catch. Each phone operates just its own station. Everyone can see a bad throw coming.

**First service.** A crêpe sticks to the ceiling. The pastry chef has already started its replacement. The ceiling begins to wobble. Can you catch both, add the right fruit and serve a double stack? Every correct order adds a floor to the celebration cake. After ninety seconds the waiter carries it through the swinging doors. Players swap jobs for dessert.

## Play the Meridian dive

Use the same server. Open [the submarine](http://127.0.0.1:8731/dive) on the Mac. Mirror the Mac or open the network address ending in `/dive` on a television. Enable sound on the TV if playing there. Before the captain starts, up to five people can open the lobby’s `/crew` link on their phones and tap **Join crew**. The crew divides the five stations between them. The host can always cover a missing station.

You have 150 seconds, three hull plates and a gold targeting ring. Ping to reveal all four treasures for three seconds. Count the dots to move the sight over one, then grab. The positions change on every dive. Ping costs 42 noise, steering costs 3 per step and a successful grab costs 14. The quiet searchlight reveals only nearby treasure and needs 12 seconds to recharge.

When noise reaches 100%, take your hands off the controls. The eye watches for just over five seconds. A command during its visit costs a hull plate. When the creature leaves, noise resets. Recover three treasures and surface for 300 points or risk all four for 800. Lose the hull or run out of air and the haul is lost.

The Mac keys are arrows to steer, **P** to ping, **L** for light, **Space** to grab and **S** to surface. On phones use the labelled controls. No microphone is involved.
