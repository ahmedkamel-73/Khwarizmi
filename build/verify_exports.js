// Usage: node verify_exports.js khwarizmi_core.wasm
const fs = require('fs');
const expected = ["kh_tokenize","kh_command_count","kh_command_opcode","kh_command_name_ptr","kh_command_name_length","kh_parse","kh_parse_error_pos","kh_abi_version","kh_execute","kh_decimal_sqrt","kh_decimal_unary","kh_decimal_error","kh_decimal_eval","kh_decimal_format_fixed","kh_decimal_transcendental","kh_decimal_power_int","kh_decimal_mod","kh_last_error","kh_execute_postfix","kh_execute_ast","kh_decimal_compare","kh_decimal_version"];
(async () => {
  const bytes = fs.readFileSync(process.argv[2] || 'khwarizmi_core.wasm');
  const mod = await WebAssembly.compile(bytes);
  const names = WebAssembly.Module.exports(mod).map(e => e.name);
  console.log('exports:', names.join(','));
  const missing = expected.filter(n => !names.includes(n));
  if (!names.includes('memory')) missing.push('memory');
  if (missing.length) { console.error('MISSING:', missing.join(',')); process.exit(1); }
  console.log('OK: all exports present');
})().catch(e => { console.error(e.stack || String(e)); process.exit(1); });
