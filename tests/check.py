"""Run from repo root with Python 3, g++ and Node.js. No hardware commands."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

src = Path("esp32_autopilot_c3/esp32_autopilot_c3.ino").read_text()
src += Path("esp32_autopilot_c3/Panel.h").read_text()

def section(start, end):
    return src[src.index(start):src.index(end, src.index(start))]

cpp = r"""
#include <cmath>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <algorithm>
using namespace std;
using String = string;
#include <map>
#include <variant>
using Value=variant<string,float,int,bool>;
map<string,Value> memory;
string brokenKey;
struct Preferences {
  bool begin(const char*,bool){return true;}
  void end(){}
  bool isKey(string key){return memory.count(key);}
  bool putBool(string k,bool v){memory[k]=v;return true;}
  bool putFloat(string k,float v){if(k==brokenKey)return false;memory[k]=v;return true;}
  bool putInt(string k,int v){memory[k]=v;return true;}
  size_t putString(string k,string v){memory[k]=v;return v.size();}
  bool getBool(string k,bool v=false){return isKey(k)?get<bool>(memory.at(k)):v;}
  float getFloat(string k){return get<float>(memory.at(k));}
  int getInt(string k){return get<int>(memory.at(k));}
  string getString(string k){return get<string>(memory.at(k));}
};

