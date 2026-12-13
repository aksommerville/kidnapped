#include "kidnapped.h"

/* Delete.
 */
 
void game_del(struct game *game) {
  if (!game) return;
  if (game->map) free(game->map);
  if (game->gmap) free(game->gmap);
  if (game->spritev) {
    while (game->spritec-->0) sprite_del(game->spritev[game->spritec]);
    free(game->spritev);
  }
  whodun_del(game->whodun);
  if (game->cluev) {
    while (game->cluec-->0) {
      struct clue *clue=game->cluev+game->cluec;
      if (clue->v) free(clue->v);
    }
    free(game->cluev);
  }
  free(game);
}

/* Read one established edge.
 */
 
static uint8_t game_read_edge(uint8_t *dstp,const uint8_t *src,int srcc,int srcd) {
  uint8_t c=0;
  int i=0,match=0;
  for (;i<srcc;i++,src+=srcd) {
    if (g.physics[*src]==NS_physics_solid) {
      if (match) break;
    } else {
      if (!match) {
        *dstp=i;
        match=1;
      }
      c++;
    }
  }
  return c;
}

/* Copy map cells.
 */
 
static void game_copy_map(uint8_t *dst,int dststride,const uint8_t *src) {
  int i=NS_sys_maph;
  for (;i-->0;dst+=dststride,src+=NS_sys_mapw) memcpy(dst,src,NS_sys_mapw);
}

/* Generate map from a screen-level map of connections, ie neighbor bits.
 */
 
static int game_generate_map_from_connections(struct game *game,const uint8_t *connv,int colc,int rowc) {
  if (game->map) return -1;
  if ((colc<1)||(rowc<1)||(colc>99)||(rowc>99)) return -1;
  game->w=colc*NS_sys_mapw;
  game->h=rowc*NS_sys_maph;
  if (!(game->map=calloc(game->w,game->h))) return -1;
  
  /* Iterate the world screenwise LRTB.
   * Pick a random map with any opening on my right or bottom connections, and an exact match for my top and left connections.
   */
  uint8_t *dstbase=game->map;
  int screeny=0;
  for (;screeny<rowc;screeny++,dstbase+=game->w*NS_sys_maph) {
    uint8_t *dstp=dstbase;
    int screenx=0;
    for (;screenx<colc;screenx++,dstp+=NS_sys_mapw,connv++) {
    
      // We'll need an exact match for (n,w). Read from what's already placed, or zeroes at the edges.
      uint8_t np=0,nc=0,wp=0,wc=0;
      if (screeny) nc=game_read_edge(&np,dstp-game->w,NS_sys_mapw,1);
      if (screenx) wc=game_read_edge(&wp,dstp-1,NS_sys_maph,game->w);
      
      struct map *map=map_with_edges(np,nc,wp,wc,(*connv)&0x08,(*connv)&0x02);
      if (!map) return -1;
      game_copy_map(dstp,game->w,map->v);
    }
  }
  
  return 0;
}

/* Generate gross map.
 */
 
static int game_generate_gmap(struct game *game,const uint8_t *connv,int colc,int rowc) {
  game->gmapw=colc;
  game->gmaph=rowc;
  if (!(game->gmap=calloc(sizeof(struct gmap),colc*rowc))) return -1;
  struct gmap *gmap=game->gmap;
  int i=colc*rowc;
  for (;i-->0;gmap++,connv++) {
    gmap->doors=*connv;
  }
  return 0;
}

/* Generate map, start.
 */
 
