/* map.h
 */
 
#ifndef MAP_H
#define MAP_H

struct map {
  const uint8_t *v; // Points into resource. Size is always (NS_sys_mapw*NS_sys_maph).
  const uint8_t *cmdv;
  int cmdc;
  int rid;
  
  // Position and width of openings on each edge. (0,0) if none. We forbid multiple.
  uint8_t np,nc;
  uint8_t sp,sc;
  uint8_t wp,wc;
  uint8_t ep,ec;
};

/* Must only be called by res_init(), during egg_client_init().
 * Builds up (g.mapv).
 */
int map_welcome(int rid,const void *serial,int serialc);

/* Find a map with this exact opening north and west, and any or no opening east and south.
 * The world map is built up LRTB, so the north and west neighbors are already placed; east and south are future.
 */
struct map *map_with_edges(uint8_t np,uint8_t nc,uint8_t wp,uint8_t wc,int eany,int sany);

#endif
