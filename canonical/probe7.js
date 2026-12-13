
const fs=require('fs'),path=require('path');
(async()=>{
 const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 const mem=new Uint8Array(e.memory.buffer),enc=new TextEncoder(),dec=new TextDecoder();
 const SP=32768,TP=200000,BP=500000,OP=1048576,TOK=32768,CODE=32768,OUTCAP=262144;
 const kh=fs.readFileSync(path.join(__dirname,'tokenizer.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'parser.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'vm.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'compiler.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'errors.kh'),'utf8');
 const fahs=fs.readFileSync(path.join(__dirname,'فحص.kh'),'utf8');
 function run(program){
  const b=enc.encode(program);mem.set(b,SP);
  const tc=e.kh_tokenize(SP,b.length,TP,TOK);
  const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
  if(!cc)return 'PARSE-ERR '+e.kh_parse_error_pos();
  const outLen=e.kh_execute(SP,b.length,BP,cc,OP,OUTCAP);
  if(e.kh_last_error())return 'RUNTIME-ERR '+e.kh_last_error();
  return dec.decode(mem.slice(OP,OP+Math.min(outLen,OUTCAP))).replace(/\n$/,'');
 }
 function chunk(n,base){ const a=[]; for(let i=0;i<n;i++) a.push((base+i)%256); return '['+a.join(',')+']'; }
 function cas(nchunks, size, seed){ const a=[]; for(let i=0;i<nchunks;i++) a.push(chunk(size, seed+i)); return '['+a.join(',')+']'; }
 function trial(label, N, nchunks, size){
   const cases=[]; for(let i=0;i<N;i++) cases.push(cas(nchunks, size, i*7));
   const names=[]; for(let i=0;i<N;i++) names.push('"ح'+i+'"');
   const refs=[]; for(let i=0;i<N;i++) refs.push('#ذهبي['+i+']');
   const prog = fahs+'\nن.ذهبي @ ['+cases.join(',')+']\nن.أسماء @ ['+names.join(',')+']\nن.متوقع @ ['+refs.join(',')+']\nن.فعلي @ ['+cases.join(',')+']\nب. ش. شغل_الفحص[#أسماء, #متوقع, #فعلي]';
   console.log(label, 'arrays~', N*nchunks*2, '=>', JSON.stringify(run(kh+'\n'+prog)));
 }
 trial('14 cases x 15 chunks x 7', 14, 15, 7);
 trial('7 cases x 15 chunks x 7', 7, 15, 7);
 trial('14 cases x 8 chunks x 7', 14, 8, 7);
 trial('14 cases x 15 chunks x 7, ONE copy (no ذهبي dup)', 14, 15, 7);
})();
