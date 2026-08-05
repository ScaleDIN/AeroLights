/* =====================================================================
   AeroLights 1.3.0 — model aircraft lighting for ESP-01 / ESP-01S
   -----------------------------------------------------------------
   NEW IN 1.3
     * Countdown bar: LEDs drain one-by-one as AP grace expires
     * 16-bit dithering pipeline — smooth dimming below 1 LSB
     * Configurable dim curve: gamma 2.2 / sqrt / smoothstep
     * Minimum output floor so LEDs never drop below WS2812 threshold
     * 3 user-named custom scenes (SC_CUSTOM1/2/3)
     * Per-channel ↺ reset button
     * Default map hints + Reset all assignments button
     * Scene reset button
   -----------------------------------------------------------------
   BOARD:  Generic ESP8266 / ESP-01S 1M
   FLASH:  1MB (FS:64KB OTA:~470KB)  — needed for OTA
   LIBS:   Adafruit NeoPixel  OR  NeoPixelBus (USE_DMA 1)
   ===================================================================== */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include <EEPROM.h>

// ---------------------------------------------------------------- build
#define FW_VERSION   "1.3.0"
#define MAX_LEDS     60
#define LED_PIN      4
#define USE_DMA      1
#define FRAME_MS     4
#define AP_PASSWORD  "flyfast1"
#define OTA_PASSWORD ""
#define RC_ENABLE    0
#define RC_PIN       0
#define SOLO_SECS    30
#define AP_RECOVERY_MS 180000UL  // bring AP back if STA reconnect fails for this long (3 min)
#define STA_RETRY_INTERVAL_MS 120000UL  // how often to open a retry window while stuck on fallback AP (2 min)
#define STA_RETRY_WINDOW_MS     8000UL  // how long each retry window stays open before reverting to pure AP (8 sec)

#if USE_DMA
  #include <NeoPixelBus.h>
  NeoPixelBus<NeoGrbFeature, NeoEsp8266Dma800KbpsMethod> strip(MAX_LEDS);
