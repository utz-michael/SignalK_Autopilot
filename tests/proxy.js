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
  for(const path of ['status','config','cmd','reboot'])assert(panel.includes(prefix+'/api/'+path),path);
  const result=await (await fetch(base+'/api/config',{method:'POST',
    headers:{'X-Autopilot-Key':'dummy',Authorization:'dummy',Cookie:'dummy'},
    body:new URLSearchParams({kp:'1.0',pass:'a+b'})})).json();
  assert.equal(result.headers['x-autopilot-key'],'dummy');
  assert(!result.headers.authorization && !result.headers.cookie);
  assert.equal(result.url,'/api/config');
  assert.equal(result.body,'kp=1.0&pass=a%2Bb');
  console.log('Proxy checks passed');
 }finally{server.close();device.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
