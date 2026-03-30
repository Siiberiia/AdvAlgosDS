#ifndef MONOMIAL_ORDER_H
#define MONOMIAL_ORDER_H

#include <string>
#include <vector>

/**
 * Мономиальные порядки на ℕ^n при фиксированном порядке переменных x₁ > x₂ > … > xₙ
 * (индекс 0 в векторе показателей — x₁).
 *
 * lex      — лексикографический: сравнение слева направо, больший показатель у старшей переменной.
 * grlex    — сначала по суммарной степени, при равенстве — lex.
 * grevlex  — сначала по суммарной степени, при равенстве — reverse lex (справа налево:
 *            у правого ненулевого различия меньший показатель даёт больший моном).
 * invlex   — «обратный» lex: сравнение справа налево (старшая — xₙ).
 * rinvlex  — сначала по суммарной степени, при равенстве — invlex (аналог grlex с invlex вместо lex).
 */
enum class MonomialOrder { Lex, GrLex, GrevLex, InvLex, RInvLex };

const char* monomialOrderName(MonomialOrder o);

/// Строгое сравнение мономов x^a и x^b: true, если x^a > x^b в порядке `ord`.
bool monomialGreater(const std::vector<int>& a, const std::vector<int>& b, MonomialOrder ord);

/// Запись монома x^exp (без коэффициента); нулевой вектор → "1".
std::string formatMonomialPure(const std::vector<std::string>& varNames, const std::vector<int>& exp);

#endif
