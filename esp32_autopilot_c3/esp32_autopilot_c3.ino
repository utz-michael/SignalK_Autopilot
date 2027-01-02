// ============================================================================
//  ESP32-C3 Kurs-Autopilot  (Schrittmotor + Reibrad am Lenkrad)
//
//  Bedienung ausschliesslich ueber die Webseite auf dem ESP (Port 80).
//  Signal K wird nur als Datenquelle gelesen (Kurs, ROT, Ruderwinkel, SOG).
//
//  Regler: Kurs-PD -> Soll-Ruderwinkel -> Ruder-P -> Schrittmotor-Drehzahl
//  Winkel intern in GRAD. Kurs steigt = Drehung nach Steuerbord,
//  Ruderwinkel + = Steuerbord.
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <FastAccelStepper.h>

// ---------------------------- Hardware / Defaults ---------------------------
// Treiber: ARCELI TB6600 (optogekoppelte Eingaenge). Verdrahtung "gemeinsame Kathode":
//   PUL+ -> STEP_PIN, DIR+ -> DIR_PIN, ENA+ -> ENABLE_PIN, PUL-/DIR-/ENA- -> GND
//   GPIO high = Optokoppler an. Beim TB6600 DEAKTIVIERT ein aktives ENA-Signal den Treiber,
//   also GPIO high = Treiber aus, GPIO low = Treiber an (entspricht "active low").
// ACHTUNG: GPIO2 ist beim ESP32-C3 ein Strapping-Pin (darf beim Booten nicht nach GND gezogen
//   werden). Mit dem Optokoppler-Eingang daran besser einen anderen Pin fuer STEP waehlen.
#define STEP_PIN   2
#define DIR_PIN    1
#define ENABLE_PIN 3
#define DEFAULT_SSID ""
#define DEFAULT_PASS ""
#define CONTROL_PERIOD_MS 50  // 20 Hz

// ------------------------------- Konfiguration ------------------------------
// OMC Cobra trial profile. Positive distances from neutral, in degrees.
constexpr float MAX_END_DEG = 30.0f;
constexpr float MIN_RESERVE_DEG = 3.0f;
constexpr float MAX_AUTO_DEG = 10.0f;
struct Config {
  String ssid = DEFAULT_SSID, pass = DEFAULT_PASS, host = "esp-autopilot";
  String skHost = "10.10.1.42"; int skPort = 3000; String skToken = "";
  float kp = 1.0f;        // Grad Ruder pro Grad Kursfehler
  float kd = 1.0f;        // Grad Ruder pro (Grad/s) Drehrate
  float hdgDb = 1.0f;     // Totband Kursfehler [Grad]
  float hdgTau = 0.5f;    // Tiefpass Kursfehler [s]
  float rudLim = MAX_AUTO_DEG;   // max. Soll-Ruderwinkel [Grad]
  float rudDb = 1.0f;     // Totband Ruder [Grad]
  float kv = 100.0f;      // Motor-Hz pro Grad Ruderfehler
  float minHz = 80.0f, maxHz = 4000.0f, accel = 6000.0f, jogHz = 800.0f;
  // Positive angular distances from neutral. Unknown measurements inhibit all motion.
  float stepsDeg = 62, rudRate = 5, portEnd = MAX_END_DEG, stbdEnd = MAX_END_DEG;
  bool omcChecked = false;  // Nominal values alone never authorize motion.
  float lashDeg = -1;
  int delayMs = -1;
  float maxKmh = 12.0f;   // darueber: Standby
  int   staleMs = 1000;   // Sensordaten aelter -> Standby
  float maxErr = 60.0f;   // Kursabweichung [Grad] ...
  float maxErrT = 10.0f;  // ... laenger als [s] -> Standby
  bool  invMot = false, invRud = false, invRot = false;
} cfg;

// Typen muessen VOR der ersten Funktion stehen (Arduino-IDE erzeugt Prototypen dort)
struct Sig { float v = NAN; uint32_t t = 0; uint32_t samples = 0; };

struct Field { const char* key; const char* label; char type; void* ptr; bool secret; };
void setField(Field& f, const String& v) {
  switch (f.type) {
    case 's': *(String*)f.ptr = v; break;
    case 'f': *(float*)f.ptr = v.toFloat(); break;
    case 'i': *(int*)f.ptr = v.toInt(); break;
    case 'b': *(bool*)f.ptr = (v == "1" || v == "true" || v == "on"); break;
  }
}
String getField(const Field& f) {
  switch (f.type) {
    case 's': return *(String*)f.ptr;
    case 'f': return String(*(float*)f.ptr, 3);
    case 'i': return String(*(int*)f.ptr);
    default:  return *(bool*)f.ptr ? "1" : "0";
  }
}

