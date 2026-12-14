
const fs=require('fs'),path=require('path');
(async()=>{
 const wasm=fs.readFileSync(path.join(__dirname,'khwarizmi_core.wasm'));
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 if(e._initialize)e._initialize();
 const need=256*1048576,have=e.memory.buffer.byteLength;
 if(have<need)e.memory.grow(Math.ceil((need-have)/65536));
 const mem=new Uint8Array(e.memory.buffer),enc=new TextEncoder(),dec=new TextDecoder();
 const SP=29360128,TP=50000000,BP=90000000,OP=130000000,TOK=4000000,CODE=4000000,OUTCAP=262144;
 const kh=fs.readFileSync(path.join(__dirname,'tokenizer.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'parser.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'vm.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'compiler.kh'),'utf8')+'\n'+fs.readFileSync(path.join(__dirname,'errors.kh'),'utf8');
 const fahs=fs.readFileSync(path.join(__dirname,'فحص.kh'),'utf8');
 const zahabi=fs.readFileSync(path.join(__dirname,'ذهبي.kh'),'utf8');
 function lit(s){if(!s.includes('"'))return '"'+s+'"';if(!s.includes("'"))return "'"+s+"'";return '"'+s.replace(/"/g,"'")+'"';}
 function bootstrapRun(program){
  const b=enc.encode(program);new Uint8Array(e.memory.buffer).set(b,SP);
  const tc=e.kh_tokenize(SP,b.length,TP,TOK);
  const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
  if(!cc)throw Error('bootstrap parse '+e.kh_parse_error_pos());
  const outLen=e.kh_execute(SP,b.length,BP,cc,OP,OUTCAP);
  if(e.kh_last_error())throw Error('bootstrap runtime '+e.kh_last_error());
  return dec.decode(new Uint8Array(e.memory.buffer).slice(OP,OP+Math.min(outLen,OUTCAP))).replace(/\n$/,'');
 }
 function flat(x){const a=[];for(const v of x)Array.isArray(v)?a.push(...flat(v)):a.push(v);return a;}
 function flipNth(x,st){
  if(st.done) return x;
  if(!Array.isArray(x)){
   if(st.n===0){ st.done=true; return (x+1)%256; }
   st.n--; return x;
  }
  return x.map(c=>flipNth(c,st));
 }
 function compileBytes(src){
  const b=enc.encode(src);new Uint8Array(e.memory.buffer).set(b,SP);
  const tc=e.kh_tokenize(SP,b.length,TP,TOK);
  const cc=e.kh_parse(SP,b.length,TP,tc,BP,CODE);
  if(!cc)throw Error('user parse '+e.kh_parse_error_pos());
  const view=new DataView(e.memory.buffer);
  const raw=[]; for(let i=0;i<cc;i++) raw.push([view.getUint32(BP+i*12,true),view.getUint32(BP+i*12+4,true),view.getUint32(BP+i*12+8,true)]);
  const enc2=new TextEncoder(); const byteToChar=new Map(); let ci=0, bi=0;
  for(const ch of src){ byteToChar.set(bi,ci); bi+=enc2.encode(ch).length; ci++; } byteToChar.set(bi,ci);
  const btc=(x)=>{ if(byteToChar.has(x)) return byteToChar.get(x); let best=0; for(const [k,v] of byteToChar) if(k<=x) best=v; return best; };
  const triples=raw.map(([op,st,len])=> (op===19||op===22||op===24||op===50) ? [op,st,len] : [op, btc(st), btc(st+len)-btc(st)]);
  const bcLit='['+triples.map(t=>'['+t.join(',')+']').join(',')+']';
  const out=bootstrapRun(kh+'\nب. ش. ترجم_إلى_واسم['+bcLit+', '+lit(src)+']');
  if(out.includes('خطأ|')) throw Error('compile:'+out);
  const parsed=JSON.parse(out);
  const bytes=new Uint8Array(flat(parsed[0]));
  if(!(bytes[0]===0&&bytes[1]===97&&bytes[2]===115&&bytes[3]===109)) throw Error('bad wasm magic');
  return parsed[0];
 }
 const tests=[
  ['قسم عادي','wasm','ب. 10 قسم 2',null],
  ['قسم على صفر','wasm','ب. 10 قسم 0',null],
  ['باقي على صفر','wasm','ب. 10 باقي 0',null],
  ['باقي عادي','wasm','ب. 10 باقي 3',null],
  ['قسم مقسوم متغير على صفر','wasm','ن.س @ 10\nب. #س قسم 0',null],
  ['قسم قاسم متغير صفر','wasm','ن.س @ 0\nب. 10 قسم #س',null],
  ['INT_MIN قسم -1','wasm','ن.س @ 0 نقص 2147483647 نقص 1\nن.م @ 0 نقص 1\nب. #س قسم #م',null],
  ['INT_MIN باقي -1 يساوي صفر','wasm','ن.س @ 0 نقص 2147483647 نقص 1\nن.م @ 0 نقص 1\nب. #س باقي #م',null],
  ['قسم بعد تعريف متغير لاحق لا يفسد المتغير','wasm','ب. 10 قسم 2\nن.س @ 7\nب. #س زاد 1',null],
  ['متغير وضرب','wasm','ن.س @ 5\nب. #س ضرب 3',null],
  ['قسمة مرتين متتاليتين','wasm','ب. 100 قسم 5 قسم 2',null],
  ['قسمة ثم صفر في الثانية','wasm','ب. 100 قسم 5 قسم 0',null],
  ['شرط صحيح ينفذ فرعه','wasm','ن.س @ 10\nن.ص @ 0\nق. #س > 5 : { ن.ص @ 99 }\nب. #ص',null],
  ['شرط خاطئ يتخطى فرعه','wasm','ن.س @ 3\nن.ص @ 0\nق. #س > 5 : { ن.ص @ 99 }\nب. #ص',null],
  ['رسالة خطأ 3','kh','ب. ش. رسالة_خطأ[3]','خطأ|القسمة على صفر'],
  ['رسالة خطأ 30','kh','ب. ش. رسالة_خطأ[30]','خطأ|تجاوز نطاق العدد الصحيح'],
  ['رسالة خطأ 26','kh','ب. ش. رسالة_خطأ[26]','خطأ|نص غير مغلق'],
  ['اصنع خطأ مع تفصيل','kh','ب. ش. اصنع_خطأ[1, "س"]','[خطأ|متغير غير معرّف: س, 1]'],
  ['مجزئ نص غير مغلق','kh',"ب. ش. حلل['ب. \"نص']",'[كلمة:ب, رمز:., خطأ|نص غير مغلق]'],
  ['مجزئ نص مغلق بلا رمز زائد','kh',"ب. ش. حلل['ب. \"نص\"']",'[كلمة:ب, رمز:., نص:"نص"]'],
  ['مجزئ نص مغلق ثم كلمة','kh',"ب. ش. حلل['ب. \"نص\" زاد 1']",'[كلمة:ب, رمز:., نص:"نص", كلمة:زاد, عدد:1]'],
  ['محلل ينقل خطأ المجزئ','kh','ب. ش. تعبير_ذري[["خطأ|نص غير مغلق"], 0]','خطأ|نص غير مغلق'],
 ];
 const corrupt = process.env.CORRUPT ? process.env.CORRUPT.split(':').map(Number) : null;
 const names=[], expectedParts=[], actualParts=[], exceptions=[], info=[];
 for(let ti=0; ti<tests.length; ti++){
   const [name, kind, src, exp] = tests[ti];
   names.push(name);
   if(kind==='wasm'){
     expectedParts.push('#ذهبي'+ti);
     try{
       let bytes=compileBytes(src);
       if(corrupt && corrupt[0]===ti){
         const st={n:corrupt[1], done:false};
         bytes=flipNth(bytes, st);
         if(!st.done) throw Error('corrupt index out of range');
       }
       actualParts.push(JSON.stringify(bytes));
       info.push({name, kind, producedBytes: flat(bytes).length});
     }catch(err){
       exceptions.push(name+': '+err.message);
       actualParts.push('[-1]');
       info.push({name, kind, error: err.message});
     }
   } else {
     expectedParts.push(lit(exp));
     try{
       const a=bootstrapRun(kh+'\n'+src);
       actualParts.push(lit(a));
       info.push({name, kind, got: a});
     }catch(err){
       exceptions.push(name+': '+err.message);
       actualParts.push(lit('استثناء'));
       info.push({name, kind, error: err.message});
     }
   }
 }
 const program=fahs+'\n'+zahabi+'\nن.أسماء @ ['+names.map(lit).join(', ')+']\nن.متوقع @ ['+expectedParts.join(', ')+']\nن.فعلي @ ['+actualParts.join(', ')+']\nب. ش. شغل_الفحص[#أسماء, #متوقع, #فعلي]';
 const out=bootstrapRun(kh+'\n'+program);
 const lines=out.split('\n');
 const last=JSON.parse(lines[lines.length-1]);
 const passed=last[0], total=last[1];
 const failedNames=lines.slice(0,-1);
 const results=info.map(it=>{
   const ok=!failedNames.includes(it.name);
   if(it.kind==='wasm'){
     return {name: it.name, expect: 'بايتات ذهبية', got: it.error ? ('خطأ ترجمة: '+it.error) : ('بايتات منتجة: '+it.producedBytes+' بايت, '+(ok?'مطابقة':'مخالفة')), passed: ok};
   }
   return {name: it.name, expect: tests.find(t=>t[0]===it.name)[3], got: it.got!==undefined ? it.got : ('خطأ: '+it.error), passed: ok};
 });
 const report={stage:'phase2-bytes',total,passed,allPassed:passed===total,failed:failedNames,exceptions,results};
 fs.writeFileSync(path.join(__dirname,'errors-fix-test-report.json'),JSON.stringify(report,null,2));
 console.log(JSON.stringify(report,null,2));
 if(!report.allPassed)process.exit(1);
})().catch(e=>{console.error(e.stack||String(e));process.exit(1);});
