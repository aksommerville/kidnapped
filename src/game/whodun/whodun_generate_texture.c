#include "game/kidnapped.h"

/* Context.
 */
 
struct whodun_texture_context {
  struct whodun *whodun;
  int srcw,srch;
  uint8_t *src;
  uint8_t *dst;
};

static void whodun_texture_context_cleanup(struct whodun_texture_context *ctx) {
  if (ctx->src) free(ctx->src);
}

/* Acquire source pixels.
 */
 
static int whodun_acquire_src(struct whodun_texture_context *ctx) {
  int texid=egg_texture_new();
  egg_texture_load_image(texid,RID_image_suspects);
  egg_texture_get_size(&ctx->srcw,&ctx->srch,texid);
  if ((ctx->srcw!=NS_sys_tilesize*4)||(ctx->srch!=NS_sys_tilesize*4)) {
    egg_texture_del(texid);
    return -1;
  }
  int srcsize=ctx->srcw*ctx->srch*4;
  if (!(ctx->src=calloc(1,srcsize))) {
    egg_texture_del(texid);
    return -1;
  }
  if (egg_texture_get_pixels(ctx->src,srcsize,texid)<0) {
    egg_texture_del(texid);
    return -1;
  }
  egg_texture_del(texid);
  return 0;
}

/* Allocate output pixels.
 */
 
static int whodun_allocate_dst(struct whodun_texture_context *ctx) {
  int w=NS_sys_tilesize*16;
  int h=NS_sys_tilesize*16;
  int stride=w<<2;
  if (!(ctx->dst=calloc(1,stride*h))) return -1;
  return 0;
}

/* Upload final pixels to a new texture.
 */
 
static int whodun_upload(struct whodun_texture_context *ctx) {
  if ((ctx->whodun->texid=egg_texture_new())<1) return -1;
  if (egg_texture_load_raw(ctx->whodun->texid,NS_sys_tilesize*16,NS_sys_tilesize*16,NS_sys_tilesize*16*4,ctx->dst,NS_sys_tilesize*16*NS_sys_tilesize*16*4)<0) return -1;
  return 0;
}

/* Colors.
 */

// 24 bits in, 32 out.
static uint32_t shake_color(uint32_t rgb) {
  int r=((rgb>>16)&0xff)+(rand()%10-5); if (r<0) r=0; else if (r>0xff) r=0xff;
  int g=((rgb>> 8)&0xff)+(rand()%10-5); if (g<0) g=0; else if (g>0xff) g=0xff;
  int b=((rgb    )&0xff)+(rand()%10-5); if (b<0) b=0; else if (b>0xff) b=0xff;
  return (r<<24)|(g<<16)|(b<<8)|0xff;
}
 
static uint32_t random_skin_color() {
  switch (rand()%5) {
    case 0: return shake_color(0xb39c6b);
    case 1: return shake_color(0x7b5736);
    case 2: return shake_color(0x573518);
    case 3: return shake_color(0xa68741);
    case 4: return shake_color(0xe4ab92);
  }
  return 0x808080ff;
}

static uint32_t randomish_color(int id) {
  switch (id) {
    case COLOR_BLACK:  return shake_color(0x101010);
    case COLOR_WHITE:  return shake_color(0xf0f0f0);
    case COLOR_BROWN:  return shake_color(0x804020);
    case COLOR_BLUE:   return shake_color(0x1040ff);
    case COLOR_RED:    return shake_color(0xff0810);
    case COLOR_GREEN:  return shake_color(0x00a020);
    case COLOR_YELLOW: return shake_color(0xe0d010);
  }
  return 0x808080ff;
}

/* Draw one suspect's tile.
 * The fun part.
 */
 
