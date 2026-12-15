#include <stdint.h>
#include <stddef.h>

void *memcpy(void *dst,const void *src,size_t n){uint8_t*d=(uint8_t*)dst;const uint8_t*s=(const uint8_t*)src;for(size_t i=0;i<n;i++)d[i]=s[i];return dst;}

/* Khwarizmi core v0.8: UTF-8 lexer + parser/compiler + functions + arrays + try/catch.
   Token record: {kind,start,length}; byte spans refer to original UTF-8 source.
   Bytecode record: {opcode,start,length}; operands reference source spans.
   This stage parses only declarations, display statements and numeric expressions. */

enum { KH_T_EOF=0, KH_T_IDENT=1, KH_T_NUMBER=2, KH_T_STRING=3,
  KH_T_HASH=4, KH_T_AT=5, KH_T_LBRACE=6, KH_T_RBRACE=7,
  KH_T_LBRACKET=8, KH_T_RBRACKET=9, KH_T_LPAREN=10, KH_T_RPAREN=11,
  KH_T_COLON=12, KH_T_SEMICOLON=13, KH_T_COMMA=14, KH_T_DOT=15,
  KH_T_OPERATOR=16, KH_T_ERROR=255 };
enum { BC_BEGIN=1, BC_DECLARE=2, BC_DISPLAY=3, BC_NUMBER=4, BC_STRING=5,
  BC_LOAD=6, BC_ADD=7, BC_SUB=8, BC_MUL=9, BC_DIV=10, BC_MOD=11, BC_END=12, BC_EQ=13, BC_NE=14, BC_GT=15, BC_LT=16, BC_GE=17, BC_LE=18, BC_JZ=19, BC_LOOP_BEGIN=20, BC_LOOP_NEXT=21, BC_JMP=22, BC_LOOP_BREAK=23, BC_CALL=24, BC_RETURN=25, BC_FUNC_END=26, BC_ARRAY_NEW=27, BC_INDEX=28, BC_LENGTH=29, BC_TRY_BEGIN=30, BC_TRY_END=31, BC_ARRAY_APPEND=32, BC_ARRAY_SLICE=33, BC_ARRAY_MERGE=34, BC_ARRAY_SORT=35, BC_ARRAY_REVERSE=36, BC_ARRAY_SEARCH=37, BC_ARRAY_FIRST=38, BC_ARRAY_LAST=39, BC_ARRAY_SPLIT=40, BC_ARRAY_JOIN=41, BC_CONCAT=42, BC_ARRAY_FILTER=43, BC_ARRAY_MAP=44, BC_ARRAY_FIND=45, BC_ARRAY_FIND_COMPARE=46, BC_GET=47, BC_ARRAY_VALUES=48, BC_NULL=49, BC_BOOL=50, BC_NUMERIC_ALIAS=51, BC_OBJECT_NEW=52, BC_OBJECT_KEYS=53, BC_TO_BOOL=54, BC_EMPTY_STRING=55, BC_TEXT_FIND=56, BC_TEXT_REPLACE=57, BC_TEXT_SLICE=58, BC_TEXT_CHAR=59, BC_TO_TEXT=60, BC_TO_NUMBER=61, BC_TYPE_OF=62, BC_FORMAT_FIXED=63, BC_MATH_SQRT=64, BC_MATH_POWER=65, BC_MATH_ROUND=66, BC_MATH_FLOOR=67, BC_MATH_CEIL=68, BC_MATH_ABS=69, BC_MATH_SIN=70, BC_MATH_COS=71, BC_MATH_TAN=72, BC_MATH_LOG=73 };

static uint32_t u8len(const uint8_t*s,uint32_t n,uint32_t i){uint8_t c=s[i];if(c<128)return 1;if((c&224)==192&&i+1<n)return 2;if((c&240)==224&&i+2<n)return 3;if((c&248)==240&&i+3<n)return 4;return 1;}
static int ws(uint8_t c){return c==32||c==9||c==13;}
static int aid(uint8_t c){return(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';}
static int dig(uint8_t c){return c>='0'&&c<='9';}
static void put(uint32_t*out,uint32_t cap,uint32_t*count,uint32_t k,uint32_t st,uint32_t len){if(*count<cap){uint32_t p=*count*3;out[p]=k;out[p+1]=st;out[p+2]=len;}(*count)++;}
__attribute__((visibility("default"))) uint32_t kh_tokenize(uint32_t sp,uint32_t sl,uint32_t op,uint32_t oc){const uint8_t*s=(const uint8_t*)(uintptr_t)sp;uint32_t*out=(uint32_t*)(uintptr_t)op;uint32_t i=0,c=0;while(i<sl){if(s[i]=='\n'){put(out,oc,&c,KH_T_SEMICOLON,i,1);i++;continue;}if(ws(s[i])){i++;continue;}uint32_t st=i,k=KH_T_ERROR;uint8_t ch=s[i];if(ch=='"'||ch=='\''){uint8_t q=ch;i++;int ok=0;while(i<sl){if(s[i]=='\\'&&i+1<sl){i+=2;continue;}if(s[i]==q){i++;ok=1;break;}i+=u8len(s,sl,i);}k=ok?KH_T_STRING:KH_T_ERROR;}else if(dig(ch)||(ch=='-'&&i+1<sl&&dig(s[i+1]))){if(ch=='-')i++;while(i<sl&&dig(s[i]))i++;if(i+1<sl&&s[i]=='.'&&dig(s[i+1])){i++;while(i<sl&&dig(s[i]))i++;}if(i<sl&&(s[i]=='e'||s[i]=='E')){uint32_t e=i++;if(i<sl&&(s[i]=='+'||s[i]=='-'))i++;uint32_t d=i;while(i<sl&&dig(s[i]))i++;if(d==i)i=e;}k=KH_T_NUMBER;}else if(aid(ch)||ch>=128){i+=u8len(s,sl,i);while(i<sl&&(aid(s[i])||s[i]>=128))i+=u8len(s,sl,i);k=KH_T_IDENT;}else{i++;switch(ch){case '#':k=KH_T_HASH;break;case '@':k=KH_T_AT;break;case '{':k=KH_T_LBRACE;break;case '}':k=KH_T_RBRACE;break;case '[':k=KH_T_LBRACKET;break;case ']':k=KH_T_RBRACKET;break;case '(':k=KH_T_LPAREN;break;case ')':k=KH_T_RPAREN;break;case ':':k=KH_T_COLON;break;case ';':k=KH_T_SEMICOLON;break;case ',':k=KH_T_COMMA;break;case '.':k=KH_T_DOT;break;case '+':case '-':case '*':case '/':case '%':case '=':case '!':case '<':case '>':case '&':case '|':if(i<sl&&((s[i]=='='&&(ch=='='||ch=='!'||ch=='<'||ch=='>'))||(s[i]==ch&&(ch=='&'||ch=='|'))||(ch=='-'&&s[i]=='>')))i++;k=KH_T_OPERATOR;break;default:k=KH_T_ERROR;}}put(out,oc,&c,k,st,i-st);}put(out,oc,&c,KH_T_EOF,sl,0);return c;}

static const uint8_t *S; static uint32_t *T; static uint32_t TC, pos; static uint32_t *B; static uint32_t BC, BCAP; static int failed; static uint32_t errpos;
static uint32_t tk(uint32_t n){return n<TC?T[n*3]:KH_T_EOF;}
static uint32_t ts(uint32_t n){return T[n*3+1];}
static uint32_t tl(uint32_t n){return T[n*3+2];}
static int eq(uint32_t n,const char*x){uint32_t l=tl(n);const char*p=x;uint32_t z=0;while(p[z])z++;if(l!=z)return 0;for(uint32_t i=0;i<l;i++)if(S[ts(n)+i]!=(uint8_t)p[i])return 0;return 1;}
static void emit(uint32_t op,uint32_t st,uint32_t len){if(BC>=BCAP){failed=1;return;}B[BC*3]=op;B[BC*3+1]=st;B[BC*3+2]=len;BC++;}
static int accept(uint32_t k){if(tk(pos)==k){pos++;return 1;}return 0;}
static int expect(uint32_t k){if(accept(k))return 1;failed=1;return 0;}
static int has_bracket_range(uint32_t open){
  if(tk(open)!=KH_T_LBRACKET)return 0;
  uint32_t depth=0;
  for(uint32_t i=open;i<TC;i++){
    if(tk(i)==KH_T_LBRACKET)depth++;
    else if(tk(i)==KH_T_RBRACKET){
      if(!depth)return 0;
      depth--;
      if(!depth)return tk(i+1)==KH_T_DOT&&tk(i+2)==KH_T_DOT&&tk(i+3)==KH_T_LBRACKET;
    }
  }
  return 0;
}
static int expr(void);
static int comparison_code(uint32_t n);
typedef struct { uint32_t count, key_start[64], key_len[64]; } KhObjDesc;
static KhObjDesc object_descs[64]; static uint32_t object_desc_count;
static int name_eq(uint32_t,uint32_t,uint32_t,uint32_t);
typedef struct { uint32_t name_start,name_len,entry,param_count,param_start[16],param_len[16]; } KhFunc;
static KhFunc funcs[256]; static uint32_t func_count; static uint32_t parse_func_depth;
typedef struct { uint32_t cmp, logic; } KhPredicate;
static KhPredicate predicates[128]; static uint32_t predicate_count;
static int expr(void);
typedef struct { uint32_t breaks[128], break_count, continues[128], continue_count, continue_target, is_numeric; } ParseLoop;
static ParseLoop parse_loops[64]; static uint32_t parse_loop_depth;
static int statement(void);

/* Declarative command registry: simple dot-expression commands are data, not parser branches.
   New entries in this class require no change to statement() dispatch logic. */
typedef struct { const char *name; uint32_t opcode; } KhCommandDesc;
static const KhCommandDesc kh_commands[] = {
  {"جيب", BC_MATH_SIN}, {"جيب_تمام", BC_MATH_COS}, {"ظل", BC_MATH_TAN},
  {"جذر", BC_MATH_SQRT}, {"تقريب", BC_MATH_ROUND}, {"أرضية", BC_MATH_FLOOR},
  {"سقف", BC_MATH_CEIL}, {"قيمة_مطلقة", BC_MATH_ABS}
};
#define KH_COMMAND_COUNT ((uint32_t)(sizeof(kh_commands)/sizeof(kh_commands[0])))
static int kh_command_name_eq(uint32_t token,const char *name){
  uint32_t n=tl(token),i=0;while(name[i])i++;if(n!=i)return 0;
  for(i=0;i<n;i++)if(S[ts(token)+i]!=(uint8_t)name[i])return 0;return 1;
}
static int kh_command_lookup(uint32_t token){
  for(uint32_t i=0;i<KH_COMMAND_COUNT;i++)if(kh_command_name_eq(token,kh_commands[i].name))return (int)i;
  return -1;
}
__attribute__((visibility("default"))) uint32_t kh_command_count(void){return KH_COMMAND_COUNT;}
__attribute__((visibility("default"))) uint32_t kh_command_opcode(uint32_t index){return index<KH_COMMAND_COUNT?kh_commands[index].opcode:0;}
__attribute__((visibility("default"))) uint32_t kh_command_name_ptr(uint32_t index){return index<KH_COMMAND_COUNT?(uint32_t)(uintptr_t)kh_commands[index].name:0;}
__attribute__((visibility("default"))) uint32_t kh_command_name_length(uint32_t index){if(index>=KH_COMMAND_COUNT)return 0;uint32_t n=0;while(kh_commands[index].name[n])n++;return n;}
static int block(void){
  if(!expect(KH_T_LBRACE))return 0;
  while(tk(pos)!=KH_T_RBRACE && tk(pos)!=KH_T_EOF && !failed){
    while(accept(KH_T_SEMICOLON)){}
    if(tk(pos)==KH_T_RBRACE)break;
    if(!statement())return 0;
    if(tk(pos)==KH_T_SEMICOLON)pos++;
    else if(tk(pos)!=KH_T_RBRACE) { failed=1; return 0; }
  }
  return expect(KH_T_RBRACE);
}
static int find_func(uint32_t st,uint32_t len){for(uint32_t i=0;i<func_count;i++)if(name_eq(st,len,funcs[i].name_start,funcs[i].name_len))return (int)i;return -1;}
static int atom(void){
  if(tk(pos)==KH_T_NUMBER){emit(BC_NUMBER,ts(pos),tl(pos));pos++;return 1;}
  if(tk(pos)==KH_T_STRING){emit(BC_STRING,ts(pos),tl(pos));pos++;return 1;}
  if(eq(pos,"null")){pos++;emit(BC_NULL,0,0);return 1;}
  if(eq(pos,"true")){pos++;emit(BC_BOOL,1,0);return 1;}
  if(eq(pos,"false")){pos++;emit(BC_BOOL,0,0);return 1;}
  if(eq(pos,"صحيح")){pos++;emit(BC_NUMERIC_ALIAS,1,0);return 1;}
  if(eq(pos,"خطأ")){pos++;emit(BC_NUMERIC_ALIAS,0,0);return 1;}
  if(eq(pos,"عكس")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_REVERSE,0,0);return 1;}
  if(eq(pos,"انضم")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_sep=0;if(accept(KH_T_AT)){if(!expr())return 0;has_sep=1;}emit(BC_ARRAY_JOIN,has_sep,0);return 1;}
  /* Bootstrap primitive: character extraction is an expression, not display-only. */
  if(eq(pos,"حرف")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_index=accept(KH_T_AT);if(has_index&&!expr())return 0;emit(BC_TEXT_CHAR,has_index,0);return 1;}
  if(eq(pos,"طول")){pos++;if(!expect(KH_T_DOT)||!atom())return 0;emit(BC_LENGTH,0,0);return 1;}
  if(eq(pos,"تنسيق")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_dec=0;
    if(accept(KH_T_AT)){if(!expr())return 0;has_dec=1;}
    emit(BC_FORMAT_FIXED,has_dec,0);return 1;
  }
  if(eq(pos,"الى_نص")||eq(pos,"الى_رقم")||eq(pos,"نوع")){
    uint32_t which=eq(pos,"الى_نص")?BC_TO_TEXT:(eq(pos,"الى_رقم")?BC_TO_NUMBER:BC_TYPE_OF);
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(which,0,0);return 1;
  }
  if(accept(KH_T_HASH)){if(tk(pos)!=KH_T_IDENT){failed=1;return 0;}emit(BC_LOAD,ts(pos),tl(pos));pos++;while(accept(KH_T_LBRACKET)){if(!expr()||!expect(KH_T_RBRACKET))return 0;emit(BC_INDEX,0,0);}return 1;}
  if(accept(KH_T_LBRACKET)){uint32_t count=0;if(tk(pos)!=KH_T_RBRACKET){do{if(!expr())return 0;count++;if(count>64){failed=1;return 0;}}while(accept(KH_T_COMMA));}if(!expect(KH_T_RBRACKET))return 0;emit(BC_ARRAY_NEW,count,0);return 1;}
  if(accept(KH_T_LBRACE)){
    if(object_desc_count>=64){failed=1;return 0;}
    uint32_t di=object_desc_count++; KhObjDesc*d=&object_descs[di]; d->count=0;
    if(tk(pos)!=KH_T_RBRACE){
      do{
        if(d->count>=64||(tk(pos)!=KH_T_STRING&&tk(pos)!=KH_T_IDENT)){failed=1;return 0;}
        uint32_t k=pos++; uint32_t ks=ts(k),kl=tl(k);
        if(tk(k)==KH_T_STRING&&kl>=2){ks++;kl-=2;}
        if(!expect(KH_T_COLON)||!expr())return 0;
        d->key_start[d->count]=ks;d->key_len[d->count]=kl;d->count++;
      }while(accept(KH_T_COMMA));
    }
    if(!expect(KH_T_RBRACE))return 0;
    emit(BC_OBJECT_NEW,di,d->count);return 1;
  }
  if(accept(KH_T_LPAREN)){if(!expr())return 0;return expect(KH_T_RPAREN);}
  if(eq(pos,"ش")){pos++;if(!expect(KH_T_DOT)||tk(pos)!=KH_T_IDENT){failed=1;return 0;}uint32_t nm=pos++;int fi=find_func(ts(nm),tl(nm));if(fi<0){failed=1;return 0;}if(!expect(KH_T_LBRACKET))return 0;uint32_t argc=0;if(tk(pos)!=KH_T_RBRACKET){do{if(!expr())return 0;argc++;}while(accept(KH_T_COMMA));}if(!expect(KH_T_RBRACKET)||argc!=funcs[fi].param_count){failed=1;return 0;}emit(BC_CALL,(uint32_t)fi,argc);return 1;}
  failed=1;return 0;
}
static int is_concat_op(uint32_t n){return tk(n)==KH_T_OPERATOR&&tl(n)==1&&S[ts(n)]=='&';}
static int op_prec(uint32_t n){
  if(eq(n,"أو"))return 1;
  if(eq(n,"و"))return 2;
  if(comparison_code(n))return 3;
  if(is_concat_op(n))return 4;
  if(eq(n,"زاد")||eq(n,"نقص"))return 5;
  if(eq(n,"ضرب")||eq(n,"قسم")||eq(n,"باقي"))return 6;
  return 0;
}
static uint32_t op_code(uint32_t n){if(is_concat_op(n))return BC_CONCAT;if(eq(n,"زاد"))return BC_ADD;if(eq(n,"نقص"))return BC_SUB;if(eq(n,"ضرب"))return BC_MUL;if(eq(n,"قسم"))return BC_DIV;return BC_MOD;}
static int expr_prec(int minp){
  if(!atom())return 0;
  while(tk(pos)==KH_T_IDENT||tk(pos)==KH_T_OPERATOR){
    int p=op_prec(pos);if(p<minp||!p)break;
    uint32_t oi=pos++;
    if(eq(oi,"و")){
      uint32_t jf=BC;emit(BC_JZ,0,0);
      if(!expr_prec(p+1))return 0;
      emit(BC_TO_BOOL,0,0);
      uint32_t je=BC;emit(BC_JMP,0,0);
      B[jf*3+1]=BC;
      emit(BC_BOOL,0,0);
      B[je*3+1]=BC;
    }else if(eq(oi,"أو")){
      uint32_t jr=BC;emit(BC_JZ,0,0);
      emit(BC_BOOL,1,0);
      uint32_t je=BC;emit(BC_JMP,0,0);
      B[jr*3+1]=BC;
      if(!expr_prec(p+1))return 0;
      emit(BC_TO_BOOL,0,0);
      B[je*3+1]=BC;
    }else if(comparison_code(oi)){
      if(!expr_prec(p+1))return 0;
      emit((uint32_t)comparison_code(oi),ts(oi),tl(oi));
    }else{
      if(!expr_prec(p+1))return 0;
      emit(op_code(oi),ts(oi),tl(oi));
    }
  }
  return !failed;
}
static int expr(void){return expr_prec(1);}
static int comparison_code(uint32_t n){if(eq(n,"=" )||eq(n,"=="))return BC_EQ;if(eq(n,"!="))return BC_NE;if(eq(n,">"))return BC_GT;if(eq(n,"<"))return BC_LT;if(eq(n,">="))return BC_GE;if(eq(n,"<="))return BC_LE;return 0;}
static int statement(void){
  while(accept(KH_T_SEMICOLON)){}
  if(tk(pos)!=KH_T_IDENT){failed=1;return 0;}
  uint32_t start=pos;
  {
    int command=kh_command_lookup(pos);
    if(command>=0){pos++;if(!expect(KH_T_DOT)||!expr())return 0;
      emit(kh_commands[command].opcode,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  }
  if(eq(pos,"لوغاريتم")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    uint32_t has_base=0;if(accept(KH_T_AT)){if(!expr())return 0;has_base=1;}
    emit(BC_MATH_LOG,has_base,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"قوة")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    uint32_t has_exp=0;if(accept(KH_T_AT)){if(!expr())return 0;has_exp=1;}else emit(BC_NUMERIC_ALIAS,2,0);
    emit(BC_MATH_POWER,has_exp,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"ع")){
    pos++;if(!expect(KH_T_DOT)||tk(pos)!=KH_T_IDENT||func_count>=256){failed=1;return 0;}
    uint32_t nm=pos++;if(!expect(KH_T_LBRACKET))return 0;
    KhFunc *fn=&funcs[func_count];fn->name_start=ts(nm);fn->name_len=tl(nm);fn->param_count=0;
    if(tk(pos)!=KH_T_RBRACKET){do{if(tk(pos)!=KH_T_IDENT||fn->param_count>=16){failed=1;return 0;}uint32_t p=pos++;fn->param_start[fn->param_count]=ts(p);fn->param_len[fn->param_count]=tl(p);fn->param_count++;}while(accept(KH_T_COMMA));}
    if(!expect(KH_T_RBRACKET)||!expect(KH_T_COLON)){failed=1;return 0;}
    uint32_t skip=BC;emit(BC_JMP,0,0);fn->entry=BC;uint32_t this_func=func_count++;
    if(eq(pos,"ارجع")){
      pos++;if(!expect(KH_T_DOT)||!expr())return 0;
      emit(BC_RETURN,0,0);
    }else if(tk(pos)==KH_T_LBRACE){
      parse_func_depth++;
      if(!block())return 0;
      parse_func_depth--;
      emit(BC_FUNC_END,this_func,0);
    }else{failed=1;return 0;}
    B[skip*3+1]=BC;return !failed;
  }
  if(eq(pos,"محاولة")){
    pos++;uint32_t begin=BC;emit(BC_TRY_BEGIN,0,0);
    if(!block())return 0;
    uint32_t end_try=BC;emit(BC_TRY_END,0,0);
    if(!eq(pos,"قبض")){failed=1;return 0;}pos++;
    uint32_t catch_pc=BC;
    if(!block())return 0;
    uint32_t after=BC;
    B[begin*3+1]=catch_pc;B[end_try*3+1]=after;
    return !failed;
  }
  if(eq(pos,"تنسيق")||eq(pos,"الى_نص")||eq(pos,"الى_رقم")||eq(pos,"نوع")){
    if(!expr())return 0;emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"ارجع")){
    if(!parse_func_depth){failed=1;return 0;}
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    emit(BC_RETURN,0,0);return !failed;
  }
  if(eq(pos,"أضف")){
    pos++;if(!expect(KH_T_DOT)||!accept(KH_T_HASH)||tk(pos)!=KH_T_IDENT){failed=1;return 0;}
    uint32_t name=pos++;
    if(accept(KH_T_AT)){
      if(tk(pos)==KH_T_SEMICOLON||tk(pos)==KH_T_RBRACE||tk(pos)==KH_T_EOF)emit(BC_EMPTY_STRING,0,0);
      else if(!expr())return 0;
    }else emit(BC_EMPTY_STRING,0,0);
    emit(BC_ARRAY_APPEND,ts(name),tl(name));return !failed;
  }
  if(eq(pos,"قيم")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_VALUES,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"مفاتيح")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_OBJECT_KEYS,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"احصل")){
    pos++;if(!expect(KH_T_DOT)||!expr()||!expect(KH_T_AT)||!expr())return 0;
    emit(BC_GET,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"اقطع")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    uint32_t has_start=0,has_end=0;
    if(accept(KH_T_AT)){if(!expr())return 0;has_start=1;
      if(accept(KH_T_AT)){if(!expr())return 0;has_end=1;}
    }
    emit(BC_ARRAY_SLICE,has_start,has_end);
    emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"ادمج")){
    pos++;if(!expect(KH_T_DOT))return 0;
    uint32_t count=0;
    do{if(!expr())return 0;count++;if(count>64){failed=1;return 0;}}while(accept(KH_T_AT));
    emit(BC_ARRAY_MERGE,count,0);
    emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"رشّح")||eq(pos,"خريطة")){int is_map=eq(pos,"خريطة");pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t fi=UINT32_MAX;if(accept(KH_T_AT)){if(tk(pos)==KH_T_IDENT){uint32_t fn=pos++;int found=find_func(ts(fn),tl(fn));if(found<0||funcs[found].param_count!=1){failed=1;return 0;}fi=(uint32_t)found;}}emit(is_map?BC_ARRAY_MAP:BC_ARRAY_FILTER,fi,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"رتّب")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_dir=0;if(accept(KH_T_AT)){has_dir=1;if(tk(pos)==KH_T_IDENT){emit(BC_STRING,ts(pos),tl(pos));pos++;}else if(!expr())return 0;}emit(BC_ARRAY_SORT,has_dir,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"فرز")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_SORT,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"عكس")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_REVERSE,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"بحث")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;if(accept(KH_T_AT)){if(!expr())return 0;}else emit(BC_EMPTY_STRING,0,0);emit(BC_ARRAY_SEARCH,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"ابحث")){pos++;if(!expect(KH_T_DOT)||!expr()||!expect(KH_T_AT))return 0;if(tk(pos)==KH_T_HASH&&tk(pos+1)==KH_T_OPERATOR){uint32_t first=predicate_count,count=0,logic=0;do{if(!accept(KH_T_HASH)){failed=1;return 0;}int cop=comparison_code(pos);if(!cop){failed=1;return 0;}pos++;if(predicate_count>=128||!expr_prec(3))return 0;predicates[predicate_count++]=(KhPredicate){(uint32_t)cop,logic};count++;if(eq(pos,"و")){logic=1;pos++;}else if(eq(pos,"أو")){logic=2;pos++;}else break;}while(!failed);emit(BC_ARRAY_FIND_COMPARE,first,count);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}if(tk(pos)==KH_T_IDENT){int fi=find_func(ts(pos),tl(pos));if(fi>=0){pos++;if(funcs[fi].param_count!=1){failed=1;return 0;}emit(BC_ARRAY_FIND,(uint32_t)fi,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}}if(!expr())return 0;emit(BC_ARRAY_SEARCH,1,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"بحث_نص")){pos++;if(!expect(KH_T_DOT)||!expr()||!expect(KH_T_AT)||!expr())return 0;emit(BC_TEXT_FIND,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"اقسم_نص")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t default_sep=!accept(KH_T_AT);if(!default_sep&&!expr())return 0;emit(BC_ARRAY_SPLIT,default_sep,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"قص")){
    pos++;if(!expect(KH_T_DOT))return 0;
    int variable_range=tk(pos)==KH_T_HASH&&tk(pos+1)==KH_T_IDENT&&has_bracket_range(pos+2);
    if(variable_range){emit(BC_LOAD,ts(pos+1),tl(pos+1));pos+=2;}
    else if(!expr())return 0;
    if(has_bracket_range(pos)){
      if(!expect(KH_T_LBRACKET)||!expr()||!expect(KH_T_RBRACKET)||!expect(KH_T_DOT)||!expect(KH_T_DOT)||!expect(KH_T_LBRACKET)||!expr()||!expect(KH_T_RBRACKET))return 0;
      emit(BC_TEXT_SLICE,1,1);
    }else{
      uint32_t has_start=0,has_end=0;
      if(accept(KH_T_AT)){if(!expr())return 0;has_start=1;if(accept(KH_T_AT)){if(!expr())return 0;has_end=1;}}
      emit(BC_TEXT_SLICE,has_start,has_end);
    }
    emit(BC_DISPLAY,ts(start),tl(start));return !failed;
  }
  if(eq(pos,"حرف")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_index=accept(KH_T_AT);if(has_index&&!expr())return 0;emit(BC_TEXT_CHAR,has_index,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"استبدل")){pos++;if(!expect(KH_T_DOT)||!expr()||!expect(KH_T_AT)||!expr())return 0;if(tk(pos)==KH_T_OPERATOR&&tl(pos)==2&&S[ts(pos)]=='-'&&S[ts(pos)+1]=='>')pos++;else if(!expect(KH_T_AT))return 0;if(!expr())return 0;emit(BC_TEXT_REPLACE,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"اول")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_FIRST,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"اخر")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_ARRAY_LAST,0,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"قسّم")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t default_sep=!accept(KH_T_AT);if(!default_sep&&!expr())return 0;emit(BC_ARRAY_SPLIT,default_sep,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"انضم")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;uint32_t has_sep=0;if(accept(KH_T_AT)){if(!expr())return 0;has_sep=1;}emit(BC_ARRAY_JOIN,has_sep,0);emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"ن")){pos++;if(!expect(KH_T_DOT)||tk(pos)!=KH_T_IDENT){failed=1;return 0;}uint32_t name=pos++;if(!expect(KH_T_AT)||!expr())return 0;emit(BC_DECLARE,ts(name),tl(name));return !failed;}
  if(eq(pos,"ب")){pos++;if(!expect(KH_T_DOT)||!expr())return 0;emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"ش")){if(!expr())return 0;emit(BC_DISPLAY,ts(start),tl(start));return !failed;}
  if(eq(pos,"ق")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    uint32_t jump=BC;emit(BC_JZ,0,0);
    if(!expect(KH_T_COLON))return 0;
    if(tk(pos)==KH_T_LBRACE){if(!block())return 0;}else if(!statement())return 0;
    B[jump*3+1]=BC;return !failed;
  }
  if(eq(pos,"د")){
    pos++;if(!expect(KH_T_DOT)||!expr())return 0;
    uint32_t begin=BC;emit(BC_LOOP_BEGIN,0,0);
    if(!expect(KH_T_COLON))return 0;
    if(parse_loop_depth>=64){failed=1;return 0;}
    ParseLoop *lp=&parse_loops[parse_loop_depth++];lp->break_count=lp->continue_count=0;lp->is_numeric=1;
    uint32_t body=BC;lp->continue_target=0;
    if(tk(pos)==KH_T_LBRACE){if(!block())return 0;}else if(!statement())return 0;
    uint32_t next=BC;emit(BC_LOOP_NEXT,body,0);uint32_t after=BC;B[begin*3+1]=after;
    for(uint32_t i=0;i<lp->break_count;i++)B[lp->breaks[i]*3+1]=after;
    for(uint32_t i=0;i<lp->continue_count;i++)B[lp->continues[i]*3+1]=next;
    parse_loop_depth--;return !failed;
  }
  if(eq(pos,"طالما")){
    pos++;if(!expect(KH_T_DOT))return 0;
    uint32_t cond_start=BC;if(!expr())return 0;
    uint32_t cond_right=pos;
    if(tk(pos)==KH_T_OPERATOR){
      uint32_t cmp=pos;int cop=comparison_code(pos);if(!cop){failed=1;return 0;}pos++;
      cond_right=pos;if(!expr())return 0;
      emit((uint32_t)cop,ts(cmp),tl(cmp));
    }
    if(parse_loop_depth>=64){failed=1;return 0;}
    ParseLoop *lp=&parse_loops[parse_loop_depth++];lp->break_count=lp->continue_count=0;lp->is_numeric=0;
    uint32_t exit_jump=BC;emit(BC_JZ,0,0);
    if(!accept(KH_T_LBRACE)){
      if(!expect(KH_T_COLON))return 0;
      if(!statement())return 0;
    }else{
      while(tk(pos)!=KH_T_RBRACE&&tk(pos)!=KH_T_EOF&&!failed){
        while(accept(KH_T_SEMICOLON)){} if(tk(pos)==KH_T_RBRACE)break;
        if(!statement())return 0;
        if(tk(pos)==KH_T_SEMICOLON)pos++;else if(tk(pos)!=KH_T_RBRACE){failed=1;return 0;}
      }
      if(!expect(KH_T_RBRACE))return 0;
    }
    uint32_t back=BC;emit(BC_JMP,cond_start,0);uint32_t after=BC;B[exit_jump*3+1]=after;
    for(uint32_t i=0;i<lp->break_count;i++)B[lp->breaks[i]*3+1]=after;
    for(uint32_t i=0;i<lp->continue_count;i++)B[lp->continues[i]*3+1]=cond_start;
    (void)cond_right;(void)back;parse_loop_depth--;return !failed;
  }
  if(eq(pos,"كسر")||eq(pos,"استمر")){
    int is_break=eq(pos,"كسر");pos++;if(!expect(KH_T_DOT)||!parse_loop_depth){failed=1;return 0;}
    ParseLoop *lp=&parse_loops[parse_loop_depth-1];uint32_t j=BC;emit(is_break&&lp->is_numeric?BC_LOOP_BREAK:BC_JMP,0,0);
    if(is_break){if(lp->break_count>=128){failed=1;return 0;}lp->breaks[lp->break_count++]=j;}
    else {if(lp->continue_count>=128){failed=1;return 0;}lp->continues[lp->continue_count++]=j;}
    return !failed;
  }
  failed=1;return 0;
}
__attribute__((visibility("default"))) uint32_t kh_parse(uint32_t sp,uint32_t sl,uint32_t tp,uint32_t tc,uint32_t bp,uint32_t bcap){S=(const uint8_t*)(uintptr_t)sp;T=(uint32_t*)(uintptr_t)tp;B=(uint32_t*)(uintptr_t)bp;TC=tc;BC=0;BCAP=bcap;pos=0;failed=0;errpos=0;parse_loop_depth=0;func_count=0;parse_func_depth=0;predicate_count=0;object_desc_count=0;emit(BC_BEGIN,0,0);while(tk(pos)!=KH_T_EOF&&!failed){if(!statement())break;if(tk(pos)==KH_T_SEMICOLON)pos++;else if(tk(pos)!=KH_T_EOF)failed=1;}errpos=(pos<TC?ts(pos):sl);if(!failed)emit(BC_END,sl,0);return failed?0:BC;}
__attribute__((visibility("default"))) uint32_t kh_parse_error_pos(void){return errpos;}
__attribute__((visibility("default"))) uint32_t kh_abi_version(void){return 27;}

