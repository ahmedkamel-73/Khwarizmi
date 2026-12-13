#include <stdint.h>
#include <stddef.h>

#define DL 64u
#define BASE 1000000000u
void *memset(void *p,int v,size_t n){uint8_t*q=(uint8_t*)p;for(size_t i=0;i<n;i++)q[i]=(uint8_t)v;return p;}
void *memmove(void *d,const void *s,size_t n){uint8_t*x=(uint8_t*)d;const uint8_t*y=(const uint8_t*)s;if(x<y){for(size_t i=0;i<n;i++)x[i]=y[i];}else if(x>y){for(size_t i=n;i;i--)x[i-1]=y[i-1];}return d;}
typedef struct { uint32_t n, d[DL]; } Big;
typedef struct { Big c; uint32_t scale; int sign; } Dec;
static uint32_t dec_error;
static void norm(Big *a){while(a->n && !a->d[a->n-1])a->n--;}
static void zero(Big *a){a->n=0;for(uint32_t i=0;i<DL;i++)a->d[i]=0;}
static int cmp(const Big*a,const Big*b){if(a->n!=b->n)return a->n>b->n?1:-1;for(uint32_t i=a->n;i;i--)if(a->d[i-1]!=b->d[i-1])return a->d[i-1]>b->d[i-1]?1:-1;return 0;}
static int add(Big*r,const Big*a,const Big*b){uint64_t carry=0;uint32_t n=a->n>b->n?a->n:b->n;if(n>=DL)return 0;for(uint32_t i=0;i<n;i++){uint64_t x=carry+(i<a->n?a->d[i]:0)+(i<b->n?b->d[i]:0);r->d[i]=(uint32_t)(x%BASE);carry=x/BASE;}r->n=n;if(carry){if(n>=DL)return 0;r->d[r->n++]=(uint32_t)carry;}return 1;}
static void sub(Big*r,const Big*a,const Big*b){int64_t borrow=0;for(uint32_t i=0;i<a->n;i++){int64_t x=(int64_t)a->d[i]-(i<b->n?b->d[i]:0)-borrow;if(x<0){x+=BASE;borrow=1;}else borrow=0;r->d[i]=(uint32_t)x;}r->n=a->n;norm(r);}
static int mul_small(Big*a,uint32_t m){uint64_t c=0;for(uint32_t i=0;i<a->n;i++){uint64_t x=(uint64_t)a->d[i]*m+c;a->d[i]=(uint32_t)(x%BASE);c=x/BASE;}if(c){if(a->n>=DL)return 0;a->d[a->n++]=(uint32_t)c;}return 1;}
static int add_small(Big*a,uint32_t v){uint64_t c=v;uint32_t i=0;while(c&&i<a->n){c+=a->d[i];a->d[i]=(uint32_t)(c%BASE);c/=BASE;i++;}if(c){if(a->n>=DL)return 0;a->d[a->n++]=(uint32_t)c;}else if(!a->n&&v){a->d[0]=v;a->n=1;}return 1;}
static int mul(Big*r,const Big*a,const Big*b){zero(r);if(!a->n||!b->n)return 1;if(a->n+b->n>DL+1)return 0;for(uint32_t i=0;i<a->n;i++){uint64_t carry=0;for(uint32_t j=0;j<b->n;j++){uint32_t k=i+j;if(k>=DL)return 0;uint64_t x=(uint64_t)a->d[i]*b->d[j]+r->d[k]+carry;r->d[k]=(uint32_t)(x%BASE);carry=x/BASE;}uint32_t k=i+b->n;while(carry){if(k>=DL)return 0;uint64_t x=(uint64_t)r->d[k]+carry;r->d[k]=(uint32_t)(x%BASE);carry=x/BASE;k++;}}r->n=a->n+b->n;if(r->n>DL)r->n=DL;norm(r);return 1;}
static int shift_base_add(Big*a,uint32_t v){if(a->n>=DL)return 0;for(uint32_t i=a->n;i;i--)a->d[i]=a->d[i-1];a->d[0]=v;a->n++;norm(a);return 1;}
static int divmod_big(const Big*a,const Big*b,Big*q,Big*rem){if(!b->n)return 0;zero(q);zero(rem);for(uint32_t ii=a->n;ii;ii--){if(!shift_base_add(rem,a->d[ii-1]))return 0;uint32_t lo=0,hi=BASE-1,best=0;while(lo<=hi){uint32_t mid=lo+(hi-lo)/2;Big t=*b;if(!mul_small(&t,mid))return 0;int c=cmp(&t,rem);if(c<=0){best=mid;if(mid==BASE-1)break;lo=mid+1;}else{if(!mid)break;hi=mid-1;}}q->d[ii-1]=best;if(best){Big t=*b;mul_small(&t,best);Big z;sub(&z,rem,&t);*rem=z;}}q->n=a->n;norm(q);return 1;}
static int pow10(Big*a,uint32_t n){for(uint32_t i=0;i<n;i++)if(!mul_small(a,10))return 0;return 1;}
static int parse_dec(Dec*x,const uint8_t*p,uint32_t n){zero(&x->c);x->scale=0;x->sign=1;uint32_t i=0;if(!n)return 0;if(p[i]=='-'||p[i]=='+'){if(p[i]=='-')x->sign=-1;i++;}int dot=0,seen=0;for(;i<n;i++){if(p[i]=='.'&&!dot){dot=1;continue;}if(p[i]<'0'||p[i]>'9')return 0;seen=1;if(!mul_small(&x->c,10)||!add_small(&x->c,p[i]-'0'))return 0;if(dot)x->scale++;}if(!seen||x->scale>100)return 0;if(!x->c.n)x->sign=1;return 1;}
static int align(Dec*a,Dec*b,uint32_t*s){*s=a->scale>b->scale?a->scale:b->scale;if(!pow10(&a->c,*s-a->scale)||!pow10(&b->c,*s-b->scale))return 0;a->scale=b->scale=*s;return 1;}
static int round_to(Dec*x,uint32_t scale){if(x->scale<=scale)return 1;uint32_t drop=x->scale-scale;Big div={0},q={0},r={0};div.d[0]=1;div.n=1;if(!pow10(&div,drop)||!divmod_big(&x->c,&div,&q,&r))return 0;Big twice=r;if(!mul_small(&twice,2))return 0;if(cmp(&twice,&div)>=0&&!add_small(&q,1))return 0;x->c=q;x->scale=scale;if(!x->c.n)x->sign=1;return 1;}
static int calc(uint32_t op,Dec*a,Dec*b,uint32_t scale,Dec*r){r->sign=1;r->scale=scale;zero(&r->c);if(op==1||op==2){if(!align(a,b,&r->scale))return 0;if(op==2)b->sign=-b->sign;if(a->sign==b->sign){if(!add(&r->c,&a->c,&b->c))return 0;r->sign=a->sign;}else{int c=cmp(&a->c,&b->c);if(c>=0){sub(&r->c,&a->c,&b->c);r->sign=a->sign;}else{sub(&r->c,&b->c,&a->c);r->sign=b->sign;}}return round_to(r,scale);}if(op==3){if(!mul(&r->c,&a->c,&b->c))return 0;r->sign=a->sign*b->sign;r->scale=a->scale+b->scale;return round_to(r,scale);}if(op==4){if(!b->c.n)return 0;Big num=a->c,den=b->c;int32_t shift=(int32_t)b->scale+(int32_t)scale-(int32_t)a->scale;if(shift>=0){if(!pow10(&num,(uint32_t)shift))return 0;}else if(!pow10(&den,(uint32_t)(-shift)))return 0;Big rem;if(!divmod_big(&num,&den,&r->c,&rem))return 0;Big twice=rem;if(!mul_small(&twice,2))return 0;if(cmp(&twice,&den)>=0&&!add_small(&r->c,1))return 0;r->sign=a->sign*b->sign;r->scale=scale;if(!r->c.n)r->sign=1;return 1;}return 0;}
static uint32_t write_dec(const Dec*x,uint8_t*out,uint32_t cap){
  uint8_t rev[640];uint32_t n=0;Big t=x->c;
  if(!t.n)rev[n++]='0';
  while(t.n){uint64_t rem=0;for(uint32_t i=t.n;i;i--){uint64_t v=rem*BASE+t.d[i-1];t.d[i-1]=(uint32_t)(v/10);rem=v%10;}norm(&t);rev[n++]=(uint8_t)('0'+rem);}
  uint32_t body=x->scale>=n?x->scale+2:n+1;
  if(!x->scale)body=n;
  uint32_t need=body+(x->sign<0&&x->c.n?1:0);if(need>cap)return 0;
  uint32_t o=0;if(x->sign<0&&x->c.n)out[o++]='-';
  if(!x->scale){for(uint32_t i=n;i;i--)out[o++]=rev[i-1];return o;}
  if(x->scale>=n){out[o++]='0';out[o++]='.';for(uint32_t i=0;i<x->scale-n;i++)out[o++]='0';for(uint32_t i=n;i;i--)out[o++]=rev[i-1];return o;}
  for(uint32_t i=n;i;i--){if(i==x->scale)out[o++]='.';out[o++]=rev[i-1];}return o;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_eval(uint32_t op,uint32_t ap,uint32_t an,uint32_t bp,uint32_t bn,uint32_t scale,uint32_t outp,uint32_t cap){Dec a,b,r;dec_error=0;if(scale>100){dec_error=2;return 0;}if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)||!parse_dec(&b,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}if(!calc(op,&a,&b,scale,&r)){dec_error=op==4&&!b.c.n?4:5;return 0;}uint32_t n=write_dec(&r,(uint8_t*)(uintptr_t)outp,cap);if(!n)dec_error=6;return n;}