static int game_generate_map(struct game *game) {
  struct candidate { int x,y,mask,omask; };

  /* Choose the world bounds in screens, and allocate a buffer of u8 per screen to mark intended connections.
   * TODO How to choose the size? I'm thinking we'll take a "small/medium/large" parameter from the user.
   * Don't go above 4x4; it won't fit in the pause menu. 3 and 4 both seem decent choices.
   */
  int colc,rowc;
  difficulty_world_size(&colc,&rowc,game->difficulty);
  uint8_t *connv=calloc(colc,rowc);
  if (!connv) return -1;
  
  /* Starting in the middle, drunk-walk new connections until we get cornered.
   */
  int startx=colc>>1;
  int starty=rowc>>1;
  int x=startx,y=starty;
  for (;;) {
    struct candidate candidatev[4];
    int candidatec=0;
    uint8_t conn=connv[y*colc+x];
    if ((x>0     )&&!(conn&0x10)) candidatev[candidatec++]=(struct candidate){x-1,y,0x10,0x08};
    if ((x<colc-1)&&!(conn&0x08)) candidatev[candidatec++]=(struct candidate){x+1,y,0x08,0x10};
    if ((y>0     )&&!(conn&0x40)) candidatev[candidatec++]=(struct candidate){x,y-1,0x40,0x02};
    if ((y<rowc-1)&&!(conn&0x02)) candidatev[candidatec++]=(struct candidate){x,y+1,0x02,0x40};
    if (!candidatec) break;
    struct candidate can=candidatev[rand()%candidatec];
    connv[y*colc+x]|=can.mask;
    x=can.x;
    y=can.y;
    connv[y*colc+x]|=can.omask;
  }
  
  /* Then sweep the whole chart repeatedly.
   * When we find a cell with no connections, connect it to any of its already-connected neighbors.
   * Stop after the first noop sweep.
   */
  for (;;) {
    int actc=0;
    uint8_t *p=connv;
    for (y=0;y<rowc;y++) {
      for (x=0;x<colc;x++,p++) {
        if (*p) continue; // Connected to something, cool.
        struct candidate candidatev[4];
        int candidatec=0;
        if ((x>0     )&&!((*p)&0x10)&&p[   -1]) candidatev[candidatec++]=(struct candidate){x-1,y,0x10,0x08};
        if ((x<colc-1)&&!((*p)&0x08)&&p[    1]) candidatev[candidatec++]=(struct candidate){x+1,y,0x08,0x10};
        if ((y>0     )&&!((*p)&0x40)&&p[-colc]) candidatev[candidatec++]=(struct candidate){x,y-1,0x40,0x02};
        if ((y<rowc-1)&&!((*p)&0x02)&&p[ colc]) candidatev[candidatec++]=(struct candidate){x,y+1,0x02,0x40};
        if (!candidatec) continue; // I have no connected neighbors. It's fine, we'll get caught on a future pass.
        struct candidate can=candidatev[rand()%candidatec];
        (*p)|=can.mask;
        connv[can.y*colc+can.x]|=can.omask;
        actc++;
      }
    }
    if (!actc) break; // Clean pass, we're done.
  }
  
  // Opportunity to add loops. Maybe at very low difficulty? Tho... I'm not sure that makes it easier.
  
  /* While we still have connv, initialize the gross map.
   */
  if (game_generate_gmap(game,connv,colc,rowc)<0) {
    free(connv);
    return -1;
  }
  
  /* Then the real cell-by-cell bit.
   */
  int err=game_generate_map_from_connections(game,connv,colc,rowc);
  free(connv);
  return err;
}

/* True if (x,y) is within the outer border and all 9 neighbor cells are vacant.
 * Map only, doesn't check sprites.
 */
 
static int game_3x3_vacant(const struct game *game,int x,int y) {
  x-=1;
  y-=1;
  if ((x<0)||(y<0)||(x>game->w-3)||(y>game->h-3)) return 0;
  const uint8_t *row=game->map+y*game->w+x;
  int yi=3;
  for (;yi-->0;row+=game->w) {
    if (g.physics[row[0]]!=NS_physics_vacant) return 0;
    if (g.physics[row[1]]!=NS_physics_vacant) return 0;
    if (g.physics[row[2]]!=NS_physics_vacant) return 0;
  }
  return 1;
}
 
static int game_5x3_vacant(const struct game *game,int x,int y) {
  x-=2;
  y-=1;
  if ((x<0)||(y<0)||(x>game->w-5)||(y>game->h-3)) return 0;
  const uint8_t *row=game->map+y*game->w+x;
  int yi=5;
  for (;yi-->0;row+=game->w) {
    if (g.physics[row[0]]!=NS_physics_vacant) return 0;
    if (g.physics[row[1]]!=NS_physics_vacant) return 0;
    if (g.physics[row[2]]!=NS_physics_vacant) return 0;
    if (g.physics[row[3]]!=NS_physics_vacant) return 0;
    if (g.physics[row[4]]!=NS_physics_vacant) return 0;
  }
  return 1;
}

/* Choose position for a new sprite.
 * Zero if we can't find one.
 */
 