Field fields[] = {
  {"ssid",   "WLAN SSID (Neustart)",              's', &cfg.ssid,    false},
  {"pass",   "WLAN Passwort (Neustart)",          's', &cfg.pass,    true},
  {"host",   "Hostname (Neustart)",               's', &cfg.host,    false},
  {"skhost", "Signal-K Host (Neustart)",          's', &cfg.skHost,  false},
  {"skport", "Signal-K Port (Neustart)",          'i', &cfg.skPort,  false},
  {"sktoken","Signal-K Token (Neustart)",         's', &cfg.skToken, true},
  {"kp",     "Kp [Grad Ruder / Grad Fehler]",     'f', &cfg.kp,      false},
  {"kd",     "Kd [Grad Ruder / (Grad/s)]",        'f', &cfg.kd,      false},
  {"hdgdb",  "Totband Kurs [Grad]",               'f', &cfg.hdgDb,   false},
  {"hdgtau", "Tiefpass Kursfehler [s]",           'f', &cfg.hdgTau,  false},
  {"rudlim", "Max. Soll-Ruder [bis 10°]",            'f', &cfg.rudLim,  false},
  {"ruddb",  "Totband Ruder [Grad]",              'f', &cfg.rudDb,   false},
  {"kv",     "Motor-Hz pro Grad Ruderfehler",     'f', &cfg.kv,      false},
  {"minhz",  "Motor min. Hz",                     'f', &cfg.minHz,   false},
  {"maxhz",  "Motor max. Hz",                     'f', &cfg.maxHz,   false},
  {"accel",  "Motor Beschleunigung [Hz/s]",       'f', &cfg.accel,   false},
  {"joghz",  "Jog-Geschwindigkeit [Hz]",          'f', &cfg.jogHz,   false},
  {"stepsdeg","STEP-Impulse pro Grad Ruder",       'f', &cfg.stepsDeg,false},
  {"rudrate", "Max. Rudergeschwindigkeit [°/s]",  'f', &cfg.rudRate, false},
  {"portend", "Anschlag Backbord [° ab Mitte]",   'f', &cfg.portEnd, false},
  {"stbdend", "Anschlag Steuerbord [° ab Mitte]", 'f', &cfg.stbdEnd, false},
  {"lashdeg", "Umkehrspiel am Ruder [°]",         'f', &cfg.lashDeg, false},
  {"delayms", "Gemessene Verzögerung [ms]",       'i', &cfg.delayMs, false},
  {"omccheck", "Mechanik am Antrieb geprüft",     'b', &cfg.omcChecked, false},
  {"maxkmh", "Obergrenze AUTO [9–12 km/h]",       'f', &cfg.maxKmh,  false},
  {"stale",  "Sensor-Timeout [ms]",               'i', &cfg.staleMs, false},
  {"maxerr", "Max. Kursabweichung [Grad]",        'f', &cfg.maxErr,  false},
  {"maxerrt","... laenger als [s]",               'f', &cfg.maxErrT, false},
  {"invmot", "Motor-Drehrichtung invertieren",    'b', &cfg.invMot,  false},
  {"invrud", "Ruderwinkel-Vorzeichen invertieren",'b', &cfg.invRud,  false},
  {"invrot", "ROT-Vorzeichen invertieren",        'b', &cfg.invRot,  false},
};
const size_t NFIELDS = sizeof(fields) / sizeof(fields[0]);

void loadConfig() {
  Preferences p; p.begin("ap", false);
  for (size_t i = 0; i < NFIELDS; i++) {
    Field& f = fields[i];
    if (!p.isKey(f.key)) continue;
    switch (f.type) {
      case 's': *(String*)f.ptr = p.getString(f.key); break;
      case 'f': *(float*)f.ptr = p.getFloat(f.key); break;
      case 'i': *(int*)f.ptr = p.getInt(f.key); break;
      case 'b': *(bool*)f.ptr = p.getBool(f.key); break;
    }
  }
  // Preserve tighter settings. A new or interrupted profile needs verification.
  if (!p.getBool("profileOK", false) || !p.isKey("stepsdeg") || !p.isKey("portend") ||
      !p.isKey("stbdend") || !p.isKey("omccheck")) cfg.omcChecked = false;
  for (float* end : {&cfg.portEnd, &cfg.stbdEnd}) {
    if (*end > MAX_END_DEG) { *end = MAX_END_DEG; cfg.omcChecked = false; }
  }
  if (cfg.rudLim > MAX_AUTO_DEG) cfg.rudLim = MAX_AUTO_DEG;
  p.end();
}
bool saveConfig() {
  Preferences p;
  if (!p.begin("ap", false)) return false;
  bool ok = p.putBool("profileOK", false) != 0;
  for (size_t i = 0; ok && i < NFIELDS; i++) {
    Field& f = fields[i];
    switch (f.type) {
      case 's': {
        const String& value = *(String*)f.ptr;
        ok = p.putString(f.key, value) == value.length();
        break;
      }
      case 'f': ok = p.putFloat(f.key, *(float*)f.ptr) != 0; break;
      case 'i': ok = p.putInt(f.key, *(int*)f.ptr) != 0; break;
      case 'b': ok = p.putBool(f.key, *(bool*)f.ptr) != 0; break;
    }
  }
  if (ok) ok = p.putBool("profileOK", true) != 0;
  p.end();
  return ok;
}

