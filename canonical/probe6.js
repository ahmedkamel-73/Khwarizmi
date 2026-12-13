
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
 function cas(seed){ return '['+chunk(51,seed)+','+chunk(51,seed+1)+','+chunk(4,seed+2)+']'; }
 for(const N of [2,4,7,10,14]){
   const cases=[]; for(let i=0;i<N;i++) cases.push(cas(i));
   const names=[]; for(let i=0;i<N;i++) names.push('"ح'+i+'"');
   const refs=[]; for(let i=0;i<N;i++) refs.push('#ذهبي['+i+']');
   const prog = fahs+'\nن.ذهبي @ ['+cases.join(',')+']\nن.أسماء @ ['+names.join(',')+']\nن.متوقع @ ['+refs.join(',')+']\nن.فعلي @ ['+cases.join(',')+']\nب. ش. شغل_الفحص[#أسماء, #متوقع, #فعلي]';
   console.log('N='+N, '=>', JSON.stringify(run(kh+'\n'+prog)));
 }
})();