/* Small native VM for the first independent execution slice. */
enum { KH_V_UNDEFINED=5 };
typedef struct { uint32_t type, start, length; double number; } KhValue;
typedef struct { uint32_t start, length; KhValue value; } KhVar;
typedef struct { uint32_t count; KhValue items[64]; } KhArray;
typedef struct { uint32_t key_start,key_len; KhValue value; } KhProperty;
typedef struct { uint32_t count; KhProperty props[64]; } KhObject;
static KhValue vstack[512];
static KhVar vars[256];
static KhArray arrays[256];
static uint32_t array_count;
static KhObject objects[256];
static uint32_t object_count;
static uint32_t vsp, var_count, runtime_error;
typedef struct { double remaining; uint32_t body_pc; } KhLoop;
static KhLoop loops[64]; static uint32_t loop_depth;
typedef struct { uint32_t start,length; KhValue value; } KhLocal;
typedef struct { uint32_t return_pc,local_count,loop_base; uint32_t filter_mode,filter_source,filter_index,filter_output,filter_func; KhLocal locals[32]; } KhFrame;
static KhFrame frames[32]; static uint32_t frame_depth;
static int kh_stringify_heap(KhValue src,KhValue *dst);
static int kh_start_filter_call(uint32_t fi,uint32_t source,uint32_t index,uint32_t output,uint32_t resume_pc,uint32_t mode){
  if(fi>=func_count||frame_depth>=32||source>=array_count||(mode!=3&&output>=array_count)){runtime_error=13;return 0;}
  KhFrame*f=&frames[frame_depth++];f->return_pc=resume_pc;f->local_count=1;f->loop_base=loop_depth;
  f->filter_mode=mode;f->filter_source=source;f->filter_index=index;f->filter_output=output;f->filter_func=fi;
  KhValue item=arrays[source].items[index];f->locals[0]=(KhLocal){funcs[fi].param_start[0],funcs[fi].param_len[0],item};
  return 1;
}
typedef struct { uint32_t catch_pc,stack_depth,frame_base,loop_base,var_count,array_count,object_count,undo_count; KhVar vars_snapshot[256]; KhFrame frames_snapshot[32]; KhLoop loops_snapshot[64]; } KhHandler;
static uint32_t handler_depth;
static int name_eq(uint32_t a,uint32_t al,uint32_t b,uint32_t bl);
enum { KH_UNDO_ARRAY_COUNT=1, KH_UNDO_ARRAY_VALUE=2, KH_UNDO_OBJECT_COUNT=3, KH_UNDO_OBJECT_VALUE=4, KH_UNDO_OBJECT_DELETE=5 };
typedef struct {
  uint32_t kind, object_id, index, old_count;
  KhValue old_value;
  KhProperty old_property;
} KhUndo;
static KhUndo array_undo[8192]; static uint32_t array_undo_count;
static int kh_undo_push(KhUndo u){
  if(!handler_depth)return 1;
  if(array_undo_count>=8192){runtime_error=28;return 0;}
  array_undo[array_undo_count++]=u;return 1;
}
static void kh_undo_to(uint32_t mark){
  while(array_undo_count>mark){
    KhUndo u=array_undo[--array_undo_count];
    if(u.kind==KH_UNDO_ARRAY_COUNT&&u.object_id<256)arrays[u.object_id].count=u.old_count;
    else if(u.kind==KH_UNDO_ARRAY_VALUE&&u.object_id<256&&u.index<64)arrays[u.object_id].items[u.index]=u.old_value;
    else if(u.kind==KH_UNDO_OBJECT_COUNT&&u.object_id<256)objects[u.object_id].count=u.old_count;
    else if(u.kind==KH_UNDO_OBJECT_VALUE&&u.object_id<256&&u.index<64)objects[u.object_id].props[u.index]=u.old_property;
    else if(u.kind==KH_UNDO_OBJECT_DELETE&&u.object_id<256&&u.index<64){
      KhObject *o=&objects[u.object_id];
      if(o->count<64&&u.index<=o->count){
        for(uint32_t i=o->count;i>u.index;i--)o->props[i]=o->props[i-1];
        o->props[u.index]=u.old_property;o->count++;
      }
    }
  }
}
static int __attribute__((unused)) kh_array_set(uint32_t id,uint32_t index,KhValue value){
  if(id>=array_count||index>=arrays[id].count){runtime_error=16;return 0;}
  if(!kh_undo_push((KhUndo){.kind=KH_UNDO_ARRAY_VALUE,.object_id=id,.index=index,.old_value=arrays[id].items[index]}))return 0;
  arrays[id].items[index]=value;return 1;
}
static int kh_array_append(uint32_t id,KhValue value){
  if(id>=array_count||arrays[id].count>=64){runtime_error=15;return 0;}
  if(!kh_undo_push((KhUndo){.kind=KH_UNDO_ARRAY_COUNT,.object_id=id,.old_count=arrays[id].count}))return 0;
  arrays[id].items[arrays[id].count++]=value;return 1;
}
static int __attribute__((unused)) kh_object_set(uint32_t id,uint32_t key_start,uint32_t key_len,KhValue value){
  if(id>=object_count){runtime_error=15;return 0;}
  KhObject *o=&objects[id];
  for(uint32_t i=0;i<o->count;i++)if(name_eq(o->props[i].key_start,o->props[i].key_len,key_start,key_len)){
    if(!kh_undo_push((KhUndo){.kind=KH_UNDO_OBJECT_VALUE,.object_id=id,.index=i,.old_property=o->props[i]}))return 0;
    o->props[i].value=value;return 1;
  }
  if(o->count>=64){runtime_error=15;return 0;}
  if(!kh_undo_push((KhUndo){.kind=KH_UNDO_OBJECT_COUNT,.object_id=id,.old_count=o->count}))return 0;
  o->props[o->count++]=(KhProperty){key_start,key_len,value};return 1;
}
static int __attribute__((unused)) kh_object_delete(uint32_t id,uint32_t key_start,uint32_t key_len){
  if(id>=object_count){runtime_error=15;return 0;}
  KhObject *o=&objects[id];
  for(uint32_t i=0;i<o->count;i++)if(name_eq(o->props[i].key_start,o->props[i].key_len,key_start,key_len)){
    if(!kh_undo_push((KhUndo){.kind=KH_UNDO_OBJECT_DELETE,.object_id=id,.index=i,.old_property=o->props[i]}))return 0;
    for(uint32_t j=i+1;j<o->count;j++)o->props[j-1]=o->props[j];o->count--;return 1;
  }
  return 1;
}
static KhHandler handlers[32];
static uint8_t *OUT; static uint32_t OUTCAP, OUTLEN;
static uint8_t KH_HEAP[65536]; static uint32_t KH_HEAP_LEN;
extern uint32_t kh_decimal_eval(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern int32_t kh_decimal_compare(uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_format_fixed(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_unary(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_mod(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_sqrt(uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_power_int(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_transcendental(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t kh_decimal_error(void);
static void out_byte(uint8_t c){if(OUTLEN<OUTCAP)OUT[OUTLEN]=c;OUTLEN++;}
static void out_span(uint32_t st,uint32_t len){for(uint32_t i=0;i<len;i++)out_byte(S[st+i]);}
static void out_heap_span(uint32_t st,uint32_t len){for(uint32_t i=0;i<len;i++)out_byte(KH_HEAP[st+i]);}
static void out_text(const char*x){while(*x)out_byte((uint8_t)*x++);}
static int name_eq(uint32_t a,uint32_t al,uint32_t b,uint32_t bl){if(al!=bl)return 0;for(uint32_t i=0;i<al;i++)if(S[a+i]!=S[b+i])return 0;return 1;}
static int kh_object_index_key(const KhProperty *p,uint32_t *index){
  if(!p->key_len||p->key_len>10)return 0;
  if(p->key_len>1&&S[p->key_start]=='0')return 0;
  uint64_t n=0;
  for(uint32_t i=0;i<p->key_len;i++){
    uint8_t c=S[p->key_start+i];
    if(c<'0'||c>'9')return 0;
    n=n*10u+(uint64_t)(c-'0');
    if(n>4294967294ULL)return 0;
  }
  *index=(uint32_t)n;
  return 1;
}
static uint32_t kh_object_enum_order(const KhObject *o,uint32_t order[64]){
  uint8_t used[64]={0};
  uint32_t count=0;
  for(;;){
    int best=-1;uint32_t best_index=UINT32_MAX;
    for(uint32_t i=0;i<o->count;i++){
      uint32_t index;
      if(!used[i]&&kh_object_index_key(&o->props[i],&index)&&(best<0||index<best_index)){
        best=(int)i;best_index=index;
      }
    }
    if(best<0)break;
    order[count++]=(uint32_t)best;used[best]=1;
  }
  for(uint32_t i=0;i<o->count;i++)if(!used[i])order[count++]=i;
  return count;
}
static void out_number(double n){if(n!=n){out_text("NaN");return;}if(n==__builtin_inf()){out_text("Infinity");return;}if(n==-__builtin_inf()){out_text("-Infinity");return;}if(n>9000000000000.0||n< -9000000000000.0){out_text("[عدد خارج نطاق العرض]");return;}int neg=n<0;if(neg){out_byte('-');n=-n;}uint64_t scaled=(uint64_t)(n*1000000.0+0.5);uint64_t whole=scaled/1000000u, frac=scaled%1000000u;char tmp[24];uint32_t k=0;if(!whole)tmp[k++]='0';while(whole){tmp[k++]=(char)('0'+whole%10);whole/=10;}while(k)out_byte((uint8_t)tmp[--k]);if(frac){out_byte('.');char f[6];for(int i=5;i>=0;i--){f[i]=(char)('0'+frac%10);frac/=10;}int end=6;while(end>0&&f[end-1]=='0')end--;for(int i=0;i<end;i++)out_byte((uint8_t)f[i]);}}
static int kh_decimal_text(KhValue v,uint8_t *tmp,uint32_t cap,const uint8_t **ptr,uint32_t *len){
  if(v.type==9){if(v.start>KH_HEAP_LEN||v.length>KH_HEAP_LEN-v.start)return 0;*ptr=KH_HEAP+v.start;*len=v.length;return 1;}
  if(v.type!=1)return 0;
  if(v.start!=UINT32_MAX&&v.length&&v.start<=65536u){*ptr=S+v.start;*len=v.length;return 1;}
  uint8_t *save=OUT;uint32_t savecap=OUTCAP,savelen=OUTLEN;OUT=tmp;OUTCAP=cap;OUTLEN=0;out_number(v.number);uint32_t n=OUTLEN;OUT=save;OUTCAP=savecap;OUTLEN=savelen;if(n>cap)return 0;*ptr=tmp;*len=n;return 1;
}
static uint32_t kh_decimal_scale(const uint8_t *p,uint32_t n){for(uint32_t i=0;i<n;i++)if(p[i]=='.')return n-i-1;return 0;}
static int kh_decimal_binary_value(uint32_t op,KhValue a,KhValue b,KhValue *out){
  uint8_t ta[512],tb[512];const uint8_t *pa,*pb;uint32_t na,nb;
  if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na)||!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb))return 0;
  uint32_t scale=0;
  if(op==1||op==2){uint32_t sa=kh_decimal_scale(pa,na),sb=kh_decimal_scale(pb,nb);scale=sa>sb?sa:sb;}
  else if(op==3){uint32_t sa=kh_decimal_scale(pa,na),sb=kh_decimal_scale(pb,nb);scale=sa+sb;if(scale>100)scale=100;}
  else scale=100;
  if(KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;
  uint32_t n=kh_decimal_eval(op,(uint32_t)(uintptr_t)pa,na,(uint32_t)(uintptr_t)pb,nb,scale,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);
  if(!n)return 0;
  /* Canonicalize trailing fractional zeroes to preserve ordinary display behavior. */
  int has_dot=0;for(uint32_t di=0;di<n;di++)if(KH_HEAP[at+di]=='.')has_dot=1;
  while(n&&KH_HEAP[at+n-1]=='0'&&has_dot)n--;
  if(n&&KH_HEAP[at+n-1]=='.')n--;
  if(!n){KH_HEAP[at]='0';n=1;}
  KH_HEAP_LEN=at+n;*out=(KhValue){9,at,n,0};return 1;
}
static int kh_decimal_to_double(KhValue v,double *out){
  if(v.type!=9)return v.type==1?(*out=v.number,1):0;
  double x=0.0;int sign=1;uint32_t i=0;if(v.length&&KH_HEAP[v.start]=='-'){sign=-1;i++;}
  int frac=0;double f=0.1;for(;i<v.length;i++){uint8_t c=KH_HEAP[v.start+i];if(c=='.'){frac=1;continue;}if(c<'0'||c>'9')return 0;if(!frac)x=x*10.0+(c-'0');else{ x+=(c-'0')*f;f*=0.1; }}*out=sign*x;return 1;
}
static int kh_store_decimal_token(uint32_t st,uint32_t len,KhValue *out){
  uint8_t digits[256],text[512];uint32_t nd=0,before=0;int sign=1,dot=0,exp_sign=1,exp=0,exp_mode=0,exp_digits=0;
  uint32_t i=0;if(!len)return 0;if(S[st+i]=='-'||S[st+i]=='+'){if(S[st+i]=='-')sign=-1;i++;}
  for(;i<len;i++){uint8_t c=S[st+i];if(c>='0'&&c<='9'){if(exp_mode){if(exp<10000)exp=exp*10+(c-'0');exp_digits++;}else{if(nd>=sizeof(digits))return 0;digits[nd++]=c;if(!dot)before++;}}else if(c=='.'&&!dot&&!exp_mode)dot=1;else if((c=='e'||c=='E')&&!exp_mode){exp_mode=1;if(i+1<len&&(S[st+i+1]=='+'||S[st+i+1]=='-')){if(S[st+i+1]=='-')exp_sign=-1;i++;}}else return 0;}
  if(!nd||(exp_mode&&!exp_digits))return 0;int32_t point=(int32_t)before+exp_sign*exp;if(point>400||point< -100)return 0;if(point<0&&-point+(int32_t)nd>100)return 0;if(point<(int32_t)nd&&point>=0&&(int32_t)nd-point>100)return 0;
  uint32_t n=0;if(sign<0){int nz=0;for(uint32_t k=0;k<nd;k++)if(digits[k]!='0')nz=1;if(nz)text[n++]='-';}
  if(point<=0){text[n++]='0';text[n++]='.';for(int32_t z=0;z< -point;z++)text[n++]='0';for(uint32_t k=0;k<nd;k++)text[n++]=digits[k];}
  else if(point>=(int32_t)nd){for(uint32_t k=0;k<nd;k++)text[n++]=digits[k];for(int32_t z=(int32_t)nd;z<point;z++)text[n++]='0';}
  else{for(int32_t k=0;k<point;k++)text[n++]=digits[k];text[n++]='.';for(uint32_t k=(uint32_t)point;k<nd;k++)text[n++]=digits[k];}
  uint32_t dot_at=n;for(uint32_t k=0;k<n;k++)if(text[k]=='.'){dot_at=k;break;}if(dot_at<n){while(n>dot_at+1&&text[n-1]=='0')n--;if(n==dot_at+1)n=dot_at;}
  uint32_t sign_len=(n&&text[0]=='-')?1u:0u,first=sign_len;while(first+1<n&&text[first]=='0'&&text[first+1]!='.')first++;if(first>sign_len){uint32_t w=sign_len;for(uint32_t k=first;k<n;k++)text[w++]=text[k];n=w;}
  if(n==0||(n==1&&text[0]=='-')){text[0]='0';n=1;}
  if(n>sizeof(KH_HEAP)-KH_HEAP_LEN)return 0;uint32_t at=KH_HEAP_LEN;for(uint32_t k=0;k<n;k++)KH_HEAP[KH_HEAP_LEN++]=text[k];*out=(KhValue){9,at,n,0};return 1;
}
static int kh_numeric_value(KhValue v){return v.type==1||v.type==9;}
static int kh_numeric_truthy(KhValue v){if(v.type==1||v.type==7)return v.number!=0.0;if(v.type==9){for(uint32_t i=0;i<v.length;i++)if(KH_HEAP[v.start+i]>='1'&&KH_HEAP[v.start+i]<='9')return 1;return 0;}return 0;}
static int kh_num_compare_values(KhValue a,KhValue b){uint8_t ta[512],tb[512];const uint8_t *pa,*pb;uint32_t na,nb;if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na)||!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb))return 0;return kh_decimal_compare((uint32_t)(uintptr_t)pa,na,(uint32_t)(uintptr_t)pb,nb);}
static int kh_decimal_unary_heap(uint32_t op,KhValue a,KhValue *out){
  uint8_t tmp[512];const uint8_t *p;uint32_t n;
  if(!kh_decimal_text(a,tmp,sizeof(tmp),&p,&n)||KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;
  uint32_t written=kh_decimal_unary(op,(uint32_t)(uintptr_t)p,n,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);
  if(!written)return 0;
  int dot=0;for(uint32_t di=0;di<written;di++)if(KH_HEAP[at+di]=='.')dot=1;
  while(written>1&&KH_HEAP[at+written-1]=='0'&&dot)written--;
  if(written&&KH_HEAP[at+written-1]=='.')written--;
  KH_HEAP_LEN=at+written;*out=(KhValue){9,at,written,0};return 1;
}
static int kh_decimal_sqrt_heap(KhValue a,KhValue *out){
  uint8_t tmp[512];const uint8_t *p;uint32_t n;if(!kh_decimal_text(a,tmp,sizeof(tmp),&p,&n)||KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;uint32_t written=kh_decimal_sqrt((uint32_t)(uintptr_t)p,n,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);if(!written)return 0;
  int dot=0;for(uint32_t i=0;i<written;i++)if(KH_HEAP[at+i]=='.')dot=1;while(written>1&&KH_HEAP[at+written-1]=='0'&&dot)written--;if(written&&KH_HEAP[at+written-1]=='.')written--;KH_HEAP_LEN=at+written;*out=(KhValue){9,at,written,0};return 1;
}
static int kh_decimal_power_int_heap(KhValue a,KhValue b,KhValue *out){
  uint8_t ta[512],tb[512];const uint8_t *pa,*pb;uint32_t na,nb;if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na)||!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb)||KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;uint32_t written=kh_decimal_power_int((uint32_t)(uintptr_t)pa,na,(uint32_t)(uintptr_t)pb,nb,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);if(!written)return 0;
  int dot=0;for(uint32_t i=0;i<written;i++)if(KH_HEAP[at+i]=='.')dot=1;while(written>1&&KH_HEAP[at+written-1]=='0'&&dot)written--;if(written&&KH_HEAP[at+written-1]=='.')written--;KH_HEAP_LEN=at+written;*out=(KhValue){9,at,written,0};return 1;
}
static int kh_decimal_trans_heap(uint32_t op,KhValue a,KhValue b,KhValue *out){
  uint8_t ta[512],tb[512];const uint8_t *pa,*pb=NULL;uint32_t na,nb=0;
  if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na))return 0;
  if(op==5||op==6){if(!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb))return 0;}
  if(KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;
  uint32_t n=kh_decimal_transcendental(op,(uint32_t)(uintptr_t)pa,na,(uint32_t)(uintptr_t)pb,nb,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);
  if(!n)return 0;
  int dot=0;for(uint32_t i=0;i<n;i++)if(KH_HEAP[at+i]=='.')dot=1;
  while(n&&dot&&KH_HEAP[at+n-1]=='0')n--;
  if(n&&KH_HEAP[at+n-1]=='.')n--;
  if(!n){KH_HEAP[at]='0';n=1;}
  KH_HEAP_LEN=at+n;*out=(KhValue){9,at,n,0};return 1;
}
static int kh_decimal_is_zero(KhValue v){uint8_t t[512];const uint8_t*p;uint32_t n;if(!kh_decimal_text(v,t,sizeof(t),&p,&n))return 0;for(uint32_t i=0;i<n;i++)if(p[i]>='1'&&p[i]<='9')return 0;return 1;}
static int kh_decimal_is_negative(KhValue v){uint8_t t[512];const uint8_t*p;uint32_t n;return kh_decimal_text(v,t,sizeof(t),&p,&n)&&n&&p[0]=='-';}
static int kh_decimal_is_integer(KhValue v){uint8_t t[512];const uint8_t*p;uint32_t n;if(!kh_decimal_text(v,t,sizeof(t),&p,&n))return 0;for(uint32_t i=0;i<n;i++)if(p[i]=='.')return 0;return 1;}
static int kh_heap_zero(KhValue*out){if(KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;uint32_t at=KH_HEAP_LEN;KH_HEAP[KH_HEAP_LEN++]='0';*out=(KhValue){9,at,1,0};return 1;}
static int kh_decimal_promote_bool(KhValue *v){
  if(v->type!=7)return 1;
  if(KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN;KH_HEAP[KH_HEAP_LEN++]=(v->number!=0.0)?'1':'0';
  *v=(KhValue){9,at,1,0};return 1;
}
static int kh_decimal_mod_heap(KhValue a,KhValue b,KhValue *out){
  uint8_t ta[512],tb[512];const uint8_t *pa,*pb;uint32_t na,nb;
  if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na)||!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb)||KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;
  uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;
  uint32_t written=kh_decimal_mod((uint32_t)(uintptr_t)pa,na,(uint32_t)(uintptr_t)pb,nb,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);
  if(!written)return 0;
  int dot=0;for(uint32_t di=0;di<written;di++)if(KH_HEAP[at+di]=='.')dot=1;
  while(written>1&&KH_HEAP[at+written-1]=='0'&&dot)written--;
  if(written&&KH_HEAP[at+written-1]=='.')written--;
  KH_HEAP_LEN=at+written;*out=(KhValue){9,at,written,0};return 1;
}
static int kh_decimal_fixed_heap(KhValue a,uint32_t decimals,KhValue *out){uint8_t tmp[512];const uint8_t *p;uint32_t n;if(!kh_decimal_text(a,tmp,sizeof(tmp),&p,&n)||KH_HEAP_LEN>=sizeof(KH_HEAP))return 0;uint32_t at=KH_HEAP_LEN,cap=(uint32_t)sizeof(KH_HEAP)-at;uint32_t written=kh_decimal_format_fixed((uint32_t)(uintptr_t)p,n,decimals,(uint32_t)(uintptr_t)(KH_HEAP+at),cap);if(!written)return 0;KH_HEAP_LEN=at+written;*out=(KhValue){4,at,written,0};return 1;}


static void out_value(KhValue v,uint32_t depth){
  if(v.type==KH_V_UNDEFINED){out_text("undefined");return;}
  if(v.type==6){out_text("null");return;}
  if(v.type==7){out_text(v.number!=0.0?"true":"false");return;}
  if(v.type==1){out_number(v.number);return;}
  if(v.type==9&&v.start<=KH_HEAP_LEN&&v.length<=KH_HEAP_LEN-v.start){out_heap_span(v.start,v.length);return;}
  if(v.type==2){out_span(v.start,v.length);return;}
  if(v.type==4&&v.start<=KH_HEAP_LEN&&v.length<=KH_HEAP_LEN-v.start){out_heap_span(v.start,v.length);return;}
  if(v.type==3&&v.start<array_count&&depth<8){KhArray*a=&arrays[v.start];out_byte('[');for(uint32_t i=0;i<a->count;i++){if(i)out_text(", ");out_value(a->items[i],depth+1);}out_byte(']');return;}
  if(v.type==8&&v.start<object_count&&depth<8){KhObject*o=&objects[v.start];uint32_t order[64];uint32_t n=kh_object_enum_order(o,order);out_byte('{');for(uint32_t i=0;i<n;i++){KhProperty*p=&o->props[order[i]];if(i)out_text(", ");out_span(p->key_start,p->key_len);out_text(": ");out_value(p->value,depth+1);}out_byte('}');return;}
  out_text("قيمة غير صالحة");
}
static uint8_t kh_text_byte(KhValue v,uint32_t i);
/* JavaScript String(value) semantics needed by انضم.: arrays flatten by comma,
   null/undefined array entries become empty fields, and objects stringify plainly. */
static void out_join_value(KhValue v,uint32_t depth){
  if(v.type==KH_V_UNDEFINED||v.type==6)return;
  if(v.type==7){out_text(v.number!=0.0?"true":"false");return;}
  if(v.type==1){out_number(v.number);return;}
  if(v.type==9&&v.start<=KH_HEAP_LEN&&v.length<=KH_HEAP_LEN-v.start){out_heap_span(v.start,v.length);return;}
  if(v.type==2){out_span(v.start,v.length);return;}
  if(v.type==4&&v.start<=KH_HEAP_LEN&&v.length<=KH_HEAP_LEN-v.start){out_heap_span(v.start,v.length);return;}
  if(v.type==3&&v.start<array_count&&depth<8){KhArray*a=&arrays[v.start];for(uint32_t i=0;i<a->count;i++){if(i)out_byte(',');out_join_value(a->items[i],depth+1);}return;}
  if(v.type==8){out_text("[object Object]");return;}
  out_text("undefined");
}
static void out_join_scalar(KhValue v){
  if(v.type==KH_V_UNDEFINED){out_text("undefined");return;}
  if(v.type==6){out_text("null");return;}
  if(v.type==8){out_text("[object Object]");return;}
  if(v.type==3){out_join_value(v,0);return;}
  out_join_value(v,0);
}
static int kh_promote_join_array(KhValue *v){
  if(v->type==3&&v->start<array_count)return 1;
  if(v->type==6||v->type==KH_V_UNDEFINED||v->type==8){
    const char *txt=v->type==6?"null":(v->type==KH_V_UNDEFINED?"undefined":"[object Object]");
    uint32_t n=0;while(txt[n])n++;
    if(n>sizeof(KH_HEAP)-KH_HEAP_LEN){runtime_error=27;return 0;}
    uint32_t at=KH_HEAP_LEN;for(uint32_t i=0;i<n;i++)KH_HEAP[KH_HEAP_LEN++]=(uint8_t)txt[i];
    *v=(KhValue){4,at,n,0};
  }
  if(array_count>=256){runtime_error=15;return 0;}
  KhArray *ar=&arrays[array_count];ar->count=0;
  if(v->type==2||v->type==4){
    uint32_t n=v->length,part=0;int comma=0;
    for(uint32_t i=0;i<n;i++)if(kh_text_byte(*v,i)==','){comma=1;break;}
    uint8_t delim=comma?',':'\n';
    for(uint32_t i=0;i<=n;i++)if(i==n||kh_text_byte(*v,i)==delim){
      uint32_t lo=part,hi=i;
      if(comma){while(lo<hi&&(kh_text_byte(*v,lo)==' '||kh_text_byte(*v,lo)=='\t'||kh_text_byte(*v,lo)=='\r'))lo++;while(hi>lo&&(kh_text_byte(*v,hi-1)==' '||kh_text_byte(*v,hi-1)=='\t'||kh_text_byte(*v,hi-1)=='\r'))hi--;}
      if(ar->count>=64){runtime_error=15;return 0;}
      ar->items[ar->count++]=(KhValue){v->type,v->start+lo,hi-lo,0};part=i+1;
    }
  }else{
    if(v->type!=1&&v->type!=9&&v->type!=6&&v->type!=7&&v->type!=KH_V_UNDEFINED&&v->type!=8){runtime_error=26;return 0;}
    ar->items[ar->count++]=*v;
  }
  v->type=3;v->start=array_count++;v->length=0;v->number=0;return 1;
}
static int push(KhValue v){if(vsp>=512){runtime_error=5;return 0;}vstack[vsp++]=v;return 1;}
static int pop(KhValue *v){if(!vsp){runtime_error=6;return 0;}*v=vstack[--vsp];return 1;}
static int get_var(uint32_t st,uint32_t len,KhValue *v){if(frame_depth){KhFrame*f=&frames[frame_depth-1];for(uint32_t i=0;i<f->local_count;i++)if(name_eq(st,len,f->locals[i].start,f->locals[i].length)){*v=f->locals[i].value;return 1;}}for(uint32_t i=0;i<var_count;i++)if(name_eq(st,len,vars[i].start,vars[i].length)){*v=vars[i].value;return 1;}return 0;}
static int set_var(uint32_t st,uint32_t len,KhValue v){if(frame_depth){KhFrame*f=&frames[frame_depth-1];for(uint32_t i=0;i<f->local_count;i++)if(name_eq(st,len,f->locals[i].start,f->locals[i].length)){f->locals[i].value=v;return 1;}if(f->local_count>=32){runtime_error=7;return 0;}f->locals[f->local_count++]=(KhLocal){st,len,v};return 1;}for(uint32_t i=0;i<var_count;i++)if(name_eq(st,len,vars[i].start,vars[i].length)){vars[i].value=v;return 1;}if(var_count>=256){runtime_error=7;return 0;}vars[var_count].start=st;vars[var_count].length=len;vars[var_count].value=v;var_count++;return 1;}
static int kh_text_compare(KhValue a,KhValue b);
static uint8_t kh_sort_buf_a[65536],kh_sort_buf_b[65536];
static int kh_sort_string(KhValue v,uint8_t *buf,uint32_t cap,uint32_t *length){
  uint8_t *save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
  OUT=buf;OUTCAP=cap;OUTLEN=0;out_join_scalar(v);
  uint32_t n=OUTLEN;OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;
  if(n>cap){runtime_error=27;return 0;}*length=n;return 1;
}
static int kh_sort_parse_number(const uint8_t *p,uint32_t n,double *out){
  uint32_t lo=0,hi=n;while(lo<hi&&(p[lo]==' '||p[lo]=='\t'||p[lo]=='\r'||p[lo]=='\n'||p[lo]=='\f'||p[lo]=='\v'))lo++;
  while(hi>lo&&(p[hi-1]==' '||p[hi-1]=='\t'||p[hi-1]=='\r'||p[hi-1]=='\n'||p[hi-1]=='\f'||p[hi-1]=='\v'))hi--;
  if(lo==hi)return 0;uint32_t i=lo;int sign=1;if(p[i]=='+'||p[i]=='-'){if(p[i++]=='-')sign=-1;if(i==hi)return 0;}
  double x=0.0;uint32_t digits=0;while(i<hi&&p[i]>='0'&&p[i]<='9'){x=x*10.0+(double)(p[i++]-'0');digits++;}
  if(i<hi&&p[i]=='.'){i++;double f=0.1;while(i<hi&&p[i]>='0'&&p[i]<='9'){x+=(double)(p[i++]-'0')*f;f*=0.1;digits++;}}
  if(!digits)return 0;
  if(i<hi&&(p[i]=='e'||p[i]=='E')){i++;int es=1;if(i<hi&&(p[i]=='+'||p[i]=='-')){if(p[i++]=='-')es=-1;}uint32_t ed=0;int e=0;while(i<hi&&p[i]>='0'&&p[i]<='9'){if(e<10000)e=e*10+(p[i]-'0');i++;ed++;}if(!ed)return 0;double m=1.0;for(int j=0;j<e&&j<308;j++)m*=10.0;if(es<0)x/=m;else x*=m;}
  if(i!=hi)return 0;*out=sign*x;return 1;
}
static int kh_sort_number(KhValue v,double *out){
  if(v.type==1){*out=v.number;return 1;}
  if(v.type==7){*out=v.number!=0.0?1.0:0.0;return 1;}
  if(v.type==6){*out=0.0;return 1;}
  uint32_t n=0;if(!kh_sort_string(v,kh_sort_buf_a,sizeof(kh_sort_buf_a),&n))return 0;
  return kh_sort_parse_number(kh_sort_buf_a,n,out);
}
static int kh_value_cmp(KhValue a,KhValue b){
  /* Keep native numeric values on the decimal comparison path.
     Booleans and null retain the historical numeric sort coercion. */
  if((a.type==1||a.type==9||a.type==7||a.type==6)&&
     (b.type==1||b.type==9||b.type==7||b.type==6)){
    if(a.type==7)a=(KhValue){1,0,0,a.number!=0.0?1.0:0.0};
    else if(a.type==6)a=(KhValue){1,0,0,0.0};
    if(b.type==7)b=(KhValue){1,0,0,b.number!=0.0?1.0:0.0};
    else if(b.type==6)b=(KhValue){1,0,0,0.0};
    return kh_num_compare_values(a,b);
  }
  double na=0.0,nb=0.0;int an=kh_sort_number(a,&na),bn=kh_sort_number(b,&nb);
  if(runtime_error)return 0;
  if(an&&bn){if(na<nb)return -1;if(na>nb)return 1;return 0;}
  uint32_t al=0,bl=0;
  if(!kh_sort_string(a,kh_sort_buf_a,sizeof(kh_sort_buf_a),&al)||!kh_sort_string(b,kh_sort_buf_b,sizeof(kh_sort_buf_b),&bl))return 0;
  uint32_t n=al<bl?al:bl;for(uint32_t i=0;i<n;i++){if(kh_sort_buf_a[i]<kh_sort_buf_b[i])return -1;if(kh_sort_buf_a[i]>kh_sort_buf_b[i])return 1;}
  return al<bl?-1:al>bl?1:0;
}
static int kh_value_equal(KhValue a,KhValue b){
  if(a.type==b.type&&(a.type==KH_V_UNDEFINED||a.type==6))return 1;
  if((a.type==1||a.type==7)&&(b.type==1||b.type==7)&&a.type==b.type)return a.number==b.number;
  if(kh_numeric_value(a)&&kh_numeric_value(b))return kh_num_compare_values(a,b)==0;
  if((a.type==2||a.type==4)&&(b.type==2||b.type==4)){if(a.length!=b.length)return 0;for(uint32_t i=0;i<a.length;i++){uint8_t x=a.type==2?S[a.start+i]:KH_HEAP[a.start+i];uint8_t y=b.type==2?S[b.start+i]:KH_HEAP[b.start+i];if(x!=y)return 0;}return 1;}
  if(a.type==3&&b.type==3&&a.start<array_count&&b.start<array_count){KhArray*x=&arrays[a.start],*y=&arrays[b.start];if(x->count!=y->count)return 0;for(uint32_t i=0;i<x->count;i++)if(!kh_value_equal(x->items[i],y->items[i]))return 0;return 1;}
  if(a.type==8&&b.type==8)return a.start==b.start;
  return 0;
}
static uint8_t kh_text_byte(KhValue v,uint32_t i){return v.type==2?S[v.start+i]:KH_HEAP[v.start+i];}
static int kh_text_compare(KhValue a,KhValue b){uint32_t n=a.length<b.length?a.length:b.length;for(uint32_t i=0;i<n;i++){uint8_t x=kh_text_byte(a,i),y=kh_text_byte(b,i);if(x<y)return -1;if(x>y)return 1;}return a.length<b.length?-1:a.length>b.length?1:0;}
static int kh_text_has(KhValue v,const char*needle){if(v.type!=2&&v.type!=4)return 0;uint32_t n=0;while(needle[n])n++;if(!n||n>v.length)return 0;for(uint32_t i=0;i+n<=v.length;i++){uint32_t j=0;while(j<n&&kh_text_byte(v,i+j)==(uint8_t)needle[j])j++;if(j==n)return 1;}return 0;}
static uint8_t kh_ascii_lower(uint8_t c){return c>='A'&&c<='Z'?(uint8_t)(c+32):c;}
static int kh_text_has_ascii_ci(KhValue v,const char*needle){if(v.type!=2&&v.type!=4)return 0;uint32_t n=0;while(needle[n])n++;if(!n||n>v.length)return 0;for(uint32_t i=0;i+n<=v.length;i++){uint32_t j=0;while(j<n&&kh_ascii_lower(kh_text_byte(v,i+j))==kh_ascii_lower((uint8_t)needle[j]))j++;if(j==n)return 1;}return 0;}
static int kh_sort_desc(KhValue v){return kh_text_has(v,"تنازل")||kh_text_has(v,"عكس")||kh_text_has(v,"نازل")||kh_text_has_ascii_ci(v,"desc");}
static int kh_compare_values(KhValue a,KhValue b,uint32_t op){if(op==BC_EQ)return kh_value_equal(a,b);if(op==BC_NE)return !kh_value_equal(a,b);int c;if(kh_numeric_value(a)&&kh_numeric_value(b))c=kh_num_compare_values(a,b);else if((a.type==2||a.type==4)&&(b.type==2||b.type==4))c=kh_text_compare(a,b);else return 0;return op==BC_GT?c>0:op==BC_LT?c<0:op==BC_GE?c>=0:op==BC_LE?c<=0:0;}
static int kh_as_array(KhValue *v){if(v->type==3&&v->start<array_count)return 1;if(v->type!=1&&v->type!=9&&v->type!=2&&v->type!=4&&v->type!=6&&v->type!=7)return 0;if(array_count>=256){runtime_error=15;return 0;}KhArray *ar=&arrays[array_count];ar->count=1;ar->items[0]=*v;v->type=3;v->start=array_count++;v->length=0;v->number=0;return 1;}
static int kh_promote_find_array(KhValue *v){
  if(v->type==3&&v->start<array_count)return 1;
  if(v->type==2||v->type==4){
    if(array_count>=256){runtime_error=15;return 0;}
    uint32_t id=array_count++, count=0, part=0, n=v->length;
    int has_comma=0;
    for(uint32_t i=0;i<n;i++)if(kh_text_byte(*v,i)==','){has_comma=1;break;}
    uint8_t sep=(uint8_t)(has_comma?',':'\n');
    for(uint32_t i=0;i<=n;i++){
      if(i==n||kh_text_byte(*v,i)==sep){
        uint32_t lo=part,hi=i;
        while(lo<hi&&(kh_text_byte(*v,lo)==' '||kh_text_byte(*v,lo)=='\t'||kh_text_byte(*v,lo)=='\r'))lo++;
        while(hi>lo&&(kh_text_byte(*v,hi-1)==' '||kh_text_byte(*v,hi-1)=='\t'||kh_text_byte(*v,hi-1)=='\r'))hi--;
        if(count>=64){runtime_error=15;return 0;}
        arrays[id].items[count++]=(KhValue){v->type,v->start+lo,hi-lo,0};
        part=i+1;
      }
    }
    arrays[id].count=count;
    v->type=3;v->start=id;v->length=0;v->number=0;
    return 1;
  }
  return kh_as_array(v);
}
static int kh_promote_slice_value(KhValue *v){
  if(v->type==3&&v->start<array_count)return 1;
  if(v->type==1||v->type==9||v->type==6||v->type==7)return kh_as_array(v);
  if(v->type!=2&&v->type!=4)return 0;
  uint32_t end=v->start+v->length, delim=',';
  int has_comma=0;
  for(uint32_t i=v->start;i<end;i++)if(kh_text_byte(*v,i-v->start)==','){has_comma=1;break;}
  if(!has_comma)delim='\n';
  if(array_count>=256){runtime_error=15;return 0;}
  uint32_t id=array_count++;
  KhArray *ar=&arrays[id];ar->count=0;
  uint32_t part=v->start;
  for(uint32_t i=v->start;i<=end;i++){
    if(i==end||kh_text_byte(*v,i-v->start)==delim){
      uint32_t lo=part,hi=i;
      if(delim==','){
        while(lo<hi&&(kh_text_byte(*v,lo-v->start)==' '||kh_text_byte(*v,lo-v->start)=='\t'))lo++;
        while(hi>lo&&(kh_text_byte(*v,hi-1-v->start)==' '||kh_text_byte(*v,hi-1-v->start)=='\t'))hi--;
      }
      if(ar->count>=64){runtime_error=15;return 0;}
      ar->items[ar->count++]=(KhValue){v->type,lo,hi-lo,0};
      part=i+1;
    }
  }
  v->type=3;v->start=id;v->length=0;v->number=0;
  return 1;
}
static uint32_t kh_text_offset(KhValue v,uint32_t cp_index){
  uint32_t i=0,cp=0;
  while(i<v.length&&cp<cp_index){uint8_t c=kh_text_byte(v,i);uint32_t n=(c<0x80)?1:((c&0xe0)==0xc0?2:((c&0xf0)==0xe0?3:((c&0xf8)==0xf0?4:1)));if(i+n>v.length)n=1;i+=n;cp++;}
  return i;
}
static uint32_t kh_text_count(KhValue v){uint32_t n=0;for(uint32_t i=0;i<v.length;i++)if((kh_text_byte(v,i)&0xc0)!=0x80)n++;return n;}
static int kh_stringify_heap(KhValue src,KhValue *dst){
  if(KH_HEAP_LEN>sizeof(KH_HEAP))return 0;
  uint8_t *save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
  uint32_t begin=KH_HEAP_LEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;
  out_join_scalar(src);
  if(OUTLEN>OUTCAP){OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;return 0;}
  KH_HEAP_LEN=OUTLEN;OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;
  *dst=(KhValue){4,begin,KH_HEAP_LEN-begin,0};return 1;
}
static int kh_to_text_heap(KhValue src,KhValue *dst){
  if(KH_HEAP_LEN>sizeof(KH_HEAP))return 0;
  uint8_t *save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
  uint32_t begin=KH_HEAP_LEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;
  if(src.type==3&&src.start<array_count){
    KhArray *ar=&arrays[src.start];
    for(uint32_t i=0;i<ar->count;i++){if(i)out_byte('\n');out_join_value(ar->items[i],0);}
  }else if(src.type!=6&&src.type!=KH_V_UNDEFINED){out_join_scalar(src);}
  if(OUTLEN>OUTCAP){OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;return 0;}
  KH_HEAP_LEN=OUTLEN;OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;
  *dst=(KhValue){4,begin,KH_HEAP_LEN-begin,0};return 1;
}
static int kh_digit_value(uint8_t c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static uint32_t kh_js_space_width(KhValue text,uint32_t i){
  if(i>=text.length)return 0;uint8_t a=kh_text_byte(text,i);
  if(a==32||(a>=9&&a<=13))return 1;
  if(i+1<text.length&&a==0xc2&&kh_text_byte(text,i+1)==0xa0)return 2;
  if(i+2<text.length){uint8_t b=kh_text_byte(text,i+1),c=kh_text_byte(text,i+2);
    if(a==0xef&&b==0xbb&&c==0xbf)return 3;
    if(a==0xe1&&b==0x9a&&c==0x80)return 3;
    if(a==0xe2&&b==0x80&&(c==0x80||(c>=0x81&&c<=0x8a)||c==0xa8||c==0xa9||c==0xaf))return 3;
    if(a==0xe2&&b==0x81&&c==0x9f)return 3;
    if(a==0xe3&&b==0x80&&c==0x80)return 3;
  }return 0;
}
static int kh_parse_js_number(KhValue text,double *out){
  uint32_t lo=0,hi=text.length;
  while(lo<hi){uint32_t w=kh_js_space_width(text,lo);if(!w)break;lo+=w;}
  while(hi>lo){uint32_t found=0;for(uint32_t w=1;w<=3&&w<=hi-lo;w++){uint32_t at=hi-w;if(kh_js_space_width(text,at)==w){found=w;break;}}if(!found)break;hi-=found;}
  if(lo==hi){*out=0.0;return 1;}
  uint32_t i=lo;int sign=1,had_sign=0;if(kh_text_byte(text,i)=='+'||kh_text_byte(text,i)=='-'){had_sign=1;if(kh_text_byte(text,i)=='-')sign=-1;i++;if(i==hi)return 0;}
  if(hi-i==8){const char *inf="Infinity";uint32_t j=0;while(j<8&&kh_text_byte(text,i+j)==(uint8_t)inf[j])j++;if(j==8){*out=sign>0?__builtin_inf():-__builtin_inf();return 1;}}
  if(!had_sign&&i+2<=hi&&kh_text_byte(text,i)=='0'&&(kh_text_byte(text,i+1)=='x'||kh_text_byte(text,i+1)=='X'||kh_text_byte(text,i+1)=='b'||kh_text_byte(text,i+1)=='B'||kh_text_byte(text,i+1)=='o'||kh_text_byte(text,i+1)=='O')){
    uint8_t prefix=kh_text_byte(text,i+1);int base=(prefix=='x'||prefix=='X')?16:((prefix=='b'||prefix=='B')?2:8);i+=2;if(i==hi)return 0;double value=0;for(;i<hi;i++){int d=kh_digit_value(kh_text_byte(text,i));if(d<0||d>=base)return 0;value=value*base+d;}*out=sign*value;return 1;
  }
  double value=0.0;int digits=0;
  while(i<hi){uint8_t c=kh_text_byte(text,i);if(c<'0'||c>'9')break;value=value*10.0+(c-'0');i++;digits++;}
  if(i<hi&&kh_text_byte(text,i)=='.'){i++;double f=0.1;while(i<hi){uint8_t c=kh_text_byte(text,i);if(c<'0'||c>'9')break;value+=(c-'0')*f;f*=0.1;i++;digits++;}}
  if(!digits)return 0;
  if(i<hi&&(kh_text_byte(text,i)=='e'||kh_text_byte(text,i)=='E')){i++;int es=1;if(i<hi&&(kh_text_byte(text,i)=='+'||kh_text_byte(text,i)=='-')){if(kh_text_byte(text,i)=='-')es=-1;i++;}if(i==hi)return 0;int e=0;while(i<hi){uint8_t c=kh_text_byte(text,i);if(c<'0'||c>'9')return 0;if(e<10000)e=e*10+(c-'0');i++;}double m=1.0;for(int j=0;j<e&&j<308;j++)m*=10.0;if(es<0)value/=m;else value*=m;}
  if(i!=hi)return 0;*out=sign*value;return 1;
}
static void kh_type_label(KhValue v,const char **label){
  if(v.type==9){*label="رقم";return;}
  if(v.type==1){*label=(v.start==UINT32_MAX&&v.length==1)?"منطقي":"رقم";return;}
  if(v.type==7){*label="منطقي";return;}
  if(v.type==2||v.type==4){
    const char *yes="صحيح",*no="خطأ";uint32_t yl=8,nl=6;int y=v.length==yl,n=v.length==nl;
    if(y){for(uint32_t i=0;i<yl;i++){uint8_t c=v.type==2?S[v.start+i]:kh_text_byte(v,i);if(c!=(uint8_t)yes[i]){y=0;break;}}}
    if(n){for(uint32_t i=0;i<nl;i++){uint8_t c=v.type==2?S[v.start+i]:kh_text_byte(v,i);if(c!=(uint8_t)no[i]){n=0;break;}}}
    *label=(y||n)?"منطقي":"نص";return;
  }
  if(v.type==3){*label="مصفوفة";return;}
  if(v.type==8){*label="كائن";return;}
  *label="غير معروف";
}
static int kh_label_heap(const char *label,KhValue *dst){uint32_t n=0;while(label[n])n++;if(n>sizeof(KH_HEAP)-KH_HEAP_LEN)return 0;uint32_t at=KH_HEAP_LEN;for(uint32_t i=0;i<n;i++)KH_HEAP[KH_HEAP_LEN++]=(uint8_t)label[i];*dst=(KhValue){4,at,n,0};return 1;}
/* Fixed decimal rendering for تنسيق. Mirrors the original scale -> floor(x+0.5) -> fixed-string flow.
   The bounded implementation supports 0..18 fractional digits and scaled magnitudes below 2^63. */
static int kh_fixed_format_heap(double value,uint32_t decimals,KhValue *dst){
  if(decimals>18)return 0;
  if(value!=value)return kh_label_heap("NaN",dst);
  if(value==__builtin_inf())return kh_label_heap("Infinity",dst);
  if(value==-__builtin_inf())return kh_label_heap("-Infinity",dst);
  double factor=1.0;for(uint32_t i=0;i<decimals;i++)factor*=10.0;
  double scaled=value*factor;
  if(scaled>9.0e18||scaled< -9.0e18)return 0;
  int negative=scaled<0.0;double magnitude=negative?-scaled:scaled;
  uint64_t rounded;
  if(!negative)rounded=(uint64_t)(magnitude+0.5);
  else{double t=magnitude-0.5;if(t<0.0)t=0.0;uint64_t q=(uint64_t)t; if((double)q<t)q++;rounded=q;}
  uint64_t unit=(uint64_t)factor;if(!unit)unit=1;
  uint64_t whole=rounded/unit,frac=rounded%unit;
  char rev[24];uint32_t rn=0;do{rev[rn++]=(char)('0'+whole%10);whole/=10;}while(whole&&rn<sizeof(rev));
  uint32_t need=(negative?1u:0u)+rn+(decimals?1u+decimals:0u);
  if(need>sizeof(KH_HEAP)-KH_HEAP_LEN)return 0;
  uint32_t at=KH_HEAP_LEN;if(negative&&rounded)KH_HEAP[KH_HEAP_LEN++]='-';
  while(rn)KH_HEAP[KH_HEAP_LEN++]=(uint8_t)rev[--rn];
  if(decimals){KH_HEAP[KH_HEAP_LEN++]='.';uint64_t div=unit/10u;for(uint32_t i=0;i<decimals;i++){uint32_t digit=div?(uint32_t)(frac/div):0;KH_HEAP[KH_HEAP_LEN++]=(uint8_t)('0'+digit);if(div)frac%=div; if(div>1)div/=10u;else div=0;}}
  *dst=(KhValue){4,at,KH_HEAP_LEN-at,0};return 1;
}
static int kh_string_equal_coerce(KhValue a,KhValue b){
  if(a.type==1&&b.type==1)return a.number==b.number;
  KhValue sa,sb;
  if(!kh_stringify_heap(a,&sa)||!kh_stringify_heap(b,&sb)){runtime_error=27;return 0;}
  if(sa.length!=sb.length)return 0;
  for(uint32_t i=0;i<sa.length;i++)if(kh_text_byte(sa,i)!=kh_text_byte(sb,i))return 0;
  return 1;
}
static int kh_string_index_coerce(KhValue a,KhValue b,int32_t *found){
  KhValue sa,sb;
  if(!kh_stringify_heap(a,&sa)||!kh_stringify_heap(b,&sb)){runtime_error=27;return 0;}
  *found=-1;
  if(!sb.length){*found=0;return 1;}
  if(sb.length>sa.length)return 1;
  for(uint32_t i=0;i+sb.length<=sa.length;i++){
    uint32_t j=0;while(j<sb.length&&kh_text_byte(sa,i+j)==kh_text_byte(sb,j))j++;
    if(j==sb.length){uint32_t units=0;for(uint32_t z=0;z<i;){uint8_t c=kh_text_byte(sa,z);uint32_t n=(c<0x80)?1:((c&0xe0)==0xc0?2:((c&0xf0)==0xe0?3:((c&0xf8)==0xf0?4:1)));if(z+n>i)n=1;units+=(n==4?2:1);z+=n;}*found=(int32_t)units;return 1;}
  }
  return 1;
}
static int kh_promote_map_array(KhValue *v){
  if(v->type==3&&v->start<array_count)return 1;
  if(v->type!=2&&v->type!=4){KhValue text_value;if(!kh_stringify_heap(*v,&text_value)){runtime_error=27;return 0;}*v=text_value;}
  if(array_count>=256){runtime_error=15;return 0;}
  uint32_t id=array_count++,count=0,part=0,n=v->length;
  for(uint32_t i=0;i<=n;i++)if(i==n||kh_text_byte(*v,i)=='\n'){
    if(count>=64){runtime_error=15;return 0;}
    arrays[id].items[count++]=(KhValue){v->type,v->start+part,i-part,0};part=i+1;
  }
  arrays[id].count=count;*v=(KhValue){3,id,0,0};return 1;
}
static int kh_promote_filter_array(KhValue *v){
  if(v->type==3&&v->start<array_count)return 1;
  if(v->type==1||v->type==9){if(array_count>=256){runtime_error=15;return 0;}KhArray*ar=&arrays[array_count];ar->count=1;ar->items[0]=*v;*v=(KhValue){3,array_count++,0,0};return 1;}
  if(v->type!=2&&v->type!=4){KhValue text_value;if(!kh_stringify_heap(*v,&text_value)){runtime_error=27;return 0;}*v=text_value;}
  if(array_count>=256){runtime_error=15;return 0;}
  uint32_t id=array_count++,count=0,part=0,n=v->length;int comma=0;
  for(uint32_t i=0;i<n;i++)if(kh_text_byte(*v,i)==','){comma=1;break;}
  uint8_t sep=comma?',':'\n';
  for(uint32_t i=0;i<=n;i++)if(i==n||kh_text_byte(*v,i)==sep){
    uint32_t lo=part,hi=i;
    if(comma){while(lo<hi&&(kh_text_byte(*v,lo)==' '||kh_text_byte(*v,lo)=='\t'||kh_text_byte(*v,lo)=='\r'))lo++;while(hi>lo&&(kh_text_byte(*v,hi-1)==' '||kh_text_byte(*v,hi-1)=='\t'||kh_text_byte(*v,hi-1)=='\r'))hi--;}
    if(count>=64){runtime_error=15;return 0;}
    arrays[id].items[count++]=(KhValue){v->type,v->start+lo,hi-lo,0};part=i+1;
  }
  arrays[id].count=count;*v=(KhValue){3,id,0,0};return 1;
}
static int kh_reverse_text(KhValue src,KhValue *dst){
  if(src.length>sizeof(KH_HEAP)-KH_HEAP_LEN)return 0;
  uint32_t out_start=KH_HEAP_LEN, end=src.length;
  while(end){
    uint32_t begin=end-1;
    while(begin>0&&(kh_text_byte(src,begin)&0xc0)==0x80)begin--;
    for(uint32_t j=begin;j<end;j++)KH_HEAP[KH_HEAP_LEN++]=kh_text_byte(src,j);
    end=begin;
  }
  *dst=(KhValue){4,out_start,KH_HEAP_LEN-out_start,0};
  return 1;
}
static int kh_make_chunk_array(KhArray *outer,const KhValue *items,uint32_t start,uint32_t count){if(array_count>=256)return 0;KhArray *chunk=&arrays[array_count];chunk->count=count;for(uint32_t i=0;i<count;i++)chunk->items[i]=items[start+i];outer->items[outer->count++]=(KhValue){3,array_count++,0,0};return 1;}
static uint32_t kh_utf8_width(uint8_t c){return c<0x80?1:((c&0xe0)==0xc0?2:((c&0xf0)==0xe0?3:((c&0xf8)==0xf0?4:1)));}
static int kh_text_replace_heap(KhValue source,KhValue oldv,KhValue newv,KhValue*out){
  KhValue a,b,c;if(!kh_stringify_heap(source,&a)||!kh_stringify_heap(oldv,&b)||!kh_stringify_heap(newv,&c)){runtime_error=27;return 0;}
  uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;uint32_t begin=KH_HEAP_LEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;
  uint32_t i=0;
  if(!b.length){
    for(;;){for(uint32_t j=0;j<c.length;j++)out_byte(kh_text_byte(c,j));if(i>=a.length)break;uint32_t w=kh_utf8_width(kh_text_byte(a,i));if(i+w>a.length)w=1;for(uint32_t j=0;j<w;j++)out_byte(kh_text_byte(a,i+j));i+=w;}
  }else{
    while(i<a.length){uint32_t j=0;while(j<b.length&&i+j<a.length&&kh_text_byte(a,i+j)==kh_text_byte(b,j))j++;if(j==b.length){for(uint32_t z=0;z<c.length;z++)out_byte(kh_text_byte(c,z));i+=b.length;}else{out_byte(kh_text_byte(a,i));i++;}}
  }
  if(OUTLEN>OUTCAP){OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;runtime_error=27;return 0;}
  KH_HEAP_LEN=OUTLEN;OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;*out=(KhValue){4,begin,KH_HEAP_LEN-begin,0};return 1;
}
static double kh_floor_d(double x){return __builtin_floor(x);}
static double kh_log_d(double x){
  if(x!=x)return __builtin_nan("");
  if(x==0.0)return -__builtin_huge_val();
  if(x<0.0)return __builtin_nan("");
  if(x==__builtin_huge_val())return x;
  int e=0;while(x>=1.4142135623730951){x*=0.5;e++;if(e>2048)return __builtin_huge_val();}
  while(x<0.7071067811865476){x*=2.0;e--;if(e< -2048)return -__builtin_huge_val();}
  double z=(x-1.0)/(x+1.0),z2=z*z,term=z,sum=0.0;
  for(int i=1;i<=99;i+=2){sum+=term/(double)i;term*=z2;}
  return 2.0*sum+(double)e*0.693147180559945309417232121458176568;
}
static double kh_exp_d(double x){
  if(x!=x)return x;
  if(x>709.782712893384)return __builtin_huge_val();
  if(x< -745.133219101941)return 0.0;
  const double ln2=0.693147180559945309417232121458176568;
  int n=(int)kh_floor_d(x/ln2+0.5);
  double r=x-(double)n*ln2,term=1.0,sum=1.0;
  for(int i=1;i<=32;i++){term*=r/(double)i;sum+=term;}
  if(n>0){for(int i=0;i<n;i++)sum*=2.0;}
  else{for(int i=0;i>n;i--)sum*=0.5;}
  return sum;
}
static double kh_sin_d(double x){
  if(x!=x||x==__builtin_huge_val()||x==-__builtin_huge_val())return __builtin_nan("");
  const double pi=3.14159265358979323846264338327950288,twopi=6.28318530717958647692528676655900576;
  x-=kh_floor_d(x/twopi+0.5)*twopi;
  if(x>pi*0.5)x=pi-x;else if(x< -pi*0.5)x=-pi-x;
  double x2=x*x,term=x,sum=x;
  for(int i=1;i<=10;i++){term*=(-x2)/((double)(2*i)*(double)(2*i+1));sum+=term;}
  return sum;
}
static double kh_cos_d(double x){
  if(x!=x||x==__builtin_huge_val()||x==-__builtin_huge_val())return __builtin_nan("");
  const double pi=3.14159265358979323846264338327950288,twopi=6.28318530717958647692528676655900576;
  x-=kh_floor_d(x/twopi+0.5)*twopi;
  double sign=1.0;
  if(x>pi*0.5){x=pi-x;sign=-1.0;}else if(x< -pi*0.5){x=-pi-x;sign=-1.0;}
  double x2=x*x,term=1.0,sum=1.0;
  for(int i=1;i<=10;i++){term*=(-x2)/((double)(2*i-1)*(double)(2*i));sum+=term;}
  return sign*sum;
}
static double kh_pow_d(double x,double y){
  if(y==0.0)return 1.0;
  if(x==1.0)return 1.0;
  if(x!=x||y!=y)return __builtin_nan("");
  if(x==0.0){if(y<0.0)return __builtin_huge_val();return 0.0;}
  if(x<0.0){if(kh_floor_d(y)!=y)return __builtin_nan("");double a=kh_exp_d(y*kh_log_d(-x));return (y-2.0*kh_floor_d(y/2.0))==1.0?-a:a;}
  return kh_exp_d(y*kh_log_d(x));
}
__attribute__((visibility("default"))) uint32_t kh_execute(uint32_t sp,uint32_t sl,uint32_t bp,uint32_t bc,uint32_t op,uint32_t oc){(void)sl;S=(const uint8_t*)(uintptr_t)sp;B=(uint32_t*)(uintptr_t)bp;OUT=(uint8_t*)(uintptr_t)op;OUTCAP=oc;OUTLEN=0;KH_HEAP_LEN=0;vsp=0;var_count=0;array_count=0;object_count=0;runtime_error=0;loop_depth=0;frame_depth=0;handler_depth=0;array_undo_count=0;for(uint32_t pc=0;pc<bc;pc++){if(runtime_error){if(handler_depth){KhHandler h=handlers[--handler_depth];kh_undo_to(h.undo_count);vsp=h.stack_depth;frame_depth=h.frame_base;loop_depth=h.loop_base;var_count=h.var_count;array_count=h.array_count;object_count=h.object_count;for(uint32_t vi=0;vi<var_count;vi++)vars[vi]=h.vars_snapshot[vi];for(uint32_t fi=0;fi<frame_depth;fi++)frames[fi]=h.frames_snapshot[fi];for(uint32_t li=0;li<loop_depth;li++)loops[li]=h.loops_snapshot[li];if(!handler_depth)array_undo_count=0;runtime_error=0;pc=h.catch_pc?h.catch_pc-1:0;continue;}break;}uint32_t code=B[pc*3],st=B[pc*3+1],len=B[pc*3+2];KhValue a,b,v;double x,y;switch(code){case BC_BEGIN:case BC_END:break;case BC_NULL:v=(KhValue){6,0,0,0};push(v);break;case BC_EMPTY_STRING:v=(KhValue){2,0,0,0};push(v);break;case BC_BOOL:v=(KhValue){7,0,0,(double)st};push(v);break;case BC_NUMERIC_ALIAS:v=(KhValue){1,UINT32_MAX,1,(double)st};push(v);break;case BC_NUMBER:if(!kh_store_decimal_token(st,len,&v)){runtime_error=8;break;}push(v);break;case BC_STRING:v=(KhValue){2,st+1,len>=2?len-2:0,0};push(v);break;case BC_LOAD:if(!get_var(st,len,&v)){runtime_error=1;break;}push(v);break;case BC_TO_BOOL:if(!pop(&v))break;if(v.type!=1&&v.type!=7&&v.type!=9){runtime_error=2;break;}v=(KhValue){7,0,0,kh_numeric_truthy(v)?1.0:0.0};push(v);break;case BC_FORMAT_FIXED:{uint32_t decimals=2;if(st){if(!pop(&b))break;if(b.type==7)decimals=(uint32_t)b.number;else if(kh_numeric_value(b)&&kh_decimal_to_double(b,&x)&&x>=0.0&&x<=100.0&&(double)(uint32_t)x==x)decimals=(uint32_t)x;else{runtime_error=29;break;}}if(decimals>100){runtime_error=29;break;}if(!pop(&a))break;if(a.type==9){if(!kh_decimal_fixed_heap(a,decimals,&v)){runtime_error=30;break;}push(v);break;}double value=0.0;if(a.type==1)value=a.number;else if(a.type==9){if(!kh_decimal_to_double(a,&value))value=__builtin_nan("");}else if(a.type==7)value=a.number!=0.0?1.0:0.0;else if(a.type==6)value=0.0;else if(a.type==3){if(!kh_stringify_heap(a,&b)){runtime_error=27;break;}a=b;if(!kh_parse_js_number(a,&value))value=__builtin_nan("");}else if(a.type==2||a.type==4){if(!kh_parse_js_number(a,&value))value=__builtin_nan("");}else value=__builtin_nan("");if(decimals>18||!kh_fixed_format_heap(value,decimals,&v)){runtime_error=30;break;}push(v);break;}case BC_MATH_SQRT:case BC_MATH_ROUND:case BC_MATH_FLOOR:case BC_MATH_CEIL:case BC_MATH_ABS:case BC_MATH_SIN:case BC_MATH_COS:case BC_MATH_TAN:{if(!pop(&a))break;if(a.type!=1&&a.type!=7&&a.type!=9){runtime_error=2;break;}if(code==BC_MATH_SQRT&&a.type==9){if(kh_decimal_is_negative(a)&&!kh_decimal_is_zero(a)){v=(KhValue){1,0,0,__builtin_nan("")};push(v);break;}if(!kh_decimal_sqrt_heap(a,&v)){runtime_error=27;break;}push(v);break;}if((code==BC_MATH_ROUND||code==BC_MATH_FLOOR||code==BC_MATH_CEIL||code==BC_MATH_ABS)&&a.type==9){uint32_t uop=code==BC_MATH_ABS?1u:(code==BC_MATH_FLOOR?2u:(code==BC_MATH_CEIL?3u:4u));if(!kh_decimal_unary_heap(uop,a,&v)){runtime_error=27;break;}push(v);break;}if((code==BC_MATH_SIN||code==BC_MATH_COS||code==BC_MATH_TAN)&&a.type==9){uint32_t top=code==BC_MATH_SIN?1u:(code==BC_MATH_COS?2u:3u);if(!kh_decimal_trans_heap(top,a,(KhValue){0,0,0,0},&v)){runtime_error=27;break;}push(v);break;}if(!kh_decimal_to_double(a,&x)){runtime_error=2;break;}if(code==BC_MATH_SQRT)x=__builtin_sqrt(x);else if(code==BC_MATH_ROUND)x=__builtin_floor(x+0.5);else if(code==BC_MATH_FLOOR)x=__builtin_floor(x);else if(code==BC_MATH_CEIL)x=__builtin_ceil(x);else if(code==BC_MATH_ABS)x=__builtin_fabs(x);else if(code==BC_MATH_SIN)x=kh_sin_d(x);else if(code==BC_MATH_COS)x=kh_cos_d(x);else{x=kh_sin_d(x)/kh_cos_d(x);}v=(KhValue){1,0,0,x};push(v);break;}case BC_MATH_LOG:{
  if(!pop(&b))break;
  if(st){
    if(!pop(&a))break;
    if((a.type!=1&&a.type!=7&&a.type!=9)||(b.type!=1&&b.type!=7&&b.type!=9)){runtime_error=2;break;}
    if(a.type==9||b.type==9){
      if(!kh_decimal_promote_bool(&a)||!kh_decimal_promote_bool(&b)){runtime_error=27;break;}
      uint8_t ta[512],tb[512];const uint8_t *pa,*pb;uint32_t na,nb;
      if(!kh_decimal_text(a,ta,sizeof(ta),&pa,&na)||!kh_decimal_text(b,tb,sizeof(tb),&pb,&nb)){runtime_error=2;break;}
      int invalid_a=na&&pa[0]=='-';
      int invalid_b=(nb&&pb[0]=='-')||(nb==1&&pb[0]=='0')||(nb==1&&pb[0]=='1');
      if(invalid_a||invalid_b){if(!kh_heap_zero(&v)){runtime_error=27;break;}push(v);break;}
      if(!kh_decimal_trans_heap(5,a,b,&v)){if(kh_decimal_error()==7){if(!kh_heap_zero(&v)){runtime_error=27;break;}}else{runtime_error=27;break;}}
      push(v);break;
    }
    if(!kh_decimal_to_double(a,&x)||!kh_decimal_to_double(b,&y)){runtime_error=2;break;}
    if(!(y>0.0&&y!=1.0&&x>0.0))x=0.0;else x=kh_log_d(x)/kh_log_d(y);
  }else{
    if(b.type!=1&&b.type!=7&&b.type!=9){runtime_error=2;break;}
    if(b.type==9){if(!kh_decimal_trans_heap(4,b,(KhValue){0,0,0,0},&v)){if(kh_decimal_error()==7){if(!kh_heap_zero(&v)){runtime_error=27;break;}}else{runtime_error=27;break;}}push(v);break;}
    if(!kh_decimal_to_double(b,&x)){runtime_error=2;break;}
    if(!(x>0.0))x=0.0;else x=kh_log_d(x);
  }
  v=(KhValue){1,0,0,x};push(v);break;
}case BC_MATH_POWER:{
  if(!pop(&b)||!pop(&a))break;
  if((a.type!=1&&a.type!=7&&a.type!=9)||(b.type!=1&&b.type!=7&&b.type!=9)){runtime_error=2;break;}
  if((a.type==9||b.type==9)){
    if(!kh_decimal_promote_bool(&a)||!kh_decimal_promote_bool(&b)){runtime_error=27;break;}
    int integer_exp=kh_decimal_is_integer(b);
    if(kh_decimal_is_zero(a)){
      if(kh_decimal_is_zero(b))v=(KhValue){1,0,0,1.0};
      else if(kh_decimal_is_negative(b))v=(KhValue){1,0,0,__builtin_inf()};
      else if(!kh_heap_zero(&v)){runtime_error=27;break;}
      push(v);break;
    }
    if(kh_decimal_is_negative(a)&&!integer_exp){v=(KhValue){1,0,0,__builtin_nan("")};push(v);break;}
    if(integer_exp){if(!kh_decimal_power_int_heap(a,b,&v)){runtime_error=27;break;}push(v);break;}
    if(!kh_decimal_trans_heap(6,a,b,&v)){runtime_error=27;break;}
    push(v);break;
  }
  if(!kh_decimal_to_double(a,&x)||!kh_decimal_to_double(b,&y)){runtime_error=2;break;}
  if(y!=y||x!=x){v=(KhValue){1,0,0,__builtin_nan("")};push(v);break;}
  if(y>2147483647.0||y< -2147483647.0){v=(KhValue){1,0,0,kh_pow_d(x,y)};push(v);break;}
  int64_t expn=(int64_t)y;if((double)expn!=y){v=(KhValue){1,0,0,kh_pow_d(x,y)};push(v);break;}
  double base=x,result=1.0;uint64_t n=(uint64_t)(expn<0?-expn:expn);
  while(n){if(n&1u)result*=base;base*=base;n>>=1;}
  if(expn<0)result=1.0/result;v=(KhValue){1,0,0,result};push(v);break;
}case BC_TO_TEXT:if(!pop(&a))break;if(a.type==1&&a.start==UINT32_MAX&&a.length==1){if(!kh_label_heap(a.number!=0.0?"صحيح":"خطأ",&v)){runtime_error=27;break;}}else if(!kh_to_text_heap(a,&v)){runtime_error=27;break;}push(v);break;case BC_TO_NUMBER:if(!pop(&a))break;if(a.type==1&&a.start==UINT32_MAX&&a.length==1){v=(KhValue){1,0,0,__builtin_nan("")};push(v);break;}if(a.type==1||a.type==9){push(a);break;}if(a.type==7){v=(KhValue){1,0,0,a.number!=0.0?1.0:0.0};push(v);break;}if(a.type==6){v=(KhValue){1,0,0,0.0};push(v);break;}if(a.type==8||a.type==KH_V_UNDEFINED){v=(KhValue){1,0,0,__builtin_nan("")};push(v);break;}if(a.type==3){if(!kh_stringify_heap(a,&b)){runtime_error=27;break;}a=b;}else if(a.type!=2&&a.type!=4){runtime_error=2;break;}if(!kh_parse_js_number(a,&x))x=__builtin_nan("");v=(KhValue){1,0,0,x};push(v);break;case BC_TYPE_OF:if(!pop(&a))break;{const char *label;kh_type_label(a,&label);if(!kh_label_heap(label,&v)){runtime_error=27;break;}push(v);}break;case BC_CONCAT:{if(!pop(&b)||!pop(&a))break;if(KH_HEAP_LEN>sizeof(KH_HEAP)){runtime_error=27;break;}uint32_t result_start=KH_HEAP_LEN;uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;out_value(a,0);out_value(b,0);if(OUTLEN>OUTCAP){runtime_error=27;}else{KH_HEAP_LEN=OUTLEN;v=(KhValue){4,result_start,KH_HEAP_LEN-result_start,0};push(v);}OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;break;}case BC_ADD:case BC_SUB:case BC_MUL:case BC_DIV:case BC_MOD:if(!pop(&b)||!pop(&a))break;if(!kh_numeric_value(a)||!kh_numeric_value(b)){runtime_error=2;break;}if(code!=BC_MOD){uint32_t dop=code==BC_ADD?1u:(code==BC_SUB?2u:(code==BC_MUL?3u:4u));if(!kh_decimal_binary_value(dop,a,b,&v)){runtime_error=code==BC_DIV?3:27;break;}push(v);break;}if(!kh_decimal_mod_heap(a,b,&v)){runtime_error=3;break;}push(v);break;case BC_EQ:case BC_NE:case BC_GT:case BC_LT:case BC_GE:case BC_LE:if(!pop(&b)||!pop(&a))break;if(code!=BC_EQ&&code!=BC_NE){int numeric=kh_numeric_value(a)&&kh_numeric_value(b);int textual=(a.type==2||a.type==4)&&(b.type==2||b.type==4);if(!numeric&&!textual){runtime_error=2;break;}}v=(KhValue){1,0,0,kh_compare_values(a,b,code)?1.0:0.0};push(v);break;case BC_JZ:if(!pop(&v))break;if(v.type!=1&&v.type!=7&&v.type!=9){runtime_error=2;break;}if(!kh_numeric_truthy(v)){if(st>bc){runtime_error=10;break;}pc=st?st-1:0;}break;case BC_LOOP_BEGIN:if(!pop(&v))break;if(!kh_numeric_value(v)||!kh_decimal_to_double(v,&x)||x<0.0||(double)(int64_t)x!=x){runtime_error=11;break;}if(x==0.0){if(st>bc){runtime_error=10;break;}pc=st?st-1:0;}else if(loop_depth>=64){runtime_error=12;break;}else{loops[loop_depth++]=(KhLoop){x,pc+1};}break;case BC_LOOP_NEXT:if(!loop_depth){runtime_error=10;break;}if(--loops[loop_depth-1].remaining>0.0){pc=st?st-1:0;}else loop_depth--;break;case BC_JMP:if(st>bc){runtime_error=10;break;}pc=st?st-1:0;break;case BC_LOOP_BREAK:if(!loop_depth||st>bc){runtime_error=10;break;}loop_depth--;pc=st?st-1:0;break;case BC_CALL:{uint32_t fi=st,argc=len;if(fi>=func_count||frame_depth>=32||argc>16){runtime_error=13;break;}KhValue args[16];for(uint32_t i=0;i<argc;i++)if(!pop(&args[argc-1-i]))break;if(runtime_error)break;KhFrame*f=&frames[frame_depth++];f->return_pc=pc;f->local_count=0;f->loop_base=loop_depth;f->filter_mode=0;for(uint32_t i=0;i<argc;i++)f->locals[f->local_count++]=(KhLocal){funcs[fi].param_start[i],funcs[fi].param_len[i],args[i]};pc=funcs[fi].entry?funcs[fi].entry-1:0;break;}case BC_RETURN:{if(!frame_depth||!pop(&v)){runtime_error=14;break;}KhFrame*f=&frames[frame_depth-1];if(f->filter_mode){uint32_t mode=f->filter_mode,src=f->filter_source,idx=f->filter_index,out=f->filter_output,fi=f->filter_func,resume=f->return_pc;loop_depth=f->loop_base;frame_depth--;int keep=(mode==2)||((v.type==1||v.type==7||v.type==9)&&kh_numeric_truthy(v));if(mode==3&&keep){pc=resume;v=(KhValue){1,0,0,(double)idx};if(!push(v))break;break;}if(mode!=3&&keep){if(arrays[out].count>=64){runtime_error=15;break;}arrays[out].items[arrays[out].count++]=(mode==2?v:arrays[src].items[idx]);}if(idx+1<arrays[src].count){if(!kh_start_filter_call(fi,src,idx+1,out,resume,mode))break;pc=funcs[fi].entry?funcs[fi].entry-1:0;}else{pc=resume;if(mode==3)v=(KhValue){1,0,0,-1.0};else v=(KhValue){3,out,0,0};if(!push(v))break;}break;}pc=f->return_pc;loop_depth=f->loop_base;frame_depth--;if(!push(v))break;break;}case BC_FUNC_END:runtime_error=14;break;case BC_TRY_BEGIN:if(handler_depth>=32){runtime_error=18;break;}KhHandler *h=&handlers[handler_depth++];h->catch_pc=st;h->stack_depth=vsp;h->frame_base=frame_depth;h->loop_base=loop_depth;h->var_count=var_count;h->array_count=array_count;h->object_count=object_count;h->undo_count=array_undo_count;for(uint32_t vi=0;vi<var_count;vi++)h->vars_snapshot[vi]=vars[vi];for(uint32_t fi=0;fi<frame_depth;fi++)h->frames_snapshot[fi]=frames[fi];for(uint32_t li=0;li<loop_depth;li++)h->loops_snapshot[li]=loops[li];break;case BC_TRY_END:if(!handler_depth){runtime_error=19;break;}handler_depth--;if(!handler_depth)array_undo_count=0;if(st>bc){runtime_error=10;break;}pc=st?st-1:0;break;case BC_OBJECT_NEW:{if(st>=object_desc_count||object_count>=256||vsp<len){runtime_error=15;break;}KhObjDesc*d=&object_descs[st];if(d->count!=len){runtime_error=10;break;}KhValue vals[64];for(uint32_t oi=0;oi<len;oi++)if(!pop(&vals[len-1-oi]))break;if(runtime_error)break;KhObject*o=&objects[object_count];o->count=0;for(uint32_t oi=0;oi<len;oi++){uint32_t found=o->count;for(uint32_t j=0;j<o->count;j++)if(o->props[j].key_len==d->key_len[oi]&&name_eq(o->props[j].key_start,o->props[j].key_len,d->key_start[oi],d->key_len[oi])){found=j;break;}if(found==o->count)o->count++;o->props[found]=(KhProperty){d->key_start[oi],d->key_len[oi],vals[oi]};}v=(KhValue){8,object_count++,0,0};push(v);break;}case BC_OBJECT_KEYS:{if(!pop(&a))break;if(array_count>=256){runtime_error=15;break;}uint32_t id=array_count++;KhArray*ar=&arrays[id];ar->count=0;if(a.type==8&&a.start<object_count){KhObject*o=&objects[a.start];uint32_t order[64];ar->count=kh_object_enum_order(o,order);for(uint32_t oi=0;oi<ar->count;oi++){KhProperty*p=&o->props[order[oi]];ar->items[oi]=(KhValue){2,p->key_start,p->key_len,0};}}else if(a.type==2||a.type==4){uint32_t begin=0;while(begin<a.length){uint32_t end=begin;while(end<a.length&&kh_text_byte(a,end)!=',')end++;uint32_t colon=begin;while(colon<end&&kh_text_byte(a,colon)!=':')colon++;if(colon<end){uint32_t lo=begin,hi=colon;while(lo<hi&&(kh_text_byte(a,lo)==' '||kh_text_byte(a,lo)=='\t'))lo++;while(hi>lo&&(kh_text_byte(a,hi-1)==' '||kh_text_byte(a,hi-1)=='\t'))hi--;if(ar->count>=64){runtime_error=15;break;}if(a.type==2)ar->items[ar->count++]=(KhValue){2,a.start+lo,hi-lo,0};else{if(hi-lo>sizeof(KH_HEAP)-KH_HEAP_LEN){runtime_error=27;break;}uint32_t at=KH_HEAP_LEN;for(uint32_t z=lo;z<hi;z++)KH_HEAP[KH_HEAP_LEN++]=kh_text_byte(a,z);ar->items[ar->count++]=(KhValue){4,at,hi-lo,0};}}begin=end+1;}}v=(KhValue){3,id,0,0};push(v);break;}case BC_ARRAY_NEW:{uint32_t n=st;if(n>64||array_count>=256||vsp<n){runtime_error=15;break;}KhArray*ar=&arrays[array_count];ar->count=n;for(uint32_t i=0;i<n;i++)ar->items[n-1-i]=vstack[--vsp];v=(KhValue){3,array_count++,0,0};push(v);break;}case BC_ARRAY_APPEND:{
  if(!pop(&b))break;
  if(!get_var(st,len,&a))a=(KhValue){0,0,0,0};
  if(a.type!=3||a.start>=array_count){
    if(array_count>=256){runtime_error=15;break;}
    uint32_t id=array_count++;arrays[id].count=0;a=(KhValue){3,id,0,0};
    if(!set_var(st,len,a))break;
  }
  if(arrays[a.start].count>=64){runtime_error=15;break;}
  if(!kh_array_append(a.start,b))break;
  break;
}case BC_ARRAY_SLICE:{KhValue ev={1,0,0,0},sv={1,0,0,0};if(len&&!pop(&ev))break;if(st&&!pop(&sv))break;if(!pop(&a))break;if(st&&(!kh_numeric_value(sv)||!kh_decimal_to_double(sv,&x)||(double)(int64_t)x!=x)){runtime_error=22;break;}if(st)sv.number=x;if(len&&(!kh_numeric_value(ev)||!kh_decimal_to_double(ev,&y)||(double)(int64_t)y!=y)){runtime_error=22;break;}if(len)ev.number=y;if(a.type==1||a.type==9||a.type==2||a.type==4||a.type==6||a.type==7){if(!kh_promote_slice_value(&a)){if(!runtime_error)runtime_error=21;break;}}if(a.type!=3||a.start>=array_count){runtime_error=21;break;}uint32_t n=arrays[a.start].count;int64_t lo=st?(int64_t)sv.number:0,hi=len?(int64_t)ev.number:(int64_t)n;if(lo<0)lo+=(int64_t)n;if(hi<0)hi+=(int64_t)n;if(lo<0)lo=0;if(hi<0)hi=0;if(lo>(int64_t)n)lo=n;if(hi>(int64_t)n)hi=n;if(hi<lo)hi=lo;if(array_count>=256){runtime_error=15;break;}KhArray*dst=&arrays[array_count];dst->count=(uint32_t)(hi-lo);for(uint32_t i=0;i<dst->count;i++)dst->items[i]=arrays[a.start].items[(uint32_t)lo+i];v=(KhValue){3,array_count++,0,0};push(v);break;}case BC_ARRAY_MERGE:{
  uint32_t n=st;
  if(n>64||vsp<n||array_count>=256){runtime_error=15;break;}
  KhValue parts[64];
  for(uint32_t i=0;i<n;i++)if(!pop(&parts[n-1-i]))break;
  if(runtime_error)break;
  uint32_t dst_id=array_count++;
  KhArray *dst=&arrays[dst_id];dst->count=0;
  for(uint32_t i=0;i<n;i++){
    KhValue q=parts[i];
    if(q.type==3&&q.start<array_count){
      KhArray *src=&arrays[q.start];
      if(dst->count+src->count>64){runtime_error=15;break;}
      for(uint32_t j=0;j<src->count;j++)dst->items[dst->count++]=src->items[j];
      continue;
    }
    if(q.type==KH_V_UNDEFINED||q.type==6)continue;
    if(q.type==1){if(dst->count>=64){runtime_error=15;break;}dst->items[dst->count++]=q;continue;}
    if(q.type==7){if(!kh_stringify_heap(q,&q)){runtime_error=27;break;}}
    if((q.type==2||q.type==4)&&q.length==0)continue;
    if(q.type==2||q.type==4||q.type==8){
      if(!kh_promote_join_array(&q)){if(!runtime_error)runtime_error=15;break;}
      if(q.type!=3||q.start>=array_count){runtime_error=15;break;}
      KhArray *src=&arrays[q.start];
      if(dst->count+src->count>64){runtime_error=15;break;}
      for(uint32_t j=0;j<src->count;j++)dst->items[dst->count++]=src->items[j];
      continue;
    }
    if(dst->count>=64){runtime_error=15;break;}
    dst->items[dst->count++]=q;
  }
  if(runtime_error)break;
  v=(KhValue){3,dst_id,0,0};push(v);break;
}case BC_ARRAY_SORT:case BC_ARRAY_REVERSE:{int descending=0;if(code==BC_ARRAY_SORT&&st){if(!pop(&b))break;descending=kh_sort_desc(b);}if(!pop(&a))break;if(code==BC_ARRAY_REVERSE&&(a.type!=3)&&(a.type!=2)&&(a.type!=4)){
  if(a.type!=1&&a.type!=9&&a.type!=6&&a.type!=7&&a.type!=8&&a.type!=KH_V_UNDEFINED){runtime_error=23;break;}
  uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
  uint32_t text_start=KH_HEAP_LEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;
  out_join_scalar(a);
  if(OUTLEN>OUTCAP){runtime_error=27;}else{KH_HEAP_LEN=OUTLEN;a=(KhValue){4,text_start,KH_HEAP_LEN-text_start,0};}
  OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;
  if(runtime_error)break;
}
if(code==BC_ARRAY_REVERSE&&a.type!=3){if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}if(!kh_reverse_text(a,&v)){runtime_error=27;break;}push(v);break;}if(code==BC_ARRAY_SORT&&!kh_promote_join_array(&a)){if(!runtime_error)runtime_error=23;break;}if(a.type!=3||a.start>=array_count){runtime_error=23;break;}if(array_count>=256){runtime_error=15;break;}KhArray*src=&arrays[a.start];KhArray*dst=&arrays[array_count];dst->count=src->count;for(uint32_t i=0;i<src->count;i++)dst->items[i]=src->items[i];if(code==BC_ARRAY_REVERSE){for(uint32_t i=0;i<dst->count/2;i++){KhValue t=dst->items[i];dst->items[i]=dst->items[dst->count-1-i];dst->items[dst->count-1-i]=t;}}else{for(uint32_t i=0;i<dst->count;i++){for(uint32_t j=0;j+1<dst->count-i;j++){int cmp=kh_value_cmp(dst->items[j],dst->items[j+1]);if(runtime_error)break;if(cmp>0){KhValue t=dst->items[j];dst->items[j]=dst->items[j+1];dst->items[j+1]=t;}}if(runtime_error)break;}if(runtime_error)break;if(descending){for(uint32_t i=0;i<dst->count/2;i++){KhValue t=dst->items[i];dst->items[i]=dst->items[dst->count-1-i];dst->items[dst->count-1-i]=t;}}}v=(KhValue){3,array_count++,0,0};push(v);break;}case BC_ARRAY_FILTER:{if(!pop(&a))break;if(!kh_promote_filter_array(&a)){if(!runtime_error)runtime_error=23;break;}if(st!=UINT32_MAX&&(st>=func_count||funcs[st].param_count!=1)){runtime_error=13;break;}if(array_count>=256){runtime_error=15;break;}uint32_t source=a.start,output=array_count++;arrays[output].count=0;if(st==UINT32_MAX){arrays[output].count=arrays[source].count;for(uint32_t fi=0;fi<arrays[source].count;fi++)arrays[output].items[fi]=arrays[source].items[fi];v=(KhValue){3,output,0,0};push(v);break;}if(arrays[source].count==0){v=(KhValue){3,output,0,0};push(v);break;}if(!kh_start_filter_call(st,source,0,output,pc,1))break;pc=funcs[st].entry?funcs[st].entry-1:0;break;}case BC_ARRAY_MAP:{if(!pop(&a))break;if(!kh_promote_map_array(&a)){if(!runtime_error)runtime_error=23;break;}if(st!=UINT32_MAX&&(st>=func_count||funcs[st].param_count!=1)){runtime_error=13;break;}if(array_count>=256){runtime_error=15;break;}uint32_t source=a.start,output=array_count++;arrays[output].count=0;if(st==UINT32_MAX){arrays[output].count=arrays[source].count;for(uint32_t mi=0;mi<arrays[source].count;mi++)arrays[output].items[mi]=arrays[source].items[mi];v=(KhValue){3,output,0,0};push(v);break;}if(arrays[source].count==0){v=(KhValue){3,output,0,0};push(v);break;}if(!kh_start_filter_call(st,source,0,output,pc,2))break;pc=funcs[st].entry?funcs[st].entry-1:0;break;}case BC_ARRAY_SEARCH:{if(!pop(&b)||!pop(&a))break;if(st&&!kh_promote_find_array(&a)){if(!runtime_error)runtime_error=23;break;}int32_t found=-1;if(a.type==3&&a.start<array_count){KhArray*src=&arrays[a.start];for(uint32_t i=0;i<src->count;i++){if(kh_string_equal_coerce(src->items[i],b)){found=(int32_t)i;break;}if(runtime_error)break;}if(runtime_error)break;}else{if(!kh_string_index_coerce(a,b,&found))break;if(runtime_error)break;}v=(KhValue){1,0,0,(double)found};push(v);break;}case BC_ARRAY_FIND:{if(!pop(&a))break;if(!kh_promote_find_array(&a)){if(!runtime_error)runtime_error=23;break;}if(st>=func_count||funcs[st].param_count!=1){runtime_error=13;break;}if(arrays[a.start].count==0){v=(KhValue){1,0,0,-1};push(v);break;}if(!kh_start_filter_call(st,a.start,0,0,pc,3))break;pc=funcs[st].entry?funcs[st].entry-1:0;break;}case BC_ARRAY_FIND_COMPARE:{KhValue rights[128];if(len>128||st+len>predicate_count||vsp<len){runtime_error=6;break;}for(uint32_t ri=0;ri<len;ri++)if(!pop(&rights[len-1-ri]))break;if(runtime_error||!pop(&a))break;if(!kh_promote_find_array(&a)){if(!runtime_error)runtime_error=23;break;}int32_t found=-1;KhArray*src=&arrays[a.start];for(uint32_t qi=0;qi<src->count;qi++){int group=1,result=0;KhValue item=src->items[qi];for(uint32_t ri=0;ri<len;ri++){KhPredicate pr=predicates[st+ri];int match=kh_compare_values(item,rights[ri],pr.cmp);if(ri&&pr.logic==2){result=result||group;group=1;}group=group&&match;}result=result||group;if(result){found=(int32_t)qi;break;}}v=(KhValue){1,0,0,(double)found};push(v);break;}case BC_TEXT_FIND:{if(!pop(&b)||!pop(&a))break;int32_t found=-1;if(!kh_string_index_coerce(a,b,&found))break;if(runtime_error)break;v=(KhValue){1,0,0,(double)found};push(v);break;}case BC_TEXT_REPLACE:{KhValue nv,ov;if(!pop(&nv)||!pop(&ov)||!pop(&a))break;if(!kh_text_replace_heap(a,ov,nv,&v))break;push(v);break;}case BC_TEXT_SLICE:{KhValue endv={1,0,0,0},startv={1,0,0,0};if(len&&!pop(&endv))break;if(st&&!pop(&startv))break;if(!pop(&a))break;if(!kh_numeric_value(startv)||!kh_numeric_value(endv)||!kh_decimal_to_double(startv,&x)||!kh_decimal_to_double(endv,&y)){runtime_error=22;break;}startv.number=x;endv.number=y;if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}uint32_t total=kh_text_count(a);double dlo=st?startv.number:0.0,dhi=len?endv.number:(double)total;if(dlo!=dlo||dhi!=dhi){runtime_error=22;break;}int64_t lo=(int64_t)dlo,hi=(int64_t)dhi;if(lo<0)lo+=(int64_t)total;if(hi<0)hi+=(int64_t)total;if(lo<0)lo=0;if(hi<0)hi=0;if(lo>(int64_t)total)lo=total;if(hi>(int64_t)total)hi=total;if(hi<lo)hi=lo;uint32_t byte_lo=kh_text_offset(a,(uint32_t)lo),byte_hi=kh_text_offset(a,(uint32_t)hi),nbytes=byte_hi-byte_lo;if(nbytes>sizeof(KH_HEAP)-KH_HEAP_LEN){runtime_error=27;break;}uint32_t at=KH_HEAP_LEN;for(uint32_t si=byte_lo;si<byte_hi;si++)KH_HEAP[KH_HEAP_LEN++]=kh_text_byte(a,si);v=(KhValue){4,at,nbytes,0};push(v);break;}case BC_TEXT_CHAR:{KhValue idxv={1,0,0,0};if(st&&!pop(&idxv))break;if(!pop(&a))break;if(!kh_numeric_value(idxv)||!kh_decimal_to_double(idxv,&x)){runtime_error=22;break;}idxv.number=x;if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}uint32_t total=kh_text_count(a);double dindex=idxv.number;if(dindex<0.0||dindex>=(double)total){v=(KhValue){4,KH_HEAP_LEN,0,0};push(v);break;}uint32_t index=(uint32_t)dindex;if((double)index!=dindex){v=(KhValue){4,KH_HEAP_LEN,0,0};push(v);break;}uint32_t byte_lo=kh_text_offset(a,index),byte_hi=kh_text_offset(a,index+1),nbytes=byte_hi-byte_lo;if(nbytes>sizeof(KH_HEAP)-KH_HEAP_LEN){runtime_error=27;break;}uint32_t at=KH_HEAP_LEN;for(uint32_t ci=byte_lo;ci<byte_hi;ci++)KH_HEAP[KH_HEAP_LEN++]=kh_text_byte(a,ci);v=(KhValue){4,at,nbytes,0};push(v);break;}case BC_ARRAY_FIRST:case BC_ARRAY_LAST:{if(!pop(&a))break;if(a.type==3&&a.start<array_count){KhArray*ar=&arrays[a.start];if(!ar->count)v=(KhValue){2,0,0,0};else v=ar->items[code==BC_ARRAY_FIRST?0:ar->count-1];}else{if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}if(!a.length)v=(KhValue){a.type,a.start,0,0};else if(code==BC_ARRAY_FIRST){uint32_t end=kh_text_offset(a,1);v=(KhValue){a.type,a.start,end,0};}else{uint32_t count=kh_text_count(a);uint32_t begin=kh_text_offset(a,count-1);v=(KhValue){a.type,a.start+begin,a.length-begin,0};}}push(v);break;}case BC_ARRAY_SPLIT:{
  if(!st&&!pop(&b))break;
  if(!pop(&a))break;
  if(st){if(KH_HEAP_LEN>=sizeof(KH_HEAP)){runtime_error=27;break;}uint32_t at=KH_HEAP_LEN;KH_HEAP[KH_HEAP_LEN++]=' ';b=(KhValue){4,at,1,0};}
  if(a.type==3&&a.start<array_count&&kh_numeric_value(b)&&kh_decimal_to_double(b,&x)){
    double dn=x;int64_t chunk=(int64_t)dn;
    if(dn<1.0||(double)chunk!=dn||dn>64.0){runtime_error=24;break;}
    KhArray*src=&arrays[a.start];if(array_count>=256){runtime_error=15;break;}
    uint32_t outer_id=array_count++;KhArray*outer=&arrays[outer_id];outer->count=0;
    for(uint32_t i=0;i<src->count;i+=(uint32_t)chunk){uint32_t n=src->count-i;if(n>(uint32_t)chunk)n=(uint32_t)chunk;if(outer->count>=64||!kh_make_chunk_array(outer,src->items,i,n)){runtime_error=15;break;}}
    if(runtime_error)break;v=(KhValue){3,outer_id,0,0};push(v);break;
  }
  if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}
  if(kh_numeric_value(b)&&kh_decimal_to_double(b,&x)){
    double dn=x;int64_t chunk=(int64_t)dn;
    if(a.length&&dn>=1.0&&dn<=64.0&&(double)chunk==dn){
      int has_comma=0;for(uint32_t i=0;i<a.length;i++)if(kh_text_byte(a,i)==','){has_comma=1;break;}
      if(has_comma){KhValue parts[64];uint32_t count=0,part=0;
        for(uint32_t i=0;i<=a.length;i++)if(i==a.length||kh_text_byte(a,i)==','){
          uint32_t lo=part,hi=i;while(lo<hi&&(kh_text_byte(a,lo)==' '||kh_text_byte(a,lo)=='\t'))lo++;while(hi>lo&&(kh_text_byte(a,hi-1)==' '||kh_text_byte(a,hi-1)=='\t'))hi--;
          if(count>=64){runtime_error=15;break;}parts[count++]=(KhValue){a.type,a.start+lo,hi-lo,0};part=i+1;
        }
        if(runtime_error)break;if(array_count>=256){runtime_error=15;break;}uint32_t outer_id=array_count++;KhArray*outer=&arrays[outer_id];outer->count=0;
        for(uint32_t i=0;i<count;i+=(uint32_t)chunk){uint32_t n=count-i;if(n>(uint32_t)chunk)n=(uint32_t)chunk;if(outer->count>=64||!kh_make_chunk_array(outer,parts,i,n)){runtime_error=15;break;}}
        if(runtime_error)break;v=(KhValue){3,outer_id,0,0};push(v);break;
      }
    }
  }
  if(b.type!=2&&b.type!=4){if(!kh_stringify_heap(b,&b)){runtime_error=27;break;}}
  if(array_count>=256){runtime_error=15;break;}
  {uint32_t outer_id=array_count++;KhArray*outer=&arrays[outer_id];outer->count=0;uint32_t end=a.length,sep_len=b.length,pos0=0;
   if(!sep_len){while(pos0<end){uint32_t next=pos0+1;while(next<end&&(kh_text_byte(a,next)&0xc0)==0x80)next++;if(outer->count>=64){runtime_error=15;break;}outer->items[outer->count++]=(KhValue){a.type,a.start+pos0,next-pos0,0};pos0=next;}}
   else{uint32_t i=0;while(i+sep_len<=end){uint32_t j=0;while(j<sep_len&&kh_text_byte(a,i+j)==kh_text_byte(b,j))j++;if(j==sep_len){if(outer->count>=64){runtime_error=15;break;}outer->items[outer->count++]=(KhValue){a.type,a.start+pos0,i-pos0,0};i+=sep_len;pos0=i;}else i++;}if(!runtime_error){if(outer->count>=64)runtime_error=15;else outer->items[outer->count++]=(KhValue){a.type,a.start+pos0,end-pos0,0};}}
   if(runtime_error)break;v=(KhValue){3,outer_id,0,0};push(v);break;}
  runtime_error=24;break;
}case BC_ARRAY_JOIN:{
  if(st&&!pop(&b))break;if(!pop(&a))break;
  if(!kh_promote_join_array(&a))break;
  uint32_t sep_start=0,sep_len=1;uint8_t default_sep=',';int sep_heap=0;
  if(st){
    if(b.type==2){sep_start=b.start;sep_len=b.length;}
    else if(b.type==4){sep_start=b.start;sep_len=b.length;sep_heap=1;}
    else{
      if(KH_HEAP_LEN>=sizeof(KH_HEAP)){runtime_error=27;break;}
      sep_start=KH_HEAP_LEN;uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
      OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;out_join_scalar(b);
      if(OUTLEN>OUTCAP){runtime_error=27;}else{KH_HEAP_LEN=OUTLEN;sep_len=KH_HEAP_LEN-sep_start;sep_heap=1;}
      OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;if(runtime_error)break;
    }
  }
  if(KH_HEAP_LEN>sizeof(KH_HEAP)){runtime_error=27;break;}
  uint32_t result_start=KH_HEAP_LEN;KhArray*src=&arrays[a.start];
  uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;
  OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;
  for(uint32_t ji=0;ji<src->count;ji++){
    if(ji){if(st){for(uint32_t sj=0;sj<sep_len;sj++)out_byte(sep_heap?KH_HEAP[sep_start+sj]:S[sep_start+sj]);}else out_byte(default_sep);}
    out_join_value(src->items[ji],0);
    if(OUTLEN>OUTCAP){runtime_error=27;break;}
  }
  if(!runtime_error)KH_HEAP_LEN=OUTLEN;
  OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;
  if(runtime_error)break;
  v=(KhValue){4,result_start,KH_HEAP_LEN-result_start,0};push(v);break;
}case BC_ARRAY_VALUES:{if(!pop(&a))break;if(array_count>=256){runtime_error=15;break;}uint32_t out_id=array_count++;KhArray*dst=&arrays[out_id];dst->count=0;if(a.type==3&&a.start<out_id){KhArray*src=&arrays[a.start];dst->count=src->count;for(uint32_t vi=0;vi<src->count;vi++)dst->items[vi]=src->items[vi];}else if(a.type==8&&a.start<object_count){KhObject*src=&objects[a.start];uint32_t order[64];dst->count=kh_object_enum_order(src,order);for(uint32_t vi=0;vi<dst->count;vi++)dst->items[vi]=src->props[order[vi]].value;}v=(KhValue){3,out_id,0,0};push(v);break;}case BC_GET:{if(!pop(&b)||!pop(&a))break;double idx=0.0;if(!kh_numeric_value(b)||!kh_decimal_to_double(b,&idx)){runtime_error=16;break;}if(a.type==3&&a.start<array_count){KhArray*ar=&arrays[a.start];if(idx>=0.0&&idx<=(double)INT32_MAX&&(double)(int32_t)idx==idx&&(uint32_t)idx<ar->count)v=ar->items[(uint32_t)idx];else v=(KhValue){KH_V_UNDEFINED,0,0,0};push(v);break;}if(a.type==1||a.type==9){uint8_t*save_out=OUT;uint32_t save_cap=OUTCAP,save_len=OUTLEN;uint32_t begin=KH_HEAP_LEN;OUT=KH_HEAP;OUTCAP=sizeof(KH_HEAP);OUTLEN=KH_HEAP_LEN;out_value(a,0);if(OUTLEN>OUTCAP){runtime_error=27;}else{KH_HEAP_LEN=OUTLEN;a=(KhValue){4,begin,KH_HEAP_LEN-begin,0};}OUT=save_out;OUTCAP=save_cap;OUTLEN=save_len;if(runtime_error)break;}if(a.type==2||a.type==4){uint32_t count=kh_text_count(a);if(idx<0.0||idx>(double)INT32_MAX||(double)(int32_t)idx!=idx||(uint32_t)idx>=count){v=(KhValue){2,0,0,0};push(v);break;}uint32_t lo=kh_text_offset(a,(uint32_t)idx),hi=kh_text_offset(a,(uint32_t)idx+1);if(a.type==2){v=(KhValue){2,a.start+lo,hi-lo,0};}else{if(hi-lo>sizeof(KH_HEAP)-KH_HEAP_LEN){runtime_error=27;break;}uint32_t out_start=KH_HEAP_LEN;for(uint32_t j=lo;j<hi;j++)KH_HEAP[KH_HEAP_LEN++]=kh_text_byte(a,j);v=(KhValue){4,out_start,hi-lo,0};}push(v);break;}runtime_error=23;break;}case BC_INDEX:if(!pop(&b)||!pop(&a))break;if(a.type==8&&a.start<object_count&&(b.type==2||b.type==4)){KhObject*o=&objects[a.start];int found=0;for(uint32_t oi=0;oi<o->count;oi++){KhProperty*p=&o->props[oi];if(p->key_len!=b.length)continue;uint32_t j=0;while(j<b.length&&S[p->key_start+j]==kh_text_byte(b,j))j++;if(j==b.length){v=p->value;found=1;break;}}if(!found)v=(KhValue){KH_V_UNDEFINED,0,0,0};push(v);break;}if(a.type!=3||a.start>=array_count||!kh_numeric_value(b)||!kh_decimal_to_double(b,&x)||(double)(int64_t)x!=x||x<0||x>=arrays[a.start].count){runtime_error=16;break;}push(arrays[a.start].items[(uint32_t)x]);break;case BC_LENGTH:if(!pop(&a))break;if(a.type==3&&a.start<array_count)v=(KhValue){1,0,0,(double)arrays[a.start].count};else{if(a.type!=2&&a.type!=4){if(!kh_stringify_heap(a,&a)){runtime_error=27;break;}}v=(KhValue){1,0,0,(double)kh_text_count(a)};}push(v);break;case BC_DECLARE:if(!pop(&v))break;if(!set_var(st,len,v))break;break;case BC_DISPLAY:if(!pop(&v))break;if(v.type==1||v.type==9||v.type==2||v.type==3||v.type==4||v.type==KH_V_UNDEFINED||v.type==6||v.type==7||v.type==8)out_value(v,0);else runtime_error=9;out_byte('\n');break;default:runtime_error=10;break;}}if(runtime_error){OUTLEN=0;switch(runtime_error){case 1:out_text("متغير غير معرّف");break;case 2:out_text("لا يمكن إجراء العملية على قيمة غير رقمية");break;case 3:out_text("خطأ: القسمة على صفر");break;case 4:out_text("باقي القسمة يتطلب عددين صحيحين");break;case 5:out_text("تجاوز سعة مكدس التنفيذ");break;case 6:out_text("مكدس التنفيذ فارغ");break;case 7:out_text("تجاوز عدد المتغيرات الحد المسموح");break;case 8:out_text("تعذر قراءة العدد");break;case 11:out_text("عدد التكرار يجب أن يكون عددًا صحيحًا غير سالب");break;case 12:out_text("تجاوز عمق الحلقات الحد المسموح");break;case 13:out_text("تعذر استدعاء الدالة أو تجاوز عمق الاستدعاء");break;case 14:out_text("إرجاع خارج سياق الدالة أو بلا قيمة");break;case 15:out_text("تجاوز سعة المصفوفات أو عدد عناصرها");break;case 16:out_text("فهرس المصفوفة غير صحيح أو خارج الحدود");break;case 17:out_text("تعذر حساب طول القيمة النصية");break;case 18:out_text("تجاوز عمق محاولات الاستثناء");break;case 19:out_text("نهاية محاولة بلا معالج مطابق");break;case 20:out_text("أضف. يتطلب متغيرًا يحتوي على مصفوفة");break;case 21:out_text("اقطع. يتطلب مصفوفة");break;case 22:out_text("اقطع. حدود القطع يجب أن تكون أعدادًا صحيحة");break;case 23:out_text("هذه العملية تتطلب مصفوفة");break;case 24:out_text("قسّم. يتطلب مصفوفة مع حجم صحيح موجب أو نصًا مع فاصل نصي");break;case 25:out_text("تعذر تحويل القيمة النصية في اول. أو اخر.");break;case 26:out_text("انضم. يتطلب مصفوفة وفاصلًا نصيًا اختياريًا أو تجاوز سعة النص الناتج");break;case 27:out_text("تجاوزت عملية ضم النصوص سعة الذاكرة الداخلية");break;case 28:out_text("تجاوز سجل التراجع عن تعديلات المصفوفات");break;case 29:out_text("تنسيق. يتطلب عددًا صحيحًا من المنازل العشرية بين 0 و100");break;case 30:out_text("تنسيق. تجاوز نطاق القيمة القابل للتنسيق في هذه النواة");break;default:out_text("خطأ داخلي في تنفيذ النواة");break;}}return OUTLEN;}
__attribute__((visibility("default"))) uint32_t kh_last_error(void){return runtime_error;}

