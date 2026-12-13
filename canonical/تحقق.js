const fs=require('fs'),path=require('path'),crypto=require('crypto');
const man=JSON.parse(fs.readFileSync(path.join(__dirname,'MANIFEST.json'),'utf8'));
let bad=0;
for(const [name,hash] of Object.entries(man.files)){
  const h=crypto.createHash('sha256').update(fs.readFileSync(path.join(__dirname,name))).digest('hex');
  const ok=h===hash; if(!ok) bad++;
  console.log((ok?'OK  ':'FAIL')+' '+name);
}
console.log(bad?('فشل: '+bad+' ملف'):'كل الملفات مطابقة للبيان');
process.exit(bad?1:0);
