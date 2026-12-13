#include "game/kidnapped.h"

/* Return a list of suspects in random order, candidates for any trick.
 * Any without a clue are omitted (this doesn't happen).
 * Those with a trick already assigned are omitted.
 * Those with a meaningful clue are prioritized to the front.
 * Never returns more than (dsta).
 */
 
static int prioritize_suspects(struct whodun_suspect **dstv,int dsta,struct game *game) {
  if (!game||!game->whodun) return 0;
  int dstc=0;
  int prioc=0; // How many at the front of (dstv) have a meaningful clue.
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->trick) continue; // Already tricked.
    if (suspect->cluec<1) continue;
    if (dstc>=dsta) break; // Full, stop here.
    int priority=0;
    if ((suspect->cluec>=1)&&(suspect->cluev[0].suspectid==SUSPECTID_CULPRIT)) priority=1;
    int insp,insc;
    if (priority) {
      insp=0;
      insc=prioc;
    } else {
      insp=prioc;
      insc=dstc-prioc;
    }
    int p=insp+rand()%(insc+1);
    memmove(dstv+p+1,dstv+p,sizeof(void*)*(dstc-p));
    dstv[p]=suspect;
    dstc++;
    if (priority) prioc++;
  }
  return dstc;
}

/* Integer in list.
 */
 
static int int_present(const int *v,int c,int q) {
  for (;c-->0;v++) if (*v==q) return 1;
  return 0;
}

/* Bribes.
 * Pick a few suspects who will not deliver their clue until you give them some particular fruit.
 * Must confirm that the fruit exists, and don't use the same fruit twice in a session.
 * We're not using prioritize_suspects because we need a first pass thru the sprites either way.
 */
 