#else
  #include <Adafruit_NeoPixel.h>
  Adafruit_NeoPixel strip(MAX_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

// --------------------------------------------------------- functions
enum : uint8_t {
  FN_NONE=0,FN_NAV_PORT,FN_NAV_STBD,FN_NAV_TAIL,
  FN_STROBE_TAIL,FN_STROBE_L,FN_STROBE_R,
  FN_BEACON_TOP,FN_BEACON_BOT,FN_LANDING_L,FN_LANDING_R,
  FN_TAXI,FN_AUX,FN_FORM_TOP,FN_FORM_SIDE,
  FN_AFTERBURNER,FN_COCKPIT,FN_GEAR_BAY,
  FN_CUSTOM1,FN_CUSTOM2,FN_CUSTOM3,FN_CUSTOM4,  // user-defined channels
  FN_CUSTOM5,FN_CUSTOM6,FN_CUSTOM7,FN_CUSTOM8,
  FN_COUNT   // 26
};
enum : uint8_t {
  MODE_STEADY=0,MODE_FLASH1,MODE_FLASH2,MODE_FLASH3,MODE_PULSE,MODE_BLINK,MODE_FLAME,MODE_IDSTROBE,MODE_CUSTOM_STROBE,MODE_BOUNCE,MODE_COUNT
};
enum : uint8_t {
  SC_OFF=0,SC_GROUND,SC_TAXI,SC_FLIGHT,SC_NIGHT,SC_IDENT,
  SC_COMBAT,SC_APPROACH,SC_CUSTOM1,SC_CUSTOM2,SC_CUSTOM3,SC_CUSTOM4,
  SC_CUSTOM5,SC_CUSTOM6,SC_CUSTOM7,SC_CUSTOM8,
  SC_COUNT   // 16
};

// ---------------------------------------------------------- dim curve
#define DC_GAMMA  1   // gamma 2.2  (default)
#define DC_SQRT   2   // sqrt (brighter low end)
#define DC_SMOOTH 3   // smoothstep S-curve

// ------------------------------------------------------------ config
#define CFG_MAGIC   0x41455242UL   // "AERB"
#define CFG_VERSION 13

#define FLAG_GAMMA     0x01
#define FLAG_SELFTEST  0x02
#define FLAG_AUTOSAVE  0x04
#define FLAG_APALWAYS  0x08
#define FLAG_LOSTALARM 0x10

struct __attribute__((packed)) ChannelCfg {
  uint8_t  r,g,b,level,mode;
  uint16_t period,onTime;
  uint8_t  phase;
};  // 10 bytes

// A user-programmable strobe pattern: an ordered sequence of flash groups,
// each with its own flash count and the gap that follows it, looping back
// to group 0 after the last group's gap. This is a fully general version of
// the fixed NORM/A-F table used by MODE_IDSTROBE — e.g. a "2-4 Flash"
// pattern is simply two groups: {count:2, gapMs:X} then {count:4, gapMs:Y}.
struct __attribute__((packed)) StrobeGroup { uint8_t count; uint16_t gapMs; }; // 3 bytes
#define MAX_STROBE_GROUPS 4
struct __attribute__((packed)) StrobePattern {
  uint8_t     numGroups;                  // 0 = slot unused/blank
  StrobeGroup groups[MAX_STROBE_GROUPS];  // 4*3 = 12 bytes
  char        name[9];                    // 8 chars + null
}; // 1+12+9 = 22 bytes
#define NUM_STROBE_SLOTS 4

struct __attribute__((packed)) Config {
  uint32_t   magic;
  uint16_t   version;
  uint8_t    numLeds,master;
  uint16_t   maxMilliamps;
  uint8_t    bootScene,flags;
  uint16_t   lostMinutes,apCountdown;
  uint8_t    ledPin;
  uint8_t    minBright;      // minimum LED output floor (0=off)
  uint8_t    dimCurve;       // 1=gamma2.2  2=sqrt  3=smoothstep
  uint32_t   sceneMask[SC_COUNT];  // 16*4 = 64 bytes
  ChannelCfg ch[FN_COUNT];         // 26*10 = 260 bytes
  uint8_t    map[MAX_LEDS];        // 60 bytes — primary function per LED
  uint8_t    map2[MAX_LEDS];       // 60 bytes — secondary function
  uint8_t    map3[MAX_LEDS];       // 60 bytes — tertiary function (highest priority when non-zero)
  uint8_t    ledLevel[MAX_LEDS];   // 60 bytes
  char       customName[8][9];     // 8*9 = 72 bytes — custom scene names (slots 8-15 only)
  char       channelName[8][9];    // 8*9 = 72 bytes — custom channel names (FN_CUSTOM1-8)
  StrobePattern customStrobe[NUM_STROBE_SLOTS]; // 4*22 = 88 bytes — user-programmable strobe patterns
  char       ssid[33],pass[65],host[17];
  uint16_t   crc;
};
Config cfg;
static_assert(sizeof(Config) < 1024, "Config overflows 1024-byte EEPROM window");

// ---------------------------------------------------------------- state
ESP8266WebServer        server(80);
ESP8266HTTPUpdateServer updater;
DNSServer               dnsServer;
bool     dnsRunning = false;

uint8_t  px[MAX_LEDS][3];
uint8_t  pxPrev[MAX_LEDS][3];
static float dsError[MAX_LEDS][3] = {{0}}; // error storage
static uint8_t lastRenderFn[MAX_LEDS] = {};  // last rendered function per LED — clear dsError on change
// gammaTab removed — dim curve is now applied inline to the float
// envelope k_curved in renderFrame(), which preserves hue exactly.
// The FLAG_GAMMA flag and cfg.dimCurve setting still work via the
// switch statement in Priority 4 of renderFrame().

uint8_t  scene      = SC_GROUND;
uint32_t identUntil = 0;
uint32_t lastFrame  = 0;
uint32_t dirtyAt    = 0;
uint32_t lastContact= 0;
bool     apMode     = false;
uint16_t lastDrawMa = 0;
uint32_t apCdEnd    = 0;
int      soloIdx    = -1;
uint32_t soloUntil  = 0;
uint32_t pendingRestart = 0; // deferred restart — set by handlers, executed in loop()

// ====================================================== strip wrapper
void ledsBegin() {
#if USE_DMA
  strip.Begin(); strip.Show();
#else
  strip.setPin(cfg.ledPin);
  strip.begin(); strip.updateLength(cfg.numLeds); strip.clear(); strip.show();
#endif
}
void ledsResize(uint8_t n) { 
#if !USE_DMA 
  strip.updateLength(n); 
#endif
}
inline void ledsSet(uint16_t i,uint8_t r,uint8_t g,uint8_t b) {
#if USE_DMA
  strip.SetPixelColor(i,RgbColor(r,g,b));
#else
  strip.setPixelColor(i,r,g,b);
#endif
}
inline void ledsShow() {
#if USE_DMA
  if(strip.CanShow()) strip.Show();
#else
  strip.show();
#endif
}

// ============================================================ storage
uint16_t crc16(const uint8_t *d, size_t len) {
  uint16_t c = 0xFFFF;
  while (len--) { c^=*d++; for(uint8_t i=0;i<8;i++) c=(c&1)?(c>>1)^0xA001:c>>1; }
  return c;
}
void setCh(uint8_t f,uint8_t r,uint8_t g,uint8_t b,uint8_t lv,
           uint8_t mode,uint16_t per,uint16_t on,uint8_t ph) {
  ChannelCfg &c=cfg.ch[f];
  c.r=r;c.g=g;c.b=b;c.level=lv;c.mode=mode;c.period=per;c.onTime=on;c.phase=ph;
}

// ------ per-channel defaults (called from loadDefaults and handleReset)
void defaultChannel(uint8_t f) {
  switch(f) {
    case FN_NAV_PORT:    setCh(f,255,  0,  0,220,MODE_STEADY,1000,100,  0); return;
    case FN_NAV_STBD:    setCh(f,  0,255,  0,220,MODE_STEADY,1000,100,  0); return;
    case FN_NAV_TAIL:    setCh(f,255,255,255,120,MODE_STEADY,1000,100,  0); return;
    case FN_STROBE_TAIL: setCh(f,255,255,255,255,MODE_FLASH2,1400, 45,  0); return;
    case FN_STROBE_L:    setCh(f,255,255,255,255,MODE_FLASH2,1400, 45,  0); return;
    case FN_STROBE_R:    setCh(f,255,255,255,255,MODE_FLASH2,1400, 45, 10); return;
    case FN_BEACON_TOP:  setCh(f,255, 30,  0,200,MODE_PULSE, 1200,120,  0); return;
    case FN_BEACON_BOT:  setCh(f,255, 30,  0,200,MODE_PULSE, 1200,120,128); return;
    case FN_LANDING_L:   setCh(f,255,210,168,255,MODE_STEADY,2000,400,  0); return;
    case FN_LANDING_R:   setCh(f,255,210,168,255,MODE_STEADY,2000,400,128); return;
    case FN_TAXI:        setCh(f,255,200,150,150,MODE_STEADY,2000,400,  0); return;
    case FN_AUX:         setCh(f,255,160, 60,120,MODE_STEADY,2000,400,  0); return;
    case FN_FORM_TOP:    setCh(f,200,160,  0, 60,MODE_STEADY,2000,400,  0); return;
    case FN_FORM_SIDE:   setCh(f,200,150,  0, 55,MODE_STEADY,2000,400,  0); return;
    case FN_AFTERBURNER: setCh(f,255, 80,  0,220,MODE_FLAME,  80,140,  0); return;
    case FN_COCKPIT:     setCh(f,200, 10,  0, 25,MODE_STEADY,2000,400,  0); return;
    case FN_GEAR_BAY:    setCh(f,255,255,240,180,MODE_STEADY,2000,400,  0); return;
    case FN_CUSTOM1: case FN_CUSTOM2: case FN_CUSTOM3: case FN_CUSTOM4:
    case FN_CUSTOM5: case FN_CUSTOM6: case FN_CUSTOM7: case FN_CUSTOM8:
                         setCh(f,255,255,255,128,MODE_STEADY,1000,100,  0); return;
    default:             setCh(f,128,128,128,128,MODE_STEADY,1000,100,  0); return;
  }
}

void loadDefaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic=CFG_MAGIC; cfg.version=CFG_VERSION;
  cfg.numLeds=8; cfg.master=200; cfg.maxMilliamps=600;
  cfg.bootScene=SC_GROUND;
  cfg.flags=FLAG_GAMMA|FLAG_SELFTEST|FLAG_AUTOSAVE;
  cfg.lostMinutes=20; cfg.apCountdown=30; cfg.ledPin=LED_PIN;
  cfg.minBright=0; cfg.dimCurve=DC_GAMMA;
  // Unique, recognisable default — each module gets its own name based on chip ID.
  // AP name becomes AeroLights-XXXX-AP; mDNS accessible at AeroLights-XXXX.local
  snprintf(cfg.host, sizeof(cfg.host), "AeroLights-%04X", (uint16_t)(ESP.getChipId() & 0xFFFF));
  memset(cfg.ledLevel,255,sizeof(cfg.ledLevel));
  strcpy(cfg.customName[0],"Custom 1"); strcpy(cfg.customName[1],"Custom 2");
  strcpy(cfg.customName[2],"Custom 3"); strcpy(cfg.customName[3],"Custom 4");
  strcpy(cfg.customName[4],"Custom 5"); strcpy(cfg.customName[5],"Custom 6");
  strcpy(cfg.customName[6],"Custom 7"); strcpy(cfg.customName[7],"Custom 8");
  strcpy(cfg.channelName[0],"Cust Ch1"); strcpy(cfg.channelName[1],"Cust Ch2");
  strcpy(cfg.channelName[2],"Cust Ch3"); strcpy(cfg.channelName[3],"Cust Ch4");
  strcpy(cfg.channelName[4],"Cust Ch5"); strcpy(cfg.channelName[5],"Cust Ch6");
  strcpy(cfg.channelName[6],"Cust Ch7"); strcpy(cfg.channelName[7],"Cust Ch8");
  for(uint8_t i=0;i<NUM_STROBE_SLOTS;i++){
    cfg.customStrobe[i].numGroups=0;              // blank — user builds their own
    memset(cfg.customStrobe[i].groups,0,sizeof(cfg.customStrobe[i].groups));
    snprintf(cfg.customStrobe[i].name,9,"Strobe %d",i+1);
  }

  for(uint8_t f=0;f<FN_COUNT;f++) defaultChannel(f);

  cfg.map[0]=FN_NAV_PORT;  cfg.map[1]=FN_NAV_STBD; cfg.map[2]=FN_NAV_TAIL;
  cfg.map[3]=FN_STROBE_TAIL;cfg.map[4]=FN_STROBE_L;cfg.map[5]=FN_STROBE_R;
  cfg.map[6]=FN_LANDING_L; cfg.map[7]=FN_LANDING_R;
  cfg.map[8]=FN_FORM_TOP;  cfg.map[9]=FN_FORM_SIDE; cfg.map[10]=FN_AFTERBURNER;
  cfg.map[11]=FN_COCKPIT;  cfg.map[12]=FN_GEAR_BAY;
  cfg.map[13]=FN_BEACON_TOP;cfg.map[14]=FN_BEACON_BOT;
  cfg.map[15]=FN_TAXI;     cfg.map[16]=FN_AUX;

  #define B(f) ((uint32_t)1UL<<(f))
  cfg.sceneMask[SC_OFF]     = 0;
  cfg.sceneMask[SC_GROUND]  = B(FN_NAV_PORT)|B(FN_NAV_STBD)|B(FN_NAV_TAIL)|B(FN_BEACON_TOP)|B(FN_BEACON_BOT);
  cfg.sceneMask[SC_TAXI]    = cfg.sceneMask[SC_GROUND]|B(FN_TAXI)|B(FN_COCKPIT);
  cfg.sceneMask[SC_FLIGHT]  = cfg.sceneMask[SC_GROUND]|B(FN_STROBE_TAIL)|B(FN_STROBE_L)|B(FN_STROBE_R)|B(FN_AFTERBURNER)|B(FN_COCKPIT);
  cfg.sceneMask[SC_NIGHT]   = cfg.sceneMask[SC_FLIGHT]|B(FN_LANDING_L)|B(FN_LANDING_R)|B(FN_FORM_TOP)|B(FN_FORM_SIDE)|B(FN_AUX);
  cfg.sceneMask[SC_IDENT]   = 0;
  cfg.sceneMask[SC_COMBAT]  = B(FN_FORM_TOP)|B(FN_FORM_SIDE)|B(FN_COCKPIT);
  cfg.sceneMask[SC_APPROACH]= cfg.sceneMask[SC_NIGHT]|B(FN_GEAR_BAY);
  cfg.sceneMask[SC_CUSTOM1] = cfg.sceneMask[SC_FLIGHT];
  cfg.sceneMask[SC_CUSTOM2] = cfg.sceneMask[SC_NIGHT];
  cfg.sceneMask[SC_CUSTOM3] = 0;
  cfg.sceneMask[SC_CUSTOM4] = cfg.sceneMask[SC_COMBAT];
  cfg.sceneMask[SC_CUSTOM5] = cfg.sceneMask[SC_APPROACH];
  cfg.sceneMask[SC_CUSTOM6] = cfg.sceneMask[SC_TAXI];
  cfg.sceneMask[SC_CUSTOM7] = 0;
  cfg.sceneMask[SC_CUSTOM8] = 0;
  #undef B
}

void saveConfig() {
  cfg.crc=crc16((uint8_t*)&cfg,sizeof(cfg)-sizeof(cfg.crc));
  EEPROM.put(0,cfg); EEPROM.commit(); dirtyAt=0;
}
void markDirty() { if(cfg.flags&FLAG_AUTOSAVE) dirtyAt=millis(); }

void loadConfig() {
  EEPROM.begin(1024);
  EEPROM.get(0,cfg);
  uint16_t want=crc16((uint8_t*)&cfg,sizeof(cfg)-sizeof(cfg.crc));
  if(cfg.magic!=CFG_MAGIC||cfg.version!=CFG_VERSION||cfg.crc!=want) {
    loadDefaults(); saveConfig();
  }
  if(cfg.numLeds<1||cfg.numLeds>MAX_LEDS) cfg.numLeds=8;
  for(uint8_t i=0;i<MAX_LEDS;i++) if(cfg.map[i]>=FN_COUNT)  cfg.map[i]=FN_NONE;
  for(uint8_t i=0;i<MAX_LEDS;i++) if(cfg.map2[i]>=FN_COUNT) cfg.map2[i]=FN_NONE;
  for(uint8_t i=0;i<MAX_LEDS;i++) if(cfg.map3[i]>=FN_COUNT) cfg.map3[i]=FN_NONE;
  if(cfg.bootScene>=SC_COUNT) cfg.bootScene=SC_GROUND;
  if(!cfg.dimCurve) cfg.dimCurve=DC_GAMMA;
  for(uint8_t i=0;i<8;i++) cfg.customName[i][8]=0; // ensure null-terminated
  for(uint8_t i=0;i<8;i++) cfg.channelName[i][8]=0;
  for(uint8_t i=0;i<NUM_STROBE_SLOTS;i++){
    cfg.customStrobe[i].name[8]=0;
    if(cfg.customStrobe[i].numGroups>MAX_STROBE_GROUPS) cfg.customStrobe[i].numGroups=MAX_STROBE_GROUPS;
  }
}

