// Arnouds Fuzzy Time: the time in words, a 24 hour bar with moon and daylight,
// an optional countdown in days, and a bar for the minutes of the phrase.
#include <pebble.h>

#include "logic.h"
#include "phrases.h"
#include "unpack.h"

#define KEY_SUNRISE 1
#define KEY_SUNSET 2
#define KEY_QUARTERS 3
#define KEY_TARGET 4

#define WORDS_TOP 25
#define BAR_X 3
#define BAR_Y 5
#define BAR_H 16

static Window *s_window;
static Layer *s_layer;
static GBitmap *s_words;
static GBitmap *s_digits;
static uint32_t s_loaded;          // resource in s_words
static int s_sunrise = -1;         // minutes after midnight, -1: unknown
static int s_sunset = -1;
static bool s_quarters;
static int s_target;               // yyyymmdd, 0: nothing to count to
static struct tm s_now;

static void prv_unpack_into(GBitmap *bitmap, uint32_t resource, int rows) {
  const ResHandle handle = resource_get_handle(resource);
  const size_t size = resource_size(handle);
  uint8_t *packed = malloc(size);
  if (bitmap && packed) {
    resource_load(handle, packed, size);
    unpack(packed, size, gbitmap_get_data(bitmap), gbitmap_get_bytes_per_row(bitmap), rows);
  }
  free(packed);
}

// A white disc outline with the lit part of the moon.
static void prv_moon(GContext *ctx, GPoint centre) {
  static const int8_t HALF[] = {6, 6, 6, 5, 4, 3, 0};     // half width, r = 6
  const int age = logic_moon(time(NULL));
  const int32_t turn = cos_lookup(TRIG_MAX_ANGLE * age / 1000);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  for (int dy = -6; dy <= 6; dy++) {
    const int w = HALF[abs(dy)];
    const int edge = (int)(w * turn / TRIG_MAX_RATIO);
    const int from = age < 500 ? edge : -w;
    const int to = age < 500 ? w : -edge;
    if (to > from) {
      graphics_draw_line(ctx, GPoint(centre.x + from, centre.y + dy),
                         GPoint(centre.x + to, centre.y + dy));
    }
  }
  graphics_draw_circle(ctx, centre, 6);
}

// The day from 0 to 24 hours: moon, daylight in white, a line for now.
static void prv_day_bar(GContext *ctx, int width) {
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_draw_rect(ctx, GRect(BAR_X, BAR_Y, width, BAR_H));
  if (s_sunrise >= 0 && s_sunset > s_sunrise) {
    const int from = BAR_X + s_sunrise * width / 1440;
    const int to = BAR_X + s_sunset * width / 1440;
    graphics_fill_rect(ctx, GRect(from, BAR_Y, to - from, BAR_H), 0, GCornerNone);
  }
  prv_moon(ctx, GPoint(BAR_X + 9, BAR_Y + BAR_H / 2));
  const int now = BAR_X + (s_now.tm_hour * 60 + s_now.tm_min) * (width - 1) / 1440;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(now - 2, BAR_Y + 1, 5, BAR_H - 2), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(now, BAR_Y - 3, 2, BAR_H + 6), 0, GCornerNone);
}

// The number of days left, black on white at the top right: a circle for one
// digit, a box for more.
static void prv_countdown(GContext *ctx, int days) {
  char text[12];
  snprintf(text, sizeof(text), "%d", days);
  int wide = -2;
  for (const char *c = text; *c; c++) {
    wide += (*c == '1' ? 5 : 9) + 2;
  }
  graphics_context_set_fill_color(ctx, GColorWhite);
  const int left = days < 10 ? 121 : 109;
  if (days < 10) {
    graphics_fill_circle(ctx, GPoint(131, BAR_Y + BAR_H / 2), 10);
  } else {
    graphics_fill_rect(ctx, GRect(left, BAR_Y - 2, 33, BAR_H + 4), 4, GCornersAll);
  }
  graphics_context_set_compositing_mode(ctx, GCompOpClear);     // paint black
  int x = left + ((days < 10 ? 21 : 33) - wide) / 2;
  for (const char *c = text; *c && s_digits; c++) {
    const int n = *c - '0';
    const int w = n == 1 ? 5 : 9;
    GBitmap *glyph = gbitmap_create_as_sub_bitmap(s_digits, GRect(n * 14 + (9 - w) / 2, 0, w, 14));
    if (glyph) {
      graphics_draw_bitmap_in_rect(ctx, glyph, GRect(x, BAR_Y + 1, w, 14));
      gbitmap_destroy(glyph);
    }
    x += w + 2;
  }
}

