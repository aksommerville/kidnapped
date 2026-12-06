#include "game/kidnapped.h"

/* We'll need a dictionary where every letter appears in all six active positions.
 * Uppercase ASCII only.
 */
static const char *abroadish_dictionary[]={
  // Starting with the easy first position:
  "ARBLE",
  "BITTO",
  "CRITTEN",
  "DARGITH",
  "EAM",
  "FLIIR",
  "GHUND",
  "HARPLE",
  "IMDEN",
  "JU",
  "KALP",
  "LEMMITA",
  "MORGINE",
  "NIFT",
  "OGGLIC",
  "PHARBEN",
  "QUESH",
  "RHA",
  "SHARVVE",
  "TRIXLE",
  "UFTI",
  "VOPP",
  "WAZIR",
  "XI",
  "YOPPA",
  "ZUB",
  // Then all the missing letters for the second position:
  "OBCHIC",
  "SCHEU",
  "UDDA",
  "EJEJ",
  "SKYLP",
  "ONNEY",
  "SPARF",
  "EQUILLITEUX",
  "TSUL",
  "ETVUS",
  "IVI",
  "OW",
  "UX",
  "EYRTEB",
  "EZZLEU",
  // And then the third, we're wearing it down:
  "TAJ",
  "POKK",
  "ZOOZ",
  "RAQUIERIME",
  "TASEG",
  "GAWAQ",
  "YAXIV",
  // Rightmost is already complete. Second from right:
  "OMBE",
  "FLUCE",
  "PORGGE",
  "QA",
  "WY",
  "YI",
  "NORBZE",
  // And some tricksy outliers for the third from right position:
  "CIL",
  "BAKAL",
  "POQUE",
};
static int abroadish_dictionaryc=sizeof(abroadish_dictionary)/sizeof(void*);

/* Find the first match for a given letter in a given position.
 * Positions are: (1,2,3)=n from the left, or (4,5,6)=n-3 from the right.
 */
 
static const char *abroadish_choose_word(char letter,int position,int nonce) {
  if ((letter>='a')&&(letter<='z')) letter-=0x20;
  if ((letter<'A')||(letter>'Z')) return 0;
  
  /* Many combos match multiple words, and why let that redundancy go to waste?
   * Take a random seed as the third parameter and use that to select among matching candidates.
   * Going this way, we do need to search the entire dictionary at each word.
   */
  #define LIMIT 10
  const char *candidatev[LIMIT];
  int candidatec=0;
  const char **p=abroadish_dictionary;
  int i=abroadish_dictionaryc;
  for (;i-->0;p++) {
    const char *w=*p;
    switch (position) {
      case 0: if (w[0]==letter) candidatev[candidatec++]=w; break;
      case 1: if (w[0]&&(w[1]==letter)) candidatev[candidatec++]=w; break;
      case 2: if (w[0]&&w[1]&&(w[2]==letter)) candidatev[candidatec++]=w; break;
      case 3: case 4: case 5: {
          int wc=0;
          while (w[wc]) wc++;
          int wp=wc-(position-2);
          if ((wp<0)||(wp>=wc)) break;
          if (w[wp]==letter) candidatev[candidatec++]=w;
        } break;
    }
    if (candidatec>=LIMIT) break;
  }
  #undef LIMIT
  if (candidatec<1) return 0;
  if (nonce<0) nonce=0;
  return candidatev[nonce%candidatec];
}

/* Force lowercase.
 */
 
static void lowercase(char *v,int c) {
  for (;c-->0;v++) {
    if ((*v>='A')&&(*v<='Z')) (*v)+=0x20;
  }
}

/* Encode message.
 */
 
int abroadish_encode(char *dst,int dsta,const char *src,int srcc,int seed) {
  seed&=0x7fffffff;
  int position=seed%6;
  int nonce=seed/6;
  int dstc=0;
  if (!src) srcc=0; else if (srcc<0) { srcc=0; while (src[srcc]) srcc++; }
  int punct=1;
  for (;srcc-->0;src++) {
    char letter=*src;
    if ((letter>='a')&&(letter<='z')) letter-=0x20;
    if ((letter<'A')||(letter>'Z')) { // Spaces and punctuation turn into punctuation in the output.
      if (!punct) {
        if (dstc<dsta) dst[dstc]='.';
        dstc++;
        punct=1;
      }
      continue;
    }
    if (dstc) { // Space after word or punctuation.
      if (dstc<dsta) dst[dstc]=' ';
      dstc++;
    }
    const char *cipher=abroadish_choose_word(letter,position,nonce++);
    if (!cipher) { // Shouldn't happen; we've verified that every combo is possible.
      //fprintf(stderr,"NO CIPHERTEXT FOR letter '%c' position=%d nonce=%d-1\n",letter,position,nonce);
      continue;
    }
    int cipherc=0;
    while (cipher[cipherc]) cipherc++;
    if (dstc<=dsta-cipherc) {
      memcpy(dst+dstc,cipher,cipherc);
      if (punct) lowercase(dst+dstc+1,cipherc-1);
      else lowercase(dst+dstc,cipherc);
    }
    dstc+=cipherc;
    punct=0;
  }
  if (!punct) {
    if (dstc<dsta) dst[dstc]='.';
    dstc++;
  }
  if (dstc<dsta) dst[dstc]=0;
  return dstc;
}