static int game_choose_sprite_position(double *x,double *y,struct game *game,int wide) {
  double sradius=wide?4.0:2.0;
  int panic=40;
  for (;;) {
    if (--panic<0) return 0;
    int ix,iy;
    if (wide) { // "wide" also means "near the perimeter".
      switch (rand()&3) {
        case 0: ix=3+rand()%6; iy=2+rand()%(game->h-4); break;
        case 1: ix=game->w-4-rand()%6; iy=2+rand()%(game->h-4); break;
        case 2: ix=2+rand()%(game->w-4); iy=2+rand()%5; break;
        case 3: ix=2+rand()%(game->w-4); iy=game->h-3-rand()%5; break;
      }
      if (!game_5x3_vacant(game,ix,iy)) continue;
    } else {
      ix=1+rand()%(game->w-2);
      iy=1+rand()%(game->h-2);
      if (!game_3x3_vacant(game,ix,iy)) continue;
    }
    *x=ix+0.5;
    *y=iy+0.5;
    int spritehit=0;
    int i=game->spritec;
    struct sprite **spritep=game->spritev;
    for (;i-->0;spritep++) {
      struct sprite *sprite=*spritep;
      double dx=sprite->x-(*x);
      if ((dx<=-sradius)||(dx>=sradius)) continue;
      double dy=sprite->y-(*y);
      if ((dy<=-sradius)||(dy>=sradius)) continue;
      spritehit=1;
      break;
    }
    if (spritehit) continue;
    return 1;
  }
}

/* Password troll.
 * If we can't find a good spot for one, we do nothing and return zero.
 * If we do spawn one, return >0.
 * No technical reason to limit it to one, but I do think the joke will get old pretty fast.
 */
 
static int game_spawn_password(struct game *game) {

  /* Trolls must divide the world in two.
   * That's only possible if there are leaf nodes, rooms with just one door.
   * Locate all the one-door rooms and pick one randomly, or decline if there aren't any.
   */
  #define CANDIDATE_LIMIT 8
  struct candidate { int x,y; } candidatev[CANDIDATE_LIMIT];
  int candidatec=0;
  struct gmap *gmap=game->gmap;
  int y=0;
  for (;y<game->gmaph;y++) {
    int x=0;
    for (;x<game->gmapw;x++,gmap++) {
      switch (gmap->doors) {
        case 0x40: case 0x10: case 0x08: case 0x02: {
            candidatev[candidatec++]=(struct candidate){x,y};
            if (candidatec>=CANDIDATE_LIMIT) goto _done_search_;
          } break;
      }
    }
  }
 _done_search_:;
  #undef CANDIDATE_LIMIT
  if (candidatec<1) return 0; // No leaf nodes. No worries, no troll.
  int candidatep=rand()%candidatec;
  int screenx=candidatev[candidatep].x;
  int screeny=candidatev[candidatep].y;
  gmap=game->gmap+screeny*game->gmapw+screenx;
  
  /* Walk outward from that leaf screen across any screens with exactly two doors.
   * ie guard as much map as we can without employing any recursive logic.
   */
  uint8_t prevdoor=0;
  for (;;) {
    struct gmap *next=gmap;
    uint8_t nextdoor;
    switch (gmap->doors&~prevdoor) {
      case 0x40: next-=game->gmapw; nextdoor=0x02; break;
      case 0x10: next--;            nextdoor=0x08; break;
      case 0x08: next++;            nextdoor=0x10; break;
      case 0x02: next+=game->gmapw; nextdoor=0x40; break;
      default: next=0; break;
    }
    if (!next) break;
    switch (next->doors&~nextdoor) {
      case 0x40: case 0x10: case 0x08: case 0x02: break; // Next is a 2-door, cool.
      default: next=0; break; // Stop.
    }
    if (!next) break;
    switch (gmap->doors&~prevdoor) {
      case 0x40: screeny--; break;
      case 0x10: screenx--; break;
      case 0x08: screenx++; break;
      case 0x02: screeny++; break;
    }
    gmap=next;
    prevdoor=nextdoor;
  }
  
  /* And that's about it.
   * Spawn our troll at the leading door of the current room.
   */
  double sx=screenx*NS_sys_mapw;
  double sy=screeny*NS_sys_maph;
  switch (gmap->doors&~prevdoor) {
    case 0x40: sx+=NS_sys_mapw*0.5; break;
    case 0x10: sy+=NS_sys_maph*0.5; break;
    case 0x08: sx+=NS_sys_mapw; sy+=NS_sys_maph*0.5; break;
    case 0x02: sx+=NS_sys_mapw*0.5; sy+=NS_sys_maph; break;
    default: return 0; // oops
  }
  struct sprite *sprite=sprite_spawn(game,sx,sy,RID_sprite_password,0,0,0,0);
  if (!sprite) return -1;
  
  return 1;
}

