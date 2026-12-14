import sys, re
# v0.86: real dynamic list storage, growth by malloc/free.
# Each KhArray descriptor points into one arena. Every descriptor starts with a
# 64-value slice (so all existing small-list code is unchanged); when a list
# grows past its slice, kh_array_reserve bump-allocates a bigger block from the
# arena and copies. No list reserves 32768 slots, and no list is capped at 64.
src, n, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
text = open(src, encoding="utf-8").read()
def rep(old, new, cnt=1):
    global text
    assert old in text, "missing: " + old[:90]
    text = text.replace(old, new, cnt)
rep("#include <stddef.h>", "#include <stddef.h>\n#include <stdlib.h>")
# 1) descriptor: inline items[64] -> pointer + capacity
rep("typedef struct { uint32_t count; KhValue items[64]; } KhArray;",
    "typedef struct { uint32_t count; uint32_t cap; KhValue *items; } KhArray;")
rep("static KhArray arrays[256];",
    "static KhArray arrays[KH_ARRAY_COUNT];\n"
    "static KhValue kh_array_arena[524288];\n"
    "static uint32_t kh_array_arena_used;")
# 2) reserve/grow, inserted after runtime_error exists
rep("static uint32_t vsp, var_count, runtime_error;",
    "static uint32_t vsp, var_count, runtime_error;\n"
    "static int kh_array_reserve(KhArray *a,uint32_t need){"
    "if(need<=a->cap)return 1;"
    "uint32_t nc=a->cap?a->cap:64;while(nc<need){if(nc>524288){nc=need;break;}nc*=2;}"
    "KhValue *ni=(KhValue*)malloc((size_t)nc*sizeof(KhValue));"
    "if(!ni){runtime_error=15;return 0;}"
    "for(uint32_t i=0;i<a->count;i++)ni[i]=a->items[i];"
    "if(a->cap>64)free(a->items);"
    "a->items=ni;a->cap=nc;return 1;}")
# 3) more descriptors + bigger text heap
text = text.replace("array_count>=256", "array_count>=KH_ARRAY_COUNT")
rep("static uint8_t KH_HEAP[65536];", "static uint8_t KH_HEAP[4194304];")
# undo bounds follow descriptor count (array undo only; object undo stays 256)
rep("u.kind==KH_UNDO_ARRAY_COUNT&&u.object_id<256", "u.kind==KH_UNDO_ARRAY_COUNT&&u.object_id<KH_ARRAY_COUNT")
rep("u.kind==KH_UNDO_ARRAY_VALUE&&u.object_id<256&&u.index<64",
    "u.kind==KH_UNDO_ARRAY_VALUE&&u.object_id<KH_ARRAY_COUNT&&u.index<arrays[u.object_id].count")
# 4) append grows instead of failing at 64
rep("if(id>=array_count||arrays[id].count>=64){runtime_error=15;return 0;}",
    "if(id>=array_count){runtime_error=15;return 0;}"
    "if(!kh_array_reserve(&arrays[id],arrays[id].count+1))return 0;")
rep("if(arrays[a.start].count>=64){runtime_error=15;break;}","")
# 5) copies of a big list reserve destination first: slice, sort/reverse, values
rep("KhArray*dst=&arrays[array_count];dst->count=(uint32_t)(hi-lo);",
    "KhArray*dst=&arrays[array_count];dst->count=(uint32_t)(hi-lo);"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
rep("KhArray*src=&arrays[a.start];KhArray*dst=&arrays[array_count];dst->count=src->count;",
    "KhArray*src=&arrays[a.start];KhArray*dst=&arrays[array_count];dst->count=src->count;"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
rep("KhArray*dst=&arrays[out_id];dst->count=0;if(a.type==3&&a.start<out_id){KhArray*src=&arrays[a.start];dst->count=src->count;",
    "KhArray*dst=&arrays[out_id];dst->count=0;if(a.type==3&&a.start<out_id){KhArray*src=&arrays[a.start];dst->count=src->count;"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
# filter/map identity copy
text = text.replace(
  "arrays[output].count=arrays[source].count;for(uint32_t fi=0;",
  "arrays[output].count=arrays[source].count;"
  "if(!kh_array_reserve(&arrays[output],arrays[output].count)){runtime_error=15;break;}"
  "for(uint32_t fi=0;")
text = text.replace(
  "arrays[output].count=arrays[source].count;for(uint32_t mi=0;",
  "arrays[output].count=arrays[source].count;"
  "if(!kh_array_reserve(&arrays[output],arrays[output].count)){runtime_error=15;break;}"
  "for(uint32_t mi=0;")
# filter/map per-item output grows
rep("if(arrays[out].count>=64){runtime_error=15;break;}arrays[out].items[arrays[out].count++]",
    "if(!kh_array_reserve(&arrays[out],arrays[out].count+1)){runtime_error=15;break;}"
    "arrays[out].items[arrays[out].count++]")
# 6) merge grows instead of failing past 64 total
text = text.replace(
  "if(dst->count+src->count>64){runtime_error=15;break;}",
  "if(!kh_array_reserve(dst,dst->count+src->count)){runtime_error=15;break;}")
text = text.replace(
  "if(dst->count>=64){runtime_error=15;break;}dst->items[dst->count++]=q;",
  "if(!kh_array_reserve(dst,dst->count+1)){runtime_error=15;break;}dst->items[dst->count++]=q;")
text = text.replace(
  "if(dst->count>=64){runtime_error=15;break;}\n     dst->items[dst->count++]=q;",
  "if(!kh_array_reserve(dst,dst->count+1)){runtime_error=15;break;}\n     dst->items[dst->count++]=q;")
# 7) reset: give every descriptor its 64-value slice, growth region after them
rep("array_count=0;object_count=0;runtime_error=0;",
    "array_count=0;object_count=0;runtime_error=0;"
    "kh_array_arena_used=KH_ARRAY_COUNT*64;"
    "for(uint32_t ai=0;ai<KH_ARRAY_COUNT;ai++){arrays[ai].count=0;arrays[ai].cap=64;"
    "arrays[ai].items=&kh_array_arena[ai*64];}")
if "#define KH_ARRAY_COUNT" not in text:
    text = "#define KH_ARRAY_COUNT %d\n" % n + text
assert "items[64]" not in text.split("KhObject")[0]
open(out, "w", encoding="utf-8").write(text)
print("patched %s -> %s KH_ARRAY_COUNT=%d reserve=%d arena=524288 heap=4MB" %
      (src, out, n, text.count("kh_array_reserve")))
