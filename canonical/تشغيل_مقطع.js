const fs=require('fs'),path=require('path');
(async()=>{
  const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
  const {instance}=await WebAssembly.instantiate(wasm,{});
  const e=instance.exports;
  const mem=new Uint8Array(e.memory.buffer),enc=new TextEncoder(),dec=new TextDecoder();
  const SP=32768,TP=200000,BP=500000,OP=1048576,TOK=32768,CODE=32768,OUTCAP=262144;
  const program=fs.readFileSync(process.argv[2],'utf8');
  const b=enc.encode(program); mem.set(b,SP);
  const tc=e.kh_tokenize(SP,b.length,TP,TOK);
  const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
  if(!cc) throw Error('parse '+e.kh_parse_error_pos());
  const outLen=e.kh_execute(SP,b.length,BP,cc,OP,OUTCAP);
  if(e.kh_last_error()) throw Error('runtime '+e.kh_last_error());
  console.log(dec.decode(mem.slice(OP,OP+Math.min(outLen,OUTCAP))).replace(/\n$/,''));
})().catch(e=>{console.error('ERR',e.message);process.exit(1);});