// --------------------------------- Signale ----------------------------------
Sig sHdg, sRot, sRud, sSog;   // Grad, Grad/s, Grad, km/h
bool fresh(const Sig& s, uint32_t ms) { return isfinite(s.v) && s.t != 0 && (millis() - s.t) <= ms; }

float wrap360(float a) { a = fmodf(a, 360.0f); if (a < 0) a += 360.0f; return a; }
float wrap180(float a) { return wrap360(a + 180.0f) - 180.0f; }
float applyDb(float e, float db) { if (e > db) return e - db; if (e < -db) return e + db; return 0; }

// ---------------------------------- Zustand ---------------------------------
enum ApState { AP_STANDBY, AP_AUTO };
ApState apState = AP_STANDBY;
char  alarmText[56] = "";
float targetDeg = 0, rudCmd = 0, rotUsed = 0, errFilt = 0;
int stallDir = 0;
uint32_t errBadSince = 0, stallRefT = 0; float stallRefRud = 0;
int jogDir = 0; uint32_t jogUntil = 0;
uint32_t restartAt = 0;
bool skConnected = false;

// All motor commands share this ceiling, including manual jog.
float limitHz() {
  return floorf(min(cfg.maxHz, cfg.stepsDeg * cfg.rudRate));
}
float effectiveRate() {
  return cfg.stepsDeg > 0 ? limitHz() / cfg.stepsDeg : 0;
}
bool measured() {
  return cfg.omcChecked && cfg.stepsDeg > 0 && cfg.portEnd > 0 && cfg.stbdEnd > 0 &&
         cfg.lashDeg >= 0 && cfg.delayMs >= 0;
}
// Estimate travel during feedback loss, loop delay and linear deceleration.
// Leave one extra degree. This cannot replace physical travel limits.
float travelReserve() {
  if (!measured() || cfg.accel < 1) return 0;
  float seconds = (float(cfg.delayMs) + cfg.staleMs + 250) * .001f;
  float dynamicDeg = 1.0f + effectiveRate() * (seconds + limitHz() / (2 * floorf(cfg.accel)));
  return max(MIN_RESERVE_DEG, dynamicDeg);
}
float safePort() { return measured() ? max(0.0f, cfg.portEnd - travelReserve()) : 0; }
float safeStbd() { return measured() ? max(0.0f, cfg.stbdEnd - travelReserve()) : 0; }
float cmdPort() { return min(cfg.rudLim, safePort()); }
float cmdStbd() { return min(cfg.rudLim, safeStbd()); }
bool beyondEnd() { return sRud.v < -cfg.portEnd || sRud.v > cfg.stbdEnd; }
bool canMove(int dir) {
  if (!measured() || !isfinite(sRud.v) || beyondEnd()) return false;
  float jogBound = cfg.rudLim + 5.0f;
  return dir > 0 ? sRud.v < min(jogBound, safeStbd()) :
         dir < 0 && sRud.v > -min(jogBound, safePort());
}

// -------------------------------- Schrittmotor ------------------------------
FastAccelStepperEngine engine;
FastAccelStepper* stepper = nullptr;

// dir: +1 = Ruder nach Steuerbord, -1 = nach Backbord; hz = Betrag
void drive(float hz, int dir) {
  if (!stepper) return;
  if (hz < 1.0f || !canMove(dir)) { if (stepper->isRunning()) stepper->stopMove(); return; }
  if (cfg.invMot) dir = -dir;
  stepper->setSpeedInHz((uint32_t)min(hz, limitHz()));
  stepper->setAcceleration((int32_t)cfg.accel);
  if (dir > 0) stepper->runForward(); else stepper->runBackward();
}

