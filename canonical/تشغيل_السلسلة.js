// تشغيل_السلسلة: يمرر كل حركة إلى خوارزمي ببصمة سابقة كاملة دون اقتطاع.
// المحمل ينقل فقط. الحساب والمقارنة في kh512.kh و تحقق.kh.
const fs=require('fs'),path=require('path');
(async()=>{
  const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
  const {instance}=await WebAssembly.instantiate(wasm,{});const e=instance.exports;
  if(e._initialize)e._initialize();
  const need=256*1048576,have=e.memory.buffer.byteLength;
  if(have<need)e.memory.grow(Math.ceil((need-have)/65536));
  const enc=new TextEncoder(),dec=new TextDecoder();
  const SP=29360128,TP=50000000,BP=90000000,OP=130000000,TOK=4000000,CODE=4000000,OUTCAP=262144;
  function run(program){
    const mem=new Uint8Array(e.memory.buffer);const b=enc.encode(program);mem.set(b,SP);
    const tc=e.kh_tokenize(SP,b.length,TP,TOK);
    const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
    if(!cc)throw Error('parse '+e.kh_parse_error_pos());
    const outLen=e.kh_execute(SP,b.length,BP,cc,OP,OUTCAP);
    if(e.kh_last_error())throw Error('runtime '+e.kh_last_error());
    const m=new Uint8Array(e.memory.buffer);
    return dec.decode(m.slice(OP,OP+Math.min(outLen,OUTCAP))).replace(/\n$/,'');
  }
  const kh512=fs.readFileSync(path.join(__dirname,'kh512.kh'),'utf8');
  const tahq=fs.readFileSync(path.join(__dirname,'تحقق.kh'),'utf8');
  const test=fs.readFileSync(path.join(__dirname,'test_kh512.kh'),'utf8');
  const SENT=test.split('\n')[0].split('@ ')[1];
  function chunks(data){const out=[];for(let i=0;i<data.length;i+=64)out.push(data.slice(i,i+64));return out;}
  const spec=JSON.parse(fs.readFileSync(process.argv[2]||path.join(__dirname,'سلسلة_إثبات.json'),'utf8'));
  let prev=spec.first_previous,allOk=true;
  for(const mv of spec.movements){
    const prevCodes=[...prev].map(c=>c.codePointAt(0));
    const driver='ن.جملة @ '+SENT+'\n'+
      'ن.نص @ ['+mv.codes.join(',')+']\n'+
      'ن.رقم @ '+mv.number+'\n'+
      'ن.سابقة @ []\n'+chunks(prevCodes).map(c=>'ن.سابقة @ ش. ألحق[#سابقة, ['+c.join(',')+']]\n').join('')+
      'ن.متوقعة @ "'+mv.expected+'"\n'+
      'ن.ناتج @ ش. تحقق_حركة[#جملة, #نص, #رقم, #سابقة, #متوقعة]\n'+
      'ب. #ناتج[0]\nب. #ناتج[1]\n';
    const lines=run(kh512+'\n'+tahq+'\n'+driver).split('\n');
    const computed=lines[0]||'',flag=(lines[1]||'').trim();
    const ok=flag==='1'&&computed===mv.expected&&prev===mv.previous;
    console.log((ok?'OK  ':'FAIL')+' حركة '+mv.number+' سابقة كاملة '+prev.length+' خانة');
    if(!ok)allOk=false;
    prev=computed;
  }
  console.log(allOk?'السلسلة سليمة: الحساب والمقارنة خوارزمي دون اقتطاع':'فشل في السلسلة');
  process.exit(allOk?0:1);
})().catch(err=>{console.error(err.stack||String(err));process.exit(1);});
