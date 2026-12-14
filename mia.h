#pragma once
// ESP-12E, hardware SPI, ST7789V 240x240 with CS tied low.
#include <Arduino.h>
#include <SPI.h>
#include <pgmspace.h>
#include <cmath>
#include <string.h>
#include "mia_data.h"

namespace mia {
constexpr int DC_PIN = 0, RESET_PIN = 2;
constexpr int X_OFFSET = 0, Y_OFFSET = 0;
constexpr uint8_t MADCTL = 0x00;  // 0x08 for a BGR panel
constexpr uint32_t SPI_HZ = 40000000;
constexpr int UNKNOWN = -10000;
constexpr int STRIPE = 6;

struct Values {
  int minute, ppm, temp, hum, scene;
};
static Values target{-1, UNKNOWN, UNKNOWN, UNKNOWN, 0};
static Values shown{-1, UNKNOWN, UNKNOWN, UNKNOWN, -1};

static bool is_night(bool valid, int hour, int start, int stop) {
  if (!valid || start == stop) return false;
  return start < stop ? (hour >= start && hour < stop) : (hour >= start || hour < stop);
}
static void measure(int minute, bool night, float co2, float temp, float hum) {
  bool good = std::isfinite(co2) && co2 > 0 && co2 < 100000;
  int level = good ? (co2 > 1500 ? 2 : (co2 > 1000 ? 1 : 0)) : 0;
  target.minute = minute;
  target.scene = (night ? 3 : 0) + level;
  target.ppm = good ? (int) lroundf(co2) : UNKNOWN;
  target.temp = std::isfinite(temp) && temp >= -99 && temp <= 125 ? (int) lroundf(temp) : UNKNOWN;
  target.hum = std::isfinite(hum) && hum >= 0 && hum <= 100 ? (int) lroundf(hum) : UNKNOWN;
}

// Aligned source, offsets in bytes. Pixel words are already in SPI byte order.
static inline uint8_t rd8(int p) { return pgm_read_byte(assets + p); }
static inline uint16_t rd16(int p) { return pgm_read_word(assets + p); }
static inline uint32_t rd32(int p) { return pgm_read_dword(assets + p); }
alignas(4) static uint16_t stripe[240 * STRIPE];
static uint32_t rowinfo[240];
static uint16_t palette[256];
static int texture, eyelid, symbol, key_a, key_b, weight;
static int mesh_y = -1;
static int16_t ux[32], uy[32];

// Load only the active scene's row index and palette into RAM.
static void pose(int scene, int frame, int phase, bool changed) {
  if (changed) {
    int table = AT_SCENES + 12 * scene;
    memcpy_P(palette, assets + rd32(table), sizeof(palette));
    memcpy_P(rowinfo, assets + rd32(table + 4), sizeof(rowinfo));
    texture = rd32(table + 8);
  }
  int step = AT_STEPS + (scene * 125 + frame) * 8;
  key_a = rd8(step);
  key_b = rd8(step + 1);
  eyelid = rd8(step + 2);
  weight = (int16_t) rd16(step + 4);
  symbol = (scene % 3) * 24 + phase;
  mesh_y = -1;
}

// Inverse projection, 16 px cells. Coordinates at each vertex are Q6.
static void grid(int y) {
  if (mesh_y == (y >> 4)) return;
  mesh_y = y >> 4;
  for (int i = 0; i < 32; ++i) {
    int p = AT_MESH + 4 * (mesh_y * 16 + i);
    uint32_t a = key_a == 0 ? 0 : rd32(p + (key_a - 1) * 1024);
    uint32_t b = rd32(p + (key_b - 1) * 1024);
    int ax = (int16_t) a, ay = (int16_t) (a >> 16);
    ux[i] = (int16_t) (ax + ((((int16_t) b - ax) * weight + 128) >> 8));
    uy[i] = (int16_t) (ay + ((((int16_t) (b >> 16) - ay) * weight + 128) >> 8));
  }
}
static inline uint16_t sample(int x, int y) {
  if ((unsigned) y >= 240) return 0;
  uint32_t r = rowinfo[y];
  int u = x - (int) (r & 255);
  if ((unsigned) u >= ((r >> 8) & 255)) return 0;
  return palette[rd8(texture + (int)(r >> 16) + u)];
}
static void dog(int dst, int y, int left, int right, int scene) {
  grid(y);
  int f = y & 15, t = 16 - f;
  int j = left >> 4;
  int x1 = ux[j]*t + ux[j+16]*f, y1 = uy[j]*t + uy[j+16]*f;
  for (int x = left; x < right; x += 16) {
    ++j;
    int x0 = x1, y0 = y1;
    x1 = ux[j]*t + ux[j+16]*f;
    y1 = uy[j]*t + uy[j+16]*f;
    if ((x0 | y0 | x1 | y1) == 0) {
      uint32_t r = rowinfo[y];
      int u = x - (int)(r & 255), count = (int)((r >> 8) & 255);
      int p = texture + (int)(r >> 16) + u;
      for (int k = 0; k < 16; ++k)
        stripe[dst+x+k] = u+k >= 0 && u+k < count ? palette[rd8(p+k)] : 0;
    } else {
      int sx = (x << 14) + 8192 + x0*16;
      int sy = (y << 14) + 8192 + y0*16;
      int dx = 16384 + x1 - x0, dy = y1 - y0;
      for (int k = 0; k < 16; ++k) {
        stripe[dst+x+k] = sample(sx >> 14, sy >> 14);
        sx += dx; sy += dy;
      }
    }
  }
  if (eyelid != 0) {
    int row = y - (scene == 0 ? 89 : 88);
    int start = scene == 0 ? 92 : 84;
    if (row >= 0 && row < 34 && left <= start && right >= start + 72) {
      int p = AT_LIDS + ((scene + eyelid - 1)*34 + row)*72;
      for (int k = 0; k < 72; ++k) stripe[dst+start+k] = palette[rd8(p+k)];
    }
  }
}

// Sparse rows for the thermometer, drop, hearts, wind and punctuation.
static void spans(int dst, int row) {
  int p = AT_UI_SPANS + rd16(AT_UI_ROWS + row*2);
  for (;;) {
    int x = rd8(p++), n = rd8(p++);
    if (!n) return;
    if (row < 29 && x >= 168 && shown.hum == 100) x -= 13;
    for (int i = 0; i < n; ++i) stripe[dst+x+i] = rd16(AT_UI_PAL + 2*rd8(p++));
  }
}
static void glyph(int dst, int row, int center, int code, int shade) {
  if ((unsigned) row >= 24) return;
  int src = AT_GLYPH + code*240 + row*10;
  for (int i = 0; i < 10; ++i) {
    int v = rd8(src+i);
    int k = dst + center - 10 + 2*i;
    if (v & 15) stripe[k] = rd16(AT_SHADES + 32*shade + 2*(v & 15));
    if (v >> 4) stripe[k+1] = rd16(AT_SHADES + 32*shade + 2*(v >> 4));
  }
}
static void digits(int dst, int row, int end, int value, int shade, int blanks) {
  if (value == UNKNOWN) {
    for (int n=0; n<blanks; ++n) glyph(dst,row,end-12*n,11,shade);
    return;
  }
  int v = value < 0 ? -value : value;
  do {
    glyph(dst,row,end,v%10,shade);
    end -= 12; v /= 10;
  } while (v);
  if (value < 0) glyph(dst,row,end,11,shade);
}
static void line(int dst, int y, int left, int right) {
  if (y >= 26 && y < 211) {
    dog(dst,y,left,right,shown.scene);
    if (y < 80 && shown.ppm != UNKNOWN) spans(dst,29+54*symbol+y-26);
    return;
  }
  for (int x=0; x<240; ++x) stripe[dst+x]=0;
  if (y < 26) {
    int m = shown.minute, h = m/60;
    glyph(dst,y-2,16,m < 0 ? 11 : h/10,0);
    glyph(dst,y-2,28,m < 0 ? 11 : h%10,0);
    glyph(dst,y-2,37,10,0);
    glyph(dst,y-2,46,m < 0 ? 11 : (m%60)/10,0);
    glyph(dst,y-2,58,m < 0 ? 11 : m%10,0);
    digits(dst,y-2,224,shown.ppm,shown.ppm == UNKNOWN ? 4 : 1 + shown.scene%3,4);
  } else {
    spans(dst,y-211);
    int end = shown.temp <= -10 && shown.temp != UNKNOWN ? 59 : (shown.temp >= 100 ? 59 : 47);
    digits(dst,y-212,end,shown.temp,0,2);
    glyph(dst,y-212,end+11,13,0);
    digits(dst,y-212,205,shown.hum,0,2);
    glyph(dst,y-212,222,12,0);
  }
}

// Transfer a few scanlines per scheduler pass. No full-size framebuffer.
struct Region { int left, top, right, bottom; };
static Region queue[6];
static int count = 0, part = 0, scan = 0;
static uint32_t last_frame = 0, epoch = 0;
static int previous_lid = 0;
static void rect(int l,int top,int r,int bottom) {
  queue[count++] = {l,top,r,bottom};
}
static void frame_start(uint32_t now) {
  bool changed = shown.scene != target.scene || (shown.ppm == UNKNOWN) != (target.ppm == UNKNOWN);
  bool top = shown.minute != target.minute || shown.ppm != target.ppm;
  bool bottom = shown.temp != target.temp || shown.hum != target.hum;
  shown = target;
  if (changed) epoch = now;
  uint32_t ms = (now - epoch) % 10000;
  int scene = shown.scene;
  pose(scene,ms/80,ms*72/10000%24,changed);
  count=0; part=0; last_frame=now;
  if (changed) rect(0,0,240,240);
  else {
    if (top) rect(0,0,240,26);
    if (bottom) rect(0,211,240,240);
    if (scene == 0 || scene == 2) {
      if (shown.ppm != UNKNOWN) rect(0,26,240,80);
      if (previous_lid != eyelid) rect(80,88,176,123);
      rect(80,128,208,211);
    } else if (scene == 3) {
      rect(0,26,240,176);
    } else if (scene == 4) {
      rect(0,26,240,192);
    } else if (scene == 5) {
      rect(0,26,240,160);
    } else {
      rect(0,26,240,211);
    }
  }
  previous_lid=eyelid;
  scan=queue[0].top;
}

static void command(uint8_t cmd) {
  digitalWrite(DC_PIN,LOW);
  SPI.transfer(cmd);
  digitalWrite(DC_PIN,HIGH);
}
static void param(uint8_t cmd,uint8_t data) { command(cmd); SPI.transfer(data); }
static void window(uint8_t cmd,int a,int b) {
  command(cmd);
  SPI.transfer((uint8_t)(a>>8)); SPI.transfer((uint8_t)a);
  SPI.transfer((uint8_t)(b>>8)); SPI.transfer((uint8_t)b);
}
static int stage = 0;
static uint32_t stamp = 0;
static bool awake = false;
static void tick() {
  uint32_t now=millis();
  if (stage < 4) {
    switch (stage) {
      case 0:
        pinMode(DC_PIN,OUTPUT); digitalWrite(DC_PIN,HIGH);
        pinMode(RESET_PIN,OUTPUT); digitalWrite(RESET_PIN,LOW);
        SPI.begin();
        SPI.setFrequency(SPI_HZ); SPI.setBitOrder(MSBFIRST); SPI.setDataMode(SPI_MODE3);
        break;
      case 1:
        if (now-stamp < 20) return;
        digitalWrite(RESET_PIN,HIGH);
        break;
      case 2:
        if (now-stamp < 150) return;
        command(0x11); // Sleep out
        break;
      case 3:
        if (now-stamp < 150) return;
        param(0x3A,0x55); param(0x36,MADCTL);
        command(0x21); command(0x13); // Inversion on, normal mode
        break;
    }
    stamp=now; ++stage; return;
  }
  if (part >= count) {
    if (now-last_frame < 80) return;
    frame_start(now);
  }
  uint32_t started=micros();
  do {
    Region &r=queue[part];
    int rows=r.bottom-scan;
    if (rows>STRIPE) rows=STRIPE;
    int w=r.right-r.left;
    for (int i=0;i<rows;++i) {
      line(i*240,scan+i,r.left,r.right);
      if (w!=240) memmove(stripe+i*w,stripe+i*240+r.left,w*2);
    }
    window(0x2A,X_OFFSET+r.left,X_OFFSET+r.right-1);
    window(0x2B,Y_OFFSET+scan,Y_OFFSET+scan+rows-1);
    command(0x2C);
    SPI.writeBytes(reinterpret_cast<uint8_t *>(stripe),w*rows*2);
    scan+=rows;
    if (scan>=r.bottom) {
      if (++part>=count) {
        if (!awake) { command(0x29); awake=true; }
        break;
      }
      scan=queue[part].top;
    }
  } while (micros()-started < 6500);
}
}  // namespace mia
