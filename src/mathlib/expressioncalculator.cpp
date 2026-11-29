// Source implementation of the SDK expression calculator.
#include "mathlib/expressioncalculator.h"
#include "mathlib/mathlib.h"
#include "mathlib/noise.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cctype>

namespace
{
void Space(const char *&p) { while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p; }
bool Token(const char *&p, const char *token)
{
    const char *q=p; Space(q);
    const size_t n=std::strlen(token);
    if (V_strnicmp(q, token, static_cast<int>(n))) return false;
    p=q+n; return true;
}
float Ramp(float x,float a,float b) { return (x-a)/(b-a); }
float Smooth(float x) { return x*x*(3.0f-2.0f*x); }
float ClampUnit(float x) { return x<0 ? 0 : x>1 ? 1 : x; }
struct Function { const char *name; int count; };
const Function functions[] = {
    {"abs",1},{"sqrt",1},{"sqr",1},{"sin",1},{"cos",1},{"tan",1},
    {"asin",1},{"acos",1},{"exp",1},{"log",1},{"floor",1},{"ceiling",1},
    {"round",1},{"sign",1},{"dtor",1},{"rtod",1},
    {"min",2},{"max",2},{"atan2",2},{"pow",2},
    {"clamp",3},{"lerp",3},{"elerp",3},{"clerp",3},{"ramp",3},{"cramp",3},
    {"inrange",3},{"noise",3},{"rescale",5},{"crescale",5}
};
float Apply(const char *name,const float *v)
{
    const float a=v[0],b=v[1],c=v[2];
    if (!std::strcmp(name,"abs")) return std::fabs(a);
    if (!std::strcmp(name,"sqr")) return a*a;
    if (!std::strcmp(name,"sqrt")) return std::sqrt(a);
    if (!std::strcmp(name,"sin")) return std::sin(a);
    if (!std::strcmp(name,"cos")) return std::cos(a);
    if (!std::strcmp(name,"tan")) return std::tan(a);
    if (!std::strcmp(name,"asin")) return std::asin(a);
    if (!std::strcmp(name,"acos")) return std::acos(a);
    if (!std::strcmp(name,"exp")) return std::exp(a);
    if (!std::strcmp(name,"log")) return std::log(a);
    if (!std::strcmp(name,"floor")) return std::floor(a);
    if (!std::strcmp(name,"ceiling")) return std::ceil(a);
    if (!std::strcmp(name,"round")) return std::floor(a+0.5f);
    if (!std::strcmp(name,"sign")) return a<0 ? -1.0f : 1.0f;
    if (!std::strcmp(name,"dtor")) return DEG2RAD(a);
    if (!std::strcmp(name,"rtod")) return RAD2DEG(a);
    if (!std::strcmp(name,"min")) return a<b ? a:b;
    if (!std::strcmp(name,"max")) return a>b ? a:b;
    if (!std::strcmp(name,"atan2")) return std::atan2(a,b);
    if (!std::strcmp(name,"pow")) return std::pow(a,b);
    if (!std::strcmp(name,"clamp")) return a<b ? b:a>c ? c:a;
    if (!std::strcmp(name,"lerp")) return b+a*(c-b);
    if (!std::strcmp(name,"elerp")) return b+Smooth(a)*(c-b);
    if (!std::strcmp(name,"clerp")) return b+ClampUnit(a)*(c-b);
    if (!std::strcmp(name,"ramp")) return Ramp(a,b,c);
    if (!std::strcmp(name,"cramp")) return ClampUnit(Ramp(a,b,c));
    if (!std::strcmp(name,"inrange")) return a>=b && a<=c;
    if (!std::strcmp(name,"noise")) return ImprovedPerlinNoise(Vector(a,b,c));
    float t=Ramp(a,b,c);
    if (!std::strcmp(name,"crescale")) t=ClampUnit(t);
    return v[3]+t*(v[4]-v[3]);
}
}

int CExpressionCalculator::FindVariableIndex(const char *var)
{
    for(int i=0;i<m_varNames.Count();++i) if(!std::strcmp(m_varNames[i].Get(),var)) return i;
    return -1;
}
void CExpressionCalculator::SetVariable(const char *var,float value)
{
    int i=FindVariableIndex(var);
    if(i<0) { i=m_varNames.AddToTail(CUtlString(var)); m_varValues.AddToTail(value); }
    else m_varValues[i]=value;
}
void CExpressionCalculator::SetVariable(int i,float value)
{
    if(i>=0 && i<m_varValues.Count()) m_varValues[i]=value;
}
int CExpressionCalculator::VariableCount() { return m_varNames.Count(); }
const char *CExpressionCalculator::VariableName(int i) { return m_varNames[i].Get(); }
bool CExpressionCalculator::Evaluate(float &value)
{
    m_stack.PopMultiple(m_stack.Count()); m_bIsBuildingArgumentList=false; value=0;
    const char *p=m_expr.Get();
    if(!ParseExpr(p)) return false;
    value=m_stack.Top(); return true;
}
bool CExpressionCalculator::BuildVariableListFromExpression()
{
    // Discovery appends new variables without invalidating existing bindings
    // or indices retained by callers across SetExpression calls.
    m_stack.PopMultiple(m_stack.Count());
    m_bIsBuildingArgumentList=true;
    const char *p=m_expr.Get();
    bool ok=ParseExpr(p); m_bIsBuildingArgumentList=false; return ok;
}
float EvaluateExpression(const char *text,float fallback)
{
    CExpressionCalculator calc(text); float value;
    return calc.Evaluate(value) ? value : fallback;
}
bool CExpressionCalculator::ParseExpr(const char *&p) { return ParseConditional(p); }
bool CExpressionCalculator::ParseConditional(const char *&p)
{
    if(!ParseOr(p)) return false;
    const char *saved=p; const int count=m_stack.Count();
    if(Token(p,"?") && ParseConditional(p) && Token(p,":") && ParseConditional(p))
    {
        float no,yes,condition; m_stack.Pop(no);m_stack.Pop(yes);m_stack.Pop(condition);
        m_stack.Push(condition ? yes:no); return true;
    }
    p=saved; m_stack.PopMultiple(m_stack.Count()-count); return true;
}