// =========================================================== rendering
uint8_t waveLevel(const ChannelCfg &c, uint32_t now) {
  uint32_t p=c.period?c.period:1000;
  uint32_t t=(now+(uint32_t)c.phase*p/255)%p;
  switch(c.mode) {
    case MODE_STEADY: return 255;
    case MODE_BLINK: {
      // onTime=0 → classic hard square wave (backward compatible).
      // onTime>0 → trapezoidal waveform: ramp up over onTime ms, plateau at 255,
      //            ramp down over 2×onTime ms (tungsten heats faster than it cools),
      //            plateau at 0, repeat. Simulates an incandescent filament bulb.
      if(!c.onTime) return (t < p/2) ? 255 : 0;
      uint32_t R = min((uint32_t)c.onTime, p/4);   // rise (capped to ¼ period)
      uint32_t F = min((uint32_t)c.onTime*2, p/4); // fall (2× rise, capped)
      if(t < R)    return (uint8_t)((uint32_t)t * 255u / R);
      if(t < p/2)  return 255;                      // on plateau
      uint32_t t2 = t - p/2;
      if(t2 < F)   return (uint8_t)((F - t2) * 255u / F);
      return 0;                                      // off plateau
    }
    case MODE_PULSE:  { float a=(2.0f*3.14159265f*t)/p; return (uint8_t)(127.5f*(1.0f-cosf(a))); }
    case MODE_FLASH1: case MODE_FLASH2: case MODE_FLASH3: {
      uint16_t on=c.onTime?c.onTime:40; uint8_t n=c.mode;
      uint32_t burst=(uint32_t)on*(2*n-1); if(t>=burst) return 0;
      return ((t/on)&1)?0:255; }
    case MODE_FLAME: {
      // Organic afterburner / candle flicker.
      // period  = slot duration in ms — shorter = faster flicker (try 50-200ms)
      // onTime  = minimum brightness floor 0-255 (flame never goes below this)
      // offset  = independent stream selector — two channels with different offsets
      //           produce DIFFERENT random patterns, not just delayed copies.
      //           Set e.g. 0 and 64 for left/right afterburners to flicker independently.
      //
      // Phase is applied to the time base so slot boundaries shift, AND XOR'd into
      // the hash seed so the random sequence itself diverges between channels.
      // Without the seed XOR, same-period channels with different offsets would
      // generate the same brightness targets just slightly out of step — visually
      // they still track each other because the targets are identical.
      uint32_t toff = now + (uint32_t)c.phase * p / 255; // phase-shifted time
      uint32_t slot = toff / p;
      uint8_t  frac = (uint8_t)((toff % p) * 255u / p);  // 0-255 position within slot
      uint8_t  lo   = c.onTime;                            // min brightness floor
      uint8_t  rng  = 255 - lo;                            // brightness range above floor
      // Wang hash seeded with both slot and phase — different offsets → different streams
      uint32_t seed = (uint32_t)c.phase;
      uint32_t ha = slot ^ seed;   ha^=ha>>16; ha*=0x45d9f3bUL; ha^=ha>>16;
      uint32_t hb = (slot+1)^seed; hb^=hb>>16; hb*=0x45d9f3bUL; hb^=hb>>16;
      uint8_t a = lo + (rng ? (uint8_t)(ha % (rng+1)) : 0);
      uint8_t b = lo + (rng ? (uint8_t)(hb % (rng+1)) : 0);
      // Smooth linear interpolation — result always stays in [lo, 255]
      return (uint8_t)(((uint32_t)a*(255u-frac) + (uint32_t)b*frac) / 255u);
    }
    case MODE_IDSTROBE: {
      // Coded ID / anti-collision strobe patterns (NORM, A-F) as used on the
      // exterior lighting panel of several USN/USAF aircraft that share this
      // switch design (P-3, E-2, C-2, S-3, F/A-18 and others) — lets a pilot
      // select a distinct flash signature so other aircraft or ground
      // observers can identify a specific airframe visually without radio.
      //
      // "Period ms" is repurposed as the pattern index 0-6 (a literal
      // millisecond period is meaningless here, since each pattern's timing
      // is fixed by spec). "Flash ms" sets the pulse width exactly as it
      // does for Flash1/2/3.
      //
      // The long gaps below are taken directly from the reference chart.
      // The chart does NOT specify the short spacing *within* a tight flash
      // cluster, so that spacing is derived from onTime using the same
      // on/off/on/off rhythm already used by Flash1/2/3, rather than an
      // arbitrary guessed constant — this keeps it configurable and visually
      // consistent with the rest of the firmware.
      //
      // NOTE: B and C are mirror images of each other — B leads with a single
      // flash then a double flash; C leads with a double flash then a single
      // flash, same gap timing either way.
      static const struct { uint8_t g1; uint16_t gap1; uint8_t g2; uint16_t gap2; } PAT[7] = {
        {3,2440,0,   0}, // 0  NORM
        {2,1920,0,   0}, // 1  A
        {1, 640,2,2560}, // 2  B: single, .64s, double, 2.56s
        {2, 640,1,2560}, // 3  C: double, .64s, single, 2.56s (reverse of B)
        {3,2880,2, 640}, // 4  D
        {3, 640,2,3200}, // 5  E
        {2, 640,2,2880}, // 6  F
      };
      uint8_t idx=c.period; if(idx>6) idx=6; // period field doubles as pattern index
      uint16_t on=c.onTime?c.onTime:40;
      uint32_t span1=(uint32_t)on*(2*PAT[idx].g1-1);
      uint32_t span2=PAT[idx].g2?(uint32_t)on*(2*PAT[idx].g2-1):0;
      uint32_t total=span1+PAT[idx].gap1+span2+PAT[idx].gap2;
      if(!total) return 0;
      uint32_t t2=now%total;
      if(t2<span1) return ((t2/on)&1)?0:255;
      t2-=span1;
      if(t2<PAT[idx].gap1) return 0;
      t2-=PAT[idx].gap1;
      if(PAT[idx].g2&&t2<span2) return ((t2/on)&1)?0:255;
      return 0;
    }
    case MODE_CUSTOM_STROBE: {
      // Fully user-programmable strobe pattern — an ordered sequence of up
      // to MAX_STROBE_GROUPS flash groups, each with its own flash count and
      // the gap that follows it, looping back to group 0 after the last gap.
      // "Period ms" is repurposed as the pattern slot index (0 to
      // NUM_STROBE_SLOTS-1); "Flash ms" is the pulse width, same meaning as
      // every other flash-based mode. Slot contents are edited in the
      // Custom Strobe Patterns section of the web UI.
      uint8_t idx=c.period; if(idx>=NUM_STROBE_SLOTS) idx=NUM_STROBE_SLOTS-1;
      const StrobePattern &sp=cfg.customStrobe[idx];
      if(!sp.numGroups) return 0; // blank slot — nothing configured yet
      uint16_t on=c.onTime?c.onTime:40;
      uint32_t total=0;
      for(uint8_t i=0;i<sp.numGroups;i++)
        total+=(uint32_t)on*(2*(uint32_t)sp.groups[i].count-1)+sp.groups[i].gapMs;
      if(!total) return 0;
      uint32_t t2=now%total, cum=0;
      for(uint8_t i=0;i<sp.numGroups;i++){
        uint32_t span=(uint32_t)on*(2*(uint32_t)sp.groups[i].count-1);
        if(t2<cum+span){ uint32_t rel=t2-cum; return ((rel/on)&1)?0:255; }
        cum+=span+sp.groups[i].gapMs;
        if(t2<cum) return 0; // inside this group's trailing gap
      }
      return 0;
    }
    case MODE_BOUNCE: {
      // KITT-style scanner: a bright spot sweeps left→right→left continuously.
      //
      // Offset (phase) = this LED's position in the scan group (0=left, 255=right).
      // Period         = full back-and-forth cycle time (ms).
      // Beam width     = controls spot size (0-255).
      //   0   → narrowest practical beam (still has the 0.10 guaranteed base, see below)
      //   50  → tight KITT spot
      //   128 → medium — adjacent LEDs always share brightness nicely for 5-8 LEDs
      //   255 → wide, diffuse glow across most of the strip
      //
      // The half-width formula adds a fixed base of 25/255≈0.10 to whatever onTime
      // supplies. This guarantees that the beam always reaches the nearest neighbour
      // even at low onTime settings: for 5 evenly-spaced LEDs (spacing ≈ 0.25) the
      // beam edge always sits past the midpoint to the next LED, eliminating the
      // dark gap between steps that would otherwise appear when w < LED spacing.
      //
      // Falloff: cosine bell (smooth taper to zero at the hard cutoff distance).
      float pos_t = 0.5f*(1.0f - cosf(2.0f*3.14159265f*(float)now/(float)p));
      // Inset LED positions into [0.05, 0.95] so the scanner (range [0, 1])
      // overshoots both ends by the same 5%.  This makes turnaround behaviour
      // strictly symmetric: left and right end LEDs are always at the same
      // distance from the scanner when it pauses, so neither neighbour is
      // brighter than the other.  Without this, the end LED sits exactly at
      // the scanner's turning point (dist=0, full brightness) with no overshoot,
      // so any tiny phase inaccuracy creates a visible left-right asymmetry.
      float pos_l = 0.05f + (c.phase / 255.0f) * 0.90f;
      float w     = (c.onTime / 255.0f) + 0.10f; // user range + guaranteed 10% base
      float dist  = fabsf(pos_t - pos_l);
      if(dist >= w) return 0;
      return (uint8_t)(0.5f*(1.0f + cosf(3.14159265f*dist/w))*255.0f);
    }
  }
  return 0;
}

