//==============================================================================
// Phoenix Hexapod - servo driver for 2x PCA9685 (I2C) on ESP32-S3
//
// Replaces Phoenix_Driver_SSC32.h. The SSC32 interpolated every move in
// hardware ("T<ms>"). The PCA9685 does not, so this driver runs a 50 Hz
// FreeRTOS task that moves every servo linearly from where it is now to the
// target over the move time that Phoenix_Code.h passes to CommitServoDriver().
//
// Servo numbers (cXXCoxaPin ...) keep the SSC32 numbering:
//   0-15  -> board 0 (PCA_ADDR_0), channel = number
//   16-31 -> board 1 (PCA_ADDR_1), channel = number - 16
//==============================================================================
#include <Wire.h>
#include <Preferences.h>

const byte cCoxaPin[] PROGMEM = {
  cRRCoxaPin,  cRMCoxaPin,  cRFCoxaPin,  cLRCoxaPin,  cLMCoxaPin,  cLFCoxaPin};
const byte cFemurPin[] PROGMEM = {
  cRRFemurPin, cRMFemurPin, cRFFemurPin, cLRFemurPin, cLMFemurPin, cLFFemurPin};
const byte cTibiaPin[] PROGMEM = {
  cRRTibiaPin, cRMTibiaPin, cRFTibiaPin, cLRTibiaPin, cLMTibiaPin, cLFTibiaPin};

//==============================================================================
// PCA9685 low level
//==============================================================================
#define PCA_MODE1     0x00
#define PCA_MODE2     0x01
#define PCA_LED0_ON_L 0x06
#define PCA_PRESCALE  0xFE

static const uint8_t g_pcaAddr[2] = { PCA_ADDR_0, PCA_ADDR_1 };

static void PcaWrite8(uint8_t addr, uint8_t reg, uint8_t val)
{
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static bool PcaInit(uint8_t addr)
{
  Wire.beginTransmission(addr);
  if (Wire.endTransmission() != 0)
    return false;

  // 50 Hz: prescale = round(osc / (4096 * 50)) - 1
  uint8_t prescale = (uint8_t)((PCA_OSC_HZ + (4096UL * 50UL) / 2) / (4096UL * 50UL) - 1);
  PcaWrite8(addr, PCA_MODE1, 0x10);        // sleep (needed to change prescale)
  PcaWrite8(addr, PCA_PRESCALE, prescale);
  PcaWrite8(addr, PCA_MODE2, 0x04);        // totem-pole outputs
  PcaWrite8(addr, PCA_MODE1, 0x20);        // wake, auto-increment
  delay(5);
  PcaWrite8(addr, PCA_MODE1, 0xA0);        // restart + auto-increment
  return true;
}

// Set channel pulse as 12-bit "off" tick (0..4095). ticks == 0xFFFF -> full off.
static void PcaSetChannel(uint8_t servo, uint16_t ticks)
{
  uint8_t addr = g_pcaAddr[servo >> 4];
  uint8_t ch   = servo & 0x0F;
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)(PCA_LED0_ON_L + 4 * ch));
  Wire.write((uint8_t)0);                  // ON_L
  Wire.write((uint8_t)0);                  // ON_H
  if (ticks == 0xFFFF) {
    Wire.write((uint8_t)0);                // OFF_L
    Wire.write((uint8_t)0x10);             // OFF_H: full-off bit
  } else {
    Wire.write((uint8_t)(ticks & 0xFF));
    Wire.write((uint8_t)(ticks >> 8));
  }
  Wire.endTransmission();
}

//==============================================================================
// Shared state between the Phoenix loop (core 1, producer) and servo task
//==============================================================================
static portMUX_TYPE g_servoMux = portMUX_INITIALIZER_UNLOCKED;

