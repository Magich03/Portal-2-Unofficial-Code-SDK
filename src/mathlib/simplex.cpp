#include "mathlib/simplex.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cfloat>
#include <climits>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <limits>
#include <cstdio>

CSimplex::CSimplex() : m_constraints(0), m_variables(0), m_tableau(nullptr),
    m_backup(nullptr), m_solution(nullptr), m_rowVariables(nullptr),
    m_columnVariables(nullptr), m_state(ITERATING) {}
CSimplex::CSimplex(int variables, int constraints) : CSimplex() { Init(variables, constraints); }
CSimplex::~CSimplex() { Destruct(); }
void CSimplex::Destruct()
{
    delete[] m_tableau; delete[] m_backup; delete[] m_rowVariables;
    m_tableau = m_backup = m_solution = nullptr;
    m_rowVariables = m_columnVariables = nullptr;
    m_constraints = m_variables = 0;
}
void CSimplex::Init(int variables, int constraints)
{
    if (variables < 0 || constraints < 0 || variables > INT_MAX - constraints - 1)
        throw std::invalid_argument("Invalid simplex dimensions");
    const size_t columns = size_t(variables) + 1, rows = size_t(constraints) + 1;
    const size_t solutionCount = size_t(variables) + constraints + 1;
    if (rows > (std::numeric_limits<size_t>::max() / sizeof(float) - solutionCount) / columns)
        throw std::length_error("Simplex tableau too large");
    const size_t cells = rows * columns + solutionCount;
    // Reserve all variable AND slack values, not just one extra tableau row.
    std::unique_ptr<float[]> table(new float[cells]());
    std::unique_ptr<float[]> backup(new float[cells]());
    std::unique_ptr<int[]> indices(new int[solutionCount - 1]());
    Destruct();
    m_variables = variables; m_constraints = constraints;
    m_tableau = table.release(); m_backup = backup.release();
    m_solution = m_tableau + rows * columns;
    m_rowVariables = indices.release(); m_columnVariables = m_rowVariables + constraints;
    m_state = ITERATING;
}
int CSimplex::NumRows() const { return m_constraints + 1; }
int CSimplex::NumColumns() const { return m_variables + 1; }
float &CSimplex::Tableau(int row, int column) { return m_tableau[size_t(row) * NumColumns() + column]; }
float CSimplex::Tableau(int row, int column) const { return m_tableau[size_t(row) * NumColumns() + column]; }
void CSimplex::Validate() { assert(m_tableau && m_backup && m_solution); }
void CSimplex::InitTableau(const float *values)
{ std::memcpy(m_tableau, values, size_t(NumRows()) * NumColumns() * sizeof(float)); }
void CSimplex::SetConstraintConst(int row, float value)
{ Tableau(row, m_variables) = value; m_solution[m_variables + row] = value; }
void CSimplex::SetConstraintFactor(int row, int column, float value) { Tableau(row, column) = value; }
void CSimplex::SetObjectiveFactor(int column, float value) { Tableau(m_constraints, column) = value; }
void CSimplex::SetObjectiveFactors(int count, const float *values)
{ for (int i = 0; i < std::min(count, m_variables); ++i) SetObjectiveFactor(i, values[i]); }
float CSimplex::GetSolution(int variable) const { return m_solution[variable]; }
float CSimplex::GetSlack(int constraint) const { return m_solution[m_variables + constraint]; }
float CSimplex::GetObjective() const { return Tableau(m_constraints, m_variables); }
void CSimplex::PrepareTableau()
{
    for (int i = 0; i < m_variables; ++i) m_columnVariables[i] = i;
    for (int i = 0; i < m_constraints; ++i) m_rowVariables[i] = m_variables + i;
    Tableau(m_constraints, m_variables) = 0;
    std::memcpy(m_backup, m_tableau, size_t(m_constraints + 2) * NumColumns() * sizeof(float));
}
void CSimplex::GatherSolution()
{
    std::fill_n(m_solution, size_t(m_variables) + m_constraints + 1, 0.0f);
    for (int i = 0; i < m_constraints; ++i)
        m_solution[m_rowVariables[i]] = Tableau(i, m_variables);
    m_solution[m_variables + m_constraints] = GetObjective();
}
int CSimplex::FindLastNegConstrRow()
{
    for (int i = m_constraints - 1; i >= 0; --i) if (Tableau(i, m_variables) < 0) return i;
    return -1;
}
int CSimplex::ChooseNegativeElementInRow(int row)
{
    int result = -1; float value = 0;
    for (int i = 0; i < m_variables; ++i)
        if (Tableau(row, i) < value) { value = Tableau(row, i); result = i; }
    return result;
}
int CSimplex::FindPivotColumn()
{
    int result = -1; float value = 0;
    for (int i = 0; i < m_variables; ++i)
        if (Tableau(m_constraints, i) > value) { value = Tableau(m_constraints, i); result = i; }
    return result;
}
int CSimplex::FindPivotRow(int column)
{
    int result = -1; float value = FLT_MAX;
    for (int i = 0; i < m_constraints; ++i)
        if (Tableau(i, column) > 1e-6f)
        {
            float ratio = Tableau(i, m_variables) / Tableau(i, column);
            if (ratio < value) { value = ratio; result = i; }
        }
    return result;
}
void CSimplex::MultiplyRow(int row, float factor)
{ for (int i = 0; i < NumColumns(); ++i) Tableau(row, i) *= factor; }
void CSimplex::AddRowMulFactor(int destination, int source, float factor)
{ for (int i = 0; i < NumColumns(); ++i) Tableau(destination, i) += Tableau(source, i) * factor; }
bool CSimplex::Pivot(int row, int column)
{
    if (std::fabs(Tableau(row, column)) < 1e-8f) { m_state = NUMERICAL_FAILURE; return false; }
    const float inverse = 1.0f / Tableau(row, column);
    MultiplyRow(row, inverse);
    for (int i = 0; i < NumRows(); ++i) if (i != row)
    {
        const float factor = -Tableau(i, column);
        AddRowMulFactor(i, row, factor);
        Tableau(i, column) = factor * inverse;
    }
    Tableau(row, column) = inverse;
    std::swap(m_rowVariables[row], m_columnVariables[column]);
    return true;
}
bool CSimplex::IteratePhase1()
{
    const int row = FindLastNegConstrRow();
    if (row < 0) return false;
    const int column = ChooseNegativeElementInRow(row);
    if (column < 0) { m_state = INFEASIBLE; return false; }
    return Pivot(row, column);
}
bool CSimplex::IteratePhase2()
{
    const int column = FindPivotColumn();
    if (column < 0) { m_state = OPTIMAL; return false; }
    const int row = FindPivotRow(column);
    if (row < 0) { m_state = UNBOUNDED; return false; }
    return Pivot(row, column);
}
CSimplex::StateEnum CSimplex::SolvePhase1(float, int limit)
{ for (int i = 0; i < limit && IteratePhase1(); ++i) {} return m_state; }
CSimplex::StateEnum CSimplex::SolvePhase2(float, int limit)
{ for (int i = 0; i < limit && IteratePhase2(); ++i) {} return m_state; }
CSimplex::StateEnum CSimplex::Solve(float tolerance, int limit)
{
    m_state = ITERATING; PrepareTableau(); SolvePhase1(tolerance, limit);
    if (m_state == ITERATING) SolvePhase2(tolerance, limit);
    GatherSolution(); return m_state;
}
void CSimplex::PrintTableau() const
{
    for (int r = 0; r < NumRows(); ++r)
    {
        for (int c = 0; c < NumColumns(); ++c) std::printf("%g%s", Tableau(r, c), c == m_variables ? "\n" : " ");
    }
}
