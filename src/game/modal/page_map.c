#include "game/kidnapped.h"

/* Single map, 3x3 tiles.
 * Background and tree annotations.
 */
 
static void map_render_cell_bg(struct page *page,int x0,int y0,const struct gmap *gmap) {
  int x1=x0+NS_sys_tilesize;
  int x2=x1+NS_sys_tilesize;
  int y1=y0+NS_sys_tilesize;
  int y2=y1+NS_sys_tilesize;
  if (!gmap->visited) {
    graf_tile(&g.graf,x0,y0,0xa0,0);
    graf_tile(&g.graf,x1,y0,0xa1,0);
    graf_tile(&g.graf,x2,y0,0xa2,0);
    graf_tile(&g.graf,x0,y1,0xb0,0);
    graf_tile(&g.graf,x1,y1,0xb1,0);
    graf_tile(&g.graf,x2,y1,0xb2,0);
    graf_tile(&g.graf,x0,y2,0xc0,0);
    graf_tile(&g.graf,x1,y2,0xc1,0);
    graf_tile(&g.graf,x2,y2,0xc2,0);
  } else {
    graf_tile(&g.graf,x0,y0,0xa3,0);
    graf_tile(&g.graf,x1,y0,(gmap->doors&0x40)?0xa7:0xa4,0);
    graf_tile(&g.graf,x2,y0,0xa5,0);
    graf_tile(&g.graf,x0,y1,(gmap->doors&0x10)?0xb6:0xb3,0);
    graf_tile(&g.graf,x1,y1,0xb4,0);
    graf_tile(&g.graf,x2,y1,(gmap->doors&0x08)?0xb8:0xb5,0);
    graf_tile(&g.graf,x0,y2,0xc3,0);
    graf_tile(&g.graf,x1,y2,(gmap->doors&0x02)?0xc7:0xc4,0);
    graf_tile(&g.graf,x2,y2,0xc5,0);
    const uint8_t *treetile=gmap->treev;
    int i=gmap->treec;
    int x=x0,y=y2-6;
    for (;i-->0;x+=10,treetile++) graf_tile(&g.graf,x,y,*treetile,0);
  }
}

/* Single map, 3x3 tiles.
 * Suspect annotations.
 */
 
static void map_render_cell_whodun(struct page *page,int x0,int y0,const struct gmap *gmap) {
  if (!gmap->visited) return;
  if (!gmap->suspectc) return;
  int x=x0+2,y=y0+10;
  const uint8_t *tileid=gmap->suspectv;
  int i=gmap->suspectc;
  for (;i-->0;x+=7,tileid++) {
    // nuns are special
    if (*tileid==0xff) {
      graf_set_image(&g.graf,RID_image_sprites);
      graf_tile(&g.graf,x,y,0x70,0);
      graf_set_input(&g.graf,g.game->whodun->texid);
    } else if (*tileid==0xfe) {
      graf_set_image(&g.graf,RID_image_sprites);
      graf_tile(&g.graf,x,y,0x71,0);
      graf_set_input(&g.graf,g.game->whodun->texid);
    } else {
      graf_tile(&g.graf,x,y,*tileid,0);
    }
  }
}

/* Render.
 */
 
static void _map_render(struct page *page,int x,int y,int w,int h) {
  if (!g.game) return;
  
  /*XXX Old way, single-tile cells.
   * It works, and I'm leaving the graphics in place, in case we want to go back.
   * But it leaves a lot of blank space, and if we made bigger cells, we could annotate them more heavily.
   *
  const int colw=NS_sys_tilesize,rowh=12;
  int herox=-1,heroy=-1;
  if (g.game->hero) {
    herox=(int)g.game->hero->x/NS_sys_mapw;
    heroy=(int)g.game->hero->y/NS_sys_maph;
  }
  int mapw=g.game->gmapw*colw;
  int maph=g.game->gmaph*rowh;
  int x0=x+(w>>1)-(mapw>>1)+(colw>>1);
  int y0=y+(h>>1)-(maph>>1)+(rowh>>1);
  graf_set_image(&g.graf,RID_image_sprites);
  const struct gmap *gmap=g.game->gmap;
  int yi=g.game->gmaph,ty=y0,row=0;
  for (;yi-->0;ty+=rowh,row++) {
    int xi=g.game->gmapw,tx=x0,col=0;
    for (;xi-->0;tx+=colw,gmap++,col++) {
      if (gmap->visited) {
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x10)?0x16:0x15,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x08)?0x18:0x17,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x40)?0x1a:0x19,0);
        graf_tile(&g.graf,tx,ty,(gmap->doors&0x02)?0x1c:0x1b,0);
        if (gmap->features&GMAP_FEATURE_MAN) graf_tile(&g.graf,tx,ty,0x1e,0);
        if (gmap->features&GMAP_FEATURE_TREE) graf_tile(&g.graf,tx,ty,0x1f,0);
      } else {
        graf_tile(&g.graf,tx,ty,0x14,0);
      }
      if ((g.framec&16)&&(col==herox)&&(row==heroy)) {
        graf_tile(&g.graf,tx,ty,0x1d,0);
      }
    }
  }
  /**/
  
  /* New way, 3x3 tiles per cell.
   * We can fit a 4x4 world just so. And that feels good, I think that's about as large as we'd want to go.
   */
  const int xspacing=NS_sys_tilesize*3;
  const int yspacing=36;
  int fullw=g.game->gmapw*xspacing;
  int fullh=g.game->gmaph*yspacing;
  int mx0=x+(w>>1)-(fullw>>1)+(NS_sys_tilesize>>1);
  int my0=y+(h>>1)-(fullh>>1)+(yspacing>>1)-NS_sys_tilesize;
  // First pass: Backgrounds and tree annotations.
  graf_set_image(&g.graf,RID_image_sprites);
  const struct gmap *gmap=g.game->gmap;
  int yi=g.game->gmaph;
  int my=my0;
  for (;yi-->0;my+=yspacing) {
    int xi=g.game->gmapw;
    int mx=mx0;
    for (;xi-->0;mx+=xspacing,gmap++) {
      map_render_cell_bg(page,mx,my,gmap);
    }
  }
  // Second pass: Suspect annotation.
  graf_set_input(&g.graf,g.game->whodun->texid);
  for (gmap=g.game->gmap,yi=g.game->gmaph,my=my0;yi-->0;my+=yspacing) {
    int xi=g.game->gmapw;
    int mx=mx0;
    for (;xi-->0;mx+=xspacing,gmap++) {
      map_render_cell_whodun(page,mx,my,gmap);
    }
  }
  // Third pass: Dot annotation. Single map.
  if (g.game->hero&&(g.framec&16)) {
    int herox=(int)g.game->hero->x/NS_sys_mapw;
    int heroy=(int)g.game->hero->y/NS_sys_maph;
    if ((herox>=0)&&(heroy>=0)&&(herox<g.game->gmapw)&&(heroy<g.game->gmaph)) {
      graf_set_image(&g.graf,RID_image_sprites);
      graf_tile(&g.graf,mx0+xspacing*herox+NS_sys_tilesize,my0+yspacing*heroy+NS_sys_tilesize,0x1d,0);
    }
  }
  /**/
}

/* Init.
 */
 
int page_map_init(struct page *page,struct modal *owner) {
  page->title_tileid=0x49;
  page->owner=owner;
  page->render=_map_render;
  return 0;
}
