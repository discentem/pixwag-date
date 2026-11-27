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
} Settings;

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
    case 1: clear(&c, 0, 22, 30, 100); break;
    case 2: hslit(&c, 33, 0, 62); hslit(&c, 67, 38, 100); break;
    case 3: hslit(&c, 33, 0, 62); hslit(&c, 67, 0, 62); break;
    case 4: vslit(&c, 50, 0, 45); clear(&c, 0, 62, 50, 100); break;
    case 5: hslit(&c, 33, 38, 100); hslit(&c, 67, 0, 62); break;
    case 6: hslit(&c, 33, 38, 100); hslit(&c, 67, 35, 65); break;
    case 7: clear(&c, 0, 28, 60, 100); break;
    case 8: hslit(&c, 33, 35, 65); hslit(&c, 67, 35, 65); break;
    case 9: hslit(&c, 33, 35, 65); hslit(&c, 67, 0, 62); break;
  }
  if (strip.size.h > 0) {
    graphics_context_set_fill_color(ctx, fg);
    graphics_fill_rect(ctx, GRect(r.origin.x + strip.origin.x, r.origin.y + strip.origin.y,
                                  strip.size.w, strip.size.h), 0, GCornerNone);
  }
}

// ---------- layout ----------

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int W = b.size.w, H = b.size.h;
  int t = W / 48;
  if (t < 2) t = 2;

  bool big = W >= 200;

  // The four blocks run edge to edge, split by a thin gutter. With the date on,
  // it is knocked out (background colour) of the bottom of the two minute
  // blocks, below the lowest slit (at 67% of the block height).
  int cw = (W - t) / 2;      // left column width
  int ch = (H - t) / 2;      // top row height
  int rx = cw + t, rw = W - rx;
  int by = ch + t, bh = H - by;

  GRect cells[4] = {
    GRect(0, 0, cw, ch), GRect(rx, 0, rw, ch),
    GRect(0, by, cw, bh), GRect(rx, by, rw, bh),
  };

  int sh = big ? 26 : 20;                  // strip height
  int mb = PBL_IF_ROUND_ELSE(H * 6 / 100, 0);  // lift off the curved edge
  GRect strip = GRect(0, bh - mb - sh, 0, sh);
  for (int i = 0; i < 4; i++) {
    GRect s = GRect(0, strip.origin.y, cells[i].size.w, s_settings.show_date && i >= 2 ? sh : 0);
    draw_digit(ctx, cells[i], s_digits[i], i < 2 ? s_settings.hour : s_settings.minute,
               s_settings.bg, t, s);
  }

  if (s_settings.show_date) {
    // Weekday in the bottom-left block, day and month in the bottom-right,
    // both hugging the centre seam so round screens don't clip them.
    GFont font = fonts_get_system_font(big ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
    int ty = by + strip.origin.y - (big ? 6 : 4);  // Gothic's capitals sit low in the box
    int pad = 4;
    graphics_context_set_text_color(ctx, s_settings.bg);
    graphics_draw_text(ctx, s_weekday, font, GRect(0, ty, cw - pad, sh + 8),
                       GTextOverflowModeFill, GTextAlignmentRight, NULL);
    graphics_draw_text(ctx, s_date, font, GRect(rx + pad, ty, rw - pad, sh + 8),
                       GTextOverflowModeFill, GTextAlignmentLeft, NULL);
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
