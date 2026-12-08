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
 - 2026-12-07 M 
 - 2026-12-08 T 
 - 2026-12-09 W 
 - 2026-12-10 R 
 - 2026-12-11 F Ideally finish by EOD. I want Saturday for refreshing the cab before the COGG party, and Sunday for tweaking anything that rises from that.
 - 2026-12-12 S COGG Christmas Party. Try hard to be finished before that so we can show it off there.
 - 2026-12-13 U Submit before EOD.
 - 2026-12-14 M Jam ends at 13:00. It's a Monday but I'll be off work. Can use this morning for final emergency fixes.

## TODO

 - Necessary before Gags.
 - [x] Fruit-bearing trees. Inventory.
 - [x] Collect inventory.
 - [x] Use inventory via pause modal.
 - [x] Clock.
 - [x] Enum-input modal.
 - [x] Text-input modal.
 - [x] Ensure a sprite can be both pushable and actionable, the chalkboard will be both. Pretty sure that's not possible yet.
 - - ...second-chance trigger works but no visible indicator. ...just a matter of dropping one "else".

 - Gags.
 - [x] Randomly-generated labyrinth with its map printed on the floor. ...DECLINE. This is a great gag, but Kidnapped isn't the game for it.
 - [x] Password troll.
 - [x] Nuns, vow of silence.
 - [x] Tourists from Abroad, encrypted text.
 - [x] Shy witnesses, must meet them at an appointed place and time.
 - [x] Quantumly entangled witnesses.
 - [x] Winner of a lifetime supply of candy; you have to cut off the supply to understand him. ...DECLINE, too complicated.
 - [x] Bribes with silly trivia hints. eg "I want the chief export of Madagascar."
 - [x] Mind-meld sleeping witnesses. ...DECLINE, not even sure how to go about it.
 
 - Necessary but any order.
 - [x] !!! Got a scenario with two suspects missing. I bet `force_legal_position` is to blame somehow. There was just one nun. ...we were letting them start OOB topwise.
 - [x] Password troll does not appear to be walking forward corridors. I only see him at leaf rooms, even when a corridor exists. Random seed 0x4ffc9478
 - [x] !!! When a chalkboard changes from fruit to its proper self, you're stuck if you overlap it.
 - [x] Elsewhere witnesses aren't showing up in the suspects list after the first visit. They should.
 - [x] Also I think writing should count as a visit for the nuns.
 - [x] I don't think we need to spawn Dot on the middle screen. Wouldn't a random screen be ok?
 - [x] Victim.
 - [x] Static signs, esp to describe gags.
 - [x] Hello modal. Choose difficulty.
 - [x] Redundant clues, maybe nix some gags, and world size, per difficulty.
 - [x] Gameover modal.
 - - Start the same, win or lose: Stop the music, show Dot pointing at the arrestee, and wait a beat.
 - [ ] Sound effects.
 - [ ] It's easy to push things such that you can't get them back out, or even to block off doorways sometimes. Need to mitigate somehow.
 - - [x] Anything pushable should be spawned from some machine, and spawning kills the previous one.
 - - [x] Better yet: Have chalkboards grow on trees. But unlike Thing Trees, they'll kill the previous instead of declining to drop one.
 - - [ ] Include a "warp home" option in the System menu in case a user improbably gets stuck behind a pushable. That warping should also kill the pushables.
 
 - Nice to have.
 - [ ] Before committing Accuse, ask the player to confirm too many times.
 - [ ] Can we make the clues page scroll? Currently limiting suspects to 16 but I'd love to go to 20 for the hardest setting.
 - - Actually I think we need this either way. At 16, I did reach the bottom line of the clues page.
 - [ ] System page in pause modal. Warp home, main menu, quit. Audio levels? Input? Cheats?
 - [ ] What if we generate the map from scratch instead of stitching resources? Would need neighbor-join logic but that's not a big deal.
 - [ ] Refine clues, esp re bald and barefoot: "The kidnapper is not wearing none shoes."
 - [ ] Can we prevent garbage clues from repeating within one session?
 - [ ] Randomize suspect colors a little, and make them prettier.
 - [ ] More options for suspect tiles. Currently only using 1/4 of available.
 - [ ] We can add extra "clue" commands to the fruit sprites, up to 16 each. Just to shake them up.
 - [x] Remove defunct clues when they're replaced. Bribe gag. Probably Elsewhere will do it too.
 - [x] What if we made map cells bigger, and then show the actual suspects and trees on that cell?
 - - Would address a kind of painful bit that always happens at the end: "OK, it's Frank! Now where the hell was he...."
 - - Tho I'm not certain that that challenge shouldn't be considered part of the game.
 - [ ] Nuns say "I don't want it" when you try to give them something. Which violates their vow of silence. Can we do a 3rd-person dialogue instead like "She can't take that, due to vow of poverty".
