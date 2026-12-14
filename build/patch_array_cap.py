import sys
# v0.86 dynamic list storage - corrected.
# Fixes on top of the previous version:
#   - the descriptor records whether its storage is malloc'd (owned), instead of
#     inferring it from cap>64
#   - the per-execute reset frees malloc'd blocks before rebinding the arena
#     slices, so kh_execute no longer leaks
#   - a static assert makes the arena size a compile-time guarantee
#   - kh_array_arena_used is gone: it was written and never read
# The integer fast path is deliberately NOT part of this patch: it changed
# integer literals and integer arithmetic from decimal to double, which is a
# number-model change, not an optimisation. It belongs in its own patch with an
# equivalence test.
src, n, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
text = open(src, encoding="utf-8").read()
def rep(old, new, cnt=1):
    global text
    assert old in text, "missing: " + old[:90]
    text = text.replace(old, new, cnt)
rep("#include <stddef.h>", "#include <stddef.h>\n#include <stdlib.h>")
rep("typedef struct { uint32_t count; KhValue items[64]; } KhArray;",
    "typedef struct { uint32_t count; uint32_t cap; KhValue *items; uint8_t owned; } KhArray;")
rep("static KhArray arrays[256];",
    "static KhArray arrays[KH_ARRAY_COUNT];\n"
    "static KhValue kh_array_arena[524288];\n"
    "_Static_assert((uint64_t)KH_ARRAY_COUNT*64u<=(uint64_t)524288u,"
    "\"KH_ARRAY_COUNT*64 overflows kh_array_arena\");")
rep("static uint32_t vsp, var_count, runtime_error;",
    "static uint32_t vsp, var_count, runtime_error;\n"
    "static int kh_array_reserve(KhArray *a,uint32_t need){"
    "if(need<=a->cap)return 1;"
    "uint32_t nc=a->cap?a->cap:64;while(nc<need){if(nc>524288){nc=need;break;}nc*=2;}"
    "KhValue *ni=(KhValue*)malloc((size_t)nc*sizeof(KhValue));"
    "if(!ni){runtime_error=15;return 0;}"
    "for(uint32_t i=0;i<a->count;i++)ni[i]=a->items[i];"
    "if(a->owned)free(a->items);"
    "a->items=ni;a->cap=nc;a->owned=1;return 1;}")
text = text.replace("array_count>=256", "array_count>=KH_ARRAY_COUNT")
rep("static uint8_t KH_HEAP[65536];", "static uint8_t KH_HEAP[4194304];")
rep("u.kind==KH_UNDO_ARRAY_COUNT&&u.object_id<256", "u.kind==KH_UNDO_ARRAY_COUNT&&u.object_id<KH_ARRAY_COUNT")
rep("u.kind==KH_UNDO_ARRAY_VALUE&&u.object_id<256&&u.index<64",
    "u.kind==KH_UNDO_ARRAY_VALUE&&u.object_id<KH_ARRAY_COUNT&&u.index<arrays[u.object_id].count")
rep("if(id>=array_count||arrays[id].count>=64){runtime_error=15;return 0;}",
    "if(id>=array_count){runtime_error=15;return 0;}"
    "if(!kh_array_reserve(&arrays[id],arrays[id].count+1))return 0;")
rep("if(arrays[a.start].count>=64){runtime_error=15;break;}","")
rep("KhArray*dst=&arrays[array_count];dst->count=(uint32_t)(hi-lo);",
    "KhArray*dst=&arrays[array_count];dst->count=(uint32_t)(hi-lo);"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
rep("KhArray*src=&arrays[a.start];KhArray*dst=&arrays[array_count];dst->count=src->count;",
    "KhArray*src=&arrays[a.start];KhArray*dst=&arrays[array_count];dst->count=src->count;"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
rep("KhArray*dst=&arrays[out_id];dst->count=0;if(a.type==3&&a.start<out_id){KhArray*src=&arrays[a.start];dst->count=src->count;",
    "KhArray*dst=&arrays[out_id];dst->count=0;if(a.type==3&&a.start<out_id){KhArray*src=&arrays[a.start];dst->count=src->count;"
    "if(!kh_array_reserve(dst,dst->count)){runtime_error=15;break;}")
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
rep("if(arrays[out].count>=64){runtime_error=15;break;}arrays[out].items[arrays[out].count++]",
    "if(!kh_array_reserve(&arrays[out],arrays[out].count+1)){runtime_error=15;break;}"
    "arrays[out].items[arrays[out].count++]")
text = text.replace(
  "if(dst->count+src->count>64){runtime_error=15;break;}",
  "if(!kh_array_reserve(dst,dst->count+src->count)){runtime_error=15;break;}")
text = text.replace(
  "if(dst->count>=64){runtime_error=15;break;}dst->items[dst->count++]=q;",
  "if(!kh_array_reserve(dst,dst->count+1)){runtime_error=15;break;}dst->items[dst->count++]=q;")
text = text.replace(
  "if(dst->count>=64){runtime_error=15;break;}\n     dst->items[dst->count++]=q;",
  "if(!kh_array_reserve(dst,dst->count+1)){runtime_error=15;break;}\n     dst->items[dst->count++]=q;")
rep("array_count=0;object_count=0;runtime_error=0;",
    "for(uint32_t ai=0;ai<KH_ARRAY_COUNT;ai++)if(arrays[ai].owned){free(arrays[ai].items);arrays[ai].owned=0;}"
    "array_count=0;object_count=0;runtime_error=0;"
    "for(uint32_t ai=0;ai<KH_ARRAY_COUNT;ai++){arrays[ai].count=0;arrays[ai].cap=64;"
    "arrays[ai].items=&kh_array_arena[ai*64];}")
if "#define KH_ARRAY_COUNT" not in text:
    text = "#define KH_ARRAY_COUNT %d\n" % n + text
assert "items[64]" not in text.split("KhObject")[0]
open(out, "w", encoding="utf-8").write(text)
print("patched %s -> %s KH_ARRAY_COUNT=%d reserve=%d" %
      (src, out, n, text.count("kh_array_reserve")))
