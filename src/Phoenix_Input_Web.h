//==============================================================================
// Phoenix Hexapod - web input controller for ESP32-S3
//
// Replaces Phoenix_Input_PS2.h. The ESP32 opens its own Wi-Fi access point
// and serves a control page; the page talks to the robot over a WebSocket.
//
// A small "WebPad" object imitates the PS2X API (Analog / ButtonPressed), so
// ControlInput() below is the original PS2 logic with the same stick maths.
//
// WebSocket protocol (text frames, browser -> robot):
//   "J lx ly rx ry"  sticks, 0..255 each, 128 = centre (PS2 convention:
//                    up on a stick = small value)
//   "B NAME"         button press event (START, SELECT, L1, L2, R1, R2, R3,
//                    CIRCLE, SQUARE, TRIANGLE, CROSS, UP, DOWN, LEFT, RIGHT)
//   "H"              heartbeat. The page never sends it any more: its "J" frame
//                    every 100 ms doubles as the heartbeat that feeds the failsafe.
// Robot -> browser: one JSON message per tick, at most 5 a second and only 2 a
// second while the robot stands still. A message always carries the live pose
//   {"q":[18 joint angles in 0.1 deg]}
// and every 500 ms also the panel fields and the trims in the same message, so
// the page updates the 3D view from "q" and the panel when the fields are there.
//
// Failsafe: no message for WEB_TIMEOUT_NEUTRAL ms -> sticks forced to centre
// (robot stops walking). No message for WEB_TIMEOUT_OFF ms -> robot switched
// off (same as pressing START).
//==============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <esp_system.h>      // esp_reset_reason()
#include <esp_wifi.h>        // esp_wifi_set_max_tx_power()
#include <stdarg.h>
#include <string.h>
#include "index_html.h"

// Joint angles (0.1 deg, before servo inversion) computed by the gait/IK code in Phoenix_Code.h.
// Phoenix_Code.h is included after this file, so declare them here. Leg order: RR RM RF LR LM LF.
extern short CoxaAngle1[6];
extern short FemurAngle1[6];
extern short TibiaAngle1[6];

//[CONSTANTS]
#define WALKMODE          0
#define TRANSLATEMODE     1
#define ROTATEMODE        2
#define SINGLELEGMODE     3

#define cTravelDeadZone   4

#define WEB_TIMEOUT_NEUTRAL  500
#define WEB_TIMEOUT_OFF      2500
#define WEB_STATUS_MS        500     // full status (panel + trims) every 500 ms
#define WEB_POSE_MS          200     // tick period; a pose goes out when it changed, so 5 Hz max
                                     // (was 100: the 10 Hz stream was what tipped a
                                     //  marginal 3V3 supply into a brownout reset)
#define WEB_IDLE_MS          500     // with the robot still, send a pose this often as a heartbeat
#define WEB_CLIENT_SILENT_MS 4000    // a page silent this long is a dead socket (a
                                     // backgrounded page still ticks about once a second)
#define WEB_MAX_TRACK        6       // clients tracked by id

#ifndef MAX_BODY_Y
#define MAX_BODY_Y 140
#endif

// Button bit masks (same names the PS2 code used)
#define PSB_START     0x0001
#define PSB_SELECT    0x0002
#define PSB_L1        0x0004
#define PSB_L2        0x0008
#define PSB_R1        0x0010
#define PSB_R2        0x0020
#define PSB_R3        0x0040
#define PSB_L3        0x0080
#define PSB_CIRCLE    0x0100
#define PSB_SQUARE    0x0200
#define PSB_TRIANGLE  0x0400
#define PSB_CROSS     0x0800
#define PSB_PAD_UP    0x1000
#define PSB_PAD_DOWN  0x2000
#define PSB_PAD_LEFT  0x4000
#define PSB_PAD_RIGHT 0x8000

#define PSS_LX 0
#define PSS_LY 1
#define PSS_RX 2
#define PSS_RY 3

static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int imin(int a, int b) { return a < b ? a : b; }

//==============================================================================
// WebPad: PS2X look-alike fed by the WebSocket
//==============================================================================
static portMUX_TYPE g_padMux = portMUX_INITIALIZER_UNLOCKED;

struct WebPad {
  // written by the WebSocket task
  volatile uint8_t  axisIn[4];
  volatile uint32_t latch;
  volatile uint32_t lastMsgMs;
  volatile bool     hasMsg;
  // snapshot used by one ControlInput() pass
  uint8_t  axis[4];
  uint32_t snap;
  uint32_t ageMs;

  void reset() {
    for (int i = 0; i < 4; i++) { axisIn[i] = 128; axis[i] = 128; }
    latch = 0; snap = 0; lastMsgMs = 0; hasMsg = false; ageMs = 0xFFFFFFFF;
  }

