# Changelog

## 1.2.1

Fixed
- Cargo drones and crew slid along straight lines through crates, parked ships and each other. They now plan a way around
  whatever is there, wait a moment if you or somebody else steps in front of them, then go around.
- You and your companion could walk through parked ships and people inside a base. Not any more.

## 1.2

Added
- Space bases at every star that you can dock at and walk around in: hangar, market, contracts desk, shipwright, crew,
  canteen and a window over the planet. Bases around dark stars are abandoned until you relight the star.
- Your own space base: craft a Base Core, unfold it in open space, and build on it. Drone Bays send ore to the Vault.
- Asteroids and a ship laser, traffic around bases, and wraiths near dark stars (none with enemies off).
- Ship upgrades you can see, and six paint jobs.
- The ring run, a timed course around every trading base.
- Distress calls from stranded haulers.
- Every base pays double for one thing at a time, shown on the star map.
- From the ground you can see the base in orbit and ships passing. Hot meals at the canteen.
- Shuttles between lit stars, contracts that take you to other bases, and warden patrols that turn back raids.
- Building kits: cabin, glass dome, deck and bridge. Clear panes.

Fixed
- About one new journey in ten began with you wedged in a block, unable to move.
- 1.1 drew every unlit cave wall in view distance, which cost it about ten frames a second. Now only those nearby.
- Play-test screenshots are written in the background instead of holding up a frame.
- "Scan new creatures" errands say how, and point out the animals.

Saves from 1.0 and 1.1 load in 1.2.

## 1.1

Fixed
- Shades more than 26 blocks away could hurt you from any distance, through solid rock. They now have to be beside you with
  a clear line. `./build/lin/sk 1 reach` guards this.
- Your own beam could break your Spire while you defended it in a raid.
- The tutorial asked for a recipe that was on another crafting tab, and long recipe lists ran into the footer.

Added
- Enemy outlines, name tags, silhouettes through walls, a radar, a callout in words, and a warning flash before Wisps fire.
- Planet map (N) that fills in as you explore, with waypoints.
- Companions you can feed, ride and fight beside.
- Waystations with trading, three pieces of gear, star charts and errands.
- Star shards that fall from the sky, glowcap caves and geodes.
- Doors, bunks to sleep in, and three coloured lamps.
- Creative mode.
- A new icon.

Saves from 1.0 load in 1.1.

## 1.0

First release.
