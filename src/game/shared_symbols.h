/* shared_symbols.h
 * This file is consumed by eggdev and editor, in addition to compiling in with the game.
 */

#ifndef SHARED_SYMBOLS_H
#define SHARED_SYMBOLS_H

#define EGGDEV_importUtil "res,font,text,graf,stdlib" /* Comma-delimited list of Egg 'util' units to include in the build. */
#define EGGDEV_ignoreData "" /* Comma-delimited glob patterns for editor and builder to ignore under src/data/ */

#define NS_sys_tilesize 16
#define NS_sys_mapw 20
#define NS_sys_maph 12
#define NS_sys_bgcolor 0x000000

#define DIFFICULTY_MIN 0
#define DIFFICULTY_MAX 4

#define CMD_map_image     0x20 /* u16:imageid */
// 'position' or 'neighbors' (or neither). Not both.
//#define CMD_map_position  0x40 /* u8:long, u8:lat, u8:plane, u8:unused */
//#define CMD_map_neighbors 0x60 /* u16:west, u16:east, u16:north, u16:south */
#define CMD_map_sprite    0x61 /* u16:position, u16:spriteid, u32:arg */
#define CMD_map_door      0x62 /* u16:position, u16:mapid, u16:dstposition, u16:arg */

#define CMD_sprite_pushable    0x01 /* --- */
#define CMD_sprite_face_hero   0x02 /* --- */
#define CMD_sprite_image       0x20 /* u16:imageid */
#define CMD_sprite_tile        0x21 /* u8:tileid, u8:xform */
#define CMD_sprite_type        0x22 /* u16:sprtype */
#define CMD_sprite_layer       0x24 /* u16:layer ; default 100 */
#define CMD_sprite_solid       0x40 /* s8:l s8:r s8:t s8:b ; Hitbox in pixels from center. */
#define CMD_sprite_eat         0xe0 /* Text */
#define CMD_sprite_clue        0xe1 /* Text */
#define CMD_sprite_name        0xe2 /* Text */

#define NS_tilesheet_physics 1
#define NS_tilesheet_family 0
#define NS_tilesheet_neighbors 0
#define NS_tilesheet_weight 0

#define NS_physics_vacant 0
#define NS_physics_solid 1

// Editor uses the comment after a 'sprtype' symbol as a prompt in the new-sprite modal.
// Should match everything after 'spriteid' in the CMD_map_sprite args.
#define NS_sprtype_dummy      0 /* (u32)0 */
#define NS_sprtype_hero       1 /* (u32)0 */
#define NS_sprtype_witness    2 /* (u16:suspectid)0 (u16)0 */
#define NS_sprtype_chalkboard 3 /* (u32)0 */
#define NS_sprtype_tree       4 /* sprite:0 (u16)0 */
#define NS_sprtype_thing      5 /* (u32)0 */
#define NS_sprtype_leaf       6 /* (u32)0 */
#define NS_sprtype_fruit      7 /* (s8)dx sprite:0 (u8)0 */
#define NS_sprtype_password   8 /* (u32)0 */
#define NS_sprtype_dialogue   9 /* (u16:strix)0 (u8:face_hero)1 (u8:context_action)92 */
#define FOR_EACH_SPRTYPE \
  _(dummy) \
  _(hero) \
  _(witness) \
  _(chalkboard) \
  _(tree) \
  _(thing) \
  _(leaf) \
  _(fruit) \
  _(password) \
  _(dialogue)

#endif
