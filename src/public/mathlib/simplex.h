// Portal 2 linear programming API. Layout and entry points verified against x86 mathlib.
#pragma once

// Maximize c*x subject to A*x <= b and x >= 0. The tableau includes the
// right-hand side column and an objective row. GetObjective returns -c*x.
// Solve mutates the tableau; reinitialize it before solving a new problem.
class CSimplex
{
public:
    enum StateEnum { INFEASIBLE = 0, UNBOUNDED = 1, OPTIMAL = 2,
                     ITERATING = 3, NUMERICAL_FAILURE = 4 };
    CSimplex();
    CSimplex(int variables, int constraints);
    ~CSimplex();
    void Init(int variables, int constraints);
    void InitTableau(const float *values);
    void SetConstraintConst(int row, float value);
    void SetConstraintFactor(int row, int column, float value);
    void SetObjectiveFactor(int column, float value);
    void SetObjectiveFactors(int count, const float *values);
    float GetSolution(int variable) const;
    float GetSlack(int constraint) const;
    float GetObjective() const;
    // The retained float parameter is unused by the reference implementation.
    StateEnum Solve(float tolerance, int iterationLimit);
    StateEnum SolvePhase1(float tolerance, int iterationLimit);
    StateEnum SolvePhase2(float tolerance, int iterationLimit);
    void PrintTableau() const;
protected:
    int NumRows() const;
    int NumColumns() const;
    float &Tableau(int row, int column);
    float Tableau(int row, int column) const;
    void Destruct();
    void Validate();
    void PrepareTableau();
    void GatherSolution();
    int FindLastNegConstrRow();
    int ChooseNegativeElementInRow(int row);
    int FindPivotColumn();
    int FindPivotRow(int column);
    void MultiplyRow(int row, float factor);
    void AddRowMulFactor(int destination, int source, float factor);
    bool Pivot(int row, int column);
    bool IteratePhase1();
    bool IteratePhase2();

    int m_constraints, m_variables;
    float *m_tableau, *m_backup, *m_solution;
    int *m_rowVariables, *m_columnVariables;
    StateEnum m_state;
private:
    CSimplex(const CSimplex &) = delete;
    CSimplex &operator=(const CSimplex &) = delete;
};
