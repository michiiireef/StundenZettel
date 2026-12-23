const http=require('http'),fs=require('fs'),path=require('path'),{chromium}=require('playwright');
const root=__dirname;const srv=http.createServer((q,r)=>{const f=path.join(root,decodeURIComponent(q.url.split('?')[0]));if(!fs.existsSync(f)){r.writeHead(404);return r.end()}
 const ext=path.extname(f);r.writeHead(200,{'Content-Type':{'.html':'text/html','.js':'text/javascript','.json':'application/json','.svg':'image/svg+xml'}[ext]||'application/octet-stream'});fs.createReadStream(f).pipe(r)}).listen(8765);
(async()=>{const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 for(const [m,o,q] of [['c70','c70_3d.png',''],['d70','d70_3d.png',''],['stack','stack_3d.png','']]){const p=await b.newPage({viewport:{width:1600,height:1200}});const errs=[];p.on('pageerror',e=>errs.push(e.message));p.on('console',x=>{if(x.type()=='error')errs.push(x.text())});
  await p.goto('http://localhost:8765/scene.html?m='+m+q);await p.waitForFunction(()=>window.DONE,null,{timeout:120000}).catch(e=>errs.push('timeout'));await p.screenshot({path:o});console.log(o,errs.slice(0,3));await p.close()}
 await b.close();srv.close()})();