static float     g_svPend[32];     // newest values from OutputServoInfoForLeg (us)
static float     g_svStart[32];    // position when the current move started
static float     g_svTarget[32];   // position the current move is heading to
static bool      g_svUsed[32];
static bool      g_svActive = false;   // false after FreeServos: next commit jumps
static bool      g_svFreeReq = true;   // outputs should be switched off
static bool      g_svFreeSent = false;
static uint32_t  g_moveStartMs = 0;
static uint32_t  g_moveDurMs = 1;
static uint16_t  g_svLastTicks[32];
static uint32_t  g_activateMs = 0;     // when the servos were last switched on from free
static uint8_t   g_svLeg[32];          // leg number of each servo (for soft start order)

static inline uint16_t UsToTicks(float us)
{
  if (us < SERVO_MIN_US) us = SERVO_MIN_US;
  if (us > SERVO_MAX_US) us = SERVO_MAX_US;
  // period = 4096 ticks * (prescale+1) / osc  (~20 ms)
  return (uint16_t)(us * 4096.0f / 20000.0f + 0.5f);
}

//==============================================================================
// CALIBRATION HELPER (serial monitor, 115200)
// Per-servo trim in microseconds (about 10 us = 1 degree), saved in flash (NVS).
// Applied on top of everything in normal driving too. Type "help" in the monitor.
//==============================================================================
static int16_t   g_trimUs[32];
static volatile bool g_calOn = false;
static float     g_calUs[32];
static bool      g_calEn[32];
static Preferences g_calPrefs;
static const char *kLegName[6] = {"RR","RM","RF","LR","LM","LF"};
static char      g_calBuf[40];
static uint8_t   g_calLen = 0;

static void CalLoad(void)
{
  memset(g_trimUs, 0, sizeof(g_trimUs));
  if (g_calPrefs.begin("hexcal", true)) {
    if (g_calPrefs.getBytesLength("trim") == sizeof(g_trimUs))
      g_calPrefs.getBytes("trim", g_trimUs, sizeof(g_trimUs));
    for (uint8_t i = 0; i < 32; i++)            // never trust flash blindly
      g_trimUs[i] = constrain(g_trimUs[i], -300, 300);
    g_calPrefs.end();
  }
}

static volatile bool g_trimSaveReq = false;   // set by the web page, done in the servo task

// Called from the web page (async task). Only touches 16-bit values; the flash write is
// done later by the servo task.
void CalTrimAdd(int pin, int delta)
{
  if (pin < 0 || pin > 31 || !g_svUsed[pin]) return;
  g_trimUs[pin] = (int16_t)constrain((int)g_trimUs[pin] + delta, -300, 300);
}
void CalTrimClear(void) { for (uint8_t i = 0; i < 32; i++) g_trimUs[i] = 0; }
void CalTrimSaveReq(void) { g_trimSaveReq = true; }
int  CalTrimGet(int pin) { return (pin >= 0 && pin < 32) ? g_trimUs[pin] : 0; }

// ---- Web cal mode (Wi-Fi page, no serial needed) -------------------------
// The web task only sets a request; the ServoTask executes it, so every
// I2C write happens on the same task as the serial 'cal' commands.
static void CalApplyOne(uint8_t pin);  // defined below, used by CalWebProcess()
// Web 'e' is one-at-a-time: it switches the previous servo off first,
// unlike serial 'e', which leaves it on until 'off'.
static volatile uint8_t g_calWebReq = 0;  // 1=enter 2=exit 3=all off 4=one pin 5=one leg
static volatile int     g_calWebArg = -1;
static int g_calActivePin = -1;           // pin held at centre, -1 = none
static int g_calActiveLeg = -1;           // leg held at centre, -1 = none

void CalWebEnterReq(void)      { g_calWebArg = -1; g_calWebReq = 1; }
void CalWebExitReq(void)       { g_calWebArg = -1; g_calWebReq = 2; }
void CalWebAllOffReq(void)     { g_calWebArg = -1; g_calWebReq = 3; }
void CalWebEnergisePinReq(int pin) { g_calWebArg = pin; g_calWebReq = 4; }
void CalWebEnergiseLegReq(int leg) { g_calWebArg = leg; g_calWebReq = 5; }
bool CalIsOn(void)      { return g_calOn; }
int  CalActivePin(void) { return g_calActivePin; }
int  CalActiveLeg(void) { return g_calActiveLeg; }