__attribute__((visibility("default"))) uint32_t kh_decimal_error(void){return dec_error;}
__attribute__((visibility("default"))) uint32_t kh_decimal_version(void){return 3;}

__attribute__((visibility("default"))) int32_t kh_decimal_compare(uint32_t ap,uint32_t an,uint32_t bp,uint32_t bn){
  Dec a,b;dec_error=0;
  if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)||!parse_dec(&b,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}
  uint32_t scale=a.scale>b.scale?a.scale:b.scale;
  if(!pow10(&a.c,scale-a.scale)||!pow10(&b.c,scale-b.scale)){dec_error=5;return 0;}
  int c=cmp(&a.c,&b.c);
  if(a.sign!=b.sign)return a.sign>b.sign?1:-1;
  return a.sign<0?-c:c;
}

static int round_to_js(Dec*x,uint32_t scale){
  if(x->scale>scale){
    uint32_t drop=x->scale-scale;Big div={0},q={0},r={0};div.d[0]=1;div.n=1;
    if(!pow10(&div,drop)||!divmod_big(&x->c,&div,&q,&r))return 0;
    Big twice=r;if(!mul_small(&twice,2))return 0;int c=cmp(&twice,&div);
    if((x->sign>=0&&c>=0)||(x->sign<0&&c>0))if(!add_small(&q,1))return 0;
    x->c=q;x->scale=scale;
  }else if(x->scale<scale){if(!pow10(&x->c,scale-x->scale))return 0;x->scale=scale;}
  if(!x->c.n)x->sign=1;return 1;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_format_fixed(uint32_t ap,uint32_t an,uint32_t scale,uint32_t outp,uint32_t cap){
  Dec a;dec_error=0;if(scale>100){dec_error=2;return 0;}
  if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)){dec_error=3;return 0;}
  if(!round_to_js(&a,scale)){dec_error=5;return 0;}
  uint32_t n=write_dec(&a,(uint8_t*)(uintptr_t)outp,cap);if(!n)dec_error=6;return n;
}