static int kh_postfix_eq(const uint8_t *s,uint32_t st,uint32_t len,const char *lit){uint32_t i=0;while(lit[i]){if(i>=len||s[st+i]!=(uint8_t)lit[i])return 0;i++;}return i==len;}
/* Temporary bootstrap bridge: consume Khwarizmi postfix expression output and
   translate only its value/operator records into the existing VM bytecode.
   This is an ABI adapter, not a second language parser. */
__attribute__((visibility("default"))) uint32_t kh_execute_postfix(uint32_t sp,uint32_t sl,uint32_t bp,uint32_t bcap,uint32_t op,uint32_t oc){
  const uint8_t *src=(const uint8_t*)(uintptr_t)sp;
  uint32_t *code=(uint32_t*)(uintptr_t)bp;
  uint32_t count=0, depth=0, start=0;
  if(!src||!code||!bcap)return 0;
#define KH_PUT(o,a,b) do{if(count>=bcap)return 0;code[count*3]=(o);code[count*3+1]=(a);code[count*3+2]=(b);count++;}while(0)
  KH_PUT(BC_BEGIN,0,0);
  while(start<sl){
    while(start<sl&&(src[start]==' '||src[start]=='\n'||src[start]=='\r'||src[start]=='\t'||src[start]=='~'))start++;
    if(start>=sl)break;
    uint32_t end=start;while(end<sl&&src[end]!='~'&&src[end]!=' '&&src[end]!='\n'&&src[end]!='\r'&&src[end]!='\t')end++;
    uint32_t len=end-start;if(!len)return 0;
    uint32_t opcode=0,st=start,olen=len;
    if(len>9&&kh_postfix_eq(src,start,9,"كلمة:")){
      st=start+9;olen=len-9;
      if(kh_postfix_eq(src,st,olen,"زاد"))opcode=BC_ADD;
      else if(kh_postfix_eq(src,st,olen,"نقص"))opcode=BC_SUB;
      else if(kh_postfix_eq(src,st,olen,"ضرب"))opcode=BC_MUL;
      else if(kh_postfix_eq(src,st,olen,"قسم"))opcode=BC_DIV;
      else if(kh_postfix_eq(src,st,olen,"باقي"))opcode=BC_MOD;
      if(!opcode||depth<2)return 0;depth--;
    }else if(src[start]=='#'){
      if(len<2)return 0;opcode=BC_LOAD;st=start+1;olen=len-1;depth++;
    }else{
      int numeric=1;for(uint32_t j=start;j<end;j++){uint8_t c=src[j];if(!((c>='0'&&c<='9')||c=='.'||c=='-')){numeric=0;break;}}
      if(!numeric)return 0;opcode=BC_NUMBER;depth++;
    }
    KH_PUT(opcode,st,olen);
    start=end;
  }
  if(depth!=1)return 0;
  KH_PUT(BC_DISPLAY,0,0);KH_PUT(BC_END,0,0);
#undef KH_PUT
  return kh_execute(sp,sl,bp,count,op,oc);
}