void renderFrame(uint32_t now) {
  memset(px,0,sizeof(px));
  bool skipPost=false; // skip minBright floor + power budget for diagnostic modes

  // --- Priority 1: solo spotlight
  if(soloIdx>=0 && now<soloUntil) {
    uint8_t s=(uint8_t)soloIdx, f=cfg.map[s];
    if(f&&f<FN_COUNT) { px[s][0]=cfg.ch[f].r>>1; px[s][1]=cfg.ch[f].g>>1; px[s][2]=cfg.ch[f].b>>1; }
    else              { px[s][0]=px[s][1]=px[s][2]=60; }
    skipPost=true;

  // --- Priority 2: AP countdown bar — LEDs drain proportionally
  } else if(apCdEnd && now<apCdEnd) {
    uint32_t rem=apCdEnd-now, tot=(uint32_t)cfg.apCountdown*1000;
    if(!tot) tot=30000;
    // litCount = ceil( rem/tot * numLeds )
    uint8_t lit=(uint8_t)((rem*(uint32_t)cfg.numLeds+tot-1)/tot);
    if(lit>cfg.numLeds) lit=cfg.numLeds;
    for(uint8_t i=0;i<cfg.numLeds;i++) {
      px[i][0]=i<lit?70:0; px[i][1]=i<lit?45:0; px[i][2]=0;
    }
    skipPost=true;

  // --- Priority 3: ident flash
  } else if(identUntil>now) {
    uint8_t v=((now/120)&1)?255:0;
    for(uint8_t i=0;i<cfg.numLeds;i++) { px[i][0]=v; px[i][1]=v; px[i][2]=v; }
    skipPost=true;

  // --- Priority 4: normal scene — dual-function Delta-Sigma dithering
  // Each LED has a primary (map) and optional secondary (map2) function.
  // Secondary takes display priority when it is in the scene mask AND its
  // waveLevel is non-zero (e.g. during the bright part of a strobe flash).
  // When secondary is between pulses (waveLevel==0), primary shows through.
  // This gives the classic aircraft nav+strobe effect on a single LED with
  // no additional configuration: red shows between flashes, white during them.
  } else {
    uint32_t mask=cfg.sceneMask[scene];
    for(uint8_t i=0;i<cfg.numLeds;i++) {
      uint8_t f1=cfg.map[i], f2=cfg.map2[i], f3=cfg.map3[i];
      bool pri=(f1&&f1<FN_COUNT&&(mask&(1UL<<f1)));
      bool sec=(f2&&f2<FN_COUNT&&(mask&(1UL<<f2)));
      bool ter=(f3&&f3<FN_COUNT&&(mask&(1UL<<f3)));

      // Tertiary > secondary > primary when non-zero (e.g. formation > strobe > nav)
      uint8_t f=0, wl=0;
      if(ter){ uint8_t w=waveLevel(cfg.ch[f3],now); if(w){f=f3;wl=w;} }
      if(!f&&sec){ uint8_t w=waveLevel(cfg.ch[f2],now); if(w){f=f2;wl=w;} }
      if(!f&&pri){ uint8_t w=waveLevel(cfg.ch[f1],now); if(w){f=f1;wl=w;} }

      if(!f){
        for(uint8_t ch=0;ch<3;ch++) dsError[i][ch]=0;
        lastRenderFn[i]=0;
        continue;
      }

      // Flush dither accumulator when the active function changes so there
      // is no ghost brightness from the previous function's error term.
      if(f!=lastRenderFn[i]){
        for(uint8_t ch=0;ch<3;ch++) dsError[i][ch]=0;
        lastRenderFn[i]=f;
      }

      const ChannelCfg &c=cfg.ch[f];
      float k=(wl/255.0f)*(c.level/255.0f)*(cfg.master/255.0f);
      float k_curved=k;
      if(cfg.flags&FLAG_GAMMA){
        switch(cfg.dimCurve){
          case DC_SQRT:   k_curved=sqrtf(k);break;
          case DC_SMOOTH: k_curved=k*k*(3.0f-2.0f*k);break;
          default:        k_curved=k*k;break;
        }
      }
      const uint8_t rgb[3]={c.r,c.g,c.b};
      uint8_t mRGB=rgb[0]; if(rgb[1]>mRGB)mRGB=rgb[1]; if(rgb[2]>mRGB)mRGB=rgb[2];
      float maxI=k_curved*(mRGB/255.0f)*(cfg.ledLevel[i]/255.0f)*255.0f;
      float damp=(maxI>=2.0f)?1.0f:(maxI/2.0f);
      for(uint8_t ch=0;ch<3;ch++){
        float ideal=k_curved*(rgb[ch]/255.0f)*(cfg.ledLevel[i]/255.0f)*255.0f+dsError[i][ch];
        uint8_t out=(ideal>=255.0f)?255:((ideal<=0.0f)?0:(uint8_t)ideal);
        dsError[i][ch]=(ideal-(float)out)*damp;
        px[i][ch]=out;
      }
    }
  }

  if(!skipPost) {
    // Minimum brightness floor: preserve colour ratio but ensure lit pixels
    // reach the WS2812's minimum reliable duty cycle
    if(cfg.minBright>0) {
      for(uint8_t i=0;i<cfg.numLeds;i++) {
        uint8_t mx=px[i][0]>px[i][1]?px[i][0]:px[i][1];
        if(px[i][2]>mx) mx=px[i][2];
        if(mx>0 && mx<cfg.minBright) {
          uint16_t sf=(uint16_t)cfg.minBright*255/mx;
          for(uint8_t ch=0;ch<3;ch++)
            px[i][ch]=(uint8_t)min((uint32_t)255,(uint32_t)px[i][ch]*sf/255);
        }
      }
    }
    // Power budget
    uint32_t sum=0;
    for(uint8_t i=0;i<cfg.numLeds;i++) sum+=px[i][0]+px[i][1]+px[i][2];
    uint32_t ma=(sum*20)/255+cfg.numLeds;
    lastDrawMa=(uint16_t)ma;
    if(cfg.maxMilliamps && ma>cfg.maxMilliamps) {
      uint32_t scale=((uint32_t)cfg.maxMilliamps*255)/ma;
      for(uint8_t i=0;i<cfg.numLeds;i++)
        for(uint8_t ch=0;ch<3;ch++) px[i][ch]=(px[i][ch]*scale)/255;
      lastDrawMa=cfg.maxMilliamps;
    }
  }

  if(memcmp(px,pxPrev,sizeof(px))==0) return;
  memcpy(pxPrev,px,sizeof(px));
  for(uint8_t i=0;i<cfg.numLeds;i++) ledsSet(i,px[i][0],px[i][1],px[i][2]);
  ledsShow();
}

void selfTest() {
  for(uint8_t i=0;i<cfg.numLeds;i++) {
    for(uint8_t j=0;j<cfg.numLeds;j++) ledsSet(j,0,0,0);
    uint8_t f=cfg.map[i];
    if(f) ledsSet(i,cfg.ch[f].r/2,cfg.ch[f].g/2,cfg.ch[f].b/2);
    else  ledsSet(i,20,20,20);
    ledsShow(); delay(90);
  }
  for(uint8_t j=0;j<cfg.numLeds;j++) ledsSet(j,0,0,0);
  ledsShow(); memset(pxPrev,0xFF,sizeof(pxPrev));
}

// ================================================================ web
#include "web_ui.h"

// --------------------------------------------------------------- helpers
long argL(const char *n,long def){return server.hasArg(n)?server.arg(n).toInt():def;}
void ok(){server.send(200,"text/plain","ok");}
void sendPortalRedirect(){server.sendHeader("Location","http://192.168.4.1/");server.send(302,"text/plain","");}

// --------------------------------------------------------------- handlers
// Shared JSON builder for the customStrobe[] array — used by both
// handleState() and handleExport() so the format only lives in one place.
// Produces: [{"n":"name","g":[[count,gap],[count,gap],...]}, ...]
String strobeJson(){
  String s="[";
  for(uint8_t i=0;i<NUM_STROBE_SLOTS;i++){
    if(i)s+=',';
    const StrobePattern &sp=cfg.customStrobe[i];
    s+="{\"n\":\""; s+=sp.name; s+="\",\"g\":[";
    for(uint8_t k=0;k<sp.numGroups;k++){
      if(k)s+=',';
      s+='['; s+=sp.groups[k].count; s+=','; s+=sp.groups[k].gapMs; s+=']';
    }
    s+="]}";
  }
  s+="]";
  return s;
}