/* Trees.
 * These go near the edges, with plenty of space around.
 * We spawn after suspects because our space requirements are a bit heavier.
 * Aim to spawn one of each species.
 * If we spawn none at all, that's ok too, the game will still work.
 */
 
static int game_spawn_trees(struct game *game) {
  int spriteidv[]={
    RID_sprite_sparkplug,RID_sprite_camera,RID_sprite_transistor,RID_sprite_lightbulb,
    RID_sprite_cherry,RID_sprite_potato,RID_sprite_lemon,RID_sprite_burger,
    RID_sprite_apple,RID_sprite_orange,
    RID_sprite_chalkboard,
  };
  int spriteidc=sizeof(spriteidv)/sizeof(int);
  while (spriteidc>0) {
    int p=rand()%spriteidc;
    int spriteid=spriteidv[p];
    spriteidc--;
    memmove(spriteidv+p,spriteidv+p+1,sizeof(int)*(spriteidc-p));
    for (;;) {
      double x,y;
      if (!game_choose_sprite_position(&x,&y,game,1)) return 0;
      uint8_t arg[4]={0};
      arg[0]=spriteid>>8;
      arg[1]=spriteid;
      struct sprite *sprite=sprite_spawn(game,x,y,RID_sprite_tree,arg,0,0,0);
      if (!sprite) return -1;
      break;
    }
  }
  return 0;
}

/* Generate one sign with the given strix, near the given suspect.
 * Returns nonzero if we do so; we're allowed to skip it.
 */
 
static int game_generate_sign(struct game *game,struct whodun_suspect *suspect,int strix,struct sprite *sprite) {
  if (!sprite) {
    sprite=sprite_witness_by_suspectid(game,suspect->suspectid);
    if (!sprite) return 0;
  }
  int x=(int)sprite->x; x-=x%NS_sys_mapw;
  int y=(int)sprite->y; y-=y%NS_sys_maph;
  int w=NS_sys_mapw;
  int h=NS_sys_maph;
  if (x<0) { w+=x; x=0; }
  if (y<0) { h+=y; y=0; }
  if (x>game->w-w) w=game->w-x;
  if (y>game->h-h) h=game->h-y;
  if ((w<1)||(h<1)) return 0;
  int panic=20;
  while (panic-->0) {
    double sx=x+rand()%w+0.5;
    double sy=y+rand()%h+0.5;
    if (!sprite_test_position(game,sx,sy,1.0)) continue;
    uint8_t arg[4]={strix>>8,strix,0,113};
    struct sprite *sign=sprite_spawn(game,sx,sy,RID_sprite_sign,arg,0,0,0);
    if (sign) return 1;
  }
  return 0;
}

/* Generate a sign near witnesses with certain tricks, by way of guidance.
 */
 
static int game_generate_signs(struct game *game) {
  int nun_done=0,abroad_done=0,quantum_done=0,bribe_done=0;
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    switch (suspect->trick) {
      case TRICK_ABROADISH: {
          if (abroad_done) continue; // heh heh i done a broad or two
          if (game_generate_sign(game,suspect,138,0)) abroad_done=1;
        } break;
      case TRICK_SILENCE: {
          if (nun_done) continue; // heh heh i done... oops, nevermind
          if (game_generate_sign(game,suspect,137,0)) nun_done=1;
        } break;
      case TRICK_ENTANGLED: {
          if (quantum_done) continue;
          if (game_generate_sign(game,suspect,139,0)) quantum_done=1;
          if (difficulty_can_use_extra_entangle_hint(game->difficulty)) {
            game_generate_sign(game,suspect,164,0);
          }
        } break;
      case TRICK_BRIBE: {
          if (bribe_done) continue;
          if (game_generate_sign(game,suspect,140,0)) bribe_done=1;
        } break;
    }
  }
  return 0;
}

/* Generate more signs regardless of difficulty.
 * I think just one, by where you start.
 */
 