// -------------------------------- Zustandswechsel ---------------------------
void goStandby(const char* alarm) {
  apState = AP_STANDBY;
  jogDir = 0; rudCmd = 0; stallRefT = 0;
  drive(0, 0);
  strlcpy(alarmText, alarm, sizeof(alarmText));
}

const char* autoBlock() {
  if (!stepper || restartAt || jogDir) return "Antrieb nicht bereit";
  if (!measured()) return "Mechanik messen und in Einstellungen bestaetigen";
  if (!skConnected) return "Signal K getrennt";
  if (!fresh(sHdg, cfg.staleMs)) return "Magnetkurs fehlt oder zu alt";
  if (!fresh(sRud, cfg.staleMs)) return "Ruderwinkel fehlt oder zu alt";
  if (beyondEnd() || sRud.v <= -safePort() || sRud.v >= safeStbd())
    return "Ruder an Sicherheitsgrenze";
  if (!fresh(sSog, 3000)) return "SOG fehlt";
  if (sSog.v < 9.0f || sSog.v > cfg.maxKmh || sSog.v > 12.0f)
    return "SOG ausserhalb AUTO-Bereich";
  return nullptr;
}

void doEngage() {
  if (apState == AP_AUTO) return;
  if (const char* reason = autoBlock()) { goStandby(reason); return; }
  jogDir = 0;
  targetDeg = sHdg.v;                       // aktuellen Kurs halten
  errFilt = 0; errBadSince = 0; stallRefT = 0;
  alarmText[0] = 0;
  apState = AP_AUTO;
}

// Track motion in rudder coordinates, before motor polarity inversion.
void guardedDrive(uint32_t now, float hz, int dir) {
  if (!canMove(dir)) { goStandby("Rudergrenze"); return; }
  if (!stallRefT || stallDir != dir) {
    stallRefT = now; stallRefRud = sRud.v; stallDir = dir;
  }
  float progress = (sRud.v - stallRefRud) * dir;
  if (progress <= -0.5f) { goStandby("Falsche Ruderrichtung"); return; }
  if (progress >= 0.5f) { stallRefT = now; stallRefRud = sRud.v; }
  else if (now - stallRefT > 3000) { goStandby("Ruder reagiert nicht"); return; }
  drive(hz, dir);
}

// ----------------------------------- Regler ---------------------------------
void controlStep(uint32_t now, float dt) {
  // ROT: Sensorwert, sonst aus Kursaenderung abgeleitet
  static uint32_t lastHdgT = 0; static float lastHdg = 0, rotEst = 0;
  if (sHdg.t != lastHdgT) {
    float dtH = (sHdg.t - lastHdgT) / 1000.0f;
    if (lastHdgT && dtH >= 0.02f && dtH < 1.0f) rotEst += 0.3f * (wrap180(sHdg.v - lastHdg) / dtH - rotEst);
    else if (!lastHdgT || dtH >= 1.0f) rotEst = 0;
    lastHdg = sHdg.v; lastHdgT = sHdg.t;
  }
  rotUsed = fresh(sRot, 500) ? sRot.v : rotEst;

  if (apState == AP_STANDBY) {
    rudCmd = 0;
    if (jogDir != 0 && (int32_t)(jogUntil - now) > 0) {
      if (!skConnected || !fresh(sRud, cfg.staleMs)) goStandby("Rudertest gesperrt");
      else guardedDrive(now, cfg.jogHz, jogDir);
    } else { jogDir = 0; stallRefT = 0; drive(0, 0); }
    return;
  }

  // ---- AUTO: Sicherheitspruefungen ----
  if (const char* reason = autoBlock()) { goStandby(reason); return; }

  // ---- aeussere Schleife: Kurs -> Soll-Ruder ----
  float e = wrap180(targetDeg - sHdg.v);
  errFilt += (dt / (cfg.hdgTau + dt)) * (e - errFilt);
  float eDb = applyDb(errFilt, cfg.hdgDb);
  rudCmd = constrain(cfg.kp * eDb - cfg.kd * rotUsed, -cmdPort(), cmdStbd());

  if (fabsf(e) > cfg.maxErr) {
    if (!errBadSince) errBadSince = now;
    if (now - errBadSince > (uint32_t)(cfg.maxErrT * 1000)) { goStandby("Kursabweichung zu gross"); return; }
  } else errBadSince = 0;

  // ---- innere Schleife: Soll-Ruder -> Motor-Drehzahl ----
  float rudErr = rudCmd - sRud.v;
  if (fabsf(rudErr) <= cfg.rudDb) {
    drive(0, 0); stallRefT = 0;
  } else {
    guardedDrive(now, max(cfg.minHz, cfg.kv * fabsf(rudErr)), rudErr > 0 ? 1 : -1);
  }
}

