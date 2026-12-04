#include "kidnapped.h"

/* Receive the one tilesheet.
 */
 
static int tilesheet_welcome(const void *v,int c) {
  struct tilesheet_reader reader;
  if (tilesheet_reader_init(&reader,v,c)<0) return -1;
  struct tilesheet_entry entry;
  while (tilesheet_reader_next(&entry,&reader)>0) {
    if (entry.tableid==NS_tilesheet_physics) {
      memcpy(g.physics+entry.tileid,entry.v,entry.c);
    }
  }
  return 0;
}

/* Welcome resource.
 * Returns >0 to list in the TOC.
 */
 
static int res_welcome(const struct rom_entry *res) {
  switch (res->tid) {
    case EGG_TID_tilesheet: if (res->rid==RID_tilesheet_world) return tilesheet_welcome(res->v,res->c); break;
    case EGG_TID_map: return map_welcome(res->rid,res->v,res->c);
    case EGG_TID_sprite: return 1;
    // Call out all known types. Just so we can issue a warning when I've added a type and forgot to say what to do with them.
    case EGG_TID_metadata:
    case EGG_TID_code:
    case EGG_TID_strings:
    case EGG_TID_image:
    case EGG_TID_song:
    case EGG_TID_sound:
      return 0;
    default: fprintf(stderr,"%s:%d:TODO: Please update for tid %d\n",__FILE__,__LINE__,res->tid); return 0;
  }
  return 0;
}

/* Initialize resource TOC.
 */
 
int res_init() {
  if (g.resc) return -1;
  struct rom_reader reader;
  if (rom_reader_init(&reader,g.rom,g.romc)<0) return -1;
  struct rom_entry res;
  while (rom_reader_next(&res,&reader)>0) {
    int err=res_welcome(&res);
    if (err<0) return err;
    if (err>0) {
      if (g.resc>=g.resa) {
        int na=g.resa+128;
        if (na>INT_MAX/sizeof(struct rom_entry)) return -1;
        void *nv=realloc(g.resv,sizeof(struct rom_entry)*na);
        if (!nv) return -1;
        g.resv=nv;
        g.resa=na;
      }
      g.resv[g.resc++]=res;
    }
  }
  return 0;
}

/* TOC access.
 */
 
int res_search(int tid,int rid) {
  int lo=0,hi=g.resc;
  while (lo<hi) {
    int ck=(lo+hi)>>1;
    const struct rom_entry *q=g.resv+ck;
         if (tid<q->tid) hi=ck;
    else if (tid>q->tid) lo=ck+1;
    else if (rid<q->rid) hi=ck;
    else if (rid>q->rid) lo=ck+1;
    else return ck;
  }
  return -lo-1;
}

int res_get(void *dstpp,int tid,int rid) {
  int p=res_search(tid,rid);
  if (p<0) return 0;
  const struct rom_entry *res=g.resv+p;
  *(const void**)dstpp=res->v;
  return res->c;
}

/* Special cache of tileid indexed by spriteid.
 */
 
uint8_t tileid_for_spriteid(int spriteid) {
  if (spriteid<1) return 0;
  if (spriteid>0xff) return 0;
  if (!g.tileid_for_spriteidv[spriteid]) {
    g.tileid_for_spriteidv[spriteid]=0x10; // placeholder, so we won't search twice for the same invalid spriteid.
    const void *serial=0;
    int serialc=res_get(&serial,EGG_TID_sprite,spriteid);
    struct cmdlist_reader reader;
    if (sprite_reader_init(&reader,serial,serialc)>=0) {
      struct cmdlist_entry cmd;
      while (cmdlist_reader_next(&cmd,&reader)>0) {
        if (cmd.opcode==CMD_sprite_tile) {
          if (cmd.arg[0]) g.tileid_for_spriteidv[spriteid]=cmd.arg[0];
          break;
        }
      }
    }
  }
  return g.tileid_for_spriteidv[spriteid];
}
