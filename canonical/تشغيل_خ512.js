// تشغيل_خ512: يشغل kh512.kh عبر مفسر النواة ويطبع البصمة. أداة انتقالية فقط.
const fs=require('fs'),path=require('path');
(async()=>{
  const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
  const {instance}=await WebAssembly.instantiate(wasm,{});
  const e=instance.exports;
  const mem=new Uint8Array(e.memory.buffer),enc=new TextEncoder(),dec=new TextDecoder();
  const SP=32768,TP=200000,BP=500000,OP=1048576,TOK=32768,CODE=32768,OUTCAP=262144;
  function run(program){
    const b=enc.encode(program); mem.set(b,SP);
    const tc=e.kh_tokenize(SP,b.length,TP,TOK);
    const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
    if(!cc) throw Error('parse '+e.kh_parse_error_pos());
    const outLen=e.kh_execute(SP,b.length,BP,cc,OP,OUTCAP);
    if(e.kh_last_error()) throw Error('runtime '+e.kh_last_error());
    return dec.decode(mem.slice(OP,OP+Math.min(outLen,OUTCAP))).replace(/\n$/,'');
  }
  const src=fs.readFileSync(path.join(__dirname,'kh512.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'test_kh512.kh'),'utf8');
  console.log(run(src));
})().catch(e=>{console.error(e.stack||String(e));process.exit(1);});
