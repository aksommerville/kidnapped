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
 - 2026-12-08 T 
 - 2026-12-09 W 
 - 2026-12-10 R 
 - 2026-12-11 F Ideally finish by EOD. I want Saturday for refreshing the cab before the COGG party, and Sunday for tweaking anything that rises from that.
 - 2026-12-12 S COGG Christmas Party. Try hard to be finished before that so we can show it off there.
 - 2026-12-13 U Submit before EOD.
 - 2026-12-14 M Jam ends at 13:00. It's a Monday but I'll be off work. Can use this morning for final emergency fixes.

## TODO

 - [x] Sound effects.
 - [x] Include a "warp home" option in the System menu in case a user improbably gets stuck behind a pushable. That warping should also kill the pushables.
 - [x] Make the transistor show up better on pause modal; its leads blend in with the paper.
 - [x] Before committing Accuse, ask the player to confirm too many times.
 - [x] Can we make the clues page scroll? Currently limiting suspects to 16 but I'd love to go to 20 for the hardest setting.
 - - Actually I think we need this either way. At 16, I did reach the bottom line of the clues page.
 - - So then we can also use larger text and add some space between them. Or alternate colors (I guess we ought to be doing that already...)
 - [x] System page in pause modal. Warp home, main menu, quit. Audio levels? Input? Cheats?
 - [x] What if we generate the map from scratch instead of stitching resources? Would need neighbor-join logic but that's not a big deal. ...DECLINE, no need.
 - [ ] Make more map options, and pretty world graphics.
 - [ ] Refine clues, esp re bald and barefoot: "The kidnapper is not wearing none shoes."
 - [ ] Can we prevent garbage clues from repeating within one session?
 - [ ] Randomize suspect colors a little, and make them prettier.
 - [ ] More options for suspect tiles. Currently only using 1/4 of available.
 - [ ] We can add extra "clue" commands to the fruit sprites, up to 16 each. Just to shake them up.
 - [ ] Double-check all clues. Must be correct, unique, and googleable.
 - [ ] Nuns say "I don't want it" when you try to give them something. Which violates their vow of silence. Can we do a 3rd-person dialogue instead like "She can't take that, due to vow of poverty".
 - [ ] Pick up fruit while it's falling.
 - [ ] Difficulty 4 is currently too sparse. Probly be ok once we can up the suspect count? Drop to 4x3 if needed.
 - [ ] We're declining to spawn fruit when there's already something falling. Is that really necessary?
 - [ ] Visual feedback picking up thing.
 - [ ] I don't like the pencil-vs-eraser in suspects page. Make it travel less for the transition.
 - [ ] Have B also dismiss dialogue.
 - [ ] Ensure pause can't be summoned at gameover or hello.
 - [ ] When the chalkboard gets rewritten, can we blank it briefly?
 - [ ] Allow pause to spawn when a dialogue is present but dismissing. Comes up a lot when somebody asks for a fruit and you move too fast.
 - [ ] If you can reach a guy for talking, you must be able to reach him for giving! Giving should check the hero's focus action first.
 - [ ] Sound effect for deleting character in text modal.
