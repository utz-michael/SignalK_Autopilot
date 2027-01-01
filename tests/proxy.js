// Local loopback only. No ESP or Signal K server needed.
const http = require('node:http');
const fs = require('node:fs');
const assert = require('node:assert/strict');
const plugin = require('../signalk-local-gui')({});
const html = fs.readFileSync('esp32_autopilot_c3/Panel.h','utf8').split('R"rawliteral(')[1].split(')rawliteral"')[0];
const prefix='/plugins/signalk-local-gui/site';
const listen = server => new Promise(resolve=>server.listen(0,'127.0.0.1',()=>resolve(server.address().port)));
const device = http.createServer(async(req,res)=>{
  if(req.url==='/'){
    res.writeHead(200,{'content-type':'text/html'});
    return res.end(html);
  }
  let body='';
  for await (const chunk of req) body+=chunk;
  res.end(JSON.stringify({url:req.url,headers:req.headers,body}));
});
let proxy;
plugin.registerWithRouter({get(){},use(path,handler){proxy=handler}});
const server=http.createServer((req,res)=>{
  req.originalUrl=req.url;
  req.url=req.url.slice(prefix.length);
  proxy(req,res);
});
(async()=>{
 try{
  plugin.start({host:'127.0.0.1',port:await listen(device)});
  const base='http://127.0.0.1:'+await listen(server)+prefix;
  const panel=await (await fetch(base+'/')).text();
  const script=panel.split('<script>')[1].split('</script>')[0];
  new Function(script);
  // Only API routes should be rewritten, including inside the generated SVG markup.
  assert.equal(panel.split(prefix+'/api/').join('/api/'),html);
  // Execute the actual proxied API functions without any login, device or credentials.
  const calls=[];
  const request=async (url,options)=>{
    calls.push([url,options]);
    return {ok:true};
  };
  const handlers=script.slice(script.indexOf('async function api('),script.indexOf('function render('));
  const controls=new Function('fetch','poll','au',handlers+';return {toggleAuto,c,post,api}');
  const ctrl=controls(request,()=>{},false);
  ctrl.toggleAuto();
  ctrl.c('adj',-1);
  controls(request,()=>{},true).toggleAuto();
  await ctrl.api(prefix+'/api/config');
  await ctrl.post(prefix+'/api/reboot');
  assert.deepEqual(calls.map(([url])=>url),['cmd?c=engage','cmd?c=adj&v=-1','cmd?c=standby','config','reboot'].map(p=>prefix+'/api/'+p));
  for(const [,options] of calls)assert(!options.headers);
  const groups=new Function(script.slice(script.indexOf('const groups='),script.indexOf('let active='))+';return groups')();
  const keys=groups.flatMap(([,names])=>names?names.split(' '):[]);
  const ino=fs.readFileSync('esp32_autopilot_c3/esp32_autopilot_c3.ino','utf8');
  const fields=ino.slice(ino.indexOf('Field fields[]'),ino.indexOf('const size_t NFIELDS'));
  assert.deepEqual(keys.sort(),Array.from(fields.matchAll(/\{"(\w+)"/g),m=>m[1]).sort());
  assert(ino.includes('fields[i].secret ? String("")'));
  assert(ino.includes('WiFi.softAP(WIFI_SETUP_SSID, WIFI_SETUP_PASSWORD)'));
  assert(!panel.includes('<dialog'));
  for(const path of ['status','config','cmd','reboot'])assert(panel.includes(prefix+'/api/'+path),path);
  const result=await (await fetch(base+'/api/config',{method:'POST',
    headers:{Authorization:'dummy',Cookie:'dummy'},
    body:new URLSearchParams({kp:'1.0',pass:'a+b'})})).json();
  for (const command of ['engage','adj&v=-1','standby','jog&v=1']) {
    const path='/api/cmd?c='+command;
    const cmd=await (await fetch(base+path,{method:'POST'})).json();
    assert.equal(cmd.url,path);
  }
  assert(!result.headers.authorization && !result.headers.cookie);
  assert.equal(result.url,'/api/config');
  assert.equal(result.body,'kp=1.0&pass=a%2Bb');
  console.log('Proxy checks passed');
 }finally{server.close();device.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