  void read_gamepad() {
    portENTER_CRITICAL(&g_padMux);
    snap  = latch;
    latch = 0;
    for (int i = 0; i < 4; i++) axis[i] = axisIn[i];
    ageMs = hasMsg ? (millis() - lastMsgMs) : 0xFFFFFFFF;
    portEXIT_CRITICAL(&g_padMux);

    if (ageMs > WEB_TIMEOUT_NEUTRAL) {      // link lost: centre everything
      for (int i = 0; i < 4; i++) axis[i] = 128;
      snap = 0;
    }
  }

  uint8_t Analog(uint8_t i)            { return axis[i]; }
  bool    ButtonPressed(uint32_t mask) { return (snap & mask) != 0; }
};

WebPad ps2x;     // keeps the original variable name used by ControlInput()

InputController  g_InputController;

static short       g_BodyYOffset;
static short       g_BodyYShift;
static byte        ControlMode;
static bool        DoubleHeightOn;
static bool        DoubleTravelOn;
static bool        WalkMethod;
static bool        g_fLinkLostReported;
static bool        g_autoWalk;            // auto walk test: walk forward on its own, no stick
static unsigned long g_autoWalkUntil;     // millis() when the 10 s test ends

static AsyncWebServer g_server(80);
static AsyncWebSocket g_ws("/ws");

extern void WebTurnRobotOff(void);

//==============================================================================
// WebSocket message handling (runs in the async TCP task)
//==============================================================================
static const struct { const char *name; uint32_t mask; } kButtons[] = {
  {"START", PSB_START}, {"SELECT", PSB_SELECT}, {"L1", PSB_L1}, {"L2", PSB_L2},
  {"R1", PSB_R1}, {"R2", PSB_R2}, {"R3", PSB_R3}, {"L3", PSB_L3},
  {"CIRCLE", PSB_CIRCLE}, {"SQUARE", PSB_SQUARE}, {"TRIANGLE", PSB_TRIANGLE},
  {"CROSS", PSB_CROSS}, {"UP", PSB_PAD_UP}, {"DOWN", PSB_PAD_DOWN},
  {"LEFT", PSB_PAD_LEFT}, {"RIGHT", PSB_PAD_RIGHT}
};

