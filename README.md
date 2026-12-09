# Kidnapped!

Requires [Egg v2](https://github.com/aksommerville/egg2) to build.

2026-12-01 Uplifting Jam #10, theme "PUNS".

Dot is a private detective tasked with determining who napped the baby goat.
The core game is an elimination puzzle, eg "the kidnapper is not wearing a blue shirt".
Every witness is also a suspect.
Open world, Zelda style.
Randomly generated scenario, hopefully very replayable.

What I'm picturing is pretty ambitious. So get the outerworld and core puzzle working good, before diving in to all the gags.

## Timeline

 - 2026-12-01 T Jam begins.
 - 2026-12-02 W 
 - 2026-12-03 R 
 - 2026-12-04 F The bare-minimum elimination puzzle works. Feeling good, we can make something fancy with this.
 - 2026-12-05 S 
 - 2026-12-06 U Last off day before targetted completion. Hopefully we're close to feature complete by EOD.
 - 2026-12-07 M Could call it done here, tho some things are still painfully lacking, eg sound effects.
 - 2026-12-08 T Tightened down even further. It's shippable now but still needs some graphics work and lil tweaks.
 - 2026-12-09 W 
 - 2026-12-10 R 
 - 2026-12-11 F Ideally finish by EOD. I want Saturday for refreshing the cab before the COGG party, and Sunday for tweaking anything that rises from that.
 - 2026-12-12 S COGG Christmas Party. Try hard to be finished before that so we can show it off there.
 - 2026-12-13 U Submit before EOD.
 - 2026-12-14 M Jam ends at 13:00. It's a Monday but I'll be off work. Can use this morning for final emergency fixes.

## TODO

 - [x] !!! 0x6b193223 dif=5. One of the quantum doppelgangers ended up blocking a door.
 - - Forcing to proper cell positions should fix it; right now they're continuous.
 - [ ] Make more map options, and pretty world graphics.
 - [x] Refine clues, esp re bald and barefoot: "The kidnapper is not wearing none shoes."
 - [x] Can we prevent garbage clues from repeating within one session?
 - [x] Randomize suspect colors a little, and make them prettier.
 - [x] More options for suspect tiles. Currently only using 1/4 of available.
 - [x] Prefer useful suspects for all tricks. Some are willy-nilly right now.
 - [x] We can add extra "clue" commands to the fruit sprites, up to 16 each. Just to shake them up.
 - [x] Double-check all clues. Must be correct, unique, and googleable.
 - [ ] Nuns say "I don't want it" when you try to give them something. Which violates their vow of silence. Can we do a 3rd-person dialogue instead like "She can't take that, due to vow of poverty".
 - [ ] Pick up fruit while it's falling.
 - [ ] We're declining to spawn fruit when there's already something falling. Is that really necessary?
 - [ ] Visual feedback picking up thing.
 - [ ] I don't like the pencil-vs-eraser in suspects page. Make it travel less for the transition.
 - [x] Have B also dismiss dialogue.
 - [ ] When the chalkboard gets rewritten, can we blank it briefly?
 - [ ] Allow pause to spawn when a dialogue is present but dismissing. Comes up a lot when somebody asks for a fruit and you move too fast.
 - [ ] If you can reach a guy for talking, you must be able to reach him for giving! Giving should check the hero's focus action first.
 - [ ] Sound effect for deleting character in text modal.
