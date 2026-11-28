// Pixwag Color Date: full-screen blocky Pixwag-style face with the date set into the seam.
// Hours on the top row, minutes on the bottom row. Each digit is a solid
// block with background-coloured cuts that leave the digit's shape.
#include <pebble.h>

#define SETTINGS_KEY 2

typedef struct {
  GColor hour;
  GColor minute;
  GColor bg;
  bool show_date;
  // Added later: kept at the end so settings saved by older versions still load.
  GColor date_color;
  bool custom_date_color;  // false: knocked out of the strip / row colours
  uint8_t date_pos;        // POS_*
} Settings;

enum { POS_BOTTOM = 0, POS_TOP = 1, POS_BETWEEN = 2 };

static Settings s_settings;
static Window *s_window;
static Layer *s_canvas;
static int s_digits[4];
static char s_weekday[8];
static char s_date[16];

// ---------- settings ----------

static void settings_defaults(void) {
  s_settings.hour = GColorWhite;
  s_settings.minute = GColorLightGray;
  s_settings.bg = GColorBlack;
  // Round screens clip the date, so it starts off there (see README).
  s_settings.show_date = PBL_IF_ROUND_ELSE(false, true);
  s_settings.date_color = GColorWhite;
  s_settings.custom_date_color = false;
  s_settings.date_pos = POS_BOTTOM;
}

static void settings_load(void) {
  settings_defaults();
  persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;
  if ((t = dict_find(iter, MESSAGE_KEY_HourColor))) s_settings.hour = GColorFromHEX(t->value->int32);
  if ((t = dict_find(iter, MESSAGE_KEY_MinuteColor))) s_settings.minute = GColorFromHEX(t->value->int32);
  if ((t = dict_find(iter, MESSAGE_KEY_BackgroundColor))) s_settings.bg = GColorFromHEX(t->value->int32);
  if ((t = dict_find(iter, MESSAGE_KEY_ShowDate))) s_settings.show_date = t->value->uint8 != 0;
  if ((t = dict_find(iter, MESSAGE_KEY_DateColor))) s_settings.date_color = GColorFromHEX(t->value->int32);
  if ((t = dict_find(iter, MESSAGE_KEY_CustomDateColor))) s_settings.custom_date_color = t->value->uint8 != 0;
  if ((t = dict_find(iter, MESSAGE_KEY_DatePosition))) {
    // Clay sends select values as strings.
    int pos = t->type == TUPLE_CSTRING ? atoi(t->value->cstring) : (int)t->value->int32;
    s_settings.date_pos = (pos >= POS_BOTTOM && pos <= POS_BETWEEN) ? pos : POS_BOTTOM;
  }
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  window_set_background_color(s_window, s_settings.bg);
  layer_mark_dirty(s_canvas);
}

// ---------- digit drawing ----------
// Cuts are given in percent of the digit block; slits are `t` pixels thick.

typedef struct {
  GContext *ctx;
  GRect r;
  int t;
} Cell;

static int px(int len, int pct) { return len * pct / 100; }

// Digits 1, 4 and 7 clear a notch in their bottom-left corner. This is the notch's
// right edge in percent of the block (0 = the digit has no such notch).
static int notch_pct(int d) { return d == 1 ? 26 : (d == 4 || d == 7) ? 30 : 0; }

// Clear a rectangle given as percentages of the block.
static void clear(Cell *c, int x0, int y0, int x1, int y1) {
  GRect r = c->r;
  int ax = r.origin.x + px(r.size.w, x0), ay = r.origin.y + px(r.size.h, y0);
  int bx = r.origin.x + px(r.size.w, x1), by = r.origin.y + px(r.size.h, y1);
  graphics_fill_rect(c->ctx, GRect(ax, ay, bx - ax, by - ay), 0, GCornerNone);
}

// Horizontal slit centred on height `y`, spanning x0..x1 (percent).
static void hslit(Cell *c, int y, int x0, int x1) {
  GRect r = c->r;
  int ax = r.origin.x + px(r.size.w, x0), bx = r.origin.x + px(r.size.w, x1);
  int cy = r.origin.y + px(r.size.h, y) - c->t / 2;
  graphics_fill_rect(c->ctx, GRect(ax, cy, bx - ax, c->t), 0, GCornerNone);
}

