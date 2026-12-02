#include "kidnapped.h"

/* Detect edges, in place.
 * Fails if there's multiple openings on one side.
 * We depend on EGG_TID_tilesheet being lower than EGG_TID_map (they are; 7<9). (g.physics) is already populated.
 */
 
static int map_detect_edges(struct map *map) {

  const uint8_t *p=map->v;
  int i=0,start=0,fin=0;
  for (;i<NS_sys_mapw;i++,p++) {
    if (g.physics[*p]==NS_physics_solid) {
      if (start) fin=1;
    } else {
      if (!start) {
        start=1;
        map->np=i;
      } else if (fin) return -1;
      map->nc++;
    }
  }
  
  for (p=map->v+(NS_sys_maph-1)*NS_sys_mapw,i=0,start=0,fin=0;i<NS_sys_mapw;i++,p++) {
    if (g.physics[*p]==NS_physics_solid) {
      if (start) fin=1;
    } else {
      if (!start) {
        start=1;
        map->sp=i;
      } else if (fin) return -1;
      map->sc++;
    }
  }
  
  for (p=map->v,i=0,start=0,fin=0;i<NS_sys_maph;i++,p+=NS_sys_mapw) {
    if (g.physics[*p]==NS_physics_solid) {
      if (start) fin=1;
    } else {
      if (!start) {
        start=1;
        map->wp=i;
      } else if (fin) return -1;
      map->wc++;
    }
  }
  
  for (p=map->v+NS_sys_mapw-1,i=0,start=0,fin=0;i<NS_sys_maph;i++,p+=NS_sys_mapw) {
    if (g.physics[*p]==NS_physics_solid) {
      if (start) fin=1;
    } else {
      if (!start) {
        start=1;
        map->ep=i;
      } else if (fin) return -1;
      map->ec++;
    }
  }
  
  return 0;
}

/* Add map to store.
 */
 
int map_welcome(int rid,const void *serial,int serialc) {
  struct map_res res={0};
  if ((rid<1)||(g.mapc&&(rid<=g.mapv[g.mapc-1].rid))) return -1; // We must receive them in order.
  if (map_res_decode(&res,serial,serialc)<0) return -1;
  if ((res.w!=NS_sys_mapw)||(res.h!=NS_sys_maph)) return -1;
  if (g.mapc>=g.mapa) {
    int na=g.mapa+128;
    if (na>INT_MAX/sizeof(struct map)) return -1;
    void *nv=realloc(g.mapv,sizeof(struct map)*na);
    if (!nv) return -1;
    g.mapv=nv;
    g.mapa=na;
  }
  struct map *map=g.mapv+g.mapc++;
  memset(map,0,sizeof(struct map));
  map->v=res.v;
  map->cmdv=res.cmd;
  map->cmdc=res.cmdc;
  map->rid=rid;
  if (map_detect_edges(map)<0) return -1;
  return 0;
}

/* Find a map with given openings.
 */
 
struct map *map_with_edges(uint8_t np,uint8_t nc,uint8_t wp,uint8_t wc,int eany,int sany) {
  #define LIMIT 20
  struct map *candidatev[LIMIT];
  int candidatec=0;
  struct map *map=g.mapv;
  int i=g.mapc;
  for (;i-->0;map++) {
    if (map->np!=np) continue;
    if (map->nc!=nc) continue;
    if (map->wp!=wp) continue;
    if (map->wc!=wc) continue;
    if (eany) {
      if (!map->ec) continue;
    } else {
      if (map->ec) continue;
    }
    if (sany) {
      if (!map->sc) continue;
    } else {
      if (map->sc) continue;
    }
    candidatev[candidatec++]=map;
    if (candidatec>=LIMIT) break;
  }
  #undef LIMIT
  if (candidatec<1) return 0;
  return candidatev[rand()%candidatec];
}
