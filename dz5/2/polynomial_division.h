#ifndef POLYNOMIAL_DIVISION_H
#define POLYNOMIAL_DIVISION_H

#include "polynomial.h"
#include "monomial_order.h"

#include <vector>

/**
 * Результат деления f на упорядоченный набор F = (f_1, …, f_s) в k[x_1,…,x_n]
 * при фиксированном мономиальном порядке (см. теорему о делении).
 *
 * f = sum_i quotients[i] * divisors[i] + remainder.
 */
struct PolynomialDivisionResult {
    std::vector<Polynomial> quotients; ///< a_1, …, a_s; размер совпадает с divisors
    Polynomial remainder;              ///< r
};

/**
 * Многочленное деление в духе Cox–Little–O'Shea:
 * делители перебираются строго по возрастанию индекса (сначала f_1, потом f_2, …).
 *
 * Остаток: либо 0, либо ни один его моном не делится на LT(f_i) ни для какого i
 * (при том же порядке).
 *
 * @throws std::invalid_argument если делители пусты, кольца не совпадают или
 *         ведущий коэффициент делителя обнуляется (деление на ноль в поле).
 */
PolynomialDivisionResult dividePolynomialsMultivariate(const Polynomial& f,
                                                       const std::vector<Polynomial>& divisors,
                                                       MonomialOrder ord);

#endif