__attribute__((visibility("default"))) uint32_t kh_decimal_unary(uint32_t op,uint32_t ap,uint32_t an,uint32_t outp,uint32_t cap){
  Dec a;dec_error=0;
  if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)){dec_error=3;return 0;}
  if(op==1){a.sign=1;}
  else if(op==2||op==3||op==4){
    if(op==4){if(!round_to_js(&a,0)){dec_error=5;return 0;}}
    else if(a.scale){
      Big div={0},q={0},r={0};div.d[0]=1;div.n=1;
      if(!pow10(&div,a.scale)||!divmod_big(&a.c,&div,&q,&r)){dec_error=5;return 0;}
      int has_rem=r.n!=0;
      if(has_rem&&((op==2&&a.sign<0)||(op==3&&a.sign>0))&&!add_small(&q,1)){dec_error=5;return 0;}
      a.c=q;a.scale=0;if(!a.c.n)a.sign=1;
    }
  } else {dec_error=7;return 0;}
  uint32_t n=write_dec(&a,(uint8_t*)(uintptr_t)outp,cap);if(!n)dec_error=6;return n;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_mod(uint32_t ap,uint32_t an,uint32_t bp,uint32_t bn,uint32_t outp,uint32_t cap){
  Dec a,b;dec_error=0;
  if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)||!parse_dec(&b,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}
  if(!b.c.n){dec_error=4;return 0;}
  uint32_t scale=a.scale>b.scale?a.scale:b.scale;
  if(!pow10(&a.c,scale-a.scale)||!pow10(&b.c,scale-b.scale)){dec_error=5;return 0;}
  Big q={0},r={0};if(!divmod_big(&a.c,&b.c,&q,&r)){dec_error=5;return 0;}
  Dec out;out.c=r;out.scale=scale;out.sign=a.sign;if(!out.c.n)out.sign=1;
  uint32_t n=write_dec(&out,(uint8_t*)(uintptr_t)outp,cap);if(!n)dec_error=6;return n;
}