// One part per minute of the phrase; in quarters with marks at -5, 0 and +5.
static void prv_minute_bar(GContext *ctx) {
  const int parts = logic_parts(s_now.tm_min, s_quarters);
  graphics_context_set_fill_color(ctx, GColorWhite);
  if (!s_quarters) {
    graphics_fill_rect(ctx, GRect(0, 164, parts * 144 / 5, 2), 0, GCornerNone);
    return;
  }
  for (int i = 0; i < 15; i++) {
    const int a = i * 144 / 15 + 1, b = (i + 1) * 144 / 15 - 1;
    const int top = i < parts ? 161 : 166;
    graphics_fill_rect(ctx, GRect(a, top, b - a + 1, 168 - top), 0, GCornerNone);
  }
  static const int8_t MARKS[][2] = {{2, 5}, {7, 9}, {12, 5}};     // part, height
  for (int i = 0; i < 3; i++) {
    const int part = MARKS[i][0];
    const int x = (part * 144 / 15 + (part + 1) * 144 / 15) / 2;
    graphics_fill_rect(ctx, GRect(x - 1, 158 - MARKS[i][1], 2, MARKS[i][1] + 1), 0, GCornerNone);
  }
}

static void prv_draw(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  const int visible = layer_get_unobstructed_bounds(layer).size.h;
  const bool obstructed = visible < bounds.size.h;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  // With Timeline Quick View only the words stay.
  if (s_words) {
    graphics_context_set_compositing_mode(ctx, GCompOpOr);
    graphics_draw_bitmap_in_rect(
        ctx, s_words, GRect(0, obstructed ? (visible - WORDS_HEIGHT) / 2 : WORDS_TOP, 144,
                            WORDS_HEIGHT));
  }
  if (obstructed) {
    return;
  }
  const int days = logic_days_left(s_now.tm_year + 1900, s_now.tm_mon + 1, s_now.tm_mday, s_target);
  // the bar takes the room the countdown leaves
  prv_day_bar(ctx, days < 0 ? 138 : (days < 10 ? 113 : 101));
  if (days >= 0) {
    prv_countdown(ctx, days);
  }
  prv_minute_bar(ctx);
}

static void prv_update(const struct tm *t) {
  s_now = *t;
  int step, spoken;
  logic_phrase(t->tm_hour, t->tm_min, s_quarters, &step, &spoken);
  if (PHRASES[step][spoken] != s_loaded) {
    s_loaded = PHRASES[step][spoken];
    prv_unpack_into(s_words, s_loaded, WORDS_HEIGHT);
  }
  layer_mark_dirty(s_layer);
}

static void prv_refresh(void) {
  const time_t now = time(NULL);
  prv_update(localtime(&now));
}

static void prv_request(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) == APP_MSG_OK) {
    dict_write_uint8(out, MESSAGE_KEY_REQUEST, 1);
    app_message_outbox_send();
  }
}

static void prv_tick(struct tm *tick_time, TimeUnits changed) {
  prv_update(tick_time);
  // every hour, and every ten minutes as long as the times are not known
  if (tick_time->tm_min == 0 || (s_sunrise < 0 && tick_time->tm_min % 10 == 0)) {
    prv_request();
  }
}

static void prv_first_request(void *data) {
  prv_request();
}

// From the phone: sun times, and from the settings page QUARTERS and TARGET.
static void prv_received(DictionaryIterator *received, void *context) {
  const Tuple *rise = dict_find(received, MESSAGE_KEY_SUNRISE);
  const Tuple *set = dict_find(received, MESSAGE_KEY_SUNSET);
  const Tuple *quarters = dict_find(received, MESSAGE_KEY_QUARTERS);
  const Tuple *target = dict_find(received, MESSAGE_KEY_TARGET);
  if (rise && set) {
    s_sunrise = rise->value->int32;
    s_sunset = set->value->int32;
    persist_write_int(KEY_SUNRISE, s_sunrise);
    persist_write_int(KEY_SUNSET, s_sunset);
  }
  if (quarters) {
    s_quarters = quarters->value->int32 != 0;
    persist_write_bool(KEY_QUARTERS, s_quarters);
  }
  if (target) {
    s_target = target->value->int32;
    persist_write_int(KEY_TARGET, s_target);
  }
  prv_refresh();
}

static void prv_unobstructed(AnimationProgress progress, void *context) {
  layer_mark_dirty(s_layer);
}

static void prv_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_words = gbitmap_create_blank(GSize(144, WORDS_HEIGHT), GBitmapFormat1Bit);
  s_digits = gbitmap_create_blank(GSize(144, 14), GBitmapFormat1Bit);
  prv_unpack_into(s_digits, RESOURCE_ID_DIGITS, 14);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, prv_draw);
  layer_add_child(root, s_layer);
  prv_refresh();
}

static void prv_unload(Window *window) {
  layer_destroy(s_layer);
  gbitmap_destroy(s_words);
  gbitmap_destroy(s_digits);
}

int main(void) {
  if (persist_exists(KEY_SUNRISE)) {
    s_sunrise = persist_read_int(KEY_SUNRISE);
    s_sunset = persist_read_int(KEY_SUNSET);
  }
  s_quarters = persist_exists(KEY_QUARTERS) && persist_read_bool(KEY_QUARTERS);
  s_target = persist_exists(KEY_TARGET) ? persist_read_int(KEY_TARGET) : 0;

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){.load = prv_load, .unload = prv_unload});
  window_stack_push(s_window, true);

  app_message_register_inbox_received(prv_received);
  app_message_open(96, 64);
  app_timer_register(3000, prv_first_request, NULL);     // when the phone side is up
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick);
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){.change = prv_unobstructed}, NULL);
  app_event_loop();
  unobstructed_area_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}