static int game_generate_bribes(struct game *game) {

  // Initial guess for how many, and get out if none per difficulty.
  int usec=difficulty_bribec(game->difficulty);
  if (usec<1) return 0;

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
  int usec=difficulty_abroadc(game->difficulty);
  if (usec<1) return 0;
  struct whodun_suspect *suspectv[32];
  int suspectc=prioritize_suspects(suspectv,32,game);
  struct whodun_suspect **suspectp=suspectv;
  int i=suspectc;
  for (;i-->0;suspectp++) {
    struct whodun_suspect *suspect=*suspectp;
    if (suspect->cluev[0].suspectid!=SUSPECTID_CULPRIT) continue; // Only encode those with a real clue -- we have to abbreviate aggressively.
    suspect->trick=TRICK_ABROADISH;
    
    /* Qualifier mod 6 is the position: 0..5 = left,left+1,left+2,right,right-1,right-2
     * The rest of the qualifier is a nonce, which should be entirely random.
     */
    suspect->trick_qual=rand();
    suspect->trick_qual-=suspect->trick_qual%6;
    int positionv[6];
    int positionc=difficulty_get_abroadish_positions(positionv,6,game->difficulty);
    suspect->trick_qual+=positionv[rand()%positionc];
    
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
  int usec=difficulty_quantumc(game->difficulty);
  if (usec<1) return 0;
  struct whodun_suspect *suspectv[32];
  int suspectc=prioritize_suspects(suspectv,32,game);
  struct whodun_suspect **suspectp=suspectv;
  int i=suspectc;
  for (;i-->0;suspectp++) {
    struct whodun_suspect *suspect=*suspectp;
    
    /* Find this suspect's existing sprite.
     */
    struct sprite *a=sprite_witness_by_suspectid(game,suspect->suspectid);
    if (!a) continue; // huh.
    
    /* Make a second one nearby.
     */
    struct sprite *b=0;
    int w=20,h=14;
    int x0=(int)a->x-(w>>1);
    int y0=(int)a->y-(h>>1);
    if (x0<0) { w+=x0; x0=0; }
    if (y0<0) { h+=y0; y0=0; }
    if (x0+w>game->w) w=game->w-x0;
    if (y0+h>game->h) h=game->h-y0;
    if ((w>0)&&(h>0)) {
      int panic=20;
      while (panic-->0) {
        double x=x0+rand()%w+0.5;
        double y=y0+rand()%h+0.5;
        if ((x<1.0)||(y<1.0)||(x>game->w-1.0)||(y>game->h-1.0)) continue;
        if (sprite_test_position(game,x,y,1.5)) {
          uint8_t arg[4]={suspect->suspectid>>8,suspect->suspectid,0,0};
          b=sprite_spawn(game,x,y,RID_sprite_witness,arg,0,0,0);
          break;
        }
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
  if (!difficulty_can_use_elsewhere(game->difficulty)) return 0;
  struct whodun_suspect *suspectv[32];
  int suspectc=prioritize_suspects(suspectv,32,game);
  struct whodun_suspect **suspectp=suspectv;
  int i=suspectc;
  for (;i-->0;suspectp++) {
    struct whodun_suspect *suspect=*suspectp;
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
 * Actually no, it would be a problem to have duplicate fruit trees. If we can't make a nun, kill the tree.
 * Not using prioritize_suspects() because we already have complex selection logic.
 */
 
static int suspect_looks_like_nun(const struct whodun_suspect *suspect) {
  if (suspect->propv[PROP_GENDER]==GENDER_MALE) return 0; // All nuns are female.
  if (suspect->propv[PROP_HAIRCOLOR]!=COLOR_WHITE) return 0; // All nuns have white hair.
  if (suspect->propv[PROP_SHIRTCOLOR]!=COLOR_BLACK) return 0; // Black habit counts as a shirt.
  if (suspect->propv[PROP_PANTSCOLOR]!=COLOR_BLACK) return 0; // Black habit counts as pants.
  if (suspect->propv[PROP_SHOESCOLOR]!=COLOR_NONE) return 0; // Nuns don't wear shoes.
  return 1; // yep she looks like a nun
}
 
static int game_generate_nuns(struct game *game) {

  /* First find the chalkboard tree.
   * We won't proceed without it, and we'll kill it if we abort for any other reason.
   */
  struct sprite *tree=0;
  struct sprite **otherp=game->spritev;
  int otheri=game->spritec;
  for (;otheri-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->defunct) continue;
    if (other->type!=&sprite_type_tree) continue;
    int fruitid=sprite_tree_get_fruit_spriteid(other);
    if (fruitid==RID_sprite_chalkboard) {
      tree=other;
      break;
    }
  }
  if (!tree) return 0;
  
  /* Confirm that the culprit and difficulty are amenable.
   * If the culprit is female, white hair, black shirt, black pants, and barefoot (either build), then she would look like a nun.
   */
  int usec=difficulty_nunc(game->difficulty);
  if (usec<1) {
    tree->defunct=1;
    return 0;
  }
  struct whodun_suspect *culprit=whodun_suspect_by_id(game->whodun,game->whodun->culprit);
  if (!culprit||suspect_looks_like_nun(culprit)) {
    tree->defunct=1;
    return 0;
  }
  
  /* Gather some candidate suspects.
   * We're looking for ones that don't have a trick yet and aren't the culprit.
   * Can't be the culprit because nuns simply wouldn't do that! They're nuns, for Pete's sake!
   * Actually that's important. We don't necessarily have a set of clues that would rule them out by props alone.
   * Props don't matter; when we pick one to nunnify, we'll alter their props.
   */
  #define CANDIDATE_LIMIT 20
  struct whodun_suspect *candidatev[CANDIDATE_LIMIT];
  int candidatec=0;
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    if (suspect->trick) continue; // Already doing something.
    if (suspect==culprit) continue; // A nun would not do that!
    if (suspect->propv[PROP_GENDER]!=GENDER_FEMALE) continue; // No boys allowed. Don't change gender because the name is already set.
    candidatev[candidatec++]=suspect;
    if (candidatec>=CANDIDATE_LIMIT) break;
  }
  #undef CANDIDATE_LIMIT
  if (candidatec<1) {
    tree->defunct=1;
    return 0;
  }
  
  /* Pick some bounds for the area we'll move nuns to.
   * Arbitrarily saying a 20x20 square centered on the tree, and clipped to the world.
   */
  int bx=(int)tree->x-10;
  int by=(int)tree->y-10;
  int bw=20,bh=20;
  if (bx<0) { bw+=bx; bx=0; }
  if (by<0) { bh+=by; by=0; }
  if (bx>game->w-bw) bw=game->w-bx;
  if (by>game->h-bh) bh=game->h-by;
  if ((bw<3)||(bh<3)) {
    tree->defunct=1;
    return 0;
  }
  
  /* Pick a few candidates and nunnify them.
   * Alter props, set the trick, and move them to somewhere near the tree.
   */
  int actualc=0;
  if (usec>candidatec) usec=candidatec;
  while (usec-->0) {
    int candidatep=rand()%candidatec;
    suspect=candidatev[candidatep];
    candidatec--;
    memmove(candidatev+candidatep,candidatev+candidatep+1,sizeof(void*)*(candidatec-candidatep));
    
    struct sprite *sprite=sprite_witness_by_suspectid(game,suspect->suspectid);
    if (!sprite) continue;
    
    // Find a spot at random, near the tree.
    int panic=20,ok=0;
    double sx,sy;
    while (panic-->0) {
      sx=bx+rand()%bw+0.5;
      sy=by+rand()%bh+0.5;
      // Don't worry about blocking doorways. They're all two meters wide and we're testing a 1-meter radius from a cell center.
      if (sprite_test_position(game,sx,sy,1.5)) {
        ok=1;
        break;
      }
    }
    if (!ok) continue; // Failed to find a spot. But do proceed, maybe the next will be luckier.
    
    // Nunnify!
    sprite->x=sx;
    sprite->y=sy;
    suspect->trick=TRICK_SILENCE;
    suspect->propv[PROP_HAIRCOLOR]=COLOR_WHITE;
    suspect->propv[PROP_SHIRTCOLOR]=COLOR_BLACK;
    suspect->propv[PROP_PANTSCOLOR]=COLOR_BLACK;
    suspect->propv[PROP_SHOESCOLOR]=COLOR_NONE;
    // Keep whatever build we had; nuns come in two sizes.
    sprite_witness_nunnify(sprite,suspect);
    actualc++;
  }
  
  /* Possible that we didn't actually nunnify anyone.
   * No worries then, but do kill the tree.
   */
  if (!actualc) {
    tree->defunct=1;
    return 0;
  }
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
  if (game_generate_bribes(game)<0) return -1;
  return 0;
}