static inline uint8_t ClampAxis(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

// Calibration trims live in the servo driver (included later)
void CalTrimAdd(int pin, int delta);
void CalTrimClear(void);
void CalTrimSaveReq(void);
int  CalTrimGet(int pin);
// Web cal mode (driver): enter/exit/all-off, energise one servo / one leg at centre
void CalWebEnterReq(void);
void CalWebExitReq(void);
void CalWebAllOffReq(void);
void CalWebEnergisePinReq(int pin);
void CalWebEnergiseLegReq(int leg);
bool CalIsOn(void);
int  CalActivePin(void);
int  CalActiveLeg(void);
void WaveStartReq(void);
void WaveStopReq(void);
int  WaveState(void);
byte GaitErrGet(void);
void GaitErrClear(void);

static void WebHandleMessage(const char *msg)
{
  portENTER_CRITICAL(&g_padMux);
  ps2x.lastMsgMs = millis();
  ps2x.hasMsg = true;
  portEXIT_CRITICAL(&g_padMux);

  if (msg[0] == 'J') {
    int a, b, c, d;
    if (sscanf(msg + 1, "%d %d %d %d", &a, &b, &c, &d) == 4) {
      ps2x.axisIn[PSS_LX] = ClampAxis(a);
      ps2x.axisIn[PSS_LY] = ClampAxis(b);
      ps2x.axisIn[PSS_RX] = ClampAxis(c);
      ps2x.axisIn[PSS_RY] = ClampAxis(d);
      // moving a stick while the wave runs = stop the wave (it only runs from a still stand)
      if (WaveState() && (abs(a - 128) > 12 || abs(b - 128) > 12 || abs(c - 128) > 12 || abs(d - 128) > 12))
        WaveStopReq();
      // moving a stick stops the auto walk test too
      if (g_autoWalk && (abs(a - 128) > 12 || abs(b - 128) > 12 || abs(c - 128) > 12 || abs(d - 128) > 12))
        g_autoWalk = false;
    }
  }
  else if (msg[0] == 'B') {
    const char *name = msg + 1;
    while (*name == ' ') name++;
    for (size_t i = 0; i < sizeof(kButtons) / sizeof(kButtons[0]); i++) {
      if (strcmp(name, kButtons[i].name) == 0) {
        portENTER_CRITICAL(&g_padMux);
        ps2x.latch |= kButtons[i].mask;
        portEXIT_CRITICAL(&g_padMux);
        break;
      }
    }
  }
  else if (msg[0] == 'W') {
    // "W1" start the hi wave (only from a still stand), "W0" stop
    if (msg[1] == '0') WaveStopReq();
    else if (msg[1] == '1') {
      bool still = g_InControlState.fRobotOn && ControlMode == WALKMODE &&
                   g_InControlState.TravelLength.x == 0 && g_InControlState.TravelLength.z == 0 &&
                   g_InControlState.TravelLength.y == 0;
      for (int i = 0; i < 4; i++) if (abs((int)ps2x.axisIn[i] - 128) > 12) still = false;
      if (still) WaveStartReq();
    }
  }
  else if (msg[0] == 'A') {
    // Auto walk test: "A1" walk forward on its own for 10 s, no stick needed,
    // "A0" stop. Only when Power is ON and not in cal mode. Moving a stick
    // (see 'J' above) or pressing STOP also stops it. This removes the
    // stick / mode / gait buttons from the test entirely: if it still
    // shuffles in place in auto mode, the gait/IK is the problem, not input.
    if (msg[1] == '0') { g_autoWalk = false; }
    else if (msg[1] == '1') {
      if (g_InControlState.fRobotOn && !CalIsOn()) {
        GaitErrClear();
        g_autoWalk = true;
        g_autoWalkUntil = millis() + 10000;
      }
    }
  }
  else if (msg[0] == 'C') {
    // web cal mode: "C1" enter (robot off, all servos off), "C0" exit,
    // "CO" all off, "CE <pin>" one servo at centre, "CL <leg>" one leg at centre
    if (msg[1] == '1') { WebTurnRobotOff(); CalWebEnterReq(); }
    else if (msg[1] == '0') CalWebExitReq();
    else if (msg[1] == 'O') CalWebAllOffReq();
    else if (msg[1] == 'E') {
      int pin; if (sscanf(msg + 2, "%d", &pin) == 1 && pin >= 0 && pin <= 31) CalWebEnergisePinReq(pin);
    }
    else if (msg[1] == 'L') {
      int leg; if (sscanf(msg + 2, "%d", &leg) == 1 && leg >= 0 && leg < 6) CalWebEnergiseLegReq(leg);
    }
  }
  else if (msg[0] == 'T') {
    // calibration: "T <pin> <delta us>" nudge one servo, "TS" save, "TC" clear all
    if (msg[1] == 'S') CalTrimSaveReq();
    else if (msg[1] == 'C') CalTrimClear();
    else {
      int pin, d;
      if (sscanf(msg + 1, "%d %d", &pin, &d) == 2 && d >= -50 && d <= 50)
        CalTrimAdd(pin, d);
    }
  }
  // 'H' heartbeat: nothing more to do
}

//==============================================================================
// In-RAM log, readable over Wi-Fi at http://192.168.4.1/log
//
// The robot is flashed over OTA with no USB serial attached, so the serial
// diagnostics are useless on the bench. Everything that matters is mirrored
// into this ring buffer and served as plain text. The buffer is in RAM, so it
// starts empty after a reset: the first line you see is that reset's reason.
//==============================================================================
#define WEBLOG_LINES 48
#define WEBLOG_LEN   118
static char g_logBuf[WEBLOG_LINES][WEBLOG_LEN];
static int  g_logNext = 0;

static void WebLog(const char *fmt, ...)
{
  char line[WEBLOG_LEN];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line, sizeof(line), fmt, ap);
  va_end(ap);
  char *dst = g_logBuf[g_logNext];
  strncpy(dst, line, WEBLOG_LEN - 1);
  dst[WEBLOG_LEN - 1] = 0;
  g_logNext = (g_logNext + 1) % WEBLOG_LINES;
  DBGSerial.println(line);
}

static String WebLogText(void)
{
  String out;
  out.reserve(WEBLOG_LINES * 80);
  for (int i = 0; i < WEBLOG_LINES; i++) {
    const char *l = g_logBuf[(g_logNext + i) % WEBLOG_LINES];
    if (!l[0]) continue;
    out += l;
    out += '\n';
  }
  if (!out.length()) out = "log empty\n";
  return out;
}

//==============================================================================
// Client bookkeeping
//
// The page sends a stick frame every 100 ms, so a client that has been silent
// for a few seconds is a dead socket: phone asleep, tab killed, Wi-Fi gone. We
// close those by silence. We deliberately do NOT close "the oldest client" when
// the count grows, which is what cleanupClients(3) did: with one stale socket in
// the list, the oldest client can be the tab the user is actually looking at,
// and closing it is indistinguishable from a crash.
//==============================================================================
static volatile uint32_t g_cliId[WEB_MAX_TRACK];
static volatile uint32_t g_cliSeen[WEB_MAX_TRACK];