uint32_t clockMs=10000;
uint32_t millis(){ return clockMs; }
void strlcpy(char* dst,const char* s,size_t n){snprintf(dst,n,"%s",s);}
float constrain(float x,float low,float high){return min(high,max(low,x));}
""" + section('#define DEFAULT_SSID','void setField') + section('Field fields[]','FastAccelStepperEngine engine') + """
int direction=0;
uint32_t hz=0;
struct FakeStepper {
  bool isRunning(){return direction!=0;}
  void stopMove(){direction=0;}
  void setSpeedInHz(uint32_t speed){hz=speed;}
  void setAcceleration(int32_t){}
  void runForward(){direction=1;}
  void runBackward(){direction=-1;}
} motor;
FakeStepper* stepper=&motor;
""" + section('void drive(', 'String statusJson') + section('bool validSettings()', 'void setupWeb()') + r"""
void sensors(float speed){
  skConnected=true;
  sSog={speed,clockMs}; sRud={0,clockMs}; sHdg={359,clockMs}; sRot={0,clockMs};
}
int main(){
  loadConfig();
  assert(cfg.rudLim==10 && cfg.stepsDeg==62 && cfg.portEnd==30 && cfg.stbdEnd==30);
  assert(!measured() && !canMove(1) && !canMove(-1));
  cfg.omcChecked=true; assert(!validSettings()); cfg.omcChecked=false;
  cfg.lashDeg=.4f; cfg.delayMs=150;
  assert(validSettings() && !measured());
  sensors(10.5); doEngage(); assert(apState==AP_STANDBY);
  cfg.omcChecked=true;
  assert(validSettings() && measured() && limitHz()==310);
  assert(cmdPort()==10 && cmdStbd()==10 && safePort()<27 && safeStbd()<27);
  cfg.rudLim=10.01f; assert(!validSettings()); cfg.rudLim=10;
  cfg.rudRate=1.5f; cfg.delayMs=0; cfg.staleMs=100;
  assert(validSettings() && travelReserve()==3 && safePort()==27 && safeStbd()==27);
  assert(safePort()*cfg.stepsDeg==1674 && cfg.stbdEnd*cfg.stepsDeg==1860);
  for(int dir:{-1,1}){
    sensors(10.5); doEngage(); sRot.v=-dir*50; controlStep(clockMs,.05f);
    assert(rudCmd==dir*10 && direction==dir);
    sRud.v=27*dir; controlStep(clockMs,.05f);
    assert(apState==AP_STANDBY && !direction && !canMove(dir) && canMove(-dir));
  }
  cfg=Config{};
  memory["profileOK"]=true; memory["rudlim"]=30.f;
  memory["portend"]=35.f; memory["stbdend"]=28.f; memory["stepsdeg"]=123.f;
  memory["kp"]=1.2f; loadConfig();
  assert(cfg.rudLim==10 && cfg.portEnd==30 && cfg.stbdEnd==28 && cfg.stepsDeg==123);
  assert(!cfg.omcChecked);
  memory["rudlim"]=7.f; loadConfig(); assert(cfg.rudLim==7); cfg.rudLim=10;
  puts("OMC profile, migration and both 10/27 degree limits passed");
  assert(validSettings() && cfg.kp==1.2f && !measured());
  cfg.kp=1;
  sensors(10); doEngage(); assert(apState==AP_STANDBY);
  jogDir=1; jogUntil=clockMs+400; controlStep(clockMs,.05f);
  assert(!direction && !jogDir);
  cfg.stepsDeg=80.36f; cfg.portEnd=29; cfg.stbdEnd=30;
  assert(!measured()); cfg.lashDeg=.4f; cfg.delayMs=150; cfg.omcChecked=true;
  assert(validSettings() && measured() && limitHz()==401);
  cfg.rudRate=4.5f;
  assert(saveConfig());
  cfg=Config{};loadConfig();
  assert(measured() && cfg.stepsDeg==80.36f && cfg.rudRate==4.5f && cfg.delayMs==150 && cfg.lashDeg==.4f);
  assert(cfg.portEnd==29 && cfg.stbdEnd==30);
  brokenKey="stbdend"; assert(!saveConfig());
  cfg=Config{};loadConfig();assert(!measured()); brokenKey.clear();
  cfg.stepsDeg=80.36f;cfg.rudRate=5;cfg.omcChecked=true;assert(saveConfig());
  puts("Profile persistence checks passed");
  assert(effectiveRate()<=5 && travelReserve()>8 && travelReserve()<9);
  assert(safePort()<21 && safeStbd()<22 && safeStbd()>21 && cmdPort()==10 && cmdStbd()==10);
  float oldReserve=travelReserve();
  cfg.delayMs=500; assert(travelReserve()>oldReserve); cfg.delayMs=150;
  cfg.stepsDeg=1600; assert(limitHz()==4000 && effectiveRate()==2.5f);
  cfg.stepsDeg=1; assert(!validSettings()); cfg.stepsDeg=80.36f;
  cfg.portEnd=5; assert(!validSettings()); cfg.portEnd=29;
  cfg.stbdEnd=30.01f; assert(!validSettings()); cfg.stbdEnd=30;
  cfg.delayMs=-2; assert(!validSettings()); cfg.delayMs=150;
  cfg.lashDeg=-.5f; assert(!validSettings()); cfg.lashDeg=.4f;
  cfg.rudRate=NAN; assert(!validSettings()); cfg.rudRate=5;
  for(int dir:{-1,1}){
    sensors(10); doEngage(); sRot.v=-dir*50; controlStep(clockMs,.05f);
    assert(rudCmd==(dir>0?cmdStbd():-cmdPort()) && direction==dir && hz==401);
    sRud.v=dir>0?safeStbd():-safePort(); controlStep(clockMs,.05f);
    assert(apState==AP_STANDBY && !direction && !canMove(dir) && canMove(-dir));
    sRud.v=dir>0?36:-30; assert(!canMove(-dir));
    sensors(10); goStandby(""); jogDir=dir; jogUntil=clockMs+400;
    controlStep(clockMs,.05f); assert(direction==dir && hz==401);
    sRud.v=-dir*.6f; controlStep(clockMs,.05f); assert(!direction && !jogDir);
    sensors(10); doEngage(); targetDeg=30; controlStep(clockMs,.05f);
    sRud.v=-.6f; controlStep(clockMs,.05f);
    assert(!direction && apState==AP_STANDBY && string(alarmText)=="Falsche Ruderrichtung");
  }
  puts("Mechanical limits and direction checks passed");
  cfg.hdgTau=-.05f; assert(!validSettings()); cfg.hdgTau=.5f;
  cfg.minHz=5000; assert(!validSettings()); cfg.minHz=80;
  for(float speed : {8.99f,12.01f,NAN}){
    sensors(speed); doEngage(); assert(apState==AP_STANDBY);
  }
  for(float speed : {9.f,10.5f,12.f}){
    sensors(speed); doEngage(); assert(apState==AP_AUTO);
    sSog.t=clockMs-3001; controlStep(clockMs,.05f);
    assert(apState==AP_STANDBY && direction==0);
  }
  sensors(10); doEngage(); targetDeg=1; controlStep(clockMs,.05f);
  assert(errFilt>0 && errFilt<2);
  sSog.v=12.1f; controlStep(clockMs,.05f); assert(apState==AP_STANDBY);
  jogDir=1; jogUntil=clockMs+400; controlStep(clockMs,.05f); assert(direction==1);
  goStandby(""); controlStep(clockMs,.05f); assert(!direction && !jogDir);
  jogDir=1; sRud.t=0; controlStep(clockMs,.05f); assert(!direction && !jogDir);
  sensors(10); doEngage(); skConnected=false; controlStep(clockMs,.05f);
  assert(apState==AP_STANDBY);
  sensors(10); doEngage(); targetDeg=30;
  for(int i=0;i<80;i++){clockMs+=50;sensors(10);controlStep(clockMs,.05f);}
  assert(apState==AP_STANDBY && !direction);
  puts("Control checks passed");
}
"""
js = section("// Passive Messfahrt", "async function api(") + r"""
const assert=require('node:assert/strict');
const dom={}, $=id=>dom[id]??={}, au=true, w180=x=>(x+540)%360-180;
const s={target:0,heading:359,ms:1000,rotSensor:true,rot:0,sog:10,rudder:0,
         kp:1,kd:1,db:1,tau:.5,lim:10,rudderCmd:0,calibrated:true,rate:5,portLim:9,stbdLim:10,
         stepsDeg:640,rudRate:5,limitHz:3200,delayMs:0,lashDeg:0,portEnd:19,stbdEnd:30,reserve:10};
