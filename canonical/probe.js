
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
  A_list100: "ن.ق @ []\nن.م @ 0\nطالما. #م < 100 { ن.ق @ #ق زاد #م \n ن.م @ #م زاد 1 }\nب. طول. #ق",
  B_nested: "ن.ق @ [[1, 2], [3, 4]]\nب. #ق[1][0]",
  C_len_number: "ب. طول. 5",
  D_list70_literal: "ن.ق @ [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70]\nب. طول. #ق",
  E_append: "ن.ق @ [1]\nن.ق @ #ق زاد 2\nب. #ق",
 };
 for(const [k,src] of Object.entries(tests)){
   try{ console.log(k,'=>',JSON.stringify(run(kh+'\n'+src))); }
   catch(err){ console.log(k,'=> EXC',err.message); }
 }
})();
