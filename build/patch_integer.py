import sys
# Integer fast path - separate from array storage.
# Bounded integers (abs <= 9e12, the display limit of out_number) are kept as
# type-1 numbers instead of decimal heap text. Outside the bound, and for
# division and negative modulo, the decimal path is unchanged.
src, out = sys.argv[1], sys.argv[2]
text = open(src, encoding="utf-8").read()
def rep(old, new):
    global text
    assert old in text, "missing: " + old[:90]
    text = text.replace(old, new, 1)
# helper: read a bounded integer from type-1 or decimal-text value
rep("static int kh_decimal_binary_value",
    "static int kh_int_value(KhValue v,int64_t *out){"
    "if(v.type==1){double d=v.number;"
    "if(d>=-9000000000000.0&&d<=9000000000000.0&&(double)(int64_t)d==d){*out=(int64_t)d;return 1;}return 0;}"
    "if(v.type!=9)return 0;const uint8_t *p;uint32_t n;char tmp[512];"
    "if(!kh_decimal_text(v,tmp,sizeof(tmp),&p,&n))return 0;"
    "uint32_t i=0;int neg=0;if(n&&p[0]==45){neg=1;i=1;}"
    "if(i>=n)return 0;int64_t x=0;"
    "for(;i<n;i++){if(p[i]<48||p[i]>57)return 0;if(x>900000000000LL)return 0;x=x*10+(p[i]-48);}"
    "if(x>9000000000000LL)return 0;*out=neg?-x:x;return 1;}\n"
    "static int kh_decimal_binary_value")
# arithmetic: add/sub/mul/mod on bounded integers, result re-checked
old = "case BC_ADD:case BC_SUB:case BC_MUL:case BC_DIV:case BC_MOD:if(!pop(&b)||!pop(&a))break;if(!kh_numeric_value(a)||!kh_numeric_value(b)){runtime_error=2;break;}"
new = old + ("{int64_t ia,ib;if(code!=BC_DIV&&kh_int_value(a,&ia)&&kh_int_value(b,&ib)){"
    "int64_t r=0;int ok=1;"
    "if(code==BC_ADD)r=ia+ib;else if(code==BC_SUB)r=ia-ib;"
    "else if(code==BC_MUL){int64_t aa=ia<0?-ia:ia;if(aa!=0&&(ib>9000000000000LL/aa||ib<-9000000000000LL/aa))ok=0;else r=ia*ib;}"
    "else{if(ib<=0||ia<0)ok=0;else r=ia%ib;}"
    "if(ok&&r>=-9000000000000LL&&r<=9000000000000LL){v=(KhValue){1,0,0,(double)r};push(v);break;}}}")
rep(old, new)
# integer literals within bound: no heap text per execution
old2 = "if(n>sizeof(KH_HEAP)-KH_HEAP_LEN)return 0;uint32_t at=KH_HEAP_LEN;for(uint32_t k=0;k<n;k++)KH_HEAP[KH_HEAP_LEN++]=text[k];*out=(KhValue){9,at,n,0};return 1;"
new2 = ("{int is_int=1;for(uint32_t k=0;k<n;k++)if(text[k]<48||text[k]>57)is_int=0;"
    "if(is_int&&n<=13){double d=0;for(uint32_t k=0;k<n;k++)d=d*10+(text[k]-48);"
    "if(d<=9000000000000.0){*out=(KhValue){1,0,0,d};return 1;}}}" + old2)
rep(old2, new2)
open(out, "w", encoding="utf-8").write(text)
print("patched %s -> %s int_value=%d" % (src, out, text.count("kh_int_value")))