static void WebClientSeen(uint32_t id)
{
  uint32_t now = millis();
  for (int i = 0; i < WEB_MAX_TRACK; i++)
    if (g_cliId[i] == id) { g_cliSeen[i] = now; return; }
  for (int i = 0; i < WEB_MAX_TRACK; i++)
    if (g_cliId[i] == 0) { g_cliSeen[i] = now; g_cliId[i] = id; return; }
  // table full: take over the longest-silent slot rather than not tracking at all
  int oldest = 0;
  for (int i = 1; i < WEB_MAX_TRACK; i++)
    if (g_cliSeen[i] < g_cliSeen[oldest]) oldest = i;
  g_cliSeen[oldest] = now;
  g_cliId[oldest] = id;
}

static void WebClientGone(uint32_t id)
{
  for (int i = 0; i < WEB_MAX_TRACK; i++)
    if (g_cliId[i] == id) { g_cliId[i] = 0; g_cliSeen[i] = 0; }
}

// True when every client we know about still has room for one more frame.
// availableForWrite(id) returns true for an id the library no longer has, so a
// stale entry costs nothing.
static bool WebRoomForOneMore(void)
{
  for (int i = 0; i < WEB_MAX_TRACK; i++) {
    uint32_t id = g_cliId[i];
    if (id && !g_ws.availableForWrite(id)) return false;
  }
  return true;
}

static void WebCloseSilentClients(void)
{
  uint32_t now = millis();
  for (int i = 0; i < WEB_MAX_TRACK; i++) {
    uint32_t id = g_cliId[i];
    if (!id) continue;
    uint32_t silent = now - g_cliSeen[i];
    if (silent > WEB_CLIENT_SILENT_MS) {
      WebLog("[%lu ms] closing silent client %u (%lu ms quiet, heap %u)\n",
                       (unsigned long)now, (unsigned)id, (unsigned long)silent,
                       (unsigned)ESP.getFreeHeap());
      g_ws.close(id);
      g_cliId[i] = 0;
      g_cliSeen[i] = 0;
    }
  }
}

static void OnWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                      AwsEventType type, void *arg, uint8_t *data, size_t len)
{
  if (type == WS_EVT_CONNECT) {
    WebClientSeen(client->id());
    WebLog("[%lu ms] Browser connected from %s (clients: %u, heap %u, min %u)\n",
                     (unsigned long)millis(), client->remoteIP().toString().c_str(),
                     (unsigned)server->count(), (unsigned)ESP.getFreeHeap(),
                     (unsigned)ESP.getMinFreeHeap());
  }
  else if (type == WS_EVT_DISCONNECT) {
    WebClientGone(client->id());
    WebLog("[%lu ms] Browser disconnected (last msg %lu ms ago, clients: %u, heap %u)\n",
                     (unsigned long)millis(), (unsigned long)(millis() - ps2x.lastMsgMs),
                     (unsigned)server->count(), (unsigned)ESP.getFreeHeap());
    for (int i = 0; i < 4; i++) ps2x.axisIn[i] = 128;
    CalWebAllOffReq();   // if calibrating, let go of the held servo
    WaveStopReq();
    g_autoWalk = false;
  }
  else if (type == WS_EVT_ERROR) {
    WebLog("[%lu ms] WebSocket error on client %u (arg %p)\n",
                     (unsigned long)millis(), (unsigned)client->id(), arg);
  }
  else if (type == WS_EVT_DATA) {
    WebClientSeen(client->id());
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      char buf[64];
      size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
      memcpy(buf, data, n);
      buf[n] = 0;
      WebHandleMessage(buf);
    }
  }
}

