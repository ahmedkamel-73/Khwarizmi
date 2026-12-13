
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
 const tests={
  F_deep_eq_true: "ب. [1, [2, 3]] = [1, [2, 3]]",
  G_deep_eq_false: "ب. [1, [2, 3]] = [1, [2, 4]]",
  H_scalar_index: "ن.س @ 5\nب. #س[0]",
  I_list_eq_order: "ب. [1, 2] = [2, 1]",
  J_empty_eq: "ب. [] = []",
  K_nested_len: "ن.ق @ [[1, 2], [3]]\nب. طول. #ق",
  L_chunk_len: "ن.ق @ [[1, 2], [3]]\nب. طول. #ق[0]",
 };
 for(const [k,src] of Object.entries(tests)){
   try{ console.log(k,'=>',JSON.stringify(run(kh+'\n'+src))); }
   catch(err){ console.log(k,'=> EXC',err.message); }
 }
})();