static int whodun_draw_suspect(struct whodun_texture_context *ctx,struct whodun_suspect *suspect) {
  
  /* Pick a source tile based on a few prominent properties.
   */
  uint8_t srctileid;
  if (suspect->propv[PROP_GENDER]==GENDER_FEMALE) { // Top half of source tiles are female.
    if (suspect->propv[PROP_BUILD]==BUILD_SKINNY) { // Top row are skinny.
      srctileid=0x00;
    } else { // Bottom row are fat.
      srctileid=0x10;
    }
  } else { // Bottom half of source tiles are male.
    // Bald is not a separate tile; just use the skin color as the hair color.
    if (suspect->propv[PROP_BUILD]==BUILD_SKINNY) { // Top row are skinny.
      srctileid=0x20;
    } else { // Bottom row are fat.
      srctileid=0x30;
    }
  }
  if ((suspect->propv[PROP_BUILD]==BUILD_FAT)&&(suspect->propv[PROP_HAIRCOLOR]==COLOR_NONE)) {
    // If fat and bald, only the first two options are reasonable. [2] and [3] are consipicuously hairy.
    // All the skinny guys are ok for baldness.
    srctileid+=(rand()&1);
  } else {
    srctileid+=(rand()&3);
  }
  
  /* Color table, again based mostly on suspect properties.
   */
  uint32_t skincolor=random_skin_color();
  uint32_t haircolor=randomish_color(suspect->propv[PROP_HAIRCOLOR]);
  if (suspect->propv[PROP_HAIRCOLOR]==COLOR_NONE) haircolor=skincolor;
  uint32_t shirtcolor=randomish_color(suspect->propv[PROP_SHIRTCOLOR]);
  uint32_t pantscolor=randomish_color(suspect->propv[PROP_PANTSCOLOR]);
  uint32_t shoescolor=randomish_color(suspect->propv[PROP_SHOESCOLOR]);
  if (suspect->propv[PROP_SHOESCOLOR]==COLOR_NONE) shoescolor=skincolor;
  
  /* Where are we copying from and to?
   */
  int srcx=(srctileid&15)*NS_sys_tilesize;
  int srcy=(srctileid>>4)*NS_sys_tilesize;
  int dstx=(suspect->tileid&15)*NS_sys_tilesize;
  int dsty=(suspect->tileid>>4)*NS_sys_tilesize;
  int srcstride=ctx->srcw*4;
  int dststride=NS_sys_tilesize*16*4;
  const uint8_t *srcrow=ctx->src+srcy*srcstride+srcx*4;
  uint8_t *dstrow=ctx->dst+dsty*dststride+dstx*4;
  
  /* Iterate. Where we find a marker pixel, write from the color table instead.
   */
  int yi=NS_sys_tilesize; for (;yi-->0;dstrow+=dststride,srcrow+=srcstride) {
    const uint8_t *srcp=srcrow;
    uint8_t *dstp=dstrow;
    int xi=NS_sys_tilesize; for (;xi-->0;dstp+=4,srcp+=4) {
      uint32_t pixel=(srcp[0]<<24)|(srcp[1]<<16)|(srcp[2]<<8)|srcp[3];
      switch (pixel) {
        case 0xff0000ff: pixel=haircolor; break;
        case 0x00ff00ff: pixel=skincolor; break;
        case 0x0000ffff: pixel=shirtcolor; break;
        case 0xffff00ff: pixel=pantscolor; break;
        case 0xff00ffff: pixel=shoescolor; break;
        // Otherwise verbatim.
      }
      dstp[0]=pixel>>24;
      dstp[1]=pixel>>16;
      dstp[2]=pixel>>8;
      dstp[3]=pixel;
    }
  }
  
  return 0;
}

/* With puzzle ready, generate tilesheet.
 */
 
int whodun_generate_texture(struct whodun *whodun) {
  int err=0,i;
  struct whodun_suspect *suspect;
  struct whodun_texture_context ctx={
    .whodun=whodun,
  };
  if ((err=whodun_acquire_src(&ctx))<0) goto _done_;
  if ((err=whodun_allocate_dst(&ctx))<0) goto _done_;
  for (i=whodun->suspectc,suspect=whodun->suspectv;i-->0;suspect++) {
    if ((err=whodun_draw_suspect(&ctx,suspect))<0) goto _done_;
  }
  if ((err=whodun_upload(&ctx))<0) goto _done_;
 _done_:;
  whodun_texture_context_cleanup(&ctx);
  return err;
}
