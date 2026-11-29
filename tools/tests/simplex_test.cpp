#include "mathlib/simplex.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <new>
#include <vector>
#include <stdexcept>

class Solver : public CSimplex
{
public:
    using CSimplex::PrepareTableau;
    using CSimplex::GatherSolution;
    using CSimplex::Pivot;
    Solver(int n, int m) : CSimplex(n, m)
    {
#ifdef SIMPLEX_REFERENCE_STORAGE
        // Oracle-only repair: reserve every solution/slack slot before invoking
        // the archived algorithms, which otherwise overrun their allocation.
        const size_t cells = size_t(n+1)*(m+1)+n+m+1;
        ::operator delete(m_tableau); ::operator delete(m_backup);
        m_tableau = static_cast<float *>(::operator new(cells*sizeof(float)));
        m_backup = static_cast<float *>(::operator new(cells*sizeof(float)));
        std::memset(m_tableau, 0, cells*sizeof(float));
        std::memset(m_backup, 0, cells*sizeof(float));
        m_solution = m_tableau + size_t(n+1)*(m+1);
#endif
    }
};
static void require(bool ok) { if (!ok) { std::fprintf(stderr,"Simplex assertion failed\n"); std::exit(2); } }
static unsigned seed = 12345;
static float sample() { seed = seed*1664525u+1013904223u; return 1.0f+float(seed%1000)/100.0f; }
int main(int argc, char **argv)
{
    static_assert(sizeof(CSimplex)==32, "Verified x86 layout");
    if (argc != 2) return 1;
    FILE *out = std::fopen(argv[1],"wb"); if (!out) return 1;
    for (int iteration=0; iteration<1000; ++iteration)
    {
        // Enumerate feasible vertices of a clipped rectangle independently.
        float a=sample(), b=sample(), cap=sample(), cx=sample(), cy=sample();
        float table[]={1,0,a, 0,1,b, 1,1,cap, cx,cy,0};
        Solver solver(2,3); solver.InitTableau(table);
        CSimplex::StateEnum state=solver.Solve(0,100);
        require(state==CSimplex::OPTIMAL);
        double best=0;
        double points[][2]={{0,0},{a,0},{0,b},{a,b},{cap,0},{0,cap},{a,cap-a},{cap-b,b}};
        for (auto &p:points)
            if(p[0]>=0 && p[1]>=0 && p[0]<=a && p[1]<=b && p[0]+p[1]<=cap+1e-6)
                if(cx*p[0]+cy*p[1]>best) best=cx*p[0]+cy*p[1];
        float x=solver.GetSolution(0), y=solver.GetSolution(1);
        require(x>=-1e-5 && y>=-1e-5 && x<=a+1e-5 && y<=b+1e-5 && x+y<=cap+1e-5);
        require(std::fabs(solver.GetObjective()+best)<1e-4*(1+best));
#ifndef SIMPLEX_REFERENCE_STORAGE
        // Reference leaves nonbasic slack cells stale; verify corrected source
        // slack values against b-A*x, not against the defective oracle cells.
        require(std::fabs(solver.GetSlack(0)-(a-x))<1e-4);
        require(std::fabs(solver.GetSlack(1)-(b-y))<1e-4);
        require(std::fabs(solver.GetSlack(2)-(cap-x-y))<1e-4);
#endif
        float result[]={float(state),x,y,solver.GetObjective()};
        require(std::fwrite(result,sizeof(result),1,out)==1);
    }
    const float cases[][6]={{-1,-1,1,3,1,0},{1,-1,1,3,1,0},{-1,0,-1,0,1,0},{1,2,1,3,1,0}};
    const int states[]={2,0,1,3};
    for(int i=0;i<4;++i)
    {
        Solver solver(1,2); solver.InitTableau(cases[i]);
        int state=solver.Solve(0,i==3?0:100); require(state==states[i]);
        float result[]={float(state),solver.GetSolution(0),solver.GetObjective()};
        require(std::fwrite(result,sizeof(result),1,out)==1);
    }
#ifndef SIMPLEX_REFERENCE_STORAGE
    // Exercise the enlarged solution storage, every setter, split phases, and
    // repeated ownership changes without modifying reference allocations.
    Solver reusable(1,1);
    for(int n=1;n<=64;++n)
    {
        const int m=2*n;
        reusable.Init(n,m);
        std::vector<float> empty(size_t(m+1)*(n+1),0), objective(n,1);
        reusable.InitTableau(empty.data());
        reusable.SetObjectiveFactors(n,objective.data());
        for(int i=0;i<n;++i)
        {
            reusable.SetConstraintFactor(i,i,1);
            reusable.SetConstraintConst(i,float(i+2));
            reusable.SetConstraintFactor(n+i,i,-1);
            reusable.SetConstraintConst(n+i,-1);
        }
        reusable.PrepareTableau();
        require(reusable.SolvePhase1(0,1000)==CSimplex::ITERATING);
        require(reusable.SolvePhase2(0,1000)==CSimplex::OPTIMAL);
        reusable.GatherSolution();
        for(int i=0;i<n;++i)
        {
            require(reusable.GetSolution(i)==float(i+2));
            require(reusable.GetSlack(i)==0);
            require(reusable.GetSlack(n+i)==float(i+1));
        }
        require(reusable.GetObjective()==-float(n*(n+3)/2));
    }
    reusable.Init(1,1);
    float tiny[]={1e-9f,1,1,0}; reusable.InitTableau(tiny);
    reusable.PrepareTableau(); require(!reusable.Pivot(0,0));
    require(reusable.SolvePhase1(0,0)==CSimplex::NUMERICAL_FAILURE);
    bool rejected=false;
    try { reusable.Init(-1,2); } catch(const std::invalid_argument &) { rejected=true; }
    require(rejected);
    reusable.Init(0,0);
    require(reusable.Solve(0,10)==CSimplex::OPTIMAL);
#endif
    std::fclose(out); std::puts("1000 bounded LPs and four solver states passed");
}
