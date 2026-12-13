
const fs=require('fs'),path=require('path');
(async()=>{
 const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 const mem=new Uint8Array(e.memory.buffer),enc=new TextEncoder(),dec=new TextDecoder();
 const SP=32768,TP=200000,BP=500000,OP=1048576,TOK=32768,CODE=32768,OUTCAP=262144;
 const kh=fs.readFileSync(path.join(__dirname,'tokenizer.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'parser.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'vm.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'compiler.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'errors.kh'),'utf8');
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
 function cas(chunks){ const a=[]; for(let i=0;i<chunks;i++) a.push(chunk(60,i)); return '['+a.join(',')+']'; }
 const twoCases = '['+cas(3)+','+cas(3)+']';
 const tests={
  R1_3level_global: 'ن.ق @ '+twoCases+'\nن.و @ '+twoCases+'\nب. #ق = #و',
  R2_3level_arg: 'ع. اختبر[ق] : {\n ن.ن @ #ق[0]\n ارجع. #ن = #ق[0]\n}\nن.ق @ '+twoCases+'\nب. ش. اختبر[#ق]',
  R3_loop_mixed: 'ع. شغل[أسماء, متوقع, فعلي] : {\n ن.ناجح @ 0\n ن.م @ 0\n طالما. #م < 2 {\n  ن.توقع @ #متوقع[#م]\n  ن.حصل @ #فعلي[#م]\n  ق. #توقع = #حصل : { ن.ناجح @ #ناجح زاد 1 }\n  ن.م @ #م زاد 1\n }\n ارجع. #ناجح\n}\nن.أسماء @ ["أ", "ب"]\nن.متوقع @ ['+twoCases.split('],[').join('],[')+']\nن.فعلي @ '+twoCases+'\nب. ش. شغل[#أسماء, #متوقع, #فعلي]',
 };
 for(const [k,src] of Object.entries(tests)){
   try{ console.log(k,'=>',JSON.stringify(run(kh+'\n'+src))); }
   catch(err){ console.log(k,'=> EXC',err.message); }
 }
})();