static void CalWebAllOffNow(void)
{
  for (uint8_t i = 0; i < 32; i++) {
    g_calEn[i] = false;
    if (g_svUsed[i]) { PcaSetChannel(i, 0xFFFF); g_svLastTicks[i] = 0xFFFF; }
  }
  g_calActivePin = -1;
  g_calActiveLeg = -1;
}

static void CalWebProcess(void)
{
  uint8_t req = g_calWebReq;
  if (!req) return;
  g_calWebReq = 0;
  int arg = g_calWebArg;

  if (req == 1) {  // enter cal mode: all servos off
    g_calOn = true;
    CalWebAllOffNow();
    DBGSerial.println(F("CAL mode ON (web), all servos off. Robot must be held in the air."));
  }
  else if (req == 2) {  // exit cal mode
    g_calOn = false;
    CalWebAllOffNow();
    portENTER_CRITICAL(&g_servoMux);
    g_svActive = false; g_svFreeReq = true; g_svFreeSent = false;
    portEXIT_CRITICAL(&g_servoMux);
    DBGSerial.println(F("CAL mode OFF (web). Servos off. Press Power on the web page to drive."));
  }
  else if (req == 3) {  // all off, stay in cal mode
    if (!g_calOn) return;
    CalWebAllOffNow();
    DBGSerial.println(F("all off (web)"));
  }
  else if (req == 4) {  // energise ONE servo at centre, previous one off first
    if (!g_calOn || arg < 0 || arg > 31 || !g_svUsed[arg]) return;
    CalWebAllOffNow();
    g_calEn[arg] = true; g_calUs[arg] = 1500; g_calActivePin = arg;
    CalApplyOne((uint8_t)arg);
    DBGSerial.printf("pin %u at centre (web)\n", (unsigned)arg);
  }
  else if (req == 5) {  // energise ONE leg (3 servos) at centre
    if (!g_calOn || arg < 0 || arg >= CNT_LEGS) return;
    CalWebAllOffNow();
    uint8_t p[3] = { pgm_read_byte(&cCoxaPin[arg]), pgm_read_byte(&cFemurPin[arg]), pgm_read_byte(&cTibiaPin[arg]) };
    for (uint8_t k = 0; k < 3; k++) { g_calEn[p[k]] = true; g_calUs[p[k]] = 1500; CalApplyOne(p[k]); delay(120); }
    g_calActiveLeg = arg;
    DBGSerial.printf("leg %s at centre (web, pins %u %u %u)\n", kLegName[arg], p[0], p[1], p[2]);
  }
}

static void CalSave(void)
{
  if (g_calPrefs.begin("hexcal", false)) {
    g_calPrefs.putBytes("trim", g_trimUs, sizeof(g_trimUs));
    g_calPrefs.end();
  }
}

static void CalApplyOne(uint8_t pin)
{
  if (g_calEn[pin])
    PcaSetChannel(pin, UsToTicks(g_calUs[pin] + g_trimUs[pin]));
}

static void CalDump(void)
{
  DBGSerial.println(F("--- trim table (us) ---"));
  for (uint8_t leg = 0; leg < CNT_LEGS; leg++) {
    uint8_t p0 = pgm_read_byte(&cCoxaPin[leg]);
    uint8_t p1 = pgm_read_byte(&cFemurPin[leg]);
    uint8_t p2 = pgm_read_byte(&cTibiaPin[leg]);
    DBGSerial.printf("%s  coxa(pin %2u) %+4d   femur(pin %2u) %+4d   tibia(pin %2u) %+4d\n",
      kLegName[leg], p0, g_trimUs[p0], p1, g_trimUs[p1], p2, g_trimUs[p2]);
  }
  DBGSerial.println(F("(copy this block to the chat; 'save' stores it in flash)"));
}