void handleState(){
  lastContact=millis();
  uint32_t cdrSec=(apCdEnd&&apCdEnd>millis())?(apCdEnd-millis())/1000:0;
  String j;j.reserve(2200);
  j="{\"v\":\"" FW_VERSION "\",\"ip\":\"";
  j+=apMode?WiFi.softAPIP().toString():WiFi.localIP().toString();
  j+="\",\"ap\":";   j+=apMode?"true":"false";
  j+=",\"rssi\":";   j+=apMode?0:WiFi.RSSI();
  j+=",\"up\":";     j+=millis()/1000;
  j+=",\"n\":";      j+=cfg.numLeds;
  j+=",\"m\":";      j+=cfg.master;
  j+=",\"cap\":";    j+=cfg.maxMilliamps;
  j+=",\"ma\":";     j+=lastDrawMa;
  j+=",\"mb\":";     j+=cfg.minBright;
  j+=",\"dc\":";     j+=cfg.dimCurve;
  j+=",\"sc\":";     j+=scene;
  j+=",\"boot\":";   j+=cfg.bootScene;
  j+=",\"fl\":";     j+=cfg.flags;
  j+=",\"apcd\":";   j+=cfg.apCountdown;
  j+=",\"cdr\":";    j+=cdrSec;
  j+=",\"solo\":";   j+=soloIdx;
  j+=",\"ssid\":\""; j+=cfg.ssid;
  j+="\",\"host\":\"";j+=cfg.host;
  j+="\",\"cnames\":[\"";j+=cfg.customName[0];
  j+="\",\"";j+=cfg.customName[1];j+="\",\"";j+=cfg.customName[2];
  j+="\",\"";j+=cfg.customName[3];j+="\",\"";j+=cfg.customName[4];
  j+="\",\"";j+=cfg.customName[5];j+="\",\"";j+=cfg.customName[6];
  j+="\",\"";j+=cfg.customName[7];j+="\"]";
  j+=",\"chnames\":[\"";j+=cfg.channelName[0];
  j+="\",\"";j+=cfg.channelName[1];j+="\",\"";j+=cfg.channelName[2];
  j+="\",\"";j+=cfg.channelName[3];j+="\",\"";j+=cfg.channelName[4];
  j+="\",\"";j+=cfg.channelName[5];j+="\",\"";j+=cfg.channelName[6];
  j+="\",\"";j+=cfg.channelName[7];j+="\"]";
  j+=",\"strobe\":";j+=strobeJson();
#if USE_DMA
  j+=",\"dma\":true,\"pin\":3";
#else
  j+=",\"dma\":false,\"pin\":";j+=cfg.ledPin;
#endif
  j+=",\"ch\":[";
  for(uint8_t f=0;f<FN_COUNT;f++){
    const ChannelCfg &c=cfg.ch[f];
    if(f)j+=',';
    j+="{\"r\":";j+=c.r;j+=",\"g\":";j+=c.g;j+=",\"b\":";j+=c.b;
    j+=",\"l\":";j+=c.level;j+=",\"md\":";j+=c.mode;j+=",\"p\":";j+=c.period;
    j+=",\"on\":";j+=c.onTime;j+=",\"ph\":";j+=c.phase;j+='}';
  }
  j+="],\"map\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map[i];}
  j+="],\"map2\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map2[i];}
  j+="],\"map3\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map3[i];}
  j+="],\"ll\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.ledLevel[i];}
  j+="],\"mask\":[";
  for(uint8_t s=0;s<SC_COUNT;s++){if(s)j+=',';j+=cfg.sceneMask[s];}
  j+="]}";
  server.send(200,"application/json",j);
}

void handleScene(){
  long s=argL("s",scene);
  if(s>=0&&s<SC_COUNT){
    scene=(uint8_t)s;
    identUntil=(scene==SC_IDENT)?millis()+3600000UL:0;
  }
  lastContact=millis();ok();
}

void handleChannel(){
  long f=argL("f",-1);
  if(f<1||f>=FN_COUNT){server.send(400,"text/plain","bad channel");return;}
  ChannelCfg &c=cfg.ch[f];
  c.r     =constrain(argL("r",  c.r),      0,255);
  c.g     =constrain(argL("g",  c.g),      0,255);
  c.b     =constrain(argL("b",  c.b),      0,255);
  c.level =constrain(argL("l",  c.level),  0,255);
  uint8_t newMode=constrain(argL("md",c.mode), 0,MODE_COUNT-1);
  // 'p' (period) is repurposed as a pattern/slot index (0-6 or 0-3) in
  // ID Strobe / Custom Strobe mode rather than a millisecond value. This
  // causes a real bug if we're not careful: switching AWAY from one of
  // those modes without the client sending an explicit 'p' (which is
  // exactly what a mode-dropdown change does — it only sends 'md') falls
  // through to reusing the OLD stored value, which is a tiny leftover
  // pattern index. Clamping that up to the normal 20ms floor makes the
  // flash-burst math (on*(2n-1)) never complete a single cycle within
  // that tiny period, so the LED reads as permanently lit instead of
  // flashing. The fix: only reinterpret/clamp the stored value when we're
  // NOT crossing the special/normal boundary; crossing it always resets
  // to a sensible default for the target mode instead.
  bool prevWasSpecial=(c.mode==MODE_IDSTROBE||c.mode==MODE_CUSTOM_STROBE);
  bool newIsSpecial  =(newMode==MODE_IDSTROBE||newMode==MODE_CUSTOM_STROBE);
  if(server.hasArg("p")){
    // Explicit value given this request — just clamp for the target mode.
    if(newMode==MODE_IDSTROBE)           c.period=constrain(argL("p",c.period),0,6);
    else if(newMode==MODE_CUSTOM_STROBE) c.period=constrain(argL("p",c.period),0,NUM_STROBE_SLOTS-1);
    else                                 c.period=constrain(argL("p",c.period),20,60000);
  } else if(newIsSpecial && !prevWasSpecial){
    c.period=0;    // entering a special mode fresh — default to the first pattern/slot
  } else if(!newIsSpecial && prevWasSpecial){
    c.period=1000; // leaving a special mode — restore a sane default period
  } else if(newMode==MODE_IDSTROBE){
    c.period=constrain(c.period,0,6);
  } else if(newMode==MODE_CUSTOM_STROBE){
    c.period=constrain(c.period,0,NUM_STROBE_SLOTS-1);
  } else {
    c.period=constrain(c.period,20,60000);
  }
  c.mode  =newMode;
  // In BOUNCE mode onTime encodes beam width (0-255), not a flash duration.
  // In BLINK  mode onTime encodes rise time (0-2000ms); 0=hard square wave.
  //   When switching INTO Blink from any other mode, reset to 0 unless the
  //   client sent an explicit 'on' param — prevents Flash-mode leftover values
  //   (e.g. 400ms) from unexpectedly creating long incandescent fades.
  bool prevWasBlink =(c.mode==MODE_BLINK);
  bool prevWasBounce=(c.mode==MODE_BOUNCE);
  if(newMode==MODE_BOUNCE){
    if(server.hasArg("on"))    c.onTime=constrain(argL("on",c.onTime),0,255);
    else if(!prevWasBounce)    c.onTime=80; // entering Bounce fresh → medium default beam
    // (keeps existing value when already in Bounce mode and no 'on' sent)
  }
  else if(newMode==MODE_BLINK){
    if(server.hasArg("on"))  c.onTime=constrain(argL("on",c.onTime),0,2000);
    else if(!prevWasBlink)   c.onTime=0; // entering Blink fresh → hard blink default
  } else                     c.onTime=constrain(argL("on",c.onTime),5,5000);
  c.phase =constrain(argL("ph",c.phase),   0,255);
  markDirty();lastContact=millis();ok();
}

void handleMap2(){
  if(server.hasArg("d")){
    String d=server.arg("d");uint8_t i=0;int start=0;
    while(i<MAX_LEDS&&start<=(int)d.length()){
      int comma=d.indexOf(',',start);
      String tok=(comma<0)?d.substring(start):d.substring(start,comma);
      long f=tok.toInt();
      cfg.map2[i++]=(f>0&&f<FN_COUNT)?(uint8_t)f:FN_NONE;
      if(comma<0)break;start=comma+1;
    }
  } else {
    long i=argL("i",-1),f=argL("f",-1);
    if(i<0||i>=MAX_LEDS||f<0||f>=FN_COUNT){server.send(400,"text/plain","bad index");return;}
    cfg.map2[i]=(uint8_t)f;
  }
  markDirty();lastContact=millis();ok();
}

void handleMap(){
  if(server.hasArg("d")){
    String d=server.arg("d");uint8_t i=0;int start=0;
    while(i<MAX_LEDS&&start<=(int)d.length()){
      int comma=d.indexOf(',',start);
      String tok=(comma<0)?d.substring(start):d.substring(start,comma);
      long f=tok.toInt();
      cfg.map[i++]=(f>0&&f<FN_COUNT)?(uint8_t)f:FN_NONE;
      if(comma<0)break;start=comma+1;
    }
  } else {
    long i=argL("i",-1),f=argL("f",-1);
    if(i<0||i>=MAX_LEDS||f<0||f>=FN_COUNT){server.send(400,"text/plain","bad index");return;}
    cfg.map[i]=(uint8_t)f;
  }
  markDirty();lastContact=millis();ok();
}