// ---------------------------------- Status ----------------------------------
uint32_t skJsonErrors = 0;
bool skSubscriptionSent = false;
String statusJson() {
  JsonDocument d;
  d["state"] = apState == AP_AUTO ? "auto" : "standby";
  const char* reason = autoBlock();
  d["block"] = reason ? reason : "";
  d["ms"] = millis();
  d["rotSensor"] = fresh(sRot, 500);
  d["kp"] = cfg.kp; d["kd"] = cfg.kd;
  d["db"] = cfg.hdgDb; d["tau"] = cfg.hdgTau;
  d["target"] = targetDeg;
  d["heading"] = fresh(sHdg, cfg.staleMs) ? sHdg.v : NAN;
  d["rudder"] = fresh(sRud, cfg.staleMs) ? sRud.v : NAN;
  d["rudderCmd"] = rudCmd;
  d["lim"] = cfg.rudLim;
  d["calibrated"] = stepper && measured();
  d["stepsDeg"] = cfg.stepsDeg; d["rudRate"] = cfg.rudRate;
  d["portEnd"] = cfg.portEnd; d["stbdEnd"] = cfg.stbdEnd;
  d["lashDeg"] = cfg.lashDeg; d["delayMs"] = cfg.delayMs;
  d["limitHz"] = limitHz(); d["rate"] = effectiveRate();
  d["portLim"] = cmdPort(); d["stbdLim"] = cmdStbd();
  d["reserve"] = travelReserve();
  d["safePort"] = safePort(); d["safeStbd"] = safeStbd();
  d["rot"] = fresh(sRot, 500) ? sRot.v : rotUsed;
  d["sog"] = fresh(sSog, 3000) ? sSog.v : NAN;
  d["sk"] = skConnected;
  d["subSent"] = skConnected && skSubscriptionSent;
  d["jsonErrors"] = skJsonErrors;
  const uint32_t now = millis();
  auto report = [&](const char* key, const Sig& sig) {
    d[key]["count"] = sig.samples;
    if (sig.t) d[key]["ageMs"] = now - sig.t;
    else d[key]["ageMs"] = nullptr;
  };
  report("hdgRx", sHdg); report("sogRx", sSog);
  report("rudRx", sRud); report("rotRx", sRot);
  d["alarm"] = alarmText;
  String s; serializeJson(d, s); return s;
}

// -------------------------------- Signal K Client ---------------------------
WebSocketsClient skWs;

void handleSkDelta(uint8_t* payload, size_t len) {
  static JsonDocument filter;
  static bool init = false;
  if (!init) {
    filter["updates"][0]["values"][0]["path"] = true;
    filter["updates"][0]["values"][0]["value"] = true;
    init = true;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload, len, DeserializationOption::Filter(filter))) { ++skJsonErrors; return; }
  uint32_t now = millis();
  for (JsonObject u : doc["updates"].as<JsonArray>()) {
    JsonArray values = u["values"].as<JsonArray>();
    for (JsonObject v : values) {
      const char* path = v["path"];
      if (!path || !v["value"].is<float>()) continue;
      float val = v["value"].as<float>();
      if (!isfinite(val) || fabsf(val) > 10000) continue;
      if (!strcmp(path, "navigation.headingMagnetic"))      { sHdg.v = wrap360(val * RAD_TO_DEG); sHdg.t = now; ++sHdg.samples; }
      else if (!strcmp(path, "navigation.rateOfTurn"))      { sRot.v = val * RAD_TO_DEG * (cfg.invRot ? -1 : 1); sRot.t = now; ++sRot.samples; }
      else if (!strcmp(path, "steering.rudderAngle"))       { sRud.v = val * RAD_TO_DEG * (cfg.invRud ? -1 : 1); sRud.t = now; ++sRud.samples; }
      else if (!strcmp(path, "navigation.speedOverGround")) { sSog.v = val * 3.6f; sSog.t = now; ++sSog.samples; }
    }
  }
}

void skEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      skConnected = true;
      sHdg.t = sRud.t = sRot.t = sSog.t = 0;
      sHdg.samples = sRud.samples = sRot.samples = sSog.samples = skJsonErrors = 0;
      // Stream actual updates only. Never refresh sensor timestamps by polling cached values.
      skSubscriptionSent = skWs.sendTXT(
        "{\"context\":\"vessels.self\",\"subscribe\":["
        "{\"path\":\"navigation.headingMagnetic\",\"policy\":\"instant\"},"
        "{\"path\":\"navigation.rateOfTurn\",\"policy\":\"instant\"},"
        "{\"path\":\"steering.rudderAngle\",\"policy\":\"instant\"},"
        "{\"path\":\"navigation.speedOverGround\",\"policy\":\"instant\"}]}");
      break;
    case WStype_DISCONNECTED:
      skConnected = false;
      sHdg.t = sRud.t = sSog.t = sRot.t = 0;
      if (apState == AP_AUTO || jogDir) goStandby("Signal K getrennt");
      break;
    case WStype_TEXT: handleSkDelta(payload, length); break;
    default: break;
  }
}