//==============================================================================
// Status / pose broadcast task (robot -> browser)
//
// One message per tick, and nothing at all when there is nothing to say:
//  - the 18 joint angles whenever they changed (10 Hz at most), plus a heartbeat
//    every WEB_IDLE_MS so the page can tell a still robot from a dead link;
//  - the panel fields and the trims every WEB_STATUS_MS, in the same message,
//    so the tick costs one frame instead of two.
//
// There is one send per tick, and the room check sits immediately in front of
// it. That matters: up to library v3.10 the default is close-on-full
// (setCloseClientOnQueueFull(true)), so an enqueue into a queue that already
// holds WS_MAX_QUEUED_MESSAGES (32) frames CLOSES the connection - which is
// exactly the NO SIGNAL / retry loop. Checking per client, right before the one
// send, keeps two sends from slipping past a single check. The check is not
// availableForWriteAll(): that answers for the whole client list, so one stale
// client with a full queue would stop the stream for the tab in use.
//==============================================================================
static void WebStatusTask(void *)
{
  char buf[640];
  int  lastQ[18] = {0};
  bool haveQ = false;
  uint32_t lastSent = 0;
  uint32_t lastHouse = 0;

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(WEB_POSE_MS));
    uint32_t now = millis();

    if (now - lastHouse >= 1000) {          // housekeeping, once a second
      lastHouse = now;
      WebCloseSilentClients();
      g_ws.cleanupClients(255);             // erase finished clients; never closes a live one
      static uint32_t lastAlive = 0;
      if (g_ws.count() && now - lastAlive >= 10000) {
        lastAlive = now;
        WebLog("[%lu ms] alive: clients %u, heap %u, min %u",
               (unsigned long)now, (unsigned)g_ws.count(),
               (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap());
      }
    }
    if (g_ws.count() == 0) continue;

    int q[18];
    for (int l = 0; l < 6; l++) {
      q[l * 3 + 0] = CoxaAngle1[l];
      q[l * 3 + 1] = FemurAngle1[l];
      q[l * 3 + 2] = TibiaAngle1[l];
    }
    bool moved = !haveQ;
    for (int i = 0; i < 18 && !moved; i++)
      if (q[i] != lastQ[i]) moved = true;

    static uint32_t lastFull = 0;
    bool full = (now - lastFull >= WEB_STATUS_MS);           // every 500 ms also send the panel
    if (full) lastFull = now;

    if (!moved && !full && (now - lastSent) < WEB_IDLE_MS) continue;

    size_t n = snprintf(buf, sizeof(buf), "{\"q\":[");
    if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
    for (int l = 0; l < 6; l++) {
      n += snprintf(buf + n, sizeof(buf) - n, "%s%d,%d,%d", l ? "," : "",
                    q[l * 3], q[l * 3 + 1], q[l * 3 + 2]);
      if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
    }
    n += snprintf(buf + n, sizeof(buf) - n, "]");
    if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;

    if (full) {
      n += snprintf(buf + n, sizeof(buf) - n,
        ",\"on\":%d,\"mode\":%d,\"gait\":%d,\"speed\":%u,\"bodyY\":%d,\"bal\":%d,"
        "\"leg\":%d,\"dh\":%d,\"dt\":%d,\"wm\":%d,\"wv\":%d,"
        "\"cal\":%d,\"cp\":%d,\"cl\":%d,\"aw\":%d,\"err\":%d",
        (int)g_InControlState.fRobotOn, (int)ControlMode, (int)g_InControlState.GaitType,
        (unsigned)g_InControlState.SpeedControl, (int)g_BodyYOffset,
        (int)g_InControlState.BalanceMode, (int)g_InControlState.SelectedLeg,
        (int)DoubleHeightOn, (int)DoubleTravelOn, (int)WalkMethod, WaveState(),
        (int)CalIsOn(), CalActivePin(), CalActiveLeg(), (int)g_autoWalk, (int)GaitErrGet());
      if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
      n += snprintf(buf + n, sizeof(buf) - n, ",\"tr\":[");
      if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
      for (int i = 0; i < 32 && n < sizeof(buf) - 8; i++) {
        n += snprintf(buf + n, sizeof(buf) - n, "%s%d", i ? "," : "", CalTrimGet(i));
        if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
      }
      n += snprintf(buf + n, sizeof(buf) - n, "]");
      if (n > sizeof(buf) - 1) n = sizeof(buf) - 1;
    }
    n += snprintf(buf + n, sizeof(buf) - n, "}");

    // one send per tick, and only when every client has room for it
    if (WebRoomForOneMore()) {
      g_ws.textAll(buf);
      lastSent = now;
      memcpy(lastQ, q, sizeof(q));
      haveQ = true;
    }
  }
}

