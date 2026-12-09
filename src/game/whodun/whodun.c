#include "game/kidnapped.h"

#define SUSPECT_LIMIT 50

int whodun_generate_texture(struct whodun *whodun);

/* Delete.
 */
 
void whodun_del(struct whodun *whodun) {
  if (!whodun) return;
  egg_texture_del(whodun->texid);
  if (whodun->suspectv) free(whodun->suspectv);
  free(whodun);
}

/* ID of any property where these two don't match.
 */
 
static int whodun_any_different_prop(const struct whodun_suspect *a,const struct whodun_suspect *b) {
  int candidatev[PROP_LIMIT]={0};
  int candidatec=0;
  int i=PROP_LIMIT;
  while (i-->0) if (a->propv[i]!=b->propv[i]) candidatev[candidatec++]=i;
  if (candidatec<1) return -1;
  return candidatev[rand()%candidatec];
}

/* Generate the puzzle.
 */
 
static int whodun_generate_puzzle(struct whodun *whodun,const struct whodun_config *config) {

  /* Allocate (suspectv), then assign name, gender, suspectid, and tileid.
   * If we run out of names, fail.
   */
  int namev[]={
    7,8,9,10,11,12,13,14,15,16,17,18,19,20,
    21,22,23,24,25,26,27,28,29,30,31,32,33,
    34,35,36,37,38,39,40,41,42,43,44,45,46,
    47,48,49,50,51,52,
  };
  int namec=sizeof(namev)/sizeof(int);
  if (namec<config->suspectc) return -1;
  if (!(whodun->suspectv=calloc(sizeof(struct whodun_suspect),config->suspectc))) return -1;
  whodun->suspectc=config->suspectc;
  int i=0;
  struct whodun_suspect *suspect=whodun->suspectv;
  for (;i<whodun->suspectc;i++,suspect++) {
    suspect->suspectid=i+1;
    suspect->tileid=i;
    int namep=rand()%namec;
    suspect->name=namev[namep];
    namec--;
    memmove(namev+namep,namev+namep+1,sizeof(int)*(namec-namep));
    if (suspect->name>=30) { // Names are sorted by gender. Female start at 30.
      suspect->propv[PROP_GENDER]=GENDER_FEMALE;
    } else {
      suspect->propv[PROP_GENDER]=GENDER_MALE;
    }
  }
  
  /* Then make a first pass assigning random valid values for the remaining visible properties.
   * PROP_HONESTY is not in play yet, leave it at 0 (TRUTH).
   */
  int comboc=5*7*7*8*2; // 5 hairs, 7 shirts, 7 pantses, 8 shoes, 2 builds. Substantially more than the count of names, that's important.
  for (i=0,suspect=whodun->suspectv;i<whodun->suspectc;i++,suspect++) {
    // Draw a random combo. If we're female and it comes up HAIRCOLOR=NONE, try again.
    // Drop the whole combo into propv[0] temporarily, so we can easily check whether it's been assigned already.
    int combo;
    for (;;) {
      combo=rand()%comboc;
      if ((suspect->propv[PROP_GENDER]==GENDER_FEMALE)&&(combo%5==COLOR_NONE)) continue;
      int already=0,j=i;
      while (j-->0) {
        if (whodun->suspectv[j].propv[0]==combo) {
          already=1;
          break;
        }
      }
      if (already) continue;
      break;
    }
    suspect->propv[0]=combo;
  }
  
  /* Expand those combos into the visible properties.
   */
  const int haircolors[5]={COLOR_NONE,COLOR_BLACK,COLOR_WHITE,COLOR_BROWN,COLOR_YELLOW};
  const int shirtcolors[7]={COLOR_BLACK,COLOR_WHITE,COLOR_BROWN,COLOR_BLUE,COLOR_RED,COLOR_GREEN,COLOR_YELLOW};
  const int pantscolors[7]={COLOR_BLACK,COLOR_WHITE,COLOR_BROWN,COLOR_BLUE,COLOR_RED,COLOR_GREEN,COLOR_YELLOW};
  const int shoescolors[8]={COLOR_NONE,COLOR_BLACK,COLOR_WHITE,COLOR_BROWN,COLOR_BLUE,COLOR_RED,COLOR_GREEN,COLOR_YELLOW};
  const int builds[2]={BUILD_SKINNY,BUILD_FAT};
  for (i=whodun->suspectc,suspect=whodun->suspectv;i-->0;suspect++) {
    int combo=suspect->propv[0];
    suspect->propv[PROP_HAIRCOLOR]=haircolors[combo%5]; combo/=5;
    suspect->propv[PROP_SHIRTCOLOR]=shirtcolors[combo%7]; combo/=7;
    suspect->propv[PROP_PANTSCOLOR]=pantscolors[combo%7]; combo/=7;
    suspect->propv[PROP_SHOESCOLOR]=shoescolors[combo%8]; combo/=8;
    suspect->propv[PROP_BUILD]=builds[combo%2];
  }
  
  /* Pick a culprit at random.
   */
  int culpritp=rand()%whodun->suspectc;
  struct whodun_suspect *culprit=whodun->suspectv+culpritp;
  whodun->culprit=culprit->suspectid;
  
  /* Keep a separate list of all suspects that haven't been ruled out.
   */
  struct whodun_suspect *pending[SUSPECT_LIMIT];
  int pendingc=0;
  for (i=whodun->suspectc,suspect=whodun->suspectv;i-->0;suspect++) {
    if (suspect==culprit) continue; // Don't rule this one out.
    pending[pendingc++]=suspect;
  }
  
  /* Then give everybody one clue.
   * As long as (pending) has somebody, the next clue rules out the next pending person.
   * Mind that one clue can rule out multiple people -- keep (pending) all the way up to date after each clue.
   * It's fine for suspects to rule themselves out. I mean, heck, that's what I'd do in an interrogration ;)
   */
  int extrac=config->extrac;
  uint8_t garbagev[]={53,54,55,56,57,58,59,60,61,62,63,64};
  int garbagec=sizeof(garbagev)/sizeof(garbagev[0]);
  for (i=whodun->suspectc,suspect=whodun->suspectv;i-->0;suspect++) {
    if (pendingc>0) {
      struct whodun_suspect *expose=pending[--pendingc];
      int propid=whodun_any_different_prop(expose,culprit);
      if (propid<0) return -1; // It's not possible for all props to be the same; we ensured every suspect is unique. Didn't we???
      suspect->cluev[suspect->cluec++]=(struct whodun_clue){
        .suspectid=SUSPECTID_CULPRIT,
        .propid=propid,
        .value=expose->propv[propid],
        .negative=1,
      };
      // And remove any other pending suspect if this clue rules them out:
      int j=pendingc;
      while (j-->0) {
        struct whodun_suspect *maybe=pending[j];
        if (maybe->propv[propid]==expose->propv[propid]) {
          pendingc--;
          memmove(pending+j,pending+j+1,sizeof(void*)*(pendingc-j));
        }
      }
    } else if (extrac-->0) {
      // It's already solvable, but they've asked for extra redundant clues.
      // Pick a random property of the culprit and deliver it positively -- a huge leap.
      int propid=rand()%6;
      suspect->cluev[suspect->cluec++]=(struct whodun_clue){
        .suspectid=SUSPECTID_CULPRIT,
        .propid=propid,
        .value=culprit->propv[propid],
        .negative=0,
      };
    } else {
      // We have nothing more to say, the puzzle is solvable.
      // Pick unique garbage clues until we run out, then repeat randomly.
      // We shouldn't run out.
      int strix;
      if (garbagec>0) {
        int p=rand()%garbagec;
        strix=garbagev[p];
        garbagec--;
        memmove(garbagev+p,garbagev+p+1,garbagec-p);
      } else {
        strix=53+rand()%12;
      }
      suspect->cluev[suspect->cluec++]=(struct whodun_clue){
        .suspectid=SUSPECTID_STATIC,
        .propid=strix,
      };
    }
  }
  
  return 0;
}

/* New.
 */

struct whodun *whodun_new(const struct whodun_config *config) {
  if (!config) return 0;
  if (config->suspectc<2) return 0;
  if (config->suspectc>SUSPECT_LIMIT) return 0;
  
  struct whodun *whodun=calloc(1,sizeof(struct whodun));
  if (!whodun) return 0;
  
  if (whodun_generate_puzzle(whodun,config)<0) {
    whodun_del(whodun);
    return 0;
  }
  
  if (whodun_generate_texture(whodun)<0) {
    whodun_del(whodun);
    return 0;
  }
  
  return whodun;
}

/* Trivial accessors.
 */

struct whodun_suspect *whodun_suspect_by_id(struct whodun *whodun,int suspectid) {
  struct whodun_suspect *suspect=whodun->suspectv;
  int i=whodun->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->suspectid==suspectid) return suspect;
  }
  return 0;
}

int whodun_count_unvisited_suspects(const struct whodun *whodun) {
  if (!whodun) return 0;
  int c=0;
  struct whodun_suspect *suspect=whodun->suspectv;
  int i=whodun->suspectc;
  for (;i-->0;suspect++) {
    if (!suspect->visited) c++;
  }
  return c;
}
