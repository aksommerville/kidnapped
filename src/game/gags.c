#include "game/kidnapped.h"

/* Integer in list.
 */
 
static int int_present(const int *v,int c,int q) {
  for (;c-->0;v++) if (*v==q) return 1;
  return 0;
}

/* Bribes.
 * Pick a few suspects who will not deliver their clue until you give them some particular fruit.
 * Must confirm that the fruit exists, and don't use the same fruit twice in a session.
 */
 
static int game_generate_bribes(struct game *game) {

  // Find the fruits and unoccupied witnesses.
  #define FRUIT_LIMIT 16
  #define WITNESS_LIMIT 16
  int fruitv[FRUIT_LIMIT]; // spriteid eg RID_sprite_apple
  int fruitc=0;
  struct sprite *witnessv[WITNESS_LIMIT];
  int witnessc=0;
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->type==&sprite_type_tree) {
      if (fruitc>=FRUIT_LIMIT) continue;
      int fruit=sprite_tree_get_fruit_spriteid(sprite);
      if (fruit<1) continue;
      if (fruit==RID_sprite_chalkboard) continue; // Not a giveable thing. TODO We could check these generically, but I think it's only going to be chalkboard.
      if (int_present(fruitv,fruitc,fruit)) continue;
      fruitv[fruitc++]=fruit;
    } else if (sprite->type==&sprite_type_witness) {
      if (witnessc>=WITNESS_LIMIT) continue;
      int suspectid=sprite_witness_get_suspectid(sprite);
      if (suspectid<1) continue;
      struct whodun_suspect *suspect=whodun_suspect_by_id(game->whodun,suspectid);
      if (!suspect) continue;
      if (suspect->trick) continue; // This guy's already doing something.
      witnessv[witnessc++]=sprite;
    }
  }
  #undef FRUIT_LIMIT
  #undef WITNESS_LIMIT
  
  // Decide how many to use.
  int usec=3;
  if (usec>fruitc) usec=fruitc;
  if (usec>witnessc) usec=witnessc;
  while (usec-->0) {
    // Random fruit and witness at each iteration.
    int fruitp=rand()%fruitc;
    int witnessp=rand()%witnessc;
    int fruit_spriteid=fruitv[fruitp];
    struct sprite *witness=witnessv[witnessp];
    fruitc--;
    witnessc--;
    memmove(fruitv+fruitp,fruitv+fruitp+1,sizeof(int)*(fruitc-fruitp));
    memmove(witnessv+witnessp,witnessv+witnessp+1,sizeof(void*)*(witnessc-witnessp));
    // Apply it.
    int suspectid=sprite_witness_get_suspectid(witness);
    struct whodun_suspect *suspect=whodun_suspect_by_id(game->whodun,suspectid);
    if (!suspect) continue;
    suspect->trick=TRICK_BRIBE;
    suspect->trick_qual=fruit_spriteid;
  }
  
  return 0;
}

/* Abroadish.
 * Pick a suspect or two at random and cause them to speak in Abroadish.
 * This can be done with no impact to any other state.
 * In fact, we don't even need to scan sprites, we can operate right off whodun->suspectv.
 */
 
static int game_generate_abroadish(struct game *game) {
  // There's already no particular pattern to suspects or their sprites, so just take the first ones.
  int usec=2;
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->trick) continue;
    if (suspect->cluec<1) continue; // should always be 1
    if (suspect->cluev[0].suspectid!=SUSPECTID_CULPRIT) continue; // Only encode those with a real clue -- we have to abbreviate aggressively.
    suspect->trick=TRICK_ABROADISH;
    suspect->trick_qual=rand();
    usec--;
    if (usec<=0) return 0;
  }
  return 0;
}

/* Quantum.
 * Pick some suspects and quantum-entangle them.
 * ie create a new sprite, and have each of them deliver half of the clue.
 */
 
static int game_generate_quantum(struct game *game) {
  int usec=3;
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->trick) continue;
    
    /* Find this suspect's existing sprite.
     */
    struct sprite *a=sprite_witness_by_suspectid(game,suspect->suspectid);
    if (!a) continue; // huh.
    
    /* Make a second one nearby.
     */
    struct sprite *b=0;
    int panic=20;
    while (panic-->0) {
      double dx=2.0+((rand()&0xffff)*6.0)/65535.0;
      double dy=2.0+((rand()&0xffff)*6.0)/65535.0;
      double x=a->x,y=a->y;
      switch (rand()&3) {
        case 0: x+=dx; y+=dy; break;
        case 1: x+=dx; y-=dy; break;
        case 2: x-=dx; y+=dy; break;
        case 3: x-=dx; y-=dy; break;
      }
      if ((x<1.0)||(y<1.0)||(x>game->w-1.0)||(y>game->h-1.0)) continue;
      if (sprite_test_position(game,x,y,1.0)) {
        uint8_t arg[4]={suspect->suspectid>>8,suspect->suspectid,0,0};
        b=sprite_spawn(game,x,y,RID_sprite_witness,arg,0,0,0);
        break;
      }
    }
    if (!b) continue; // Couldn't manage it, no worries, forget this guy.
    
    /* Commit.
     */
    suspect->trick=TRICK_ENTANGLED;
    sprite_witness_set_variation(a,0);
    sprite_witness_set_variation(b,1);
    usec--;
    if (usec<=0) return 0;
  }
  return 0;
}

/* Elsewhere.
 * Random suspect will refuse to speak directly, but instead ask you to rendez-vous near one of the trees at an appointed time.
 * The suspect and tree must have some distance between them.
 * Actually we don't need to do much of anything here.
 * Just pick any unused witness. When you talk to him, he'll pick a tree, and if can't find one, he'll fall back to no-trick.
 */
 
static int game_generate_elsewheres(struct game *game) {
  int panic=20;
  while (panic-->0) {
    int suspectp=rand()%game->whodun->suspectc;
    struct whodun_suspect *suspect=game->whodun->suspectv+suspectp;
    if (suspect->trick) continue;
    suspect->trick=TRICK_ELSEWHERE;
    return 0;
  }
  return 0;
}

/* Nuns.
 * We can only proceed if:
 *  - A chalkboard tree exists.
 *  - The culprit is not female, white hair, black shirt, black pants, barefoot.
 * If we can proceed, we'll replace props on a few innocent suspects, and move them nearer the tree.
 * If we can't, we'll change the tree to some fruit. No point growing chalkboards if there's nobody to write on them.
 */
 
static int game_generate_nuns(struct game *game) {
  //TODO
  return 0;
}

/* Muffle.
 * Suspect is eating a lifetime supply of candy.
 * I'm not exactly sure how this works. Delay until the easier ones are done.
 */
 
static int game_generate_muffle(struct game *game) {
  //TODO
  return 0;
}

/* Sleep.
 * Suspect is asleep, so you have to mind-meld and enter his dream.
 * ...that's about all I got, I haven't thought thru what that actually means. Delay.
 */
 
static int game_generate_sleep(struct game *game) {
  //TODO
  return 0;
}

/* Generate gags, main entry point.
 * The game is pretty much ready at this point.
 * In fact if we leave it untouched, it's perfectly valid, if a bit bland.
 */
 
int game_generate_gags(struct game *game) {
  if (game_generate_nuns(game)<0) return -1;
  if (game_generate_abroadish(game)<0) return -1;
  if (game_generate_elsewheres(game)<0) return -1;
  if (game_generate_quantum(game)<0) return -1;
  if (game_generate_muffle(game)<0) return -1;
  if (game_generate_bribes(game)<0) return -1;
  if (game_generate_sleep(game)<0) return -1;
  return 0;
}