#ifdef KH_TESTING
__attribute__((visibility("default"))) uint32_t kh_test_transaction_journal(uint32_t sp){
  S=(const uint8_t*)(uintptr_t)sp;array_count=1;object_count=1;arrays[0].count=2;
  arrays[0].items[0]=(KhValue){1,0,0,10};arrays[0].items[1]=(KhValue){1,0,0,20};
  objects[0].count=2;objects[0].props[0]=(KhProperty){0,3,{1,0,0,1}};objects[0].props[1]=(KhProperty){4,3,{1,0,0,2}};
  handler_depth=1;array_undo_count=0;uint32_t outer=0;
  if(!kh_array_set(0,0,(KhValue){1,0,0,99}))return 1;
  if(!kh_array_append(0,(KhValue){1,0,0,30}))return 2;
  if(!kh_object_set(0,0,3,(KhValue){1,0,0,11}))return 3;
  if(!kh_object_set(0,8,3,(KhValue){1,0,0,3}))return 4;
  if(!kh_object_delete(0,4,3))return 5;
  uint32_t inner=array_undo_count;
  if(!kh_array_set(0,1,(KhValue){1,0,0,88}))return 6;
  kh_undo_to(inner);
  if(arrays[0].items[1].number!=20)return 7;
  /* A successful nested transaction keeps its journal entries for the outer transaction. */
  if(!kh_object_set(0,4,3,(KhValue){1,0,0,55}))return 8;
  kh_undo_to(outer);handler_depth=0;
  if(arrays[0].count!=2||arrays[0].items[0].number!=10||arrays[0].items[1].number!=20)return 9;
  if(objects[0].count!=2||objects[0].props[0].value.number!=1||objects[0].props[1].value.number!=2)return 10;
  return 0;
}
#endif