static int game_generate_mandatory_signs(struct game *game) {
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->type==&sprite_type_hero) {
      if (game_generate_sign(game,0,161,sprite)<0) return -1;
    }
  }
  return 0;
}

/* Generate sprites.
 */
 
static int game_generate_sprites(struct game *game) {
  int colc=game->w/NS_sys_mapw;
  int rowc=game->h/NS_sys_maph;
  int midcol=colc>>1;
  int midrow=rowc>>1;
  struct sprite *sprite;
  double x,y;
  
  /* Spawn a hero in the center of any map.
   */
  int herocol=rand()%colc;
  int herorow=rand()%rowc;
  x=game->startx=herocol*NS_sys_mapw+NS_sys_mapw*0.5;
  y=game->starty=herorow*NS_sys_maph+NS_sys_maph*0.5;
  if (!(sprite=sprite_spawn(game,game->startx,game->starty,RID_sprite_hero,0,0,0,0))) return -1;
  
  /* And the victim, close to the hero.
   */
  if (!(sprite=sprite_spawn(game,x+3.0,y,RID_sprite_victim,0,0,0,0))) return -1;
  
  /* Spawn a sprite for each suspect.
   */
  struct whodun_suspect *suspect=game->whodun->suspectv;
  int i=game->whodun->suspectc;
  for (;i-->0;suspect++) {
    game_choose_sprite_position(&x,&y,game,0);
    uint8_t arg[4]={suspect->suspectid>>8,suspect->suspectid,0,0};
    if (!(sprite=sprite_spawn(game,x,y,RID_sprite_witness,arg,0,0,0))) return -1;
  }
  
  /* Spawn a bunch of trees around the perimeter.
   */
  if (game_spawn_trees(game)<0) return -1;
  
  /* Spawn a password troll if we find a good spot for one.
   */
  if (difficulty_can_use_password_troll(game->difficulty)) {
    if (game_spawn_password(game)<0) return -1;
  }
  
  /* Apply gags.
   */
  if (difficulty_can_use_gags(game->difficulty)) {
    if (game_generate_gags(game)<0) return -1;
  }
  
  /* With the witnesses finished, now place some helpful signs.
   */
  if (difficulty_can_use_signs(game->difficulty)) {
    if (game_generate_signs(game)<0) return -1;
  }
  if (game_generate_mandatory_signs(game)<0) return -1;
  
  /* Add sprite features to gmap.
   */
  struct sprite **p=game->spritev;
  for (i=game->spritec;i-->0;p++) {
    sprite=*p;
    int sx=(int)sprite->x/NS_sys_mapw;
    int sy=(int)sprite->y/NS_sys_maph;
    if ((sx<0)||(sy<0)||(sx>=game->gmapw)||(sy>=game->gmaph)) continue;
    struct gmap *gmap=game->gmap+sy*game->gmapw+sx;
    
    if (sprite->type==&sprite_type_witness) {
      gmap->features|=GMAP_FEATURE_MAN;
      if (gmap->suspectc<GMAP_NOTE_LIMIT) {
        struct whodun_suspect *suspect=whodun_suspect_by_id(game->whodun,sprite_witness_get_suspectid(sprite));
        if (suspect) {
          if (suspect->trick==TRICK_SILENCE) {
            gmap->suspectv[gmap->suspectc++]=(suspect->propv[PROP_BUILD]==BUILD_FAT)?0xff:0xfe;
          } else {
            gmap->suspectv[gmap->suspectc++]=suspect->tileid;
          }
        }
      }
    
    } else if (sprite->type==&sprite_type_tree) {
      gmap->features|=GMAP_FEATURE_TREE;
      if (gmap->treec<GMAP_NOTE_LIMIT) {
        uint8_t tileid=sprite_tree_get_fruit_tileid(sprite);
        if (tileid==0x50) tileid=0x5d; // Chalkboard, use a different thumbnail.
        gmap->treev[gmap->treec++]=tileid;
      }
    }
  }
  
  return 0;
}

/* New.
 */
 
struct game *game_new(int difficulty) {
  struct game *game=calloc(1,sizeof(struct game));
  if (!game) return 0;
  
  game->spriteid_next=1;
  if (difficulty<DIFFICULTY_MIN) game->difficulty=DIFFICULTY_MIN;
  else if (difficulty>DIFFICULTY_MAX) game->difficulty=DIFFICULTY_MAX;
  else game->difficulty=difficulty;
  
