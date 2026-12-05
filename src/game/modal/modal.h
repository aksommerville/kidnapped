/* modal.h
 */
 
#ifndef MODAL_H
#define MODAL_H

struct modal;
struct modal_type;
struct sprite;
struct whodun_suspect;
struct game;

struct modal {
  const struct modal_type *type;
  int defunct; // Set nonzero to delete me at the next opportunity.
  int opaque; // If nonzero, we won't bother rendering anything below.
  int capture; // If nonzero, nothing below me gets updated.
};

struct modal_type {
  const char *name;
  int objlen;
  void (*del)(struct modal *modal);
  int (*init)(struct modal *modal,const void *args,int argslen);
  void (*update)(struct modal *modal,double elapsed);
  void (*render)(struct modal *modal);
};

void modal_del(struct modal *modal);
struct modal *modal_new(const struct modal_type *type,const void *args,int argslen);

struct modal *modal_spawn(const struct modal_type *type,const void *args,int argslen);

struct modal *topmost_modal();
struct modal *topmost_modal_of_type(const struct modal_type *type);
int modals_should_suppress_clock();

/* Updating returns >0 if a modal was updated.
 * If it returns zero, main should proceed with updating the game.
 * No errors.
 * (bgpresent) if we rendered the game below, otherwise modals_render must clear.
 */
int modals_update(double elapsed);
void modals_render(int bgpresent);
int modals_will_overwrite_framebuffer();

void modals_drop_all();

/* Types.
 ******************************************************************************/
 
extern const struct modal_type modal_type_hello;
extern const struct modal_type modal_type_pause;
extern const struct modal_type modal_type_dialogue;
extern const struct modal_type modal_type_gameover;
extern const struct modal_type modal_type_enum;
extern const struct modal_type modal_type_text;

/* "page" is used by modal_type_pause, for the sub-content.
 */
struct page {
  uint8_t title_tileid;
  struct modal *owner;
  void *extra;
  void (*del)(struct page *page);
  void (*move)(struct page *page,int dx,int dy);
  void (*activate)(struct page *page);
  void (*unfocus)(struct page *page); // Lose input focus.
  void (*focus)(struct page *page); // Come into view. NOT the reverse of focus exactly.
  void (*update)(struct page *page,double elapsed);
  void (*render)(struct page *page,int x,int y,int w,int h);
};

int page_things_init(struct page *page,struct modal *owner);
int page_system_init(struct page *page,struct modal *owner);
int page_map_init(struct page *page,struct modal *owner);
int page_clues_init(struct page *page,struct modal *owner);
int page_suspects_init(struct page *page,struct modal *owner);
int page_accuse_init(struct page *page,struct modal *owner);
void modal_pause_focus_page_list(struct modal *modal);
void modal_pause_dismiss(struct modal *modal);

struct modal_args_dialogue {
  const char *text;
  int textc;
  uint32_t fgcolor,bgcolor;
  const struct sprite *speaker;
  double speakerx,speakery; // Only used if nonzero, and (speaker) null. World meters.
  int screenx,screeny; // Third chance: A focus position in framebuffer pixels. If (screenx>0).
  const char *caption;
  int captionc;
  uint32_t captioncolor;
  int skip_fade_in;
  int skip_fade_out;
};

struct modal *begin_witness_dialogue(struct game *game,struct whodun_suspect *suspect,struct sprite *witness,int skip_fade_in,int variation);

/* Leave (g.game) and especially (g.game->whodun) in scope during gameover.
 */
struct modal_args_gameover {
  int suspectid_arrested;
};

struct modal_args_enum {
  int prompt_strix; // Zero is perfectly sensible.
  const struct text_insertion *prompt_insv;
  int prompt_insc;
  void (*cb)(struct modal *modal,int result); // result is strix or 0 if cancelled
  void *userdata;
};

int modal_enum_add_option(struct modal *modal,int strix,int enable); // There's a hard-coded limit.
int modal_enum_set_default(struct modal *modal,int strix); // If you don't set, it's the first option.
void *modal_enum_get_userdata(const struct modal *modal);

struct modal_args_text {
  int prompt_strix;
  void (*cb)(struct modal *modal,int result,const char *text,int textc); // result is 0 (cancelled) or 1 (submitted)
  void *userdata;
  uint32_t promptcolor;
  uint32_t entrycolor;
};

void *modal_text_get_userdata(const struct modal *modal);

#endif
