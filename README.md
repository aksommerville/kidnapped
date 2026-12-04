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
 - 2026-12-04 F 
 - 2026-12-05 S 
 - 2026-12-06 U 
 - 2026-12-07 M 
 - 2026-12-08 T 
 - 2026-12-09 W 
 - 2026-12-10 R 
 - 2026-12-11 F 
 - 2026-12-12 S COGG Christmas Party. Try hard to be finished before that so we can show it off there.
 - 2026-12-13 U Submit before EOD.
 - 2026-12-14 M Jam ends at 13:00. It's a Monday but I'll be off work. Can use this morning for final emergency fixes.

## TODO

 - Gags
 - [ ] Randomly-generated labyrinth with its map printed on the floor.
 - [ ] Password troll.
 - [ ] Nuns, vow of silence.
 - [ ] Tourists from Abroad, encrypted text.
 - [ ] Shy witnesses, must meet them at an appointed place and time.
 - [ ] Quantumly entangled witnesses.
 - [ ] Winner of a lifetime supply of candy; you have to cut off the supply to understand him.
 - [ ] Bribes with silly trivia hints. eg "I want the chief export of Madagascar."
 - [ ] Mind-meld sleeping witnesses.
 
 - Core Puzzle
 - [x] Suspect graphics.
 - [x] Clues dialogue.
 - [x] Generate the elimination puzzle. Ensure it's always possible etc.
 
 - Outerworld
 - [x] Fixed camera but pans continuously as you approach an edge. Would that work? Try it out. ...heck yeah, looks great
 - [x] Generate world map randomly. Maybe compose maps in editor and stitch together a la Plunder Squad?
 - [x] Generic sprites.
 - [x] Hero sprite.
 - [x] Trigger dialogue etc.
 - [ ] What if we generate the map from scratch instead of stitching resources? Would need neighbor-join logic but that's not a big deal.
 - [ ] Fruit-bearing trees. Inventory.
 - [ ] Victim, and trigger completion.
 - [x] Instead of telling the victim who done it, trigger completion from the pause menu while looking at the suspect.
 
 - [x] Dialogue modal.
 - [ ] Pause modal.
 - - [x] Visited suspects. With properties and crossing-off.
 - - [x] Auto-generated map.
 - - [x] All clues.
 - - [ ] Inventory.
 - - [ ] System: Main menu, quit. Audio levels? Input? Cheats?
 - [ ] Hello modal. Choose difficulty.
 - [x] Music.
 - [ ] Sound effects.
 - [ ] It's easy to push things such that you can't get them back out, or even to block off doorways sometimes. Need to mitigate somehow.
 - [ ] "The kidnapper is not wearing none shoes."
 - [ ] Randomize suspect colors a little, and make them prettier.
 - [x] Second-chance context trigger if nothing armed.
 - [x] Suspects page: Do a 2-dimensional layout of suspects.
 - [x] Preserve page selection in pause modal across visits.
