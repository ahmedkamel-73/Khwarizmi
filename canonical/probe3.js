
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
  P1_multiline_list: "ن.ق @ [\n[1, 2],\n[3, 4]\n]\nب. #ق[1][0]",
  P2_singleline_list: "ن.ق @ [[1, 2], [3, 4]]\nب. #ق[1][0]",
  P3_multiline_after_bracket: "ن.ق @ [[1, 2],\n[3, 4]]\nب. #ق[1][0]",
  P4_digit_name: "ن.ذهبي0 @ [1, 2]\nب. #ذهبي0[1]",
  P5_letter_name: "ن.ذهبيا @ [1, 2]\nب. #ذهبيا[1]",
 };
 for(const [k,src] of Object.entries(tests)){
   try{ console.log(k,'=>',JSON.stringify(run(kh+'\n'+src))); }
   catch(err){ console.log(k,'=> EXC',err.message); }
 }
})();