//==============================================================================
// Init: called once by setup()
//==============================================================================
void InputController::Init(void)
{
  ps2x.reset();

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);                // no Wi-Fi power save: avoids latency spikes
  WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
  WiFi.setSleep(false);
  // 8.5 dBm (34 * 0.25 dBm) instead of the 19.5 dBm default: about a third of the
  // TX current, still far more range than one room. Must come after the AP starts.
  esp_wifi_set_max_tx_power(34);
  WebLog("Reset reason code: %d (1=power-on, 3=software, 4=panic, 5-7=watchdog, 9=brownout)\n",
                   (int)esp_reset_reason());
  DBGSerial.print(F("Wi-Fi AP \""));
  DBGSerial.print(WIFI_AP_SSID);
  DBGSerial.print(F("\"  open http://"));
  DBGSerial.println(WiFi.softAPIP());

  g_ws.onEvent(OnWsEvent);
  g_server.addHandler(&g_ws);
  g_server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", index_html);
  });
  // plain-text diagnostics, readable from the phone: http://192.168.4.1/log
  g_server.on("/log", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", WebLogText());
  });
  g_server.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("/");
  });
  g_server.begin();
  // The page is 35 KB and the simple send() path copies it into a String on every
  // load, so the largest free block matters more than total free heap. Logged at
  // boot so a failed page load can be told apart from a dropped socket.
  WebLog("Heap after server start: free %u, min %u, largest block %u\n",
                   (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
                   (unsigned)ESP.getMaxAllocHeap());

  // 5120 bytes: the task builds a 640-byte frame on its stack and snprintf needs
  // a few hundred more. The old 4096 was already close before the pose was added.
  xTaskCreatePinnedToCore(WebStatusTask, "webstat", 5120, NULL, 1, NULL, 0);

  // SMOOTH-TRIPOD FIX: stand tall by default (was 0). At BodyPos.y=0 the
  // feet sit only 25 mm below the body, the legs are almost flat, the tibia
  // tip meets the floor at a shallow angle and there is almost no downward
  // force, so the feet skid. At 40 the legs are much more vertical, the
  // feet grip, and the lift is genuinely vertical.
  g_BodyYOffset = 40;
  g_BodyYShift = 0;
  g_fLinkLostReported = false;

  ControlMode = WALKMODE;
  DoubleHeightOn = false;
  // SMOOTH-TRIPOD FIX: full travel by default (was halved). Without this a
  // full stick gives only ~63 mm stride, ~8 mm per stance step - less than
  // servo backlash / foot slip, so the robot shuffles in place. Full
  // travel gives ~127 mm stride, ~18 mm per stance step.
  DoubleTravelOn = true;
  WalkMethod = false;

#if LOW_CURRENT_PROFILE
  g_InControlState.SpeedControl = LC_SPEED_CONTROL;
#else
  // SMOOTH-TRIPOD FIX: slower step (was 100 ms). Step time is
  // NomGaitSpeed(90) + InputTimeDelay*2 + SpeedControl, so ~240 ms at full
  // stick instead of ~172 ms - servos actually reach full lift before the
  // next step starts. Speed up with PAD_RIGHT if it feels too slow.
  g_InControlState.SpeedControl = 150;
#endif
}

void InputController::AllowControllerInterrupts(boolean fAllow)
{
  // We don't need to do anything...
}