// Vertical slit centred on width `x`, spanning y0..y1 (percent).
static void vslit(Cell *c, int x, int y0, int y1) {
  GRect r = c->r;
  int ay = r.origin.y + px(r.size.h, y0), by = r.origin.y + px(r.size.h, y1);
  int cx = r.origin.x + px(r.size.w, x) - c->t / 2;
  graphics_fill_rect(c->ctx, GRect(cx, ay, c->t, by - ay), 0, GCornerNone);
}

// `strip` > 0 re-fills that rectangle (relative to the block) in the digit colour
// after the cuts, so knocked-out date text always sits on solid colour.
static void draw_digit(GContext *ctx, GRect r, int d, GColor fg, GColor bg, int t, GRect strip) {
  graphics_context_set_fill_color(ctx, fg);
  graphics_fill_rect(ctx, r, 0, GCornerNone);
  graphics_context_set_fill_color(ctx, bg);
  Cell c = { ctx, r, t };
  switch (d) {
    case 0: vslit(&c, 50, 22, 78); break;
    case 1: clear(&c, 0, 22, notch_pct(1), 100); break;
    case 2: hslit(&c, 33, 0, 62); hslit(&c, 67, 38, 100); break;
    case 3: hslit(&c, 33, 0, 62); hslit(&c, 67, 0, 62); break;
    case 4: vslit(&c, notch_pct(4), 0, 45); clear(&c, 0, 62, notch_pct(4), 100); break;
    case 5: hslit(&c, 33, 38, 100); hslit(&c, 67, 0, 62); break;
    case 6: hslit(&c, 33, 38, 100); hslit(&c, 67, 35, 65); break;
    case 7: clear(&c, 0, 28, notch_pct(7), 100); break;
    case 8: hslit(&c, 33, 35, 65); hslit(&c, 67, 35, 65); break;
    case 9: hslit(&c, 33, 35, 65); hslit(&c, 67, 0, 62); break;
  }
  if (strip.size.h > 0) {
    graphics_context_set_fill_color(ctx, fg);
    graphics_fill_rect(ctx, GRect(r.origin.x + strip.origin.x, r.origin.y + strip.origin.y,
                                  r.size.w - strip.origin.x, strip.size.h), 0, GCornerNone);
  }
}