void handleLedLevel(){
  if(server.hasArg("d")){
    String d=server.arg("d");uint8_t i=0;int start=0;
    while(i<MAX_LEDS&&start<=(int)d.length()){
      int comma=d.indexOf(',',start);
      String tok=(comma<0)?d.substring(start):d.substring(start,comma);
      cfg.ledLevel[i++]=(uint8_t)constrain(tok.toInt(),0,255);
      if(comma<0)break;start=comma+1;
    }
  } else {
    long i=argL("i",-1),v=argL("v",-1);
    if(i<0||i>=MAX_LEDS||v<0){server.send(400,"text/plain","bad params");return;}
    cfg.ledLevel[i]=(uint8_t)constrain(v,0,255);
  }
  markDirty();lastContact=millis();ok();
}

void handleMask(){
  long s=argL("s",-1),m=argL("m",-1);
  if(s<0||s>=SC_COUNT||m<0){server.send(400,"text/plain","bad scene");return;}
  cfg.sceneMask[s]=(uint32_t)m;
  markDirty();lastContact=millis();ok();
}

void handleMaster(){
  if(server.hasArg("v"))    cfg.master      =constrain(argL("v",  cfg.master),     0,255);
  if(server.hasArg("cap"))  cfg.maxMilliamps=constrain(argL("cap",cfg.maxMilliamps),0,9000);
  if(server.hasArg("mb"))   cfg.minBright   =constrain(argL("mb", cfg.minBright),  0,60);
  if(server.hasArg("dc"))   cfg.dimCurve    =constrain(argL("dc", cfg.dimCurve),   1,3);
  if(server.hasArg("boot")) cfg.bootScene   =constrain(argL("boot",cfg.bootScene), 0,SC_COUNT-1);
  if(server.hasArg("fl"))   cfg.flags       =(cfg.flags&0xF8)|(argL("fl",cfg.flags)&0x07);
  if(server.hasArg("apcd")) cfg.apCountdown =constrain(argL("apcd",cfg.apCountdown),0,300);
  if(server.hasArg("pin")){
    uint8_t np=(uint8_t)constrain(argL("pin",cfg.ledPin),0,16);
    if(np!=cfg.ledPin){cfg.ledPin=np;saveConfig();server.send(200,"text/plain","restarting");pendingRestart=millis()+600;return;}
  }
  if(server.hasArg("n")){
    uint8_t nv=constrain(argL("n",cfg.numLeds),1,MAX_LEDS);
    if(nv!=cfg.numLeds){
      for(uint8_t i=0;i<MAX_LEDS;i++)ledsSet(i,0,0,0);ledsShow();
      cfg.numLeds=nv;ledsResize(nv);memset(pxPrev,0xFF,sizeof(pxPrev));
    }
  }
  markDirty();lastContact=millis();ok();
}

// Returns the factory-default bitmask for any scene index
uint32_t defaultSceneMask(uint8_t s) {
  const uint32_t GP = (1UL<<FN_NAV_PORT)|(1UL<<FN_NAV_STBD)|(1UL<<FN_NAV_TAIL)|(1UL<<FN_BEACON_TOP)|(1UL<<FN_BEACON_BOT);
  const uint32_t FL = GP|(1UL<<FN_STROBE_TAIL)|(1UL<<FN_STROBE_L)|(1UL<<FN_STROBE_R)|(1UL<<FN_AFTERBURNER)|(1UL<<FN_COCKPIT);
  const uint32_t NG = FL|(1UL<<FN_LANDING_L)|(1UL<<FN_LANDING_R)|(1UL<<FN_FORM_TOP)|(1UL<<FN_FORM_SIDE)|(1UL<<FN_AUX);
  switch(s) {
    case SC_OFF:      return 0;
    case SC_GROUND:   return GP;
    case SC_TAXI:     return GP|(1UL<<FN_TAXI)|(1UL<<FN_COCKPIT);
    case SC_FLIGHT:   return FL;
    case SC_NIGHT:    return NG;
    case SC_IDENT:    return 0;
    case SC_COMBAT:   return (1UL<<FN_FORM_TOP)|(1UL<<FN_FORM_SIDE)|(1UL<<FN_COCKPIT);
    case SC_APPROACH: return NG|(1UL<<FN_GEAR_BAY);
    case SC_CUSTOM1:  return FL;
    case SC_CUSTOM2:  return NG;
    case SC_CUSTOM3:  return 0;
    case SC_CUSTOM4:  return (1UL<<FN_FORM_TOP)|(1UL<<FN_FORM_SIDE)|(1UL<<FN_COCKPIT);
    case SC_CUSTOM5:  return NG|(1UL<<FN_GEAR_BAY);
    case SC_CUSTOM6:  return GP|(1UL<<FN_TAXI)|(1UL<<FN_COCKPIT);
    case SC_CUSTOM7:  return 0;
    case SC_CUSTOM8:  return 0;
    default:          return 0;
  }
}

void handleReset(){
  String w=server.hasArg("w")?server.arg("w"):"";
  if(w=="ch"){
    long f=argL("f",-1);
    if(f<1||f>=FN_COUNT){server.send(400,"text/plain","bad channel");return;}
    defaultChannel((uint8_t)f);
  } else if(w=="scene"){
    long s=argL("s",-1);
    if(s<0||s>=SC_COUNT){server.send(400,"text/plain","bad scene");return;}
    cfg.sceneMask[s]=defaultSceneMask((uint8_t)s);
  } else if(w=="scenes"){
    for(uint8_t s=0;s<SC_COUNT;s++) cfg.sceneMask[s]=defaultSceneMask(s);
  } else if(w=="map"){
    memset(cfg.map,0,sizeof(cfg.map));
    memset(cfg.map2,0,sizeof(cfg.map2));
    memset(cfg.map3,0,sizeof(cfg.map3));
    cfg.map[0]=FN_NAV_PORT; cfg.map[1]=FN_NAV_STBD; cfg.map[2]=FN_NAV_TAIL;
    cfg.map[3]=FN_STROBE_TAIL; cfg.map[4]=FN_STROBE_L; cfg.map[5]=FN_STROBE_R;
    cfg.map[6]=FN_LANDING_L; cfg.map[7]=FN_LANDING_R;
    cfg.map[8]=FN_FORM_TOP; cfg.map[9]=FN_FORM_SIDE; cfg.map[10]=FN_AFTERBURNER;
    cfg.map[11]=FN_COCKPIT; cfg.map[12]=FN_GEAR_BAY;
    cfg.map[13]=FN_BEACON_TOP; cfg.map[14]=FN_BEACON_BOT;
    cfg.map[15]=FN_TAXI; cfg.map[16]=FN_AUX;
  } else {server.send(400,"text/plain","unknown reset target");return;}
  saveConfig();lastContact=millis();ok();
}

void handleCustomName(){
  long i=argL("i",-1);
  if(i<0||i>7){server.send(400,"text/plain","bad index");return;}  // 0-7 custom offset
  String n=server.arg("n");
  if(!n.length()){server.send(400,"text/plain","empty name");return;}
  strlcpy(cfg.customName[i],n.c_str(),9);
  saveConfig();lastContact=millis();ok();
}

void handleWifi(){
  strlcpy(cfg.ssid,server.arg("s").c_str(),sizeof(cfg.ssid));
  // Only overwrite password when the user actually typed one.
  // The password field is never pre-filled in the UI (security), so an empty
  // submission means "leave it unchanged" — not "clear it".
  if(server.hasArg("p")&&server.arg("p").length())
    strlcpy(cfg.pass,server.arg("p").c_str(),sizeof(cfg.pass));
  if(server.hasArg("h")&&server.arg("h").length())
    strlcpy(cfg.host,server.arg("h").c_str(),sizeof(cfg.host));
  saveConfig();
  server.send(200,"text/plain","restarting");
  pendingRestart=millis()+600; // deferred — let TCP close before restarting
}

void handleClearWifi(){
  memset(cfg.ssid,0,sizeof(cfg.ssid));memset(cfg.pass,0,sizeof(cfg.pass));
  saveConfig();lastContact=millis();ok();
}

void handleSolo(){
  long i=argL("i",-2);
  if(i>=0&&i<MAX_LEDS){soloIdx=(int)i;soloUntil=millis()+(uint32_t)SOLO_SECS*1000;}
  else{soloIdx=-1;soloUntil=0;memset(pxPrev,0xFF,sizeof(pxPrev));}
  lastContact=millis();ok();
}

void handleChannelName(){
  long i=argL("i",-1);
  if(i<0||i>7){server.send(400,"text/plain","bad index");return;}  // 0-7 → FN_CUSTOM1-8
  String n=server.arg("n");
  if(!n.length()){server.send(400,"text/plain","empty name");return;}
  strlcpy(cfg.channelName[i],n.c_str(),9);
  saveConfig();lastContact=millis();ok();
}

// Save a custom strobe pattern slot's group sequence.
// GET /api/strobe?slot=0&g=2,640,4,2880  (count,gapMs pairs, up to
// MAX_STROBE_GROUPS pairs — i.e. up to 8 comma-separated numbers)
// GET /api/strobe?slot=0&g=  (empty) clears the slot back to blank.
void handleStrobePattern(){
  long slot=argL("slot",-1);
  if(slot<0||slot>=NUM_STROBE_SLOTS){server.send(400,"text/plain","bad slot");return;}
  StrobePattern &sp=cfg.customStrobe[slot];
  String g=server.hasArg("g")?server.arg("g"):"";
  if(!g.length()){
    sp.numGroups=0;
    memset(sp.groups,0,sizeof(sp.groups));
  } else {
    // Parse "count,gap,count,gap,..." into up to MAX_STROBE_GROUPS pairs.
    uint8_t ng=0; int start=0;
    while(ng<MAX_STROBE_GROUPS && start<=(int)g.length()){
      int c1=g.indexOf(',',start); if(c1<0)break;
      String cntTok=g.substring(start,c1);
      int c2=g.indexOf(',',c1+1);
      String gapTok=(c2<0)?g.substring(c1+1):g.substring(c1+1,c2);
      long cnt=constrain(cntTok.toInt(),1,20);
      long gap=constrain(gapTok.toInt(),0,20000);
      sp.groups[ng].count=(uint8_t)cnt;
      sp.groups[ng].gapMs=(uint16_t)gap;
      ng++;
      if(c2<0)break; start=c2+1;
    }
    sp.numGroups=ng;
  }
  saveConfig();lastContact=millis();ok();
}