static uint32_t div_small_inplace(Big *a,uint32_t d){uint64_t rem=0;for(uint32_t i=a->n;i;i--){uint64_t v=rem*BASE+a->d[i-1];a->d[i-1]=(uint32_t)(v/d);rem=v%d;}norm(a);return (uint32_t)rem;}
static int big_sqrt_floor(const Big *n,Big *root){
  if(!n->n){zero(root);return 1;}
  zero(root);uint32_t k=(n->n+1u)/2u;if(k>=DL)return 0;root->n=k+1u;root->d[k]=1;
  for(uint32_t iter=0;iter<256;iter++){
    Big q={0},rem={0},sum={0};if(!divmod_big(n,root,&q,&rem)||!add(&sum,root,&q))return 0;div_small_inplace(&sum,2);
    if(cmp(&sum,root)>=0)break;*root=sum;
  }
  Big sq={0};if(!mul(&sq,root,root))return 0;
  for(;;){if(cmp(&sq,n)<=0)break;if(!root->n)return 0;sub(root,root,&(Big){.n=1,.d={1}});if(!mul(&sq,root,root))return 0;}
  return 1;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_sqrt(uint32_t ap,uint32_t an,uint32_t outp,uint32_t cap){
  Dec a;dec_error=0;if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)){dec_error=3;return 0;}
  if(a.sign<0){dec_error=7;return 0;}
  Big n=a.c;if(!pow10(&n,200u-a.scale)){dec_error=5;return 0;}
  Big r={0};if(!big_sqrt_floor(&n,&r)){dec_error=5;return 0;}
  Big sq={0},rem={0},threshold=r;if(!mul(&sq,&r,&r)){dec_error=5;return 0;}sub(&rem,&n,&sq);
  if(!add_small(&threshold,1)){dec_error=5;return 0;}
  if(cmp(&rem,&threshold)>=0&&!add_small(&r,1)){dec_error=5;return 0;}
  Dec out;out.c=r;out.scale=100;out.sign=1;uint32_t written=write_dec(&out,(uint8_t*)(uintptr_t)outp,cap);if(!written)dec_error=6;return written;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_power_int(uint32_t ap,uint32_t an,uint32_t bp,uint32_t bn,uint32_t outp,uint32_t cap){
  Dec base,exp;dec_error=0;
  if(!parse_dec(&base,(const uint8_t*)(uintptr_t)ap,an)||!parse_dec(&exp,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}
  if(exp.scale||exp.c.n>1|| (exp.c.n&&exp.c.d[0]>1000u)){dec_error=7;return 0;}
  uint32_t e=exp.c.n?exp.c.d[0]:0;int negative=exp.sign<0;
  Dec result;zero(&result.c);result.c.d[0]=1;result.c.n=1;result.scale=0;result.sign=1;
  while(e){if(e&1u){Dec tmp;if(!calc(3,&result,&base,100,&tmp)){dec_error=5;return 0;}result=tmp;}e>>=1;if(e){Dec tmp;if(!calc(3,&base,&base,100,&tmp)){dec_error=5;return 0;}base=tmp;}}
  if(negative){Dec one;zero(&one.c);one.c.d[0]=1;one.c.n=1;one.scale=0;one.sign=1;Dec tmp;if(!calc(4,&one,&result,100,&tmp)){dec_error=5;return 0;}result=tmp;}
  uint32_t written=write_dec(&result,(uint8_t*)(uintptr_t)outp,cap);if(!written)dec_error=6;return written;
}

/* High-precision transcendental kernel. Internal guard precision: 120 decimal places. */
#define HP_SCALE 120u
static int hp_parse(Dec *x,const char *s){
  zero(&x->c);x->scale=0;x->sign=1;uint32_t i=0;int dot=0,seen=0;
  if(s[i]=='-'||s[i]=='+'){if(s[i]=='-')x->sign=-1;i++;}
  for(;s[i];i++){if(s[i]=='.'&&!dot){dot=1;continue;}if(s[i]<'0'||s[i]>'9')return 0;seen=1;if(!mul_small(&x->c,10)||!add_small(&x->c,(uint32_t)(s[i]-'0')))return 0;if(dot)x->scale++;}
  if(!seen||x->scale>HP_SCALE)return 0;
  if(x->scale<HP_SCALE){if(!pow10(&x->c,HP_SCALE-x->scale))return 0;x->scale=HP_SCALE;}
  if(!x->c.n)x->sign=1;return 1;
}
static int hp_const(Dec*x,const char*s){return hp_parse(x,s);}
static int hp_add(const Dec*a,const Dec*b,Dec*r){Dec x=*a,y=*b;return calc(1,&x,&y,HP_SCALE,r);}
static int hp_sub(const Dec*a,const Dec*b,Dec*r){Dec x=*a,y=*b;return calc(2,&x,&y,HP_SCALE,r);}
static int hp_mul(const Dec*a,const Dec*b,Dec*r){Dec x=*a,y=*b;return calc(3,&x,&y,HP_SCALE,r);}
static int hp_div(const Dec*a,const Dec*b,Dec*r){Dec x=*a,y=*b;return calc(4,&x,&y,HP_SCALE,r);}
static int hp_neg(Dec*x){if(x->c.n)x->sign=-x->sign;return 1;}
static int hp_abs_cmp(const Dec*a,const Dec*b){return cmp(&a->c,&b->c);}
static int hp_one(Dec*x){return hp_const(x,"1");}
static int hp_two(Dec*x){return hp_const(x,"2");}
static int hp_finish(Dec*x,uint8_t*out,uint32_t cap){if(!round_to(x,100))return 0;while(x->scale&&x->c.n){Big q={0},r={0},ten={0};ten.d[0]=10;ten.n=1;if(!divmod_big(&x->c,&ten,&q,&r)||r.n)break;x->c=q;x->scale--;}uint32_t n=write_dec(x,out,cap);return n;}
static int hp_mod_positive(Dec*x,const Dec*m){
  uint32_t scale=x->scale>m->scale?x->scale:m->scale;Big a=x->c,b=m->c,q={0},r={0};
  if(!pow10(&a,scale-x->scale)||!pow10(&b,scale-m->scale)||!divmod_big(&a,&b,&q,&r))return 0;
  x->c=r;x->scale=scale;x->sign=1;return 1;
}
static int hp_sincos(Dec x,Dec *sout,Dec *cout){
  Dec pi,two_pi,one,x2,term_s,sum_s,term_c,sum_c,tmp;
  int original_sign=x.sign;
#define HPCHK(E) do { if(!(E)){dec_error=5;return 0;} } while(0)
  HPCHK(hp_const(&pi,"3.141592653589793238462643383279502884197169399375105820974944592307816406286208998628034825342117067982148086513282306647"));
  HPCHK(hp_two(&two_pi));
  HPCHK(hp_mul(&pi,&two_pi,&tmp)); two_pi=tmp;
  Dec limit; HPCHK(hp_const(&limit,"100000000000000000000"));
  HPCHK(hp_abs_cmp(&x,&limit)<=0);
  HPCHK(hp_mod_positive(&x,&two_pi));
  if(original_sign<0&&x.c.n)x.sign=-1;
  if(x.sign>0&&cmp(&x.c,&pi.c)>0){HPCHK(hp_sub(&x,&two_pi,&tmp));x=tmp;}
  if(x.sign<0&&cmp(&x.c,&pi.c)>0){HPCHK(hp_add(&x,&two_pi,&tmp));x=tmp;}
  HPCHK(hp_one(&one)); HPCHK(hp_mul(&x,&x,&x2));
  term_s=x;sum_s=x;term_c=one;sum_c=one;
  for(uint32_t n=1;n<=100;n++){
    Dec d1,d2,d,nd;char buf[16];uint32_t z=0,v;
    v=2u*n;do{buf[z++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<z/2;i++){char q=buf[i];buf[i]=buf[z-1-i];buf[z-1-i]=q;}buf[z]=0;
    HPCHK(hp_const(&d1,buf));
    v=2u*n+1u;z=0;do{buf[z++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<z/2;i++){char q=buf[i];buf[i]=buf[z-1-i];buf[z-1-i]=q;}buf[z]=0;
    HPCHK(hp_const(&d2,buf));HPCHK(hp_mul(&d1,&d2,&d));
    HPCHK(hp_mul(&term_s,&x2,&nd));HPCHK(hp_div(&nd,&d,&tmp));term_s=tmp;hp_neg(&term_s);HPCHK(hp_add(&sum_s,&term_s,&tmp));sum_s=tmp;
    v=2u*n-1u;z=0;do{buf[z++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<z/2;i++){char q=buf[i];buf[i]=buf[z-1-i];buf[z-1-i]=q;}buf[z]=0;
    HPCHK(hp_const(&d1,buf));
    v=2u*n;z=0;do{buf[z++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<z/2;i++){char q=buf[i];buf[i]=buf[z-1-i];buf[z-1-i]=q;}buf[z]=0;
    HPCHK(hp_const(&d2,buf));HPCHK(hp_mul(&d1,&d2,&d));HPCHK(hp_mul(&term_c,&x2,&nd));HPCHK(hp_div(&nd,&d,&tmp));term_c=tmp;hp_neg(&term_c);HPCHK(hp_add(&sum_c,&term_c,&tmp));sum_c=tmp;
  }
  *sout=sum_s;*cout=sum_c;
#undef HPCHK
  return 1;
}
static uint32_t hp_big_digits(const Big *a){
  if(!a->n)return 1;uint32_t top=a->d[a->n-1],d=0;do{d++;top/=10u;}while(top);return (a->n-1u)*9u+d;
}
static int hp_ln(Dec x,Dec*out){
  if(x.sign<0||!x.c.n)return 0;
  Dec one,two,y,tmp,z,num,den,z2,term,sum,ln2,ln10,kd,ks,part;
  if(!hp_one(&one)||!hp_two(&two))return 0;
  uint32_t digits=hp_big_digits(&x.c);int32_t mag=(int32_t)digits-1-(int32_t)x.scale;
  int32_t shift=(int32_t)digits-1;
  y=x;
  if(shift> (int32_t)HP_SCALE){
    Big div={0},q={0},rem={0};div.d[0]=1;div.n=1;
    if(!pow10(&div,(uint32_t)(shift-(int32_t)HP_SCALE))||!divmod_big(&y.c,&div,&q,&rem))return 0;
    Big twice=rem;if(!mul_small(&twice,2))return 0;if(cmp(&twice,&div)>=0&&!add_small(&q,1))return 0;y.c=q;
  }else if(shift<(int32_t)HP_SCALE){if(!pow10(&y.c,HP_SCALE-(uint32_t)shift))return 0;}
  y.scale=HP_SCALE;y.sign=1;
  int32_t twos=0;
  while(cmp(&y.c,&two.c)>=0&&twos<4){if(!hp_div(&y,&two,&tmp))return 0;y=tmp;twos++;}
  if(!hp_sub(&y,&one,&num)||!hp_add(&y,&one,&den)||!hp_div(&num,&den,&z)||!hp_mul(&z,&z,&z2))return 0;
  term=z;sum=z;
  for(uint32_t n=1;n<=220;n++){
    if(!hp_mul(&term,&z2,&tmp))return 0;term=tmp;
    char buf[16];uint32_t v=2u*n+1u,zl=0;do{buf[zl++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<zl/2;i++){char q=buf[i];buf[i]=buf[zl-1-i];buf[zl-1-i]=q;}buf[zl]=0;
    if(!hp_const(&kd,buf)||!hp_div(&term,&kd,&tmp)||!hp_add(&sum,&tmp,&ks))return 0;sum=ks;
  }
  if(!hp_two(&two)||!hp_mul(&sum,&two,&sum)||!hp_const(&ln2,"0.693147180559945309417232121458176568075500134360255254120680009493393621969694715605863326996418687542001481020570685734")||!hp_const(&ln10,"2.302585092994045684017991454684364207601101488628772976033327900967572609677352480235997205089598298341967784042286248862"))return 0;
  if(twos){if(!hp_const(&kd,"1"))return 0;char kb[16];uint32_t av=(uint32_t)twos,zlen=0;do{kb[zlen++]=(char)('0'+av%10u);av/=10u;}while(av);for(uint32_t i=0;i<zlen/2;i++){char q=kb[i];kb[i]=kb[zlen-1-i];kb[zlen-1-i]=q;}kb[zlen]=0;if(!hp_const(&kd,kb)||!hp_mul(&ln2,&kd,&part)||!hp_add(&sum,&part,&tmp))return 0;sum=tmp;}
  if(mag){uint32_t av=(uint32_t)(mag<0?-mag:mag);char kb[16];uint32_t zlen=0;do{kb[zlen++]=(char)('0'+av%10u);av/=10u;}while(av);for(uint32_t i=0;i<zlen/2;i++){char q=kb[i];kb[i]=kb[zlen-1-i];kb[zlen-1-i]=q;}kb[zlen]=0;if(!hp_const(&kd,kb)||!hp_mul(&ln10,&kd,&part))return 0;if(mag<0)hp_neg(&part);if(!hp_add(&sum,&part,&tmp))return 0;sum=tmp;}
  *out=sum;return 1;
}
static int hp_exp(Dec x,Dec*out){
  Dec lim,one,two,threshold,term,sum,tmp,den,next;
  if(!hp_const(&lim,"700"))return 0;
  Dec ax=x;ax.sign=1;if(cmp(&ax.c,&lim.c)>0)return 0;
  if(!hp_one(&one)||!hp_two(&two)||!hp_const(&threshold,"0.125"))return 0;
  uint32_t k=0;
  while(cmp(&ax.c,&threshold.c)>0&&k<16){if(!hp_div(&x,&two,&tmp))return 0;x=tmp;ax=x;ax.sign=1;k++;}
  term=one;sum=one;
  for(uint32_t n=1;n<=220;n++){
    if(!hp_mul(&term,&x,&tmp))return 0;
    char buf[16];uint32_t v=n,z=0;do{buf[z++]=(char)('0'+v%10u);v/=10u;}while(v);for(uint32_t i=0;i<z/2;i++){char q=buf[i];buf[i]=buf[z-1-i];buf[z-1-i]=q;}buf[z]=0;
    if(!hp_const(&den,buf)||!hp_div(&tmp,&den,&next))return 0;
    term=next;
    if(!hp_add(&sum,&term,&tmp))return 0;
    sum=tmp;
  }
  for(uint32_t i=0;i<k;i++){if(!hp_mul(&sum,&sum,&tmp))return 0;sum=tmp;}
  *out=sum;return 1;
}
static int hp_power(Dec base,Dec exponent,Dec*out){
  Dec one,lnb,product;
  if(!base.c.n){if(!exponent.c.n)return hp_one(out);if(exponent.sign<0)return 0;return hp_const(out,"0");}
  if(base.sign<0){
    if(exponent.scale)return 0;
    if(exponent.c.n>1|| (exponent.c.n&&exponent.c.d[0]>1000u))return 0;
    uint32_t e=exponent.c.n?exponent.c.d[0]:0;Dec result;if(!hp_one(&result))return 0;
    while(e){if(e&1u){if(!hp_mul(&result,&base,&product))return 0;result=product;}e>>=1;if(e){if(!hp_mul(&base,&base,&product))return 0;base=product;}}
    if(exponent.sign<0){if(!hp_one(&one)||!hp_div(&one,&result,&product))return 0;result=product;}
    *out=result;return 1;
  }
  if(!hp_ln(base,&lnb)||!hp_mul(&lnb,&exponent,&product)||!hp_exp(product,out))return 0;
  return 1;
}
__attribute__((visibility("default"))) uint32_t kh_decimal_transcendental(uint32_t op,uint32_t ap,uint32_t an,uint32_t bp,uint32_t bn,uint32_t outp,uint32_t cap){
  Dec a,b,r,s,c;dec_error=0;
  if(!parse_dec(&a,(const uint8_t*)(uintptr_t)ap,an)){dec_error=3;return 0;}
  if(a.scale<HP_SCALE){if(!pow10(&a.c,HP_SCALE-a.scale)){dec_error=5;return 0;}a.scale=HP_SCALE;}
  if(op==1||op==2||op==3){
    if(!hp_sincos(a,&s,&c)){if(dec_error<100u)dec_error=5;return 0;}
    if(op==1)r=s;else if(op==2)r=c;else if(!hp_div(&s,&c,&r)){dec_error=5;return 0;}
  }else if(op==4){if(!hp_ln(a,&r)){dec_error=7;return 0;}}
  else if(op==5){
    if(!parse_dec(&b,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}
    if(b.scale<HP_SCALE){if(!pow10(&b.c,HP_SCALE-b.scale)){dec_error=5;return 0;}b.scale=HP_SCALE;}
    Dec lna,lnb;if(!hp_ln(a,&lna)||!hp_ln(b,&lnb)||!hp_div(&lna,&lnb,&r)){dec_error=7;return 0;}
  }else if(op==6){
    if(!parse_dec(&b,(const uint8_t*)(uintptr_t)bp,bn)){dec_error=3;return 0;}
    if(b.scale<HP_SCALE){if(!pow10(&b.c,HP_SCALE-b.scale)){dec_error=5;return 0;}b.scale=HP_SCALE;}
    if(!hp_power(a,b,&r)){dec_error=7;return 0;}
  }else{dec_error=7;return 0;}
  uint32_t n=hp_finish(&r,(uint8_t*)(uintptr_t)outp,cap);if(!n)dec_error=6;return n;
}