recording=true;
for(let i=0;i<=300;i++){s.ms+=400;sample(s)}
assert(!recording && rows.length===301 && rows[0].error===1);
assert.match(dom.result.textContent,/Zu wenig/);
for(let i=0;i<rows.length;i++){
 const r=rows[i];
 r.rudder=3*Math.sin(i/9)+Math.cos(i/4);
 if(i)r.rot=rows[i-1].rot+.4*(.15*rows[i-1].rudder-.35*rows[i-1].rot);
}
assert.match(analyse(rows),/Keine robuste/);
for(const r of rows)r.kp=.3;
assert.match(analyse(rows),/Simulation: Kp/);
assert.equal(rows[0].stepsDeg,640);
rows[0].cmd=-9;assert.match(analyse(rows),/Ruderlimit/);rows[0].cmd=0;
rows[0].rudder=10;assert.match(analyse(rows),/Ruderlimit/);rows[0].rudder=1;
for(const r of rows){r.delayMs=150;r.lashDeg=.4;r.rate=3}
assert.match(analyse(rows),/Simulation|Keine robuste/);
for(const r of rows.slice(215))r.rot=0;
assert.match(analyse(rows),/Gegenprobe/);
for(const bad of [{calibrated:false},{sog:8},{rotSensor:false},{ms:s.ms+2000},{target:10}]){
 recording=true;sample({...s,...bad});assert(!recording && rows.length===301)
}
console.log("Trial checks passed");
"""
with TemporaryDirectory() as tmp:
    path=Path(tmp)
    (path/"control.cpp").write_text(cpp)
    run(["g++","-std=c++17",str(path/"control.cpp"),"-o",str(path/"control")],check=True)
    run([str(path/"control")],check=True)
    run(["node","--check"],input=section("<script>","</script>")[8:],text=True,check=True)
    run(["node"],input=js,text=True,check=True)