// ------------------------------------ Webseite ------------------------------
WebServer server(80);

#include "Panel.h"

// Best-effort browser check only. No secret or user session is required.
// The Signal K proxy strips Origin but forwards Fetch Metadata if supplied.
bool foreignPost() {
  String origin = server.header("Origin");
  if (server.header("Sec-Fetch-Site") != "cross-site" &&
      (!origin.length() || origin.equalsIgnoreCase(String("http://") + server.hostHeader()))) return false;
  server.send(403, "text/plain", "Fremde Webseite");
  return true;
}

bool validSettings() {
  if (!(cfg.stepsDeg >= 0 && cfg.stepsDeg <= 100000 && cfg.rudRate > 0 && cfg.rudRate <= 40 &&
        cfg.portEnd >= 0 && cfg.portEnd <= MAX_END_DEG && cfg.stbdEnd >= 0 && cfg.stbdEnd <= MAX_END_DEG &&
        (cfg.lashDeg == -1 || (cfg.lashDeg >= 0 && cfg.lashDeg <= MAX_END_DEG)) &&
        cfg.delayMs >= -1 && cfg.delayMs <= 3000)) return false;
  if (cfg.omcChecked && !measured()) return false;
  if (measured() && (limitHz() < cfg.minHz || cmdPort() <= cfg.rudDb || cmdStbd() <= cfg.rudDb ||
                     cfg.lashDeg >= min(cfg.portEnd, cfg.stbdEnd))) return false;
  return cfg.maxKmh >= 9 && cfg.maxKmh <= 12 && cfg.staleMs >= 100 && cfg.staleMs <= 3000 &&
    cfg.kp > 0 && cfg.kp <= 20 && cfg.kd >= 0 && cfg.kd <= 50 &&
    cfg.hdgDb >= 0 && cfg.hdgDb <= 15 && cfg.hdgTau >= 0 && cfg.hdgTau <= 10 &&
    cfg.rudLim > 0 && cfg.rudLim <= MAX_AUTO_DEG && cfg.rudDb >= 0 && cfg.rudDb < cfg.rudLim &&
    cfg.minHz >= 1 && cfg.minHz <= cfg.maxHz && cfg.maxHz <= 50000 &&
    cfg.jogHz >= 1 && cfg.jogHz <= cfg.maxHz && cfg.kv > 0 && cfg.kv <= 10000 &&
    cfg.accel >= 1 && cfg.accel <= 1000000 && cfg.maxErr > 0 && cfg.maxErr <= 180 &&
    cfg.maxErrT > 0 && cfg.maxErrT <= 60 && cfg.skPort > 0 && cfg.skPort <= 65535;
}

const char* settingsError() {
  if (cfg.maxKmh < 9 || cfg.maxKmh > 12) return "Grenzen: AUTO-Obergrenze auf 9 bis 12 km/h setzen";
  if (cfg.omcChecked) {
    if (cfg.lashDeg < 0 && cfg.delayMs < 0) return "Umkehrspiel und Verzögerung messen und eintragen";
    if (cfg.lashDeg < 0) return "Umkehrspiel messen und eintragen";
    if (cfg.delayMs < 0 || cfg.delayMs > 3000) return "Verzögerung in ms prüfen (0 bis 3000)";
    if (!measured() || cfg.portEnd > MAX_END_DEG || cfg.stbdEnd > MAX_END_DEG)
      return "Schritte pro Grad und beide Anschläge prüfen (positiv, bis 30°)";
    if (cfg.lashDeg >= min(cfg.portEnd, cfg.stbdEnd)) return "Umkehrspiel muss kleiner als beide Anschläge sein";
    if (limitHz() < cfg.minHz) return "Motor: Mindestfrequenz über mechanischem Limit";
    if (cmdPort() <= cfg.rudDb || cmdStbd() <= cfg.rudDb) return "Zu wenig Ruderweg nach Abzug der Sicherheitsreserve";
  }
  return "Werte für Regelung, Motor, Grenzen und Netzwerk prüfen";
}