// An incomplete operation rolls back to its left operand, matching the SDK's
// prefix-expression contract. Each lower precedence stage owns its checkpoint.
#define BINARY_PARSER(method,next,operators,result) \
bool CExpressionCalculator::method(const char *&p) { \
    if(!next(p)) return false; \
    for(;;) { const char *saved=p; int count=m_stack.Count(); int op=-1; \
        operators \
        if(op<0 || !method(p)) { p=saved; m_stack.PopMultiple(m_stack.Count()-count); return true; } \
        float b,a; m_stack.Pop(b);m_stack.Pop(a); m_stack.Push(result); } }
BINARY_PARSER(ParseOr,ParseAnd,if(Token(p,"||")) op=0;, (a!=0 || b!=0) ? 1.0f:0.0f)
BINARY_PARSER(ParseAnd,ParseEquality,if(Token(p,"&&")) op=0;, (a!=0 && b!=0) ? 1.0f:0.0f)
BINARY_PARSER(ParseEquality,ParseLessGreater,if(Token(p,"==")) op=0; else if(Token(p,"!=")) op=1;, (op==0 ? a==b:a!=b) ? 1.0f:0.0f)
BINARY_PARSER(ParseLessGreater,ParseAddSub,if(Token(p,"<=")) op=0; else if(Token(p,">=")) op=1; else if(Token(p,"<")) op=2; else if(Token(p,">")) op=3;, (op==0 ? a<=b:op==1 ? a>=b:op==2 ? a<b:a>b) ? 1.0f:0.0f)
BINARY_PARSER(ParseAddSub,ParseDivMul,if(Token(p,"+")) op=0; else if(Token(p,"-")) op=1;, op==0 ? a+b:a-b)
BINARY_PARSER(ParseDivMul,ParseUnary,if(Token(p,"*")) op=0; else if(Token(p,"/")) op=1; else if(Token(p,"%")) op=2;, op==0 ? a*b:op==1 ? a/b:std::fmod(a,b))
#undef BINARY_PARSER

bool CExpressionCalculator::ParseUnary(const char *&p)
{
    const char *saved=p; int op=-1;
    if(Token(p,"+")) op=0; else if(Token(p,"-")) op=1; else if(Token(p,"!")) op=2;
    if(op>=0 && ParseUnary(p)) { float &v=m_stack.Top(); if(op==1)v=-v; if(op==2)v=!v; return true; }
    p=saved; return ParsePrimary(p);
}

// The function groups share the same parser, with a fixed arity per entry.
#define FUNCTION_PARSER(method,arity) \
bool CExpressionCalculator::method(const char *&p) { \
    for(const Function &f:functions) { if(f.count!=arity) continue; \
        const char *saved=p; int count=m_stack.Count(); int variables=m_varNames.Count(); \
        if(!Token(p,f.name)) continue; \
        if(!Token(p,"(")) return false; \
        bool ok=true; \
        for(int i=0;ok && i<arity;++i) ok=(i==0 || Token(p,",")) && ParseExpr(p); \
        if(ok && Token(p,")")) { float v[5]={}; for(int i=arity-1;i>=0;--i)m_stack.Pop(v[i]); m_stack.Push(Apply(f.name,v)); return true; } \
        p=saved; m_stack.PopMultiple(m_stack.Count()-count); \
        m_varNames.RemoveMultipleFromTail(m_varNames.Count()-variables); \
        m_varValues.RemoveMultipleFromTail(m_varValues.Count()-variables); return false; } return false; }
FUNCTION_PARSER(Parse1ArgFunc,1)
FUNCTION_PARSER(Parse2ArgFunc,2)
FUNCTION_PARSER(Parse3ArgFunc,3)
FUNCTION_PARSER(Parse5ArgFunc,5)
#undef FUNCTION_PARSER

bool CExpressionCalculator::ParsePrimary(const char *&p)
{
    Space(p); const char *saved=p; const int count=m_stack.Count();
    if(Token(p,"(") && ParseExpr(p) && Token(p,")")) return true;
    p=saved; m_stack.PopMultiple(m_stack.Count()-count);
    char *end=nullptr; float number=static_cast<float>(std::strtod(p,&end));
    if(end!=p) { p=end; m_stack.Push(number); return true; }
    if(Parse1ArgFunc(p) || Parse2ArgFunc(p) || Parse3ArgFunc(p) || Parse5ArgFunc(p)) return true;
    for(const Function &f:functions)
    {
        const char *q=p;
        if(Token(q,f.name) && Token(q,"(")) return false;
    }
    if(!m_bIsBuildingArgumentList) p=saved;
    // Last assignment wins when names differ only by case, as in the archive.
    for(int i=m_varNames.Count()-1;i>=0;--i)
    {
        const char *q=p;
        if(Token(q,m_varNames[i].Get())) { p=q; m_stack.Push(m_varValues[i]); return true; }
    }
    if(!m_bIsBuildingArgumentList) return false;
    const char *endName=p;
    while(std::isalnum(static_cast<unsigned char>(*endName)) || *endName=='_') ++endName;
    CUtlString name; name.SetDirect(p, static_cast<int>(endName-p));
    SetVariable(name.Get(),0); p=endName; m_stack.Push(0); return true;
}