static void CalHelp(void)
{
  DBGSerial.println(F(
    "CAL commands (pin = servo number from Hex_Cfg.h, leg = 0..5 = RR RM RF LR LM LF):\n"
    "  s/t/dump/save/clear work any time: after START the robot holds its stand pose and s moves it live\n"
    "  cal          enter calibration mode (all servos off)\n"
    "  e <pin>      energise ONE servo at centre (1500 us + its trim)\n"
    "  c <leg>      energise one leg (3 servos) at centre\n"
    "  s <pin> <n>  change trim of that servo by n us (e.g. s 5 +10)\n"
    "  t <pin> <n>  set trim of that servo to n us\n"
    "  p <pin> <us> raw test pulse 500..2500 (trim added)\n"
    "  off          all servos off (stay in cal mode)\n"
    "  dump         print trim table\n"
    "  save         store trims in flash;  clear = zero all trims\n"
    "  exit         leave cal mode (servos off, then press START on the page)\n"
    "  (web page: Calibration > Enter cal mode, tap one servo, All Off - same thing, no serial)"));
}

static void CalCommand(char *line)
{
  char *cmd = strtok(line, " \t");
  if (!cmd) return;
  char *a1 = strtok(NULL, " \t");
  char *a2 = strtok(NULL, " \t");
  int  v1 = a1 ? atoi(a1) : -1;
  int  v2 = a2 ? atoi(a2) : 0;

  if (!strcmp(cmd, "help") || !strcmp(cmd, "?")) { CalHelp(); return; }
  if (!strcmp(cmd, "dump")) { CalDump(); return; }
  if (!strcmp(cmd, "cal")) {
    g_calOn = true;      // from here the driving code is ignored by the servo task
    g_calActivePin = -1; g_calActiveLeg = -1;
    for (uint8_t i = 0; i < 32; i++) {          // switch every servo off first
      g_calEn[i] = false;
      if (g_svUsed[i]) { PcaSetChannel(i, 0xFFFF); g_svLastTicks[i] = 0xFFFF; }
    }
    DBGSerial.println(F("CAL mode ON, all servos off. Robot must be held in the air. 'help' for commands."));
    return;
  }
  if (!strcmp(cmd, "exit")) {
    g_calOn = false;
    g_calActivePin = -1; g_calActiveLeg = -1;
    portENTER_CRITICAL(&g_servoMux);
    g_svActive = false; g_svFreeReq = true; g_svFreeSent = false;
    portEXIT_CRITICAL(&g_servoMux);
    DBGSerial.println(F("CAL mode OFF. Servos off. Press START on the web page to drive."));
    return;
  }
  bool isTrim = !strcmp(cmd, "s") || !strcmp(cmd, "t") || !strcmp(cmd, "save") || !strcmp(cmd, "clear");
  if (!g_calOn && !isTrim) { DBGSerial.println(F("Type 'cal' first (s, t, dump, save, clear work any time).")); return; }

  if (!strcmp(cmd, "off")) {
    for (uint8_t i = 0; i < 32; i++) if (g_svUsed[i]) { g_calEn[i] = false; PcaSetChannel(i, 0xFFFF); }
    g_calActivePin = -1; g_calActiveLeg = -1;
    DBGSerial.println(F("all off"));
  }
  else if (!strcmp(cmd, "save")) { CalSave(); DBGSerial.println(F("saved")); }
  else if (!strcmp(cmd, "clear")) {
    memset(g_trimUs, 0, sizeof(g_trimUs));
    if (g_calOn) for (uint8_t i = 0; i < 32; i++) CalApplyOne(i);
    DBGSerial.println(F("trims zeroed (not saved yet)"));
  }
  else if (!strcmp(cmd, "c")) {
    if (v1 < 0 || v1 >= CNT_LEGS) { DBGSerial.println(F("leg 0..5")); return; }
    uint8_t p[3] = { pgm_read_byte(&cCoxaPin[v1]), pgm_read_byte(&cFemurPin[v1]), pgm_read_byte(&cTibiaPin[v1]) };
    for (uint8_t k = 0; k < 3; k++) { g_calEn[p[k]] = true; g_calUs[p[k]] = 1500; CalApplyOne(p[k]); delay(120); }
    g_calActiveLeg = v1; g_calActivePin = -1;
    DBGSerial.printf("leg %s at centre (pins %u %u %u)\n", kLegName[v1], p[0], p[1], p[2]);
  }
  else {
    if (v1 < 0 || v1 > 31 || !g_svUsed[v1]) { DBGSerial.println(F("unknown pin")); return; }
    uint8_t pin = (uint8_t)v1;
    if (!strcmp(cmd, "e")) { g_calEn[pin] = true; g_calUs[pin] = 1500; g_calActivePin = pin; g_calActiveLeg = -1; }
    else if (!strcmp(cmd, "p")) { g_calEn[pin] = true; g_calUs[pin] = constrain(v2, 500, 2500); }
    else if (!strcmp(cmd, "s")) { g_trimUs[pin] = constrain(g_trimUs[pin] + v2, -300, 300); }
    else if (!strcmp(cmd, "t")) { g_trimUs[pin] = constrain(v2, -300, 300); }
    else { DBGSerial.println(F("unknown command, type help")); return; }
    if (!g_calOn) { DBGSerial.printf("pin %u: trim now %+d us (live, applied to the pose)\n", pin, g_trimUs[pin]); return; }
    CalApplyOne(pin);
    DBGSerial.printf("pin %u: base %.0f us, trim %+d us -> %.0f us%s\n", pin, g_calUs[pin], g_trimUs[pin],
      g_calUs[pin] + g_trimUs[pin], g_calEn[pin] ? "" : "  (servo not energised; use e <pin>)");
  }
}

