// تشغيل_التحقق: يمرر كل حركة إلى خوارزمي (بصمة + مقارنة)، ويسلسل ببصمة خوارزمي المحسوبة.
// المحمل يفعل شيئين فقط: يقرأ المدخلات ويطبع النتيجة. الحساب والمقارنة خوارزمي.
// الجملة الأم ثابتة لكل الحركات (من test_kh512.kh). النص هو نص الحركة.
// للسلسلة الحقيقية: السابقة الكاملة 128 رمزا تتجاوز سقف 64، فيُستخدم هنا إثبات منطق بسابقة مختصرة (2) حتى يُعاد بناء wasm.
const fs = require('fs'), path = require('path');
(async () => {
  const wasm = fs.readFileSync(path.join(__dirname, 'khwarizmi_core.wasm'));
  const { instance } = await WebAssembly.instantiate(wasm, {});
  const e = instance.exports;
  const mem = new Uint8Array(e.memory.buffer), enc = new TextEncoder(), dec = new TextDecoder();
  const SP = 32768, TP = 200000, BP = 500000, OP = 1048576, TOK = 32768, CODE = 32768, OUTCAP = 262144;
  function run(program) {
    const b = enc.encode(program); mem.set(b, SP);
    const tc = e.kh_tokenize(SP, b.length, TP, TOK);
    const cc = e.kh_parse(SP, b.length, TP, tc, BP, CODE);
    if (!cc) throw Error('parse ' + e.kh_parse_error_pos());
    const outLen = e.kh_execute(SP, b.length, BP, cc, OP, OUTCAP);
    if (e.kh_last_error()) throw Error('runtime ' + e.kh_last_error());
    return dec.decode(mem.slice(OP, OP + Math.min(outLen, OUTCAP))).replace(/\n$/, '');
  }
  const kh512 = fs.readFileSync(path.join(__dirname, 'kh512.kh'), 'utf8');
  const tahq = fs.readFileSync(path.join(__dirname, 'تحقق.kh'), 'utf8');
  const MOTHER = [1575, 1604, 1603, 1604, 1605, 1577, 32, 1607, 1610, 32, 1575, 1604, 1571, 1589, 1604, 1548, 32, 1608, 1575, 1604, 1578, 1585, 1578, 1610, 1576, 32, 1607, 1608, 32, 1575, 1604, 1583, 1604, 1610, 1604, 1548, 32, 1608, 1575, 1604, 1593, 1608, 1583, 1577, 32, 1607, 1610, 32, 1575, 1604, 1573, 1579, 1576, 1575, 1578];
  const spec = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  let prevFull = spec.first_previous;
  let allOk = true;
  for (const mv of spec.movements) {
    const prevForKh = spec.truncate_previous ? prevFull.slice(0, spec.truncate_previous) : prevFull;
    const prevCodes = [...prevForKh].map(c => c.codePointAt(0));
    const driver = 'ن.جملة @ [' + MOTHER.join(', ') + ']\n' +
      'ن.نص @ [' + mv.codes.join(', ') + ']\n' +
      'ن.رقم @ ' + mv.number + '\n' +
      'ن.سابقة @ [' + prevCodes.join(', ') + ']\n' +
      'ن.متوقعة @ "' + mv.expected + '"\n' +
      'ن.ناتج @ ش. تحقق_حركة[#جملة, #نص, #رقم, #سابقة, #متوقعة]\n' +
      'ب. #ناتج[0]\n' +
      'ب. #ناتج[1]\n';
    const out = run(kh512 + '\n' + tahq + '\n' + driver);
    const lines = out.split('\n');
    const computed = lines[0] || '';
    const flag = (lines[1] || '').trim();
    const ok = flag === '1' && computed === mv.expected;
    console.log((ok ? 'OK  ' : 'FAIL ') + 'حركة ' + mv.number + ' (خوارزمي: ' + computed.slice(0, 12) + '...، متطابقة=' + flag + ')');
    if (!ok) allOk = false;
    prevFull = computed;
  }
  console.log(allOk ? 'السلسلة سليمة: الحساب والمقارنة خوارزمي' : 'فشل في السلسلة');
  process.exit(allOk ? 0 : 1);
})().catch(e => { console.error(e.stack || String(e)); process.exit(1); });