  if (game_generate_map(game)<0) {
    game_del(game);
    return 0;
  }
  
  struct whodun_config config={
    .suspectc=difficulty_suspectc(game->difficulty),
    .extrac=difficulty_extra_clues(game->difficulty),
  };
  if (!(game->whodun=whodun_new(&config))) {
    game_del(game);
    return 0;
  }
  
  if (game_generate_sprites(game)<0) {
    game_del(game);
    return 0;
  }
  
  play_song(RID_song_bananaconda);
  
  return game;
}

/* Record clue.
 */
 
int game_record_clue(struct game *game,const char *src,int srcc,int spriteid) {
  if (!src) return 0; // Don't record the empty string.
  if (srcc<0) { srcc=0; while (src[srcc]) srcc++; }
  if (srcc<1) return 0;
  
  struct clue *replace=0;
  struct clue *clue=game->cluev;
  int i=game->cluec;
  for (;i-->0;clue++) {
    if ((clue->c==srcc)&&!memcmp(clue->v,src,srcc)) {
      // Already have this text, don't need it twice.
      // But we do need to remove any clue for this (spriteid).
      // So when they change from "please pay me" to "thanks, and here's the clue...", we only keep the second bit.
      for (i=game->cluec;i-->0;) {
        struct clue *other=game->cluev+i;
        if (other==clue) continue;
        if (other->spriteid==spriteid) {
          game->cluec--;
          if (other->v) free(other->v);
          memmove(other,other+1,sizeof(struct clue)*(game->cluec-i));
        }
      }
      return 0;
    }
    if (clue->spriteid==spriteid) replace=clue;
  }
  
  if (!replace) {
    if (game->cluec>=game->cluea) {
      int na=game->cluea+16;
      if (na>INT_MAX/sizeof(struct clue)) return -1;
      void *nv=realloc(game->cluev,sizeof(struct clue)*na);
      if (!nv) return -1;
      game->cluev=nv;
      game->cluea=na;
    }
    replace=game->cluev+game->cluec++;
    memset(replace,0,sizeof(struct clue));
  }
  
  char *nv=malloc(srcc+1);
  if (!nv) return -1;
  memcpy(nv,src,srcc);
  nv[srcc]=0;
  if (replace->v) free(replace->v);
  replace->v=nv;
  replace->c=srcc;
  replace->spriteid=spriteid;
  return 1;
}

/* Is the hero looking at a suspect?
 */
 
static int is_suspect(struct sprite *sprite,void *userdata) {
  if (sprite->type==&sprite_type_witness) return 1;
  return 0;
}
 
struct whodun_suspect *game_get_fingered_suspect(struct game *game) {
  if (!game) return 0;
  struct sprite *sprite=game_get_fingered_sprite(game,is_suspect,0);
  if (!sprite||(sprite->type!=&sprite_type_witness)) return 0;
  int suspectid=sprite_witness_get_suspectid(sprite);
  return whodun_suspect_by_id(game->whodun,suspectid);
}

struct sprite *game_get_fingered_sprite(struct game *game,int (*filter)(struct sprite *sprite,void *userdata),void *userdata) {
  if (!game) return 0;
  struct sprite **p=game->spritev;
  int i=game->spritec;
  for (;i-->0;p++) {
    struct sprite *sprite=*p;
    if (sprite->defunct) continue;
    if (sprite->type==&sprite_type_hero) {
      return sprite_hero_looking_at(sprite,filter,userdata);
    }
  }
  return 0;
}

/* Inventory.
 */
 
int game_thingv_search(struct game *game,int rid) {
  int i=game->thingc;
  while (i-->0) {
    if (game->thingv[i]==rid) return i;
  }
  return -1;
}

int game_thingv_add(struct game *game,int rid) {
  if (game_thingv_search(game,rid)>=0) return 0;
  if (game->thingc>=THING_LIMIT) return -1;
  game->thingv[game->thingc++]=rid;
  return 1;
}

int game_thingv_remove(struct game *game,int rid) {
  int p=game_thingv_search(game,rid);
  if (p<0) return 0;
  game->thingc--;
  memmove(game->thingv+p,game->thingv+p+1,sizeof(int)*(game->thingc-p));
  return 1;
}