static void CalPoll(void)
{
  while (DBGSerial.available()) {
    char ch = (char)DBGSerial.read();
    if (ch == '\r' || ch == '\n') {
      if (g_calLen) { g_calBuf[g_calLen] = 0; g_calLen = 0; CalCommand(g_calBuf); }
    }
    else if (g_calLen < sizeof(g_calBuf) - 1) g_calBuf[g_calLen++] = ch;
  }
}

//==============================================================================
// HI WAVE (right front leg), non-blocking state machine inside the servo task.
// Raise 0.5-1.3 s, 3 waves 1.3-3.5 s (coxa +-25 deg only), lower 3.5-4.3 s.
// The wave pose is computed RELATIVE to the live stand pose captured when the
// wave starts: femur/tibia go the OPPOSITE way from the reference pose below,
// mirrored around the real stand (so trims are automatically included, since
// they are applied later at the output stage). This is what makes the leg wave
// UP; the first version aimed at fixed angles and the leg waved down on the
// real robot.
//==============================================================================
static float AngleToUs(short a1);          // defined further down
static volatile uint8_t g_waveReq = 0;     // 1 = start, 2 = stop (set from the web task)
static volatile uint8_t g_wavePub = 0;     // 0 idle, 1 running, 2 returning (for the page)
static uint8_t  g_waveState = 0;
static uint32_t g_waveT0 = 0, g_waveStopT0 = 0;
static float    g_waveLastK = 0, g_waveLastW[3] = {1500, 1500, 1500};
static float    g_waveStand[3] = {1500, 1500, 1500};  // live stand pose captured at wave start
// WAVE_REVERSE 1: flips the wave direction of femur+tibia around the live stand (use if the leg waves DOWN).
#define WAVE_REVERSE    1
#define WAVE_TOTAL_MS   4500
#define WAVE_STOP_MS    400
#define WAVE_COXA_DEG   25.0f
#define WAVE_FEMUR_DEG  (-75.0f)   // reference pose (the one that waved down); the wave mirrors it around stand
#define WAVE_TIBIA_DEG  60.0f      // reference pose (the one that waved down); the wave mirrors it around stand

