import sys, re
# Correct fix (v0.85): Khwarizmi arrays are CHUNKED - each KhArray holds 64 items,
# and a big list is an outer array pointing at chunk arrays.
# The old patch wrongly grew the CHUNK to 32768, so every one of the 256 arrays
# reserved 32768 slots even when empty -> ~477 MB of BSS.
# This patch keeps chunk size 64 and grows only:
#   - chunk COUNT: arrays[256] -> arrays[KH_ARRAY_COUNT=4096]  (17000 items need 266 chunks)
#   - number heap: KH_HEAP 64KB -> 1MB (17000 multi-digit numbers need ~85KB of text)
# Total static footprint stays ~8 MB.
src, n, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
text = open(src, encoding="utf-8").read()
assert "typedef struct { uint32_t count; KhValue items[64]; } KhArray;" in text, "KhArray chunk size must stay 64"
assert "static uint8_t KH_HEAP[65536];" in text
text = text.replace("static KhArray arrays[256];", "static KhArray arrays[KH_ARRAY_COUNT];")
text = re.sub(r"array_count>=256", "array_count>=KH_ARRAY_COUNT", text)
text = text.replace("static uint8_t KH_HEAP[65536];", "static uint8_t KH_HEAP[1048576];")
if "#define KH_ARRAY_COUNT" not in text:
    text = "#define KH_ARRAY_COUNT %d\n" % n + text
open(out, "w", encoding="utf-8").write(text)
print("patched %s -> %s KH_ARRAY_COUNT=%d chunks=%d heap=1MB" % (src, out, n, text.count("KH_ARRAY_COUNT")))
