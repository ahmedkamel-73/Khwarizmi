// تحقق-انتقالي v0.2: يعيد حساب السلسلة كلها بالترتيب ويقارن العمودين، ويتحقق من قسم النقل kh512_port. أداة انتقالية فقط.
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const ref = require('./kh512_reference.js');
const oldMan = JSON.parse(fs.readFileSync(path.join(__dirname, 'MANIFEST.json'), 'utf8')).files;
const tr = JSON.parse(fs.readFileSync(path.join(__dirname, 'MANIFEST-KH512.json'), 'utf8'));
const files = [];
for (const name of tr.order) {
  files.push({ name: name, data: fs.readFileSync(path.join(__dirname, name)) });
}
const got = ref.chain(files);
let ok = true;
for (const name of tr.order) {
  const sha = crypto.createHash('sha256').update(fs.readFileSync(path.join(__dirname, name))).digest('hex');
  const good = sha === oldMan[name] && sha === tr.files[name].sha256 && got[name].kh512 === tr.files[name].kh512 && got[name].rotation_method === tr.files[name].rotation_method && got[name].previous === tr.files[name].previous;
  console.log((good ? 'OK  ' : 'FAIL ') + name + ' (دوران ' + got[name].rotation_method + ')');
  if (!good) ok = false;
}
const port = tr.kh512_port;
const portData = fs.readFileSync(path.join(__dirname, 'kh512.kh'));
const portSha = crypto.createHash('sha256').update(portData).digest('hex');
const portFp = ref.fingerprint([...portData], port.chain_movement, port.previous);
const portTv = ref.fingerprint([1571], 1, '0');
const portGood = portSha === port.sha256 && portFp.hash === port.kh512 && portFp.method === port.rotation_method && portTv.hash === port.test_vector && portData.toString('utf8').includes('باقي_ثلث') && portData.toString('utf8').includes('جديد_ثالث') && !portData.toString('utf8').includes('اقرأ') && port.run_matches_python_reference === true;
console.log((portGood ? 'OK  ' : 'FAIL ') + 'kh512.kh (نقل، حركة ' + port.chain_movement + ', دوران ' + port.rotation_method + ')');
if (!portGood) ok = false;
console.log(ok ? 'العمودان مطابقان والسلسلة سليمة: كل بصمة تحمل التي قبلها' : 'فشل انتقالي');
process.exit(ok ? 0 : 1);
