#include "game/kidnapped.h"

int whodun_generate_texture(struct whodun *whodun);

/* Bribery message.
 */
 
static int whodun_bribe_text(char *dst,int dsta,const struct whodun *whodun,const struct whodun_suspect *speaker,const struct game *game) {
  
  /* Collect the available clues for this fruit.
   */
  #define CANDIDATE_LIMIT 16
  struct candidate { const char *v; int c; } candidatev[CANDIDATE_LIMIT];
  int candidatec=0;
  const void *serial=0;
  int serialc=res_get(&serial,EGG_TID_sprite,speaker->trick_qual);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,serial,serialc)<0) return 0;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    if (cmd.opcode==CMD_sprite_clue) {
      candidatev[candidatec++]=(struct candidate){.v=(char*)cmd.arg,.c=cmd.argc};
      if (candidatec>=CANDIDATE_LIMIT) break;
    }
  }
  #undef CANDIDATE_LIMIT
  
  /* Pick a candidate based on (suspectid).
   * Not random! It needs to be the same text every time for one suspect.
   */
  if (candidatec<1) return 0;
  int candidatep=speaker->suspectid%candidatec;
  const char *clue=candidatev[candidatep].v;
  int cluec=candidatev[candidatep].c;
  
  /* Similarly, there are 4 templates to pick from.
   */
  int strix=131+(speaker->suspectid*speaker->trick_qual)%4;
  
  struct text_insertion ins={.mode='s',.s={.v=clue,.c=cluec}};
  return text_format_res(dst,dsta,1,strix,&ins,1);
}

/* "Meet me elsewhere" message.
 *XXX sprite_witness will manage this
 
static int whodun_elsewhere_text(char *dst,int dsta,const struct whodun *whodun,const struct whodun_suspect *speaker,const struct game *game) {
  return 0;//TODO
}
/**/

/* Abbreviated clues encoded in Abroadish.
 */
 
static int whodun_abroadish_text(char *dst,int dsta,const struct whodun *whodun,const struct whodun_suspect *speaker,const struct game *game) {
  if (speaker->cluec<1) return 0;
  const struct whodun_clue *clue=speaker->cluev;
  if (clue->suspectid!=SUSPECTID_CULPRIT) return 0;
  char tmp[64];
  int tmpc=0;
  if (clue->negative) {
    if (tmpc<=sizeof(tmp)-3) memcpy(tmp+tmpc,"NOT",3);
    tmpc+=3;
  }
  const char *src="",*src2="";
  if ((clue->propid==PROP_HAIRCOLOR)&&(clue->value==COLOR_NONE)) src="BALD";
  else if ((clue->propid==PROP_SHOESCOLOR)&&(clue->value==COLOR_NONE)) src="BAREFOOT";
  else switch (clue->propid) {
    case PROP_GENDER: src=(clue->value==GENDER_MALE)?"MALE":"FEMALE"; break;
    case PROP_BUILD: src=(clue->value==BUILD_FAT)?"FAT":"SKINNY"; break;
    case PROP_HAIRCOLOR: src2="HAIR"; goto _colors_;
    case PROP_SHIRTCOLOR: src2="SHIRT"; goto _colors_;
    case PROP_PANTSCOLOR: src2="PANTS"; goto _colors_;
    case PROP_SHOESCOLOR: src2="SHOES"; goto _colors_;
    default: _colors_: switch (clue->value) {
      case COLOR_BLACK: src="BLACK"; break;
      case COLOR_WHITE: src="WHITE"; break;
      case COLOR_BROWN: src="BROWN"; break;
      case COLOR_BLUE: src="BLUE"; break;
      case COLOR_RED: src="RED"; break;
      case COLOR_GREEN: src="GREEN"; break;
      case COLOR_YELLOW: src="YELLOW"; break;
    } break;
  }
  if (src[0]) {
    if (tmpc<sizeof(tmp)) tmp[tmpc]=' '; tmpc++;
    int srcc=0; while (src[srcc]) srcc++;
    if (tmpc<=sizeof(tmp)-srcc) memcpy(tmp+tmpc,src,srcc);
    tmpc+=srcc;
  }
  if (src2[0]) {
    if (tmpc<sizeof(tmp)) tmp[tmpc]=' '; tmpc++;
    int srcc=0; while (src2[srcc]) srcc++;
    if (tmpc<=sizeof(tmp)-srcc) memcpy(tmp+tmpc,src2,srcc);
    tmpc+=srcc;
  }
  if (tmpc>sizeof(tmp)) return 0;
  int dstc=abroadish_encode(dst,dsta,tmp,tmpc,speaker->trick_qual);
  return dstc;
}

/* Muffled or sleepy text, just a substitute message.
 */
 
static int whodun_muffle_text(char *dst,int dsta,const struct whodun *whodun,const struct whodun_suspect *speaker,const struct game *game) {
  const char *src=0;
  int srcc=text_get_string(&src,1,63);
  if (srcc<=dsta) memcpy(dst,src,srcc);
  return srcc;
}
 
static int whodun_sleep_text(char *dst,int dsta,const struct whodun *whodun,const struct whodun_suspect *speaker,const struct game *game) {
  const char *src=0;
  int srcc=text_get_string(&src,1,64);
  if (srcc<=dsta) memcpy(dst,src,srcc);
  return srcc;
}

/* Filter text for quantum entanglement.
 */
 
