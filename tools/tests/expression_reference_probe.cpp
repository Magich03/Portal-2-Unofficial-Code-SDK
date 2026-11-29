// Characterize the archived evaluator before replacing it with source.
#include "mathlib/expressioncalculator.h"
#include "mathlib/mathlib.h"
#include <windows.h>
#include <cstdio>
#include <cstring>

static unsigned Bits(float value)
{
    unsigned bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

int main()
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    MathLib_Init();
    const char *cases[] = {
        "", " ", "1", " 1 + 2 ", "1+2*3", "(1+2)*3", "-2*-3", "--2",
        "!0", "!2", "1<2", "2<=2", "2==2", "2!=2", "0||2", "2&&3",
        "0?2:3", "1?2:3", "1?0?2:3:4", "0?1:0?2:3", "1/0", "0/0",
        "5%2", "-5%2", "1e2", ".5", "0x10", "1 2", "1+", "(1", "1)",
        "abs(-3)", "sqrt(9)", "sqr(3)", "sin(0)", "cos(0)", "tan(0)",
        "asin(0)", "acos(1)", "atan(0)", "atan2(0,1)", "pow(2,3)",
        "min(2,3)", "max(2,3)", "floor(-1.2)", "ceiling(1.2)", "round(1.5)",
        "sign(-3)", "exp(0)", "log(1)", "dtor(180)", "rtod(3.14159265)",
        "clamp(4,1,3)", "lerp(.25,10,20)", "ramp(5,0,10)",
        "rescale(5,0,10,20,40)", "inrange(2,1,3)", "unknown(1)",
        "x", "x+x*y", "X+x", "foo_bar+2", "sin(x)+y", "0&&unknown", "1||unknown",
        "x+xy", "xy+x", "a.b", "pi", "PI", "1&&unknown", "0||unknown",
        "1?2:unknown", "0?unknown:3", "1?2", "!!1", "1<2<3", "2==2==1",
        "sin (0)", "SIN(0)", "sin(0,1)", "clamp(1,2)", "noise(1,2,3)",
        "smoothstep(.3)", "sign(0)", "round(-1.5)", "elerp(.25,10,20)",
        "clerp(.25,10,20)", "clerp(2,10,20)", "cramp(15,0,10)",
        "crescale(15,0,10,20,40)", "ramp(1,1,1)", "rescale(1,1,1,3,4)",
        "1-2-3", "8/4/2", "2+3*4+5", "noise(.25,.5,.75)",
        "noise(-.3,2.1,1.7)", "sin", "sin+1", "sinx", "sin("
    };
    auto record = [](const char *expression)
    {
        CExpressionCalculator calc(expression);
        float value = 12345.0f;
        bool valid = calc.Evaluate(value);
        std::printf("eval\t%s\t%d\t%08x\t%08x\n", expression, valid,
            Bits(value), Bits(EvaluateExpression(expression, -9876.0f)));
        bool listed = calc.BuildVariableListFromExpression();
        std::printf("vars\t%s\t%d\t%d", expression, listed, calc.VariableCount());
        for (int i=0; i<calc.VariableCount(); ++i)
            std::printf("\t%s", calc.VariableName(i));
        std::puts("");
        calc.SetVariable("x", 2.0f);
        calc.SetVariable("y", 3.0f);
        std::printf("assigned\t%s\t%d", expression, calc.VariableCount());
        for (int i=0; i<calc.VariableCount(); ++i)
            std::printf("\t%s", calc.VariableName(i));
        std::puts("");
        value = 12345.0f;
        valid = calc.Evaluate(value);
        std::printf("bound\t%s\t%d\t%08x\t%d\n", expression, valid, Bits(value), calc.FindVariableIndex("x"));
    };
    for (const char *expression : cases) record(expression);
    unsigned state=3719;
    for(int i=0;i<500;++i)
    {
        state=state*1664525u+1013904223u;
        const float a=(static_cast<int>(state>>16)-32768)/8192.0f;
        state=state*1664525u+1013904223u;
        const float b=(static_cast<int>(state>>16)-32768)/8192.0f;
        char expression[256];
        std::snprintf(expression,sizeof(expression),"(%g+%g)*2-%g/3",a,b,a);
        record(expression);
        const char *functions[]={"sin","cos","sqrt","abs","round","dtor","rtod"};
        std::snprintf(expression,sizeof(expression),"%s(%g)",functions[i%7],a);
        record(expression);
        std::snprintf(expression,sizeof(expression),"noise(%g,%g,.375)",a,b);
        record(expression);
    }
    CExpressionCalculator reusable("x+2*y");
    auto stateRecord = [&reusable](const char *stage)
    {
        float value=12345.0f;
        const bool ok=reusable.Evaluate(value);
        std::printf("api\t%s\t%d\t%08x\t%d",stage,ok,Bits(value),reusable.VariableCount());
        for(int i=0;i<reusable.VariableCount();++i)
            std::printf("\t%s:%d",reusable.VariableName(i),reusable.FindVariableIndex(reusable.VariableName(i)));
        std::printf("\tmissing:%d\n",reusable.FindVariableIndex("missing"));
    };
    stateRecord("initial");
    reusable.SetVariable("x",3); reusable.SetVariable("y",4);
    stateRecord("assigned");
    reusable.SetVariable(0,7); reusable.SetVariable(1,-2);
    stateRecord("indexed");
    reusable.SetVariable("x",9);
    stateRecord("reassigned");
    reusable.SetExpression("y-x"); stateRecord("new-expression");
    reusable.BuildVariableListFromExpression(); stateRecord("rebuilt-list");
    reusable.SetVariable(0,11); reusable.SetVariable(1,5); stateRecord("rebuilt-indexed");
    reusable.SetExpression("(x"); stateRecord("failed-expression");
    reusable.SetExpression("x+y"); stateRecord("after-failure");
    reusable.SetExpression("x+x+Y+y");
    reusable.BuildVariableListFromExpression(); stateRecord("case-list");
    reusable.SetVariable("Y",2); reusable.SetVariable("y",3); stateRecord("case-assigned");
    reusable.SetExpression("1"); stateRecord("constant-keeps-list");
    reusable.BuildVariableListFromExpression(); stateRecord("constant-rediscovered");
    return 0;
}