//==============================================================================
// Main input function: same logic as the PS2 version
//==============================================================================
void InputController::ControlInput(void)
{
  boolean fAdjustLegPositions = false;
  ps2x.read_gamepad();

  // Failsafe: browser gone for too long -> robot off
  if (ps2x.ageMs > WEB_TIMEOUT_OFF) {
    if (g_InControlState.fRobotOn) {
      if (!g_fLinkLostReported) {
        DBGSerial.println(F("Link lost, robot off"));
        g_fLinkLostReported = true;
      }
      WebTurnRobotOff();
    }
  }
  else {
    g_fLinkLostReported = false;
  }

  if (ps2x.ButtonPressed(PSB_START) && !CalIsOn()) {
    if (g_InControlState.fRobotOn) {
      DBGSerial.println(F("Robot Off"));
      WebTurnRobotOff();
    }
    else {
      g_InControlState.fRobotOn = 1;
      DBGSerial.println(F("Robot On"));
      fAdjustLegPositions = true;
      // Power ON always starts in Walk mode, Tripod 8, no right-stick-walk,
      // no balance. A mode button tapped earlier (Translate / Rotate /
      // Single leg) used to stay on silently, and then the left stick
      // no longer walked at all - it just shifted/tilted the body, which
      // looks like shuffling in place.
      ControlMode = WALKMODE;
      WalkMethod = false;
      g_InControlState.BalanceMode = false;
#ifdef OPT_SINGLELEG
      g_InControlState.SelectedLeg = 255;
#endif
      if (g_InControlState.GaitType != 4) {
        g_InControlState.GaitType = 4;
        GaitSelect();
      }
      GaitErrClear();
      g_autoWalk = false;
    }
  }

  if (g_InControlState.fRobotOn) {
    if (ps2x.ButtonPressed(PSB_L1)) {
      MSound( 1, 50, 2000);
      if (ControlMode != TRANSLATEMODE )
        ControlMode = TRANSLATEMODE;
      else {
#ifdef OPT_SINGLELEG
        if (g_InControlState.SelectedLeg==255)
          ControlMode = WALKMODE;
        else
#endif
          ControlMode = SINGLELEGMODE;
      }
    }
    if (ps2x.ButtonPressed(PSB_L2)) {
      MSound( 1, 50, 2000);
      if (ControlMode != ROTATEMODE)
        ControlMode = ROTATEMODE;
      else {
#ifdef OPT_SINGLELEG
        if (g_InControlState.SelectedLeg == 255)
          ControlMode = WALKMODE;
        else
#endif
          ControlMode = SINGLELEGMODE;
      }
    }

#ifdef OPT_SINGLELEG
    if (ps2x.ButtonPressed(PSB_CIRCLE)) {
      if (abs(g_InControlState.TravelLength.x)<cTravelDeadZone && abs(g_InControlState.TravelLength.z)<cTravelDeadZone
        && abs(g_InControlState.TravelLength.y*2)<cTravelDeadZone )   {
        if (ControlMode != SINGLELEGMODE) {
          ControlMode = SINGLELEGMODE;
          if (g_InControlState.SelectedLeg == 255)
            g_InControlState.SelectedLeg=cRF;
        }
        else {
          ControlMode = WALKMODE;
          g_InControlState.SelectedLeg=255;
        }
      }
    }
#endif

    if (ps2x.ButtonPressed(PSB_SQUARE)) {
      g_InControlState.BalanceMode = !g_InControlState.BalanceMode;
      if (g_InControlState.BalanceMode) {
        MSound(1, 250, 1500);
      }
      else {
        MSound( 2, 100, 2000, 50, 4000);
      }
    }
    if (ps2x.ButtonPressed(PSB_TRIANGLE)) {
      if (g_BodyYOffset>0)
        g_BodyYOffset = 0;
      else
        g_BodyYOffset = 40;
      fAdjustLegPositions = true;
    }

    if (ps2x.ButtonPressed(PSB_PAD_UP)) {
      g_BodyYOffset += 10;
      fAdjustLegPositions = true;
      if (g_BodyYOffset > MAX_BODY_Y)
        g_BodyYOffset = MAX_BODY_Y;
    }

    if (ps2x.ButtonPressed(PSB_PAD_DOWN) && g_BodyYOffset) {
      if (g_BodyYOffset > 10)
        g_BodyYOffset -= 10;
      else
        g_BodyYOffset = 0;

      fAdjustLegPositions = true;
    }

    if (ps2x.ButtonPressed(PSB_PAD_RIGHT)) {
      if (g_InControlState.SpeedControl>0) {
        g_InControlState.SpeedControl = g_InControlState.SpeedControl - 50;
        MSound( 1, 50, 2000);
      }
    }

    if (ps2x.ButtonPressed(PSB_PAD_LEFT)) {
      if (g_InControlState.SpeedControl<2000 ) {
        g_InControlState.SpeedControl = g_InControlState.SpeedControl + 50;
        MSound( 1, 50, 2000);
      }
    }

    byte lx = ps2x.Analog(PSS_LX);
    byte ly = ps2x.Analog(PSS_LY);

//==============================================================================

    if (ControlMode == WALKMODE) {
      if (ps2x.ButtonPressed(PSB_SELECT)
      && abs(g_InControlState.TravelLength.x)<cTravelDeadZone
      && abs(g_InControlState.TravelLength.z)<cTravelDeadZone
        && abs(g_InControlState.TravelLength.y*2)<cTravelDeadZone  ) {
        g_InControlState.GaitType = g_InControlState.GaitType+1;
        if (g_InControlState.GaitType<NUM_GAITS) {
          MSound( 1, 50, 2000);
        }
        else {
          MSound(2, 50, 2000, 50, 2250);
          g_InControlState.GaitType = 0;
        }
        GaitSelect();
      }

      if (ps2x.ButtonPressed(PSB_R1)) {
        MSound( 1, 50, 2000);
        DoubleHeightOn = !DoubleHeightOn;
        if (DoubleHeightOn)
          g_InControlState.LegLiftHeight = 80;
        else
#if LOW_CURRENT_PROFILE
          g_InControlState.LegLiftHeight = LC_LEG_LIFT;
#else
          g_InControlState.LegLiftHeight = (g_InControlState.GaitType == 4) ? 50 : 60;
#endif
      }

      if (ps2x.ButtonPressed(PSB_R2)) {
        MSound(1, 50, 2000);
        DoubleTravelOn = !DoubleTravelOn;
      }

      if (ps2x.ButtonPressed(PSB_R3)) {
        MSound(1, 50, 2000);
        WalkMethod = !WalkMethod;
      }

      if (WalkMethod)
        g_InControlState.TravelLength.z = (ps2x.Analog(PSS_RY)-128);

      else {
        g_InControlState.TravelLength.x = -(lx - 128);
        g_InControlState.TravelLength.z = (ly - 128);
      }

      if (!DoubleTravelOn) {
        g_InControlState.TravelLength.x = g_InControlState.TravelLength.x/2;
        g_InControlState.TravelLength.z = g_InControlState.TravelLength.z/2;
      }

      g_InControlState.TravelLength.y = -(ps2x.Analog(PSS_RX) - 128)/4;
    }

//==============================================================================

    g_BodyYShift = 0;
    if (ControlMode == TRANSLATEMODE) {
      g_InControlState.BodyPos.x = (lx - 128)/2;
      g_InControlState.BodyPos.z = -(ly - 128)/3;
      g_InControlState.BodyRot1.y = (ps2x.Analog(PSS_RX) - 128)*2;
      g_BodyYShift = (-(ps2x.Analog(PSS_RY) - 128)/2);
    }

//==============================================================================

    if (ControlMode == ROTATEMODE) {
      g_InControlState.BodyRot1.x = (ly - 128);
      g_InControlState.BodyRot1.y = (ps2x.Analog(PSS_RX) - 128)*2;
      g_InControlState.BodyRot1.z = (lx - 128);
      g_BodyYShift = (-(ps2x.Analog(PSS_RY) - 128)/2);
    }

//==============================================================================

#ifdef OPT_SINGLELEG
    if (ControlMode == SINGLELEGMODE) {
      if (ps2x.ButtonPressed(PSB_SELECT)) {
        MSound(1, 50, 2000);
        if (g_InControlState.SelectedLeg<(CNT_LEGS-1))
          g_InControlState.SelectedLeg = g_InControlState.SelectedLeg+1;
        else
          g_InControlState.SelectedLeg=0;
      }

      g_InControlState.SLLeg.x = (ps2x.Analog(PSS_LX) - 128)/2;
      g_InControlState.SLLeg.y = (ps2x.Analog(PSS_RY) - 128)/10;
      g_InControlState.SLLeg.z = (ps2x.Analog(PSS_LY) - 128)/2;

      if (ps2x.ButtonPressed(PSB_R2)) {
        MSound(1, 50, 2000);
        g_InControlState.fSLHold = !g_InControlState.fSLHold;
      }
    }
#endif

    // Auto walk test: override everything the sticks / mode buttons could
    // have set, for 10 s, then stop. Forward only, full stick, no turn,
    // no strafe, no body shift/tilt, Tripod 8, lift 60, height 40.
    if (g_autoWalk) {
      if ((long)(millis() - g_autoWalkUntil) >= 0) {
        g_autoWalk = false;
        g_InControlState.TravelLength.x = 0;
        g_InControlState.TravelLength.z = 0;
        g_InControlState.TravelLength.y = 0;
      } else {
        ControlMode = WALKMODE;
        WalkMethod = false;
        g_InControlState.BalanceMode = false;
        DoubleTravelOn = true;
        g_BodyYOffset = 40;
        g_BodyYShift = 0;
        if (g_InControlState.GaitType != 4) {
          g_InControlState.GaitType = 4;
          GaitSelect();
        }
        g_InControlState.LegLiftHeight = 50;
        g_InControlState.SpeedControl = 150;
        g_InControlState.BodyPos.x = 0;
        g_InControlState.BodyPos.z = 0;
        g_InControlState.BodyRot1.x = 0;
        g_InControlState.BodyRot1.y = 0;
        g_InControlState.BodyRot1.z = 0;
        g_InControlState.TravelLength.x = 0;
        g_InControlState.TravelLength.z = -127;   // full forward
        g_InControlState.TravelLength.y = 0;
      }
    }

    g_InControlState.InputTimeDelay = 128 - imax(imax(abs(lx - 128), abs(ly - 128)), abs((int)ps2x.Analog(PSS_RX) - 128));
    if (g_autoWalk) g_InControlState.InputTimeDelay = 0;  // full speed, no stick delay
  }

  g_InControlState.BodyPos.y = imin(imax(g_BodyYOffset + g_BodyYShift, 0), MAX_BODY_Y);

  if (fAdjustLegPositions)
    AdjustLegPositionsToBodyHeight();
}

//==============================================================================
// WebTurnRobotOff - zero everything and switch the robot off
//==============================================================================
void WebTurnRobotOff(void)
{
  g_InControlState.BodyPos.x = 0;
  g_InControlState.BodyPos.y = 0;
  g_InControlState.BodyPos.z = 0;
  g_InControlState.BodyRot1.x = 0;
  g_InControlState.BodyRot1.y = 0;
  g_InControlState.BodyRot1.z = 0;
  g_InControlState.TravelLength.x = 0;
  g_InControlState.TravelLength.z = 0;
  g_InControlState.TravelLength.y = 0;
  g_BodyYOffset = 40;  // keep the tall stand after power-off, see Init()
  g_BodyYShift = 0;
#ifdef OPT_SINGLELEG
  g_InControlState.SelectedLeg = 255;
#endif
  ControlMode = WALKMODE;
  WalkMethod = false;
  g_InControlState.BalanceMode = false;
  g_autoWalk = false;
  g_InControlState.fRobotOn = 0;
  AdjustLegPositionsToBodyHeight();
}