static int whodun_filter_quantumly(char *v,int c,int p) {

  // First normalize in place. Remove all space and punctuation, and make everything uppercase.
  char *dst=v;
  const char *src=v;
  int dstc=0;
  int i=c;
  for (;i-->0;src++) {
    if ((*src>='a')&&(*src<='z')) dst[dstc++]=(*src)-0x20;
    else if ((*src>='A')&&(*src<='Z')) dst[dstc++]=*src;
    else if ((*src>='0')&&(*src<='9')) dst[dstc++]=*src;
  }
  c=dstc;

  // Then a similar pass, skipping by two.
  if (p) p=1;
  dst=v;
  src=v;
  dstc=0;
  for (;p<c;p+=2) dst[dstc++]=src[p];
  
  return dstc;
}

/* Generate straight text for one clue.
 */
 
static int whodun_clue_text(
  char *dst,int dsta,
  struct whodun *whodun,
  const struct whodun_suspect *speaker,
  const struct game *game,
  const struct whodun_clue *clue
) {

  // "static" clues are just a string.
  if (clue->suspectid==SUSPECTID_STATIC) {
    const char *src=0;
    int srcc=text_get_string(&src,1,clue->propid);
    if (srcc<=dsta) memcpy(dst,src,srcc);
    return srcc;
  }
  
  // Positive or SUSPECTID_CULPRIT follow the same pattern.
  if ((clue->suspectid>0)||(clue->suspectid==SUSPECTID_CULPRIT)) {
    int name_strix;
    if (clue->suspectid==SUSPECTID_CULPRIT) {
      name_strix=65;
    } else {
      struct whodun_suspect *target=whodun_suspect_by_id(whodun,clue->suspectid);
      if (!target) return -1;
      name_strix=target->name;
    }
    const int color_strixv[]={84,85,86,87,88,89,90,91};
    int prop_strix;
    int template_strix;
    //TODO COLOR_NONE for PROP_HAIRCOLOR and PROP_SHOESCOLOR needs different strings.
    switch (clue->propid) {
      // Build, gender, and honesty only have two values, so they are always phrased positively, even if the clue is modelled negative.
      case PROP_BUILD: if (clue->negative) template_strix=clue->value?66:67; else template_strix=clue->value?67:66; break;
      case PROP_GENDER: if (clue->negative) template_strix=clue->value?68:69; else template_strix=clue->value?69:68; break;
      case PROP_HONESTY: if (clue->negative) template_strix=clue->value?73:74; else template_strix=clue->value?74:73; break;
      // Other properties have various choices, mostly depending on pluralization.
      case PROP_HAIRCOLOR: prop_strix=80; if (clue->negative) template_strix=(speaker->suspectid&1)?75:79; else template_strix=(speaker->suspectid&1)?70:78; break;
      case PROP_SHIRTCOLOR: prop_strix=81; if (clue->negative) template_strix=(speaker->suspectid&1)?77:79; else template_strix=(speaker->suspectid&1)?71:78; break;
      case PROP_PANTSCOLOR: prop_strix=82; if (clue->negative) template_strix=(speaker->suspectid&1)?76:75; else template_strix=(speaker->suspectid&1)?71:70; break;
      case PROP_SHOESCOLOR: prop_strix=83; if (clue->negative) template_strix=(speaker->suspectid&1)?76:75; else template_strix=(speaker->suspectid&1)?71:70; break;
      default: return -1;
    }
    struct text_insertion insv[]={
      {.mode='r',.r={.rid=1,.strix=name_strix}},
      {.mode='r',.r={.rid=1,.strix=color_strixv[clue->value&7]}},
      {.mode='r',.r={.rid=1,.strix=prop_strix}},
    };
    return text_format_res(dst,dsta,1,template_strix,insv,3);
  }
    
  //TODO SUSPECTID_FACT. If we're keeping that, decide how it works.
  return -1;
}

/* Compose text.
 */

int whodun_compose_text(
  char *dst,int dsta,
  struct whodun *whodun,
  const struct whodun_suspect *speaker,
  int variation,
  const struct game *game
) {

  /* Are we doing something different due to trick?
   */
  switch (speaker->trick) {
    case TRICK_BRIBE: if (!speaker->satisfied) return whodun_bribe_text(dst,dsta,whodun,speaker,game); break;
    //XXX case TRICK_ELSEWHERE: if (variation==1) return whodun_elsewhere_text(dst,dsta,whodun,speaker,game); break;
    case TRICK_SILENCE: if (variation==0) return 0; break;
    case TRICK_ABROADISH: return whodun_abroadish_text(dst,dsta,whodun,speaker,game);
    case TRICK_MUFFLE: if (!speaker->satisfied) return whodun_muffle_text(dst,dsta,whodun,speaker,game); break;
    case TRICK_SLEEP: if (variation==0) return whodun_sleep_text(dst,dsta,whodun,speaker,game); break;
  }
  
  /* Compose each clue in order, with a space between.
   */
  int dstc=0;
  const struct whodun_clue *clue=speaker->cluev;
  int i=speaker->cluec;
  for (;i-->0;clue++) {
    if (dstc) {
      if (dstc<dsta) dst[dstc]=' ';
      dstc++;
    }
    int err=whodun_clue_text(dst+dstc,dsta-dstc,whodun,speaker,game,clue);
    if (err<0) return err;
    dstc+=err;
  }
  
  /* Then tricks have an opportunity to filter it.
   */
  switch (speaker->trick) {
    case TRICK_ENTANGLED: if (dstc<=dsta) dstc=whodun_filter_quantumly(dst,dstc,variation); break;
  }
  if (dstc<dsta) dst[dstc]=0;
  return dstc;
}