void WaveStartReq(void) { g_waveReq = 1; }
void WaveStopReq(void)  { g_waveReq = 2; }
int  WaveState(void)    { return g_wavePub; }

static float WaveSmooth(float x) { x = x < 0 ? 0 : (x > 1 ? 1 : x); return x * x * (3 - 2 * x); }

static float WaveAngleUs(float deg, int inv, int mn, int mx)
{
  int a = (int)lroundf(deg * 10.0f);          // 0.1 degree units, like the Phoenix code
  if (a < mn) a = mn;                          // Hex_Cfg.h mechanical limits
  if (a > mx) a = mx;
  if (inv) a = -a;
  return AngleToUs((short)a);
}

static float WaveClampUs(float us, int inv, int mn, int mx)
{
  float lo = WaveAngleUs(mn * 0.1f, inv, mn, mx);
  float hi = WaveAngleUs(mx * 0.1f, inv, mn, mx);
  return constrain(us, min(lo, hi), max(lo, hi));
}

// W receives the wave pose: coxa swings around the live stand, femur/tibia are
// the reference pose mirrored around the live stand (2*stand - reference).
static void WaveCompute(uint32_t elMs, float &k, float W[3])
{
  float t = elMs / 1000.0f;
  k = WaveSmooth((t - 0.5f) / 0.8f) - WaveSmooth((t - 3.6f) / 0.8f);
  float w = WaveSmooth((t - 1.3f) / 0.25f) - WaveSmooth((t - 3.5f) / 0.2f);
  float c = WAVE_COXA_DEG * w * sinf(2.0f * (float)M_PI * (t - 1.3f) / 0.73f);
  const float *S = g_waveStand;
  W[0] = WaveClampUs(S[0] + WaveAngleUs(c,  cRFCoxaInv,  cRFCoxaMin1,  cRFCoxaMax1)
                           - WaveAngleUs(0,  cRFCoxaInv,  cRFCoxaMin1,  cRFCoxaMax1),
                     cRFCoxaInv, cRFCoxaMin1, cRFCoxaMax1);
  const float wsg = WAVE_REVERSE ? -1.0f : 1.0f;   // +1: mirrored pose (2S - ref), -1: reversed (ref itself)
  W[1] = WaveClampUs(S[1] + wsg * (S[1] - WaveAngleUs(WAVE_FEMUR_DEG, cRFFemurInv, cRFFemurMin1, cRFFemurMax1)),
                     cRFFemurInv, cRFFemurMin1, cRFFemurMax1);
  W[2] = WaveClampUs(S[2] + wsg * (S[2] - WaveAngleUs(WAVE_TIBIA_DEG, cRFTibiaInv, cRFTibiaMin1, cRFTibiaMax1)),
                     cRFTibiaInv, cRFTibiaMin1, cRFTibiaMax1);
}