void handleStrobeName(){
  long slot=argL("slot",-1);
  if(slot<0||slot>=NUM_STROBE_SLOTS){server.send(400,"text/plain","bad slot");return;}
  String n=server.arg("n");
  if(!n.length()){server.send(400,"text/plain","empty name");return;}
  strlcpy(cfg.customStrobe[slot].name,n.c_str(),9);
  saveConfig();lastContact=millis();ok();
}

void handleMap3(){
  if(server.hasArg("d")){
    String d=server.arg("d");uint8_t i=0;int start=0;
    while(i<MAX_LEDS&&start<=(int)d.length()){
      int comma=d.indexOf(',',start);
      String tok=(comma<0)?d.substring(start):d.substring(start,comma);
      long f=tok.toInt();
      cfg.map3[i++]=(f>0&&f<FN_COUNT)?(uint8_t)f:FN_NONE;
      if(comma<0)break;start=comma+1;
    }
  } else {
    long i=argL("i",-1),f=argL("f",-1);
    if(i<0||i>=MAX_LEDS||f<0||f>=FN_COUNT){server.send(400,"text/plain","bad index");return;}
    cfg.map3[i]=(uint8_t)f;
  }
  markDirty();lastContact=millis();ok();
}

// Minimal read-only endpoints for HomeKit/Homebridge polling.
// These avoid requiring Homebridge to parse the full /api/state JSON.
void handleGetScene(){
  lastContact=millis();
  String j="{\"scene\":";j+=scene;j+=",\"name\":\"";
  // Include the scene name (built-in names hard-coded, custom from cfg)
  const char* builtins[]={"Off","Ground","Taxi","Flight","Night","Ident","Combat","Approach"};
  if(scene<8)j+=builtins[scene];
  else if(scene<16)j+=cfg.customName[scene-8];
  else j+="?";
  j+="\"}";
  server.send(200,"application/json",j);
}
void handleGetBrightness(){
  lastContact=millis();
  String j="{\"brightness\":";j+=cfg.master;j+="}";
  server.send(200,"application/json",j);
}

// ============================================================== web setup
// WiFi scan — async, polled by client at 500ms intervals
// Returns 202 while scan is in progress, 200+JSON when complete.
// Follows the pattern from clock_core_esp8266.cpp which proved stable.
void handleWifiScan(){
  int n=WiFi.scanComplete();
  if(n==-2){
    WiFi.scanNetworks(/*async*/true);   // hidden=false: hidden scan races the AP beacon on some SDK builds
    server.send(202,"text/plain","Scanning");return;
  }
  if(n==-1){server.send(202,"text/plain","Scanning");return;}
  String j="[";
  for(int i=0;i<n;i++){
    if(i)j+=',';
    // Escape SSID: replace '"' and '\' so we don't break JSON
    String ssid=WiFi.SSID(i);
    ssid.replace("\\","\\\\"); ssid.replace("\"","\\\"");
    j+="{\"s\":\"";j+=ssid;
    j+="\",\"r\":";j+=WiFi.RSSI(i);
    j+=",\"e\":";j+=(WiFi.encryptionType(i)!=ENC_TYPE_NONE)?1:0;
    j+='}';
  }
  j+="]";
  WiFi.scanDelete();
  server.send(200,"application/json",j);
}

// Export all settings (except WiFi credentials) as a JSON file download.
// Import is handled entirely in JavaScript using the existing REST API,
// so no /api/import endpoint is needed on the firmware side.
void handleExport(){
  lastContact=millis();
  String j;j.reserve(2200);
  j="{\"type\":\"aerolights-config\",\"v\":\"" FW_VERSION "\"";
  j+=",\"n\":";      j+=cfg.numLeds;
  j+=",\"m\":";      j+=cfg.master;
  j+=",\"cap\":";    j+=cfg.maxMilliamps;
  j+=",\"mb\":";     j+=cfg.minBright;
  j+=",\"dc\":";     j+=cfg.dimCurve;
  j+=",\"fl\":";     j+=cfg.flags;
  j+=",\"boot\":";   j+=cfg.bootScene;
  j+=",\"apcd\":";   j+=cfg.apCountdown;
  j+=",\"cnames\":[\"";j+=cfg.customName[0];
  j+="\",\"";j+=cfg.customName[1];j+="\",\"";j+=cfg.customName[2];
  j+="\",\"";j+=cfg.customName[3];j+="\",\"";j+=cfg.customName[4];
  j+="\",\"";j+=cfg.customName[5];j+="\",\"";j+=cfg.customName[6];
  j+="\",\"";j+=cfg.customName[7];j+="\"]";
  j+=",\"chnames\":[\"";j+=cfg.channelName[0];
  j+="\",\"";j+=cfg.channelName[1];j+="\",\"";j+=cfg.channelName[2];
  j+="\",\"";j+=cfg.channelName[3];j+="\",\"";j+=cfg.channelName[4];
  j+="\",\"";j+=cfg.channelName[5];j+="\",\"";j+=cfg.channelName[6];
  j+="\",\"";j+=cfg.channelName[7];j+="\"]";
  j+=",\"strobe\":";j+=strobeJson();
  j+=",\"ch\":[";
  for(uint8_t f=0;f<FN_COUNT;f++){
    const ChannelCfg &c=cfg.ch[f];
    if(f)j+=',';
    j+="{\"r\":";j+=c.r;j+=",\"g\":";j+=c.g;j+=",\"b\":";j+=c.b;
    j+=",\"l\":";j+=c.level;j+=",\"md\":";j+=c.mode;j+=",\"p\":";j+=c.period;
    j+=",\"on\":";j+=c.onTime;j+=",\"ph\":";j+=c.phase;j+='}';
  }
  j+="],\"map\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map[i];}
  j+="],\"map2\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map2[i];}
  j+="],\"map3\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.map3[i];}
  j+="],\"ll\":[";
  for(uint8_t i=0;i<cfg.numLeds;i++){if(i)j+=',';j+=cfg.ledLevel[i];}
  j+="],\"mask\":[";
  for(uint8_t s=0;s<SC_COUNT;s++){if(s)j+=',';j+=cfg.sceneMask[s];}
  j+="]}";
  String fname="aerolights-";
  if(cfg.host[0]) fname+=cfg.host; else fname+="config";
  fname+=".json";
  server.sendHeader("Content-Disposition","attachment; filename=\""+fname+"\"");
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"application/json",j);
}

void setupWeb(){
  server.on("/",[](){ lastContact=millis(); server.sendHeader("Cache-Control","no-store"); server.send_P(200,"text/html",PAGE_INDEX); });
  server.on("/generate_204",              sendPortalRedirect);
  server.on("/hotspot-detect.html",       sendPortalRedirect);
  server.on("/library/test/success.html", sendPortalRedirect);
  server.on("/ncsi.txt",                  sendPortalRedirect);
  server.on("/connecttest.txt",           sendPortalRedirect);
  server.on("/redirect",                  sendPortalRedirect);
  server.on("/success.txt",               sendPortalRedirect);
  server.on("/api/state",     handleState);
  server.on("/api/scene",     handleScene);
  server.on("/api/ch",        handleChannel);
  server.on("/api/map",       handleMap);
  server.on("/api/map2",      handleMap2);
  server.on("/api/map3",      handleMap3);
  server.on("/api/ll",        handleLedLevel);
  server.on("/api/mask",      handleMask);
  server.on("/api/master",    handleMaster);
  server.on("/api/reset",     handleReset);
  server.on("/api/cname",     handleCustomName);
  server.on("/api/fnname",    handleChannelName);
  server.on("/api/strobe",    handleStrobePattern);
  server.on("/api/strobename",handleStrobeName);
  server.on("/api/wifi",      handleWifi);
  server.on("/api/wifiscan",  handleWifiScan);
  server.on("/api/clearwifi", handleClearWifi);
  server.on("/api/solo",      handleSolo);
  server.on("/api/export",    handleExport);
  server.on("/api/save",      [](){ saveConfig(); ok(); });
  server.on("/api/test",      [](){ ok(); selfTest(); });
  server.on("/api/ident",     [](){ identUntil=millis()+(uint32_t)constrain(argL("s",30),1,3600)*1000UL; lastContact=millis();ok(); });
  server.on("/api/reboot",    [](){ server.send(200,"text/plain","bye"); pendingRestart=millis()+600; });
  server.on("/api/factory",   [](){ server.send(200,"text/plain","reset"); loadDefaults(); saveConfig(); pendingRestart=millis()+600; });
  server.onNotFound([](){ if(apMode) sendPortalRedirect(); else server.send(404,"text/plain","not found"); });
  updater.setup(&server);
  server.begin();
}

