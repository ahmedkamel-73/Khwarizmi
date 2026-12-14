// تحقق: يعيد حساب سلسلة KH-512 v0.4 و SHA-256 لكل ملف في البيان ويقارن.
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const ref=require('./kh512_reference.js');
const root=path.join(__dirname,'..');
const man=JSON.parse(fs.readFileSync(path.join(root,'MANIFEST-KH512.json'),'utf8'));
const names=Object.keys(man);
const files=names.map(name=>({name:name,data:fs.readFileSync(path.join(root,name))}));
const got=ref.chain(files);
let bad=0;
for(const name of names){
  const sha=crypto.createHash('sha256').update(fs.readFileSync(path.join(root,name))).digest('hex');
  const ok=sha===man[name].sha256&&got[name].kh512===man[name].kh512&&got[name].rotation_method===man[name].rotation_method&&got[name].previous===man[name].previous;
  if(!ok)bad++;
  console.log((ok?'OK  ':'FAIL')+' '+name);
}
console.log(bad?('فشل: '+bad+' ملف'):'السلسلة سليمة: كل بصمة تحمل التي قبلها');
process.exit(bad?1:0);