void setupWeb() {
  const char* headers[] = {"Origin", "Sec-Fetch-Site"};
  server.collectHeaders(headers, 2);
  server.on("/", HTTP_GET, []() { server.sendHeader("Cache-Control", "no-store"); server.send_P(200, "text/html; charset=utf-8", INDEX_HTML); });
  server.on("/api/status", HTTP_GET, []() { server.send(200, "application/json", statusJson()); });

  server.on("/api/cmd", HTTP_POST, []() {
    String k = server.arg("c"); float v = server.arg("v").toFloat();
    if (k != "standby" && foreignPost()) return;
    if (k == "engage") {
      doEngage();
      if (apState != AP_AUTO) { server.send(409, "text/plain", alarmText); return; }
    }
    else if (k == "standby") { alarmText[0] = 0; goStandby(""); }
    else if (k == "adj") { if (apState == AP_AUTO && fabsf(v) <= 30.0f) targetDeg = wrap360(targetDeg + v); }
    else if (k == "jog") {
      int dir = v > 0 ? 1 : -1;
      if (!stepper || alarmText[0] || apState != AP_STANDBY || restartAt || fabsf(v) != 1 ||
          !skConnected || !fresh(sRud, cfg.staleMs) || !canMove(dir)) {
        server.send(409, "text/plain", "Rudertest gesperrt"); return;
      }
      jogDir = dir; jogUntil = millis() + 400;
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/config", HTTP_GET, []() {
    JsonDocument d; JsonArray a = d.to<JsonArray>();
    for (size_t i = 0; i < NFIELDS; i++) {
      JsonObject o = a.add<JsonObject>();
      o["key"] = fields[i].key; o["label"] = fields[i].label;
      o["type"] = String(fields[i].type); o["secret"] = fields[i].secret;
      o["value"] = fields[i].secret ? String("") : getField(fields[i]);
    }
    String s; serializeJson(d, s); server.send(200, "application/json", s);
  });
  server.on("/api/config", HTTP_POST, []() {
    if (foreignPost()) return;
    if (apState != AP_STANDBY || jogDir || restartAt || (stepper && stepper->isRunning())) { server.send(409, "text/plain", "Standby erforderlich"); return; }
    Config previous = cfg;
    int n = 0;
    for (size_t i = 0; i < NFIELDS; i++) {
      if (!server.hasArg(fields[i].key)) continue;
      n++;
      String v = server.arg(fields[i].key);
      if (fields[i].secret && v.length() == 0) continue;
      if (fields[i].type == 'f' || fields[i].type == 'i') {
        char* end = nullptr;
        double number = strtod(v.c_str(), &end);
        if (!v.length() || *end || !isfinite(number) || fabs(number) > 1000000 ||
            (fields[i].type == 'i' && v != String((int)number))) {
          cfg = previous; server.send(400, "text/plain; charset=utf-8", String("Zahl prüfen: ") + fields[i].label); return;
        }
      }
      setField(fields[i], v);
    }
    if (n == 0) { server.send(400, "text/plain", "keine Daten empfangen"); return; }
    if (!server.hasArg("omccheck") && (cfg.stepsDeg != previous.stepsDeg ||
        cfg.portEnd != previous.portEnd || cfg.stbdEnd != previous.stbdEnd ||
        cfg.lashDeg != previous.lashDeg || cfg.delayMs != previous.delayMs)) cfg.omcChecked = false;
    if (!validSettings()) {
      const char* message = settingsError();
      cfg = previous;
      server.send(400, "text/plain; charset=utf-8", message);
      return;
    }
    // Never forward existing credentials to a newly configured destination.
    if ((previous.skHost != cfg.skHost || previous.skPort != cfg.skPort) &&
        !server.arg("sktoken").length()) cfg.skToken = "";
    if (previous.ssid != cfg.ssid && !server.arg("pass").length()) cfg.pass = "";
    if (previous.invRud != cfg.invRud || previous.invRot != cfg.invRot) sRud.t = sRot.t = 0;
    if (!saveConfig()) {
      cfg = previous; cfg.omcChecked = false;
      goStandby("Speicherfehler - Mechanik pruefen");
      server.send(500, "text/plain", alarmText); return;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/reboot", HTTP_POST, []() {
    if (foreignPost()) return;
    if (apState != AP_STANDBY || jogDir) { server.send(409, "text/plain", "Standby erforderlich"); return; }
    restartAt = millis() + 500; server.send(200, "text/plain", "OK"); });
  server.begin();
}

// ------------------------------------ Setup ---------------------------------
// Fallback AP only; the boot WiFi uses the separately stored SSID/password.
// This published default is not access control for an untrusted network.
constexpr char WIFI_SETUP_SSID[] = "Autopilot-Setup";
constexpr char WIFI_SETUP_PASSWORD[] = "Autopilot2027";
static_assert(sizeof(WIFI_SETUP_PASSWORD) >= 9 && sizeof(WIFI_SETUP_PASSWORD) <= 64,
              "WPA2 passphrase must be 8–63 characters");
constexpr uint32_t WIFI_SETUP_DELAY_MS = 5UL * 60UL * 1000UL;
constexpr uint32_t WIFI_RETRY_MS = 30000UL;
uint32_t wifiStartedAt, wifiLastTry, wifiLastApTry;
bool wifiEverConnected = false;
bool wifiWasConnected = false;
bool setupApActive = false;
bool wifiConfigured = false;
bool skClientStarted = false;

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(cfg.host.c_str());
  WiFi.setAutoReconnect(true);
  wifiConfigured = cfg.ssid.length() > 0;
  wifiStartedAt = wifiLastTry = wifiLastApTry = millis();
  if (wifiConfigured) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
}

// Beim Start ohne Verbindung nach fuenf Minuten das geschuetzte Setup-Netz anbieten.
bool serviceWifi() {
  const uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiWasConnected)
      Serial.printf("WLAN verbunden, IP %s\n", WiFi.localIP().toString().c_str());
    wifiEverConnected = wifiWasConnected = true;
    if (WiFi.getMode() == WIFI_AP_STA && WiFi.mode(WIFI_STA)) {
      setupApActive = false;
      Serial.println("Autopilot-Setup aus");
    }
    return true;
  }
  if (wifiWasConnected) {
    wifiWasConnected = false;
    wifiLastTry = now;
    // Do not keep previously received sensor values valid across a WiFi loss.
    skConnected = false;
    sHdg.t = sRud.t = sSog.t = sRot.t = 0;
    if (apState == AP_AUTO || jogDir) goStandby("WLAN getrennt");
    if (skClientStarted) skWs.disconnect();
  }
  if (!wifiEverConnected && !setupApActive &&
      now - wifiStartedAt >= WIFI_SETUP_DELAY_MS && now - wifiLastApTry >= WIFI_RETRY_MS) {
    wifiLastApTry = now;
    setupApActive = WiFi.mode(WIFI_AP_STA) && WiFi.softAP(WIFI_SETUP_SSID, WIFI_SETUP_PASSWORD);
    Serial.println(setupApActive ? "Autopilot-Setup aktiv (192.168.4.1)" : "Setup-AP Start fehlgeschlagen");
  }
  if (wifiConfigured && now - wifiLastTry >= WIFI_RETRY_MS) {
    wifiLastTry = now;
    WiFi.reconnect();
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  loadConfig();
  if (isfinite(cfg.maxKmh) && cfg.maxKmh > 12) cfg.maxKmh = 12;
  if (!validSettings()) {
    strlcpy(alarmText, "Konfiguration pruefen, dann Neustart", sizeof(alarmText));
    setupWifi(); setupWeb(); return;
  }

  engine.init();
  stepper = engine.stepperConnectToPin(STEP_PIN);
  if (stepper) {
    stepper->setDirectionPin(DIR_PIN);
    stepper->setEnablePin(ENABLE_PIN);    // active low
    stepper->setAutoEnable(true);
    stepper->setDelayToDisable(500);
    stepper->setAcceleration((int32_t)cfg.accel);
  } else {
    Serial.println("FEHLER: Stepper konnte nicht initialisiert werden");
  }

  setupWifi();
  setupWeb();

  String path = "/signalk/v1/stream?subscribe=none";
  if (cfg.skToken.length()) path += "&token=" + cfg.skToken;
  skWs.begin(cfg.skHost.c_str(), cfg.skPort, path.c_str());
  skWs.onEvent(skEvent);
  skWs.setReconnectInterval(2000);
  skWs.enableHeartbeat(15000, 3000, 2);
  skClientStarted = true;
}

// ------------------------------------ Loop ----------------------------------
void loop() {
  static uint32_t lastCtl = 0;
  if (serviceWifi() && skClientStarted) skWs.loop();
  server.handleClient();

  uint32_t now = millis();
  if (now - lastCtl >= CONTROL_PERIOD_MS) {
    float dt = (now - lastCtl) / 1000.0f;
    lastCtl = now;
    if (dt > 0.25f && (apState == AP_AUTO || jogDir)) goStandby("Regelzyklus verzoegert");
    else controlStep(now, dt);
  }
  if (restartAt && (int32_t)(now - restartAt) >= 0) ESP.restart();
}
