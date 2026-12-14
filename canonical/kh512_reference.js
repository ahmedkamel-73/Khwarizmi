// KH-512 v0.4 - الجملة الكاملة هي الأساس، و"الجملة الأم" اسمها لا مدخلها.
const S = "الكلمة هي الأصل، والترتيب هو الدليل، والعودة هي الإثبات";
const SEP = 0x2016, MOD = 32749;
function rot1(x){ return x.length ? x.slice(1).concat(x[0]) : x; }
function rot2(x){ if (x.length < 2) return x; const y = x.slice(-2).concat(x.slice(0, -2)); return [y[1], y[0]].concat(y.slice(2)); }
function rot3(x){ const y = x.slice().reverse(); return y.length ? y.slice(1).concat(y[0]) : y; }
const ROTS = {1: rot1, 2: rot2, 3: rot3};
function identifier(){ const seq = rot3(rot2(rot1([...S].map(c => c.codePointAt(0)))));
  return seq.filter(c => (c >= 1569 && c <= 1610) || (c >= 48 && c <= 57)).slice(0, 32).map(c => String.fromCodePoint(c)).join(''); }
function mix(X){ const n = X.length, third = Math.floor(n / 3);
  for (let r = 0; r < 9; r++) X = X.map((v, j) => (v * 31 + X[(j + 1) % n] * X[(j + third) % n] + X[(j + 1) % n] + j) % MOD);
  return X; }
function fingerprint(Tcodes, N, P){
  const m = ((N - 1) % 3) + 1;
  const Sm = ROTS[m]([...S].map(c => c.codePointAt(0)));
  const W = Sm.concat([SEP], Tcodes, [SEP], [...String(N)].map(c => c.codePointAt(0)), [SEP], [...P].map(c => c.codePointAt(0)));
  const X = mix(W); let acc = new Array(128).fill(0);
  X.forEach((x, j) => { acc[j % 128] = (acc[j % 128] * 31 + x * x + j) % MOD; });
  for (let p = 0; p < 9; p++) acc = acc.map((v, j) => (v * 31 + acc[(j + 1) % 128] * acc[(j + 64) % 128] + acc[(j + 1) % 128] + j) % MOD);
  return { hash: acc.map(a => (Math.floor(a / 2046) % 16).toString(16)).join(''), method: m };
}
function chain(files){ let prev = "0"; const out = {};
  files.forEach((f, i) => { const r = fingerprint([...f.data], i + 1, prev); out[f.name] = { kh512: r.hash, rotation_method: r.method, previous: prev }; prev = r.hash; });
  return out; }
module.exports = { fingerprint, chain, identifier };