// ---------- layout ----------

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int W = b.size.w, H = b.size.h;
  int t = W / 48;
  if (t < 2) t = 2;

  bool big = W >= 200;

  // The four blocks run edge to edge. Where the date goes depends on the setting:
  //   bottom:  knocked out of a strip at the bottom of the two minute blocks
  //   top:     knocked out of a strip at the top of the two hour blocks
  //   between: in a band between the two rows
  // The strips sit clear of the digits' slits (33% and 67% of the block height).
  bool date = s_settings.show_date;
  int pos = s_settings.date_pos;
  bool between = date && pos == POS_BETWEEN;
  bool top = date && pos == POS_TOP, bottom = date && pos == POS_BOTTOM;
  int band = between ? (big ? 30 : 22) : t;
  int cw = (W - t) / 2;      // left column width
  int ch = (H - band) / 2;   // top row height
  int rx = cw + t, rw = W - rx;
  int by = ch + band, bh = H - by;

  GRect cells[4] = {
    GRect(0, 0, cw, ch), GRect(rx, 0, rw, ch),
    GRect(0, by, cw, bh), GRect(rx, by, rw, bh),
  };

  int sh = big ? 26 : 20;                          // strip height
  int margin = PBL_IF_ROUND_ELSE(H * 6 / 100, 0);  // lift off the curved edge
  int strip_y = top ? margin : bh - margin - sh;   // relative to its block
  int pad = 4;                                     // text inset from the centre seam
  GFont font = fonts_get_system_font(big ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);

  // A bottom strip would otherwise run across the notch of a 1, 4 or 7 and turn its
  // straight stem into a hook. Start the strip at the notch edge when the text fits
  // to the right of it; otherwise fall back to the full-width strip.
  int strip_x[4] = {0, 0, 0, 0};
  int date_dx = 0;  // shifts the day/month text clear of a notch in the right block
  if (bottom) {
    GRect big_box = GRect(0, 0, W, 100);
    int ww = graphics_text_layout_get_content_size(s_weekday, font, big_box,
                                                   GTextOverflowModeFill, GTextAlignmentLeft).w;
    int dw = graphics_text_layout_get_content_size(s_date, font, big_box,
                                                   GTextOverflowModeFill, GTextAlignmentLeft).w;
    int nl = px(cw, notch_pct(s_digits[2]));
    if (nl > 0 && ww + pad + 2 <= cw - nl) strip_x[2] = nl;
    int nr = px(rw, notch_pct(s_digits[3]));
    if (nr > 0 && dw + pad + 2 <= rw - nr) {
      strip_x[3] = nr;
      date_dx = nr;
    }
  }
  for (int i = 0; i < 4; i++) {
    bool has_strip = (top && i < 2) || (bottom && i >= 2);
    GRect strip = GRect(strip_x[i], strip_y, cells[i].size.w, has_strip ? sh : 0);
    draw_digit(ctx, cells[i], s_digits[i], i < 2 ? s_settings.hour : s_settings.minute,
               s_settings.bg, t, strip);
  }

  if (date) {
    // Gothic draws capitals several pixels below the top of its box.
    int lift = big ? 6 : 4;
    GColor wd_color, dt_color;
    if (s_settings.custom_date_color) {
      wd_color = dt_color = s_settings.date_color;
    } else if (between) {
      wd_color = s_settings.hour;
      dt_color = s_settings.minute;
    } else {
      wd_color = dt_color = s_settings.bg;  // knocked out of the strip
    }

    if (between) {
      // Weekday flush left, day and month flush right; on round screens keep
      // the text in from the curved edge.
      int pad = PBL_IF_ROUND_ELSE(W * 8 / 100, 1);
      GRect tr = GRect(pad, ch - 1, W - 2 * pad, band + 8);
      graphics_context_set_text_color(ctx, wd_color);
      graphics_draw_text(ctx, s_weekday, font, tr, GTextOverflowModeFill, GTextAlignmentLeft, NULL);
      graphics_context_set_text_color(ctx, dt_color);
      graphics_draw_text(ctx, s_date, font, tr, GTextOverflowModeFill, GTextAlignmentRight, NULL);
    } else {
      // Weekday in the left block, day and month in the right, both hugging
      // the centre seam so round screens don't clip them.
      int ty = (top ? 0 : by) + strip_y - lift;
      graphics_context_set_text_color(ctx, wd_color);
      graphics_draw_text(ctx, s_weekday, font, GRect(0, ty, cw - pad, sh + 8),
                         GTextOverflowModeFill, GTextAlignmentRight, NULL);
      graphics_context_set_text_color(ctx, dt_color);
      graphics_draw_text(ctx, s_date, font, GRect(rx + pad + date_dx, ty, rw - pad - date_dx, sh + 8),
                         GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    }
  }
}

// ---------- time ----------

static void upcase(char *s) {
  for (; *s; s++) {
    if (*s >= 'a' && *s <= 'z') *s -= 'a' - 'A';
  }
}

static void update_time(struct tm *now) {
  int h = now->tm_hour;
  if (!clock_is_24h_style()) {
    h %= 12;
    if (h == 0) h = 12;
  }
  s_digits[0] = h / 10;
  s_digits[1] = h % 10;
  s_digits[2] = now->tm_min / 10;
  s_digits[3] = now->tm_min % 10;

  // e.g. "FRI" and "27 NOV"
  strftime(s_weekday, sizeof(s_weekday), "%a", now);
  strftime(s_date, sizeof(s_date), "%d %b", now);
  upcase(s_weekday);
  upcase(s_date);

  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void tick(struct tm *now, TimeUnits changed) { update_time(now); }

// ---------- app ----------

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

static void init(void) {
  settings_load();
  s_window = window_create();
  window_set_background_color(s_window, s_settings.bg);
  window_set_window_handlers(s_window, (WindowHandlers){ .load = window_load, .unload = window_unload });
  window_stack_push(s_window, true);

  time_t t = time(NULL);
  update_time(localtime(&t));
  tick_timer_service_subscribe(MINUTE_UNIT, tick);

  app_message_register_inbox_received(inbox_received);
  app_message_open(256, 64);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