// ============================================================= network
void startNetwork(){
  WiFi.persistent(false);

  // AP name follows the user-chosen hostname (updates on next boot after hostname change)
  char apName[34];
  if(cfg.host[0]) snprintf(apName,sizeof(apName),"%s-AP",cfg.host);
  else            snprintf(apName,sizeof(apName),"AeroLights-%04X",(uint16_t)(ESP.getChipId()&0xFFFF));

  // Always start the AP immediately so the UI is reachable during boot.
  // The reference code (clock_core_esp8266.cpp) always does AP first — this
  // avoids ever having to switch modes mid-session, which is what drops AP
  // clients. We additionally call WiFi.disconnect() before softAP() because
  // the SDK can leave the STA layer in a state that disrupts AP beaconing.
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();                                     // ← key stability fix
  WiFi.softAP(apName, AP_PASSWORD);
  dnsServer.start(53,"*",WiFi.softAPIP());
  dnsRunning=true; apMode=true;

  if(cfg.ssid[0]){
    WiFi.hostname(cfg.host);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);   // before begin() — SDK can reset it during assoc
    // CRITICAL: disable SDK auto-reconnect. With it enabled the SDK continuously
    // scans every channel looking for the AP, which disrupts our own AP beacons
    // every few seconds and causes connected phones to drop. We handle reconnects
    // via our own 30-second watchdog in loop() so STA retries are infrequent.
    WiFi.setAutoReconnect(false);
    WiFi.begin(cfg.ssid,cfg.pass);
    apCdEnd=(cfg.apCountdown>0)?millis()+(uint32_t)cfg.apCountdown*1000:0;
  }
  if(MDNS.begin(cfg.host))MDNS.addService("http","tcp",80);
}

// ============================================================= RC input
#if RC_ENABLE
volatile uint32_t rcRise=0; volatile uint16_t rcPulse=0;
void IRAM_ATTR rcIsr(){uint32_t n=micros();if(digitalRead(RC_PIN))rcRise=n;else{uint32_t w=n-rcRise;if(w>800&&w<2200)rcPulse=(uint16_t)w;}}
void rcPoll(){static uint8_t last=255;uint16_t w;noInterrupts();w=rcPulse;interrupts();if(!w)return;
uint8_t s=(w<1300)?SC_GROUND:(w<1700?SC_FLIGHT:SC_NIGHT);if(s!=last){last=s;scene=s;identUntil=0;}}
#endif

// ================================================================ setup
void setup(){
#if !USE_DMA
  Serial.begin(115200);Serial.println(F("\nAeroLights " FW_VERSION));
#endif
  loadConfig();
  ledsBegin();ledsResize(cfg.numLeds);
  scene=cfg.bootScene;
  if(cfg.flags&FLAG_SELFTEST)selfTest();
  startNetwork();setupWeb();
  ArduinoOTA.setHostname(cfg.host);
  if(strlen(OTA_PASSWORD))ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([](){ for(uint8_t i=0;i<cfg.numLeds;i++)ledsSet(i,0,0,40);ledsShow(); });
  ArduinoOTA.onProgress([](unsigned int p,unsigned int t){
    uint8_t lit=(uint32_t)p*cfg.numLeds/(t?t:1);
    for(uint8_t i=0;i<cfg.numLeds;i++)ledsSet(i,0,i<lit?40:0,i<lit?0:40);ledsShow();});
  ArduinoOTA.begin();
#if RC_ENABLE
  pinMode(RC_PIN,INPUT);attachInterrupt(digitalPinToInterrupt(RC_PIN),rcIsr,CHANGE);
#endif
  lastContact=millis();
}

// ================================================================= loop
void loop(){
  ArduinoOTA.handle();server.handleClient();MDNS.update();
  if(dnsRunning)dnsServer.processNextRequest();
#if RC_ENABLE
  rcPoll();
#endif
  uint32_t now=millis();
  // ---- AP/STA state machine ----
  bool staUp=(cfg.ssid[0]&&WiFi.status()==WL_CONNECTED);

  // apCountdown=0: drop AP immediately as soon as STA connects
  if(apMode&&staUp&&!(cfg.flags&FLAG_APALWAYS)&&apCdEnd==0&&cfg.ssid[0]){
    if(dnsRunning){dnsServer.stop();dnsRunning=false;}
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apMode=false;
    memset(pxPrev,0xFF,sizeof(pxPrev));
  }

  // Countdown-based transitions
  if(apCdEnd&&now>apCdEnd){
    apCdEnd=0;
    if(staUp&&!(cfg.flags&FLAG_APALWAYS)){
      // STA up — drop AP, go pure STA (cleanest WiFi operation)
      if(dnsRunning){dnsServer.stop();dnsRunning=false;}
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      apMode=false;
    } else {
      // STA never connected during the boot window — settle into pure
      // WIFI_AP for stability (brief ~200ms dropout during this one mode
      // switch). The periodic retry watchdog below picks up from here and
      // will keep trying the saved network in the background.
      WiFi.disconnect(false);
      WiFi.mode(WIFI_AP);
      WiFi.setSleepMode(WIFI_NONE_SLEEP);
    }
    memset(pxPrev,0xFF,sizeof(pxPrev));
  }
  // Deferred restart — handlers set pendingRestart instead of calling ESP.restart()
  // directly. Calling restart inside an HTTP handler races the TCP stack on ESP8266
  // and hangs silently. Checking here lets the connection close first.
  if(pendingRestart&&now>pendingRestart){
    pendingRestart=0;
    WiFi.disconnect(false);  // clean STA state before reset
    delay(50);
    ESP.restart();
  }

  // Solo timeout
  if(soloIdx>=0&&now>=soloUntil){soloIdx=-1;memset(pxPrev,0xFF,sizeof(pxPrev));}
  // Render
  if(now-lastFrame>=FRAME_MS){lastFrame=now;renderFrame(now);}
  // Autosave
  if(dirtyAt&&now-dirtyAt>4000)saveConfig();
  // Lost-model alarm
  if((cfg.flags&FLAG_LOSTALARM)&&cfg.lostMinutes&&now-lastContact>(uint32_t)cfg.lostMinutes*60000UL&&identUntil<now){identUntil=now+60000UL;lastContact=now;}
  // Periodic sleep-mode enforcement (SDK can silently re-enable modem sleep)
  static uint32_t sleepKa=0;
  if(now-sleepKa>30000){sleepKa=now;WiFi.setSleepMode(WIFI_NONE_SLEEP);}
  // ---- WiFi reconnection watchdog — two cooperating mechanisms ----
  //
  // (1) Pure-STA disconnect (apMode=false): retry every 30s. If nothing
  //     works for AP_RECOVERY_MS, bring the AP back up once so local
  //     control is never permanently lost.
  //
  // (2) AP-only fallback (apMode=true, no STA connection, not mid-countdown):
  //     this covers BOTH "boot countdown expired without connecting" and
  //     "post-recovery AP brought up after case (1)". Previously nothing
  //     ever retried once apMode became true, so the controller could get
  //     permanently stuck on the fallback AP even after the saved network
  //     came back. Fixed with periodic bounded retry windows: every
  //     STA_RETRY_INTERVAL_MS, briefly bring the STA radio up alongside the
  //     AP and attempt a connection; if it doesn't succeed within
  //     STA_RETRY_WINDOW_MS, drop back to pure AP (stability) and wait for
  //     the next scheduled window. The moment a window succeeds, the
  //     existing "apMode&&staUp" transition block above tears the AP down
  //     and moves to pure STA on the very next loop iteration.
  static uint32_t disconnectedSince = 0;
  if(!apMode&&cfg.ssid[0]){
    if(WiFi.status()!=WL_CONNECTED){
      if(!disconnectedSince) disconnectedSince=now;
      static uint32_t retry=0;
      if(now-retry>30000){retry=now;WiFi.reconnect();}
      if(now-disconnectedSince>AP_RECOVERY_MS){
        WiFi.mode(WIFI_AP_STA);
        char apName[34];
        if(cfg.host[0]) snprintf(apName,sizeof(apName),"%s-AP",cfg.host);
        else            snprintf(apName,sizeof(apName),"AeroLights-%04X",(uint16_t)(ESP.getChipId()&0xFFFF));
        WiFi.softAP(apName, AP_PASSWORD);
        dnsServer.start(53,"*",WiFi.softAPIP());
        dnsRunning=true; apMode=true;
        disconnectedSince=0;
        apCdEnd=0; // no countdown — mechanism (2) below takes over from here
      }
    } else {
      disconnectedSince=0; // connection restored — reset the recovery timer
    }
  }

  static uint32_t nextStaRetry  = 0;
  static uint32_t retryWinStart = 0;
  static bool     retryWinOpen  = false;
  if(apMode&&cfg.ssid[0]&&!staUp&&apCdEnd==0){
    if(retryWinOpen){
      if(now-retryWinStart>STA_RETRY_WINDOW_MS){
        retryWinOpen=false;
        nextStaRetry=now+STA_RETRY_INTERVAL_MS;
        if(WiFi.status()!=WL_CONNECTED){
          WiFi.mode(WIFI_AP); // window failed — back to pure AP until next scheduled try
        }
      }
    } else if(now>=nextStaRetry){
      WiFi.mode(WIFI_AP_STA);
      WiFi.begin(cfg.ssid,cfg.pass);
      retryWinStart=now;
      retryWinOpen=true;
    }
  } else if(retryWinOpen){
    retryWinOpen=false; // connected (or countdown/ssid state changed) — cancel any open window
  }
  yield();  // feed the ESP8266 SDK background tasks; omitting this can starve
}           // the WiFi stack when our render loop runs faster than FRAME_MS
