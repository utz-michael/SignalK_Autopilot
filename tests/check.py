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
uint32_t clockMs=10000;
uint32_t millis(){ return clockMs; }
void strlcpy(char* dst,const char* s,size_t n){snprintf(dst,n,"%s",s);}
float constrain(float x,float low,float high){return min(high,max(low,x));}
""" + section('#define DEFAULT_SSID','struct Field') + section('Sig sHdg','FastAccelStepperEngine engine') + """
bool stepper=true;
int direction=0;
void drive(float,int dir){direction=dir;}
""" + section('void goStandby','String statusJson') + section('bool validSettings()', 'void setupWeb()') + r"""
void sensors(float speed){
  skConnected=true;
  sSog={speed,clockMs}; sRud={0,clockMs}; sHdg={359,clockMs}; sRot={0,clockMs};
}
int main(){
  assert(validSettings());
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
js = section("// Passive Messfahrt", "let key=") + r"""
const assert=require('node:assert/strict');
const dom={}, $=id=>dom[id]??={}, au=true, w180=x=>(x+540)%360-180;
const s={target:0,heading:359,ms:1000,rotSensor:true,rot:0,sog:10,rudder:0,
         kp:1,kd:1,db:1,tau:.5,lim:30,rudderCmd:0};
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
for(const r of rows.slice(215))r.rot=0;
assert.match(analyse(rows),/Gegenprobe/);
for(const bad of [{sog:8},{rotSensor:false},{ms:s.ms+2000},{target:10}]){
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