/* Stage 0.70 bootstrap adapter: execute the complete AST emitted by parser.kh
   in one VM invocation, so declarations and later variable loads share state.
   The adapter does not parse Khwarizmi source or decide expression precedence. */
static int kh_ast_bytes_eq(const uint8_t *s,uint32_t at,uint32_t limit,const uint8_t *v,uint32_t n){if(at>limit||n>limit-at)return 0;for(uint32_t i=0;i<n;i++)if(s[at+i]!=v[i])return 0;return 1;}
static uint32_t kh_ast_find(const uint8_t *s,uint32_t from,uint32_t to,uint8_t ch){for(uint32_t i=from;i<to;i++)if(s[i]==ch)return i;return to;}
static int kh_ast_emit_postfix(const uint8_t *src,uint32_t from,uint32_t to,uint32_t *code,uint32_t cap,uint32_t *count){
  uint32_t depth=0,pos=from;
  while(pos<to){
    while(pos<to&&(src[pos]==' '||src[pos]=='\t'||src[pos]=='\r'||src[pos]=='\n'||src[pos]=='~'))pos++;
    if(pos>=to)break;
    uint32_t end=kh_ast_find(src,pos,to,'~');
    uint32_t len=end-pos,op=0,st=pos,olen=len;
    if(len>=9&&kh_postfix_eq(src,pos,9,"كلمة:")){
      st=pos+9;olen=len-9;
      if(kh_postfix_eq(src,st,olen,"زاد"))op=BC_ADD;
      else if(kh_postfix_eq(src,st,olen,"نقص"))op=BC_SUB;
      else if(kh_postfix_eq(src,st,olen,"ضرب"))op=BC_MUL;
      else if(kh_postfix_eq(src,st,olen,"قسم"))op=BC_DIV;
      else if(kh_postfix_eq(src,st,olen,"باقي"))op=BC_MOD;
      if(!op||depth<2)return 0;
      depth--;
    }else if(src[pos]=='#'){
      if(len<2)return 0;op=BC_LOAD;st=pos+1;olen=len-1;depth++;
    }else if(kh_postfix_eq(src,pos,len,"true")){
      op=BC_BOOL;st=1;olen=0;depth++;
    }else if(kh_postfix_eq(src,pos,len,"false")){
      op=BC_BOOL;st=0;olen=0;depth++;
    }else if(kh_postfix_eq(src,pos,len,"null")){
      op=BC_NULL;st=0;olen=0;depth++;
    }else if(len>=2&&(src[pos]=='\''||src[pos]=='\"')&&src[end-1]==src[pos]){
      op=BC_STRING;depth++;
    }else{
      int numeric=len>0;
      for(uint32_t j=pos;j<end;j++)if(!((src[j]>='0'&&src[j]<='9')||src[j]=='.'||src[j]=='-')){numeric=0;break;}
      if(!numeric)return 0;op=BC_NUMBER;depth++;
    }
    if(*count>=cap)return 0;
    code[*count*3]=op;code[*count*3+1]=st;code[*count*3+2]=olen;(*count)++;
    pos=end<to?end+1:end;
  }
  return depth==1;
}
__attribute__((visibility("default"))) uint32_t kh_execute_ast(uint32_t sp,uint32_t sl,uint32_t bp,uint32_t bcap,uint32_t op,uint32_t oc){
  const uint8_t *src=(const uint8_t*)(uintptr_t)sp;uint32_t *code=(uint32_t*)(uintptr_t)bp;
  static const uint8_t def_prefix[]={0xD8,0xAA,0xD8,0xB9,0xD8,0xB1,0xD9,0x8A,0xD9,0x81,'|'}; /* تعريف| */
  static const uint8_t show_prefix[]={0xD8,0xB9,0xD8,0xB1,0xD8,0xB6,'|'}; /* عرض| */
  static const uint8_t separator[]={0xC2,0xA6}; /* ¦ */
  if(!src||!code||bcap<3){runtime_error=10;return 0;}
  uint32_t count=0,rec=0;
#define KH_AST_PUT(o,a,b) do{if(count>=bcap){runtime_error=10;return 0;}code[count*3]=(o);code[count*3+1]=(a);code[count*3+2]=(b);count++;}while(0)
  KH_AST_PUT(BC_BEGIN,0,0);
  while(rec<sl){
    uint32_t end=rec;while(end+1<sl&&!(src[end]==separator[0]&&src[end+1]==separator[1]))end++;
    uint32_t has_separator=(end+1<sl&&src[end]==separator[0]&&src[end+1]==separator[1]);
    uint32_t rec_end=has_separator?end:sl;
    if(rec_end==rec){runtime_error=10;return 0;}
    if(rec_end-rec>=sizeof(def_prefix)&&kh_ast_bytes_eq(src,rec,rec_end,def_prefix,sizeof(def_prefix))){
      uint32_t name_start=rec+sizeof(def_prefix),bar=kh_ast_find(src,name_start,rec_end,'|');
      if(bar==name_start||bar==rec_end||!kh_ast_emit_postfix(src,bar+1,rec_end,code,bcap,&count)){runtime_error=10;return 0;}
      KH_AST_PUT(BC_DECLARE,name_start,bar-name_start);
    }else if(rec_end-rec>=sizeof(show_prefix)&&kh_ast_bytes_eq(src,rec,rec_end,show_prefix,sizeof(show_prefix))){
      if(!kh_ast_emit_postfix(src,rec+sizeof(show_prefix),rec_end,code,bcap,&count)){runtime_error=10;return 0;}
      KH_AST_PUT(BC_DISPLAY,0,0);
    }else{runtime_error=10;return 0;}
    rec=has_separator?end+2:sl;
  }
  KH_AST_PUT(BC_END,0,0);
#undef KH_AST_PUT
  return kh_execute(sp,sl,bp,count,op,oc);
}
