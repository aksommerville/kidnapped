/* whodun.h
 * Model for the core puzzle:
 *  - A bunch of suspects who are also witnesses.
 *  - Each suspect has certain identifiable properties, like hair color.
 *  - The witnesses give clues that eliminate other suspects.
 *  - The full set of clues always suffices to reduce the suspect pool to one.
 */
 
#ifndef WHODUN_H
#define WHODUN_H

struct game;

#define PROP_HAIRCOLOR  0 /* NONE,BLACK,WHITE,BROWN,YELLOW */
#define PROP_SHIRTCOLOR 1 /* BLACK,WHITE,BROWN,BLUE,RED,GREEN,YELLOW */
#define PROP_PANTSCOLOR 2 /* BLACK,WHITE,BROWN,BLUE,RED,GREEN,YELLOW */
#define PROP_SHOESCOLOR 3 /* NONE,BLACK,WHITE,BROWN,BLUE,RED,GREEN,YELLOW */
#define PROP_BUILD      4
#define PROP_GENDER     5
#define PROP_HONESTY    6
#define PROP_LIMIT      7

#define GENDER_FEMALE 0
#define GENDER_MALE   1

#define BUILD_SKINNY 0
#define BUILD_FAT    1

#define HONESTY_TRUTH 0
#define HONESTY_LIES  1

// Same COLOR constants for the appropriate properties, but they aren't necessarily all applicable.
#define COLOR_NONE   0
#define COLOR_BLACK  1
#define COLOR_WHITE  2
#define COLOR_BROWN  3
#define COLOR_BLUE   4
#define COLOR_RED    5
#define COLOR_GREEN  6
#define COLOR_YELLOW 7

#define CLUE_LIMIT 2

// (suspectid>0) tells some property of another suspect. For establishing my honesty, or possibly his.
#define SUSPECTID_CULPRIT -1 /* Describe a property of the culprit. This is the usual case. */
#define SUSPECTID_FACT    -2 /* Tell a plain fact about the world. For establishing honesty, or maybe as filler. */
#define SUSPECTID_STATIC  -3 /* Just a canned string; (propid) is strix. */

#define TRICK_NONE      0 /* Just tell me the clue. */
#define TRICK_BRIBE     1 /* Must give me something first. qual=spriteid */
#define TRICK_ELSEWHERE 2 /* Must meet me somewhere else at an appointed time. */
#define TRICK_SILENCE   3 /* I don't speak; you need to wheel a chalkboard to me. */
#define TRICK_ABROADISH 4 /* I don't speak English. qual=(nonce*6)+position */
#define TRICK_ENTANGLED 5 /* My clue should be delivered by two different sprites. */
#define TRICK_MUFFLE    6 /* Must cut off my candy supply before you can understand me. */
#define TRICK_SLEEP     7 /* Must enter my dream. */

struct whodun_clue {
  int suspectid;
  int propid;
  int value;
  int negative;
};

struct whodun_suspect {

  int suspectid; // >0, and unique within the whodun.
  int name; // strings:1
  uint8_t tileid; // In the whodun's dynamic tilesheet. Pre-colored.
  int propv[PROP_LIMIT];

  struct whodun_clue cluev[CLUE_LIMIT];
  int cluec;
  
  int trick;
  int trick_qual;
  int satisfied; // Nonzero if we're ready, depending on (trick).
  int visited; // Hero has spoken to me.
  int crossout; // Player ruled me out.
};

struct whodun {
  int texid;
  struct whodun_suspect *suspectv;
  int suspectc,suspecta;
  int culprit; // suspectid
};

struct whodun_config {
  int suspectc; // 2..46. The suspects page can show 24 but it's tight. Recommended limit 21.
  int use_liars;
};

void whodun_del(struct whodun *whodun);

struct whodun *whodun_new(const struct whodun_config *config);

struct whodun_suspect *whodun_suspect_by_id(struct whodun *whodun,int suspectid);
int whodun_count_unvisited_suspects(const struct whodun *whodun);

/* Produce some text ready for display, for a given speaker.
 * (variation) depends on (speaker->trick):
 *  - TRICK_ENTANGLED: 0 or 1, deliver the evens or the odds.
 *  - TRICK_ELSEWHERE: 0 if in the unsafe position or 1 if ready to talk.
 *  - TRICK_SILENCE: 0 for the silence text (empty string), or 1 for what we write on the chalkboard.
 * We might need (game) if the trick has external context.
 * If the speaker has multiple clues, they get concatenated sensibly.
 */
int whodun_compose_text(
  char *dst,int dsta,
  struct whodun *whodun,
  const struct whodun_suspect *speaker,
  int variation,
  const struct game *game
);

int abroadish_encode(char *dst,int dsta,const char *src,int srcc,int seed);

#endif
