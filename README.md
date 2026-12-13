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
 - 2026-12-09 W Published.
 - 2026-12-10 R 
 - 2026-12-11 F 
 - 2026-12-12 S 
 - 2026-12-13 U 
 - 2026-12-14 M Jam ends at 13:00.
 
## TODO

Lots of great feedback from the COGG party, and I bet we can knock out most of this before closing.

- [x] Default to 2 peppers rather than 3.
- [x] Some kind of indication at the start like "If this is too hard, you can return to the intro via pause modal and reduce your peppers."
- [x] Messaging at gameover about "If you play again, it's a whole new puzzle."
- [x] Report time and difficulty at gameover.
- [x] Can we monospace the clues and force quantum clues next to each other?
- - Forcing the quantum clues adjacent would be tricky. We're not recording suspectid. Could look it up, but it would be messy. I think no.
- [x] How about showing the witness next to each clue? ...too complicated, and space is dear.
- [x] Limit Abroadish position based on difficulty. Use the full 6 only at 4 peppers, and start with only the first position.
- [x] Draw entangled witnesses as alternate rows instead of low alpha.
- [x] Some loud hint in the first room letting you know that pause exists.
- [x] Shorten rendez-vous time if they look near completion.
- [x] Change the Abroadish sign a little: Don't say "accent", it's a false hint. Something like "If you meet someone from Abroad, greet them with 'Hurgle epsti lemma laka orphit.'"
- [x] "OK, close enough" from the Password Troll if you omit the article. ...actually no. He doesn't speak on successes, that would be weird.
- [x] Sometimes the elsewhere witness doesn't appear hiding behind the tree initially. What gives?
- - I swear I've seen it, but can't get it to repro, nor can I see any way this might happen. Oh well, the gag still works if we don't see that preview.
- [x] Spamming shake on a tree causes the animation to restart and delays appearance of the fruit. Can we have the fruit appear mid-spam?
- [x] Review the thing clues again, ensure googlability.
- - A few dicey ones remain, if you're depending entirely on google, but I think they're all tractable.
- - The set of items is small enough that brute force is a perfectly reasonable option.
