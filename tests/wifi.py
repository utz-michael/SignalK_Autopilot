"""Simulate the actual firmware's WiFi service with a controlled millis() clock.

Requires Python 3 and g++. No ESP or network is accessed.
"""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

source = Path("esp32_autopilot_c3/esp32_autopilot_c3.ino").read_text()
wifi = source[source.index("constexpr char WIFI_SETUP_SSID"):source.index("void setup() {")]
cpp = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
using namespace std;
constexpr int WIFI_STA = 1, WIFI_AP_STA = 3, WL_CONNECTED = 3;
uint32_t clockMs;
uint32_t millis(){ return clockMs; }

struct FakeWiFi {
  int modeValue = 0, connectStatus = 0;
  bool apOk = true, modeOk = true;
  int tries = 0, begins = 0, apStarts = 0;
  string ssid, pass, apSsid, apPass;
  bool mode(int v){ if (!modeOk) return false; modeValue=v; return true; }
  int getMode(){ return modeValue; }
  void setHostname(const char*){}
  void setAutoReconnect(bool enabled){ assert(enabled); }
  void begin(const char* s,const char* p){ begins++; ssid=s; pass=p; }
  int status(){ return connectStatus; }
  struct IP { string toString(){ return "192.168.1.23"; } };
  IP localIP(){ return {}; }
  bool softAP(const char* s,const char* p){ apStarts++; apSsid=s; apPass=p; return apOk; }
  void reconnect(){ tries++; }
} WiFi;
struct { void printf(const char*,const char*){} void println(const char*){} } Serial;
struct { string host="esp", ssid="boat", pass="boat-password"; } cfg;
bool skConnected = false;
struct Sig { uint32_t t=0; } sHdg,sRot,sRud,sSog;
enum ApState { AP_STANDBY, AP_AUTO } apState=AP_STANDBY;
int jogDir=0, stops=0;
string alarm;
void goStandby(const char* msg){ apState=AP_STANDBY; jogDir=0; stops++; alarm=msg; }
struct { int disconnects=0; void disconnect(){ disconnects++; } } skWs;
''' + wifi + r'''
void reset(uint32_t start=100){
  WiFi=FakeWiFi{};
  wifiEverConnected=wifiWasConnected=setupApActive=wifiConfigured=skClientStarted=false;
  clockMs=start; stops=jogDir=0; skConnected=false; apState=AP_STANDBY;
  sHdg.t=sRot.t=sRud.t=sSog.t=0;
  skWs.disconnects=0; alarm.clear();
  cfg.ssid="boat"; cfg.pass="boat-password";
}
bool at(uint32_t elapsed){clockMs=wifiStartedAt+elapsed; return serviceWifi();}
int main(){
  reset(); setupWifi();
  assert(WiFi.begins==1 && WiFi.ssid=="boat" && WiFi.pass=="boat-password");
  assert(WiFi.modeValue==WIFI_STA);
  assert(!at(29999) && WiFi.tries==0 && WiFi.apStarts==0);
  assert(!at(30000) && WiFi.tries==1);
  assert(!at(299999) && WiFi.apStarts==0);
  assert(!at(300000) && setupApActive && WiFi.apStarts==1);
  assert(WiFi.modeValue==WIFI_AP_STA);
  assert(WiFi.apSsid=="Autopilot-Setup" && WiFi.apPass=="Autopilot2027");
  int prior=WiFi.tries;
  assert(!at(330000) && WiFi.tries==prior+1 && WiFi.apStarts==1);
  WiFi.connectStatus=WL_CONNECTED;
  assert(at(331000) && WiFi.modeValue==WIFI_STA && !setupApActive);

  // Later router outage: immediate standby, discard old data, no startup AP.
  skClientStarted=skConnected=true; apState=AP_AUTO;
  sHdg.t=sRot.t=sRud.t=sSog.t=clockMs;
  WiFi.connectStatus=0;
  prior=WiFi.tries;
  assert(!at(332000) && apState==AP_STANDBY && stops==1 && !skConnected);
  assert(!sHdg.t && !sRot.t && !sRud.t && !sSog.t && skWs.disconnects==1);
  assert(!at(361999) && WiFi.tries==prior);
  assert(!at(362000) && WiFi.tries==prior+1);
  assert(!at(800000) && WiFi.apStarts==1 && stops==1);
  WiFi.connectStatus=WL_CONNECTED;
  assert(at(801000) && apState==AP_STANDBY && !skConnected);

  // Router ready before deadline: never start AP; later loss in JOG also stops.
  reset(); setupWifi(); WiFi.connectStatus=WL_CONNECTED;
  assert(at(1000) && WiFi.apStarts==0);
  skClientStarted=true; jogDir=1; skConnected=true; WiFi.connectStatus=0;
  assert(!at(2000) && !jogDir && stops==1);
  assert(!at(400000) && WiFi.apStarts==0);

  // Empty SSID: wait full five minutes, no reconnects; protected AP still works.
  reset(); cfg.ssid=""; setupWifi();
  assert(!at(299999) && WiFi.begins==0 && WiFi.tries==0 && WiFi.apStarts==0);
  assert(!at(300000) && setupApActive && WiFi.apPass=="Autopilot2027");
  assert(!at(360000) && WiFi.tries==0 && WiFi.apStarts==1);

  // AP startup failure: retry after 30s, never start an open network.
  reset(); setupWifi(); WiFi.apOk=false;
  assert(!at(300000) && WiFi.apStarts==1 && !setupApActive);
  assert(!at(329999) && WiFi.apStarts==1);
  WiFi.apOk=true;
  assert(!at(330000) && WiFi.apStarts==2 && setupApActive);

  // uint32_t millis rollover: exact deadline/retry values still work.
  reset(UINT32_MAX-1000); setupWifi();
  assert(!at(299999) && WiFi.apStarts==0);
  assert(!at(300000) && setupApActive);

  puts("WiFi startup, 5-minute deadline, WPA2 default, retries, recovery, standby and rollover passed");
}
'''
with TemporaryDirectory() as d:
    src=Path(d)/"wifi.cpp"
    binary=Path(d)/"wifi"
    src.write_text(cpp)
    run(["g++", "-std=c++17", "-Wall", "-Wextra", str(src), "-o", str(binary)], check=True)
    run([str(binary)], check=True)
