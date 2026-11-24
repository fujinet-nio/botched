#include "visual.h"
#include "botched/wire/v1.h"
void ba_animation_begin(ba_animation *a, unsigned e) {
  a->event = e;
  a->frame = 0;
  a->active = 1;
  a->effect = 0;
  a->points = a->shunt = 0;
  /* Stock-A500 feedback: fewer render steps and roughly one-third shorter
   * holds. Spatial floors also prevent accelerated CPUs racing through moves.
   */
  a->duration =
      e == 9                                       ? 10
      : e == 8                                     ? 8
      : e == 16                                    ? 6
      : (e == 20 || e == 24 || e == 30 || e == 15) ? 8
      : (e == 1 || e == 2 || e == 3 || e == 4 || e == 5 || e == 6 || e == 7)
          ? 1
          : 5;
  a->minimum_fields = e == 9                          ? 45
                      : e == 8                        ? 30
                      : (e == 20 || e == 30)          ? 40
                      : (e == 24 || e == 15)          ? 35
                      : (e == 3 || e == 4 || e == 16) ? 30
                      : (e == 5 || e == 7)            ? 14
                                                      : 20;
}
void ba_animation_record(ba_animation *a, const uint8_t *r, unsigned n) {
  const uint8_t *p;
  unsigned e;
  if (!r || n < 13 || !bw_validate_record(r, n) || r[0] != 21)
    return; /* called after validated replay apply */
  p = r + 13;
  e = r[2];
  a->subject = 0;
  if (e == 8 || e == 9)
    a->subject = p[0];
  if (e == 19) {
    a->effect = 1;
    a->sx = p[1];
    a->sy = p[2];
    a->subject = p[0];
  }
  if (e == 28) {
    a->effect = 1;
    a->sx = p[1];
    a->sy = p[2];
    a->subject = p[4];
  }
  if (e == 24) {
    a->effect = 2;
    a->sx = p[1];
    a->sy = p[2];
  }
  if (e == 10) {
    a->effect = 3;
    a->sx = p[2];
    a->sy = p[3];
  }
  if (e == 20 || e == 17 || e == 22) {
    a->effect = e == 20 ? 4 : e == 17 ? 7 : 8;
    a->sx = p[e == 20 ? 2 : e == 17 ? 4 : 1];
    a->sy = p[e == 20 ? 3 : e == 17 ? 5 : 2];
  }
  if (e == 25 || e == 15 || e == 30) {
    a->subject = p[e == 25 ? 1 : 0];
    a->effect = e == 25 ? 5 : 6;
    if (e == 30) {
      a->points = p[1];
      a->shunt = p[2] == 4;
      if (a->shunt)
        a->minimum_fields = 60;
    } else if (e == 15)
      a->points = 5;
  }
  if (a->subject && a->subject <= 4) {
    a->tx = a->before.players[a->subject - 1][2];
    a->ty = a->before.players[a->subject - 1][3];
    /* A disabled owner may still earn sabotage points. Its cleared position
     * is not a board location: retain the caption/hold, omit a false burst. */
    if (a->effect == 6 && (a->before.players[a->subject - 1][1] & 1))
      a->effect = 0;
    if (a->effect == 5 || a->effect == 6) {
      a->sx = a->tx;
      a->sy = a->ty;
    }
  }
}
int ba_animation_advance(ba_animation *a, uint32_t elapsed_fields) {
  if (!a->active)
    return -1;
  if (a->minimum_fields &&
      elapsed_fields <
          ((uint32_t)(a->frame + 1) * a->minimum_fields + a->duration - 1) /
              a->duration)
    return -1;
  return ba_animation_tick(a);
}
int ba_animation_tick(ba_animation *a) {
  if (!a->active)
    return 0;
  if (++a->frame < a->duration)
    return 0;
  a->active = 0;
  return 1;
}
int ba_effect_cell(const ba_animation *a, int x, int y) {
  int sx = a->sx, sy = a->sy;
  if (!a->active || !a->effect)
    return 0;
  if (a->effect == 1)
    return (x == sx && x == a->tx && y >= (sy < a->ty ? sy : a->ty) &&
            y <= (sy > a->ty ? sy : a->ty)) ||
           (y == sy && y == a->ty && x >= (sx < a->tx ? sx : a->tx) &&
            x <= (sx > a->tx ? sx : a->tx));
  if (a->effect == 3)
    return x == sx && y == sy;
  /* Rays extend at most 23 pixels from the tile centre: three cells across.
   * Floating labels are tracked separately by their actual screen rectangle. */
  return x >= sx - 1 && x <= sx + 1 && y >= sy - 1 && y <= sy + 1;
}
int ba_lerp(int from, int to, const ba_animation *a) {
  if (!a->active)
    return to;
  return from + (to - from) * (int)a->frame / (int)a->duration;
}
unsigned ba_tile_image(const ba_world *w, unsigned cell) {
  unsigned k = (w->tiles[cell / 2] >> ((cell & 1) * 4)) & 15, i, j, dir;
  if (k > 13)
    return 0;
  for (i = 0; i < w->attributes_count; ++i) {
    const uint8_t *a = w->attributes[i];
    if ((unsigned)a[1] * w->width + a[0] != cell)
      continue;
    if (k == 2)
      return BA_SPAWN + (a[2] - 1) % 4;
    if (k == 3)
      return 18 + (a[2] - 1) % 4;
    if (k == 7)
      return 39 + (a[4] & 3);
    if (k == 5) {
      dir = a[4];
      for (j = 0; j < w->groups_count; ++j)
        if (w->groups[j][0] == a[2] && w->groups[j][1])
          dir = (dir + 2) & 3;
      return 14 + (dir & 3);
    }
    break;
  }
  return k;
}