// Called every 20 ms from the servo task with the normal positions in pos[].
static void WaveStep(float *pos, bool freeNow)
{
  uint8_t req = g_waveReq; g_waveReq = 0;
  const uint8_t pin[3] = { cRFCoxaPin, cRFFemurPin, cRFTibiaPin };
  uint32_t now = millis();
  bool linkOk = ps2x.hasMsg && (now - ps2x.lastMsgMs) < 700;

  if (freeNow || g_calOn) { g_waveState = 0; }                       // robot off or calibrating
  else if (req == 1 && g_waveState == 0 && g_svActive && linkOk) {    // start only from a running stand
    g_waveState = 1; g_waveT0 = now; g_waveLastK = 0;
    for (uint8_t j = 0; j < 3; j++) g_waveStand[j] = pos[pin[j]];    // capture the live (trimmed-stand) pose
  }
  else if ((req == 2 || !linkOk) && g_waveState == 1) {              // Stop button or link lost
    g_waveState = 2; g_waveStopT0 = now;
  }

  if (g_waveState == 1) {
    uint32_t el = now - g_waveT0;
    if (el >= WAVE_TOTAL_MS) { g_waveState = 0; }
    else { float k; WaveCompute(el, k, g_waveLastW); g_waveLastK = k; }
  }
  if (g_waveState == 2) {
    uint32_t el2 = now - g_waveStopT0;
    if (el2 >= WAVE_STOP_MS) g_waveState = 0;
  }
  g_wavePub = g_waveState;
  if (g_waveState == 0) return;

  float k = g_waveLastK;
  if (g_waveState == 2) k = g_waveLastK * (1.0f - WaveSmooth((now - g_waveStopT0) / (float)WAVE_STOP_MS));
  for (uint8_t j = 0; j < 3; j++)
    pos[pin[j]] = pos[pin[j]] * (1.0f - k) + g_waveLastW[j] * k;
}

static void ServoTask(void *)
{
  TickType_t lastWake = xTaskGetTickCount();
  float    pos[32];
  bool     freeNow;
  bool     sendFree;

  for (;;) {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(20));

    CalPoll();
    CalWebProcess();
    if (g_trimSaveReq) { g_trimSaveReq = false; CalSave(); DBGSerial.println(F("trims saved (web)")); }
    if (g_calOn) continue;   // calibration mode: driving code is ignored

    portENTER_CRITICAL(&g_servoMux);
    freeNow  = g_svFreeReq;
    sendFree = freeNow && !g_svFreeSent;
    if (sendFree)
      g_svFreeSent = true;
    if (!freeNow) {
      uint32_t t = millis() - g_moveStartMs;
      float f = (g_moveDurMs == 0 || t >= g_moveDurMs) ? 1.0f : (float)t / (float)g_moveDurMs;
      for (uint8_t i = 0; i < 32; i++)
        if (g_svUsed[i])
          pos[i] = g_svStart[i] + (g_svTarget[i] - g_svStart[i]) * f;
    }
    portEXIT_CRITICAL(&g_servoMux);
    WaveStep(pos, freeNow);

    if (sendFree) {
      for (uint8_t i = 0; i < 32; i++)
        if (g_svUsed[i]) {
          PcaSetChannel(i, 0xFFFF);
          g_svLastTicks[i] = 0xFFFF;
        }
    }
    else if (!freeNow) {
      for (uint8_t i = 0; i < 32; i++) {
        if (!g_svUsed[i]) continue;
#if SOFT_START_SERVOS
        // legs are energised one after another after switch-on
        if (g_svLastTicks[i] == 0xFFFF &&
            (millis() - g_activateMs) < (uint32_t)g_svLeg[i] * SOFT_START_STAGGER_MS)
          continue;
#endif
        uint16_t t = UsToTicks(pos[i] + g_trimUs[i]);
        if (t != g_svLastTicks[i]) {
          PcaSetChannel(i, t);
          g_svLastTicks[i] = t;
        }
      }
    }
  }
}

//==============================================================================
// ServoDriver
//==============================================================================
void ServoDriver::Init(void)
{
  CalLoad();
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(I2C_FREQ);

  for (uint8_t b = 0; b < 2; b++) {
    bool ok = PcaInit(g_pcaAddr[b]);
    DBGSerial.print(F("PCA9685 board "));
    DBGSerial.print(b);
    DBGSerial.print(F(" @0x"));
    DBGSerial.print(g_pcaAddr[b], HEX);
    DBGSerial.println(ok ? F(": OK") : F(": NOT FOUND, check wiring and address"));
  }

  for (uint8_t i = 0; i < 32; i++) {
    g_svUsed[i] = false;
    g_svPend[i] = g_svStart[i] = g_svTarget[i] = 1500;
    g_svLastTicks[i] = 0xFFFF;
  }
  for (uint8_t leg = 0; leg < CNT_LEGS; leg++) {
    g_svUsed[pgm_read_byte(&cCoxaPin[leg])]  = true;
    g_svUsed[pgm_read_byte(&cFemurPin[leg])] = true;
    g_svUsed[pgm_read_byte(&cTibiaPin[leg])] = true;
    g_svLeg[pgm_read_byte(&cCoxaPin[leg])]  = leg;
    g_svLeg[pgm_read_byte(&cFemurPin[leg])] = leg;
    g_svLeg[pgm_read_byte(&cTibiaPin[leg])] = leg;
  }

  xTaskCreatePinnedToCore(ServoTask, "servo", 6144, NULL, 5, NULL, 1);
}

uint16_t ServoDriver::GetBatteryVoltage(void)
{
  return 0;   // no battery sensing wired; cTurnOffVol is not defined
}

void ServoDriver::BeginServoUpdate(void)
{
}

//==============================================================================
// Same angle -> pulse mapping as the SSC32 version (MG90S calibrated).
//==============================================================================
#define cPwmDiv       991
#define cPFConst      592

static inline float AngleToUs(short a1)
{
  return (float)(((long)(a1 + 900)) * 1000 / cPwmDiv + cPFConst);
}

void ServoDriver::OutputServoInfoForLeg(byte LegIndex, short sCoxaAngle1, short sFemurAngle1, short sTibiaAngle1)
{
  uint8_t pc = pgm_read_byte(&cCoxaPin[LegIndex]);
  uint8_t pf = pgm_read_byte(&cFemurPin[LegIndex]);
  uint8_t pt = pgm_read_byte(&cTibiaPin[LegIndex]);

  portENTER_CRITICAL(&g_servoMux);
  g_svPend[pc] = AngleToUs(sCoxaAngle1);
  g_svPend[pf] = AngleToUs(sFemurAngle1);
  g_svPend[pt] = AngleToUs(sTibiaAngle1);
  portEXIT_CRITICAL(&g_servoMux);
}

//==============================================================================
// Start a move of all servos to the pending targets over wMoveTime ms.
//==============================================================================
void ServoDriver::CommitServoDriver(word wMoveTime)
{
  portENTER_CRITICAL(&g_servoMux);
  float f = 1.0f;
  if (g_svActive) {
    // new move starts from wherever the previous one has got to
    uint32_t t = millis() - g_moveStartMs;
    f = (g_moveDurMs == 0 || t >= g_moveDurMs) ? 1.0f : (float)t / (float)g_moveDurMs;
  }
  for (uint8_t i = 0; i < 32; i++) {
    if (!g_svUsed[i]) continue;
    if (g_svActive)
      g_svStart[i] = g_svStart[i] + (g_svTarget[i] - g_svStart[i]) * f;
    else
      g_svStart[i] = g_svPend[i];      // coming from free: jump straight to target
    g_svTarget[i] = g_svPend[i];
  }
  g_moveStartMs = millis();
  if (g_moveStartMs == 0) g_moveStartMs = 1;
  if (!g_svActive) g_activateMs = g_moveStartMs;   // switching on from free
  g_moveDurMs   = wMoveTime ? wMoveTime : 1;
  g_svActive    = true;
  g_svFreeReq   = false;
  g_svFreeSent  = false;
  portEXIT_CRITICAL(&g_servoMux);
}

//==============================================================================
// Switch every servo output off (servos go limp). Safe to call every loop.
//==============================================================================
void ServoDriver::FreeServos(void)
{
  portENTER_CRITICAL(&g_servoMux);
  g_svActive  = false;
  g_svFreeReq = true;
  portEXIT_CRITICAL(&g_servoMux);
}

void ServoDriver::IdleTime(void)
{
}
