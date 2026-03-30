#include "polynomial_division.h"

#include <cmath>
#include <stdexcept>

namespace {

constexpr double kLcEps = 1e-9;

bool isZeroPoly(const Polynomial& p) { return p.getSupport().empty(); }

/// LM(g) делит LM(f) как мономы: показатели g покомпонентно ≤ показателей f.
bool leadingMonomialDivides(const std::vector<int>& expG, const std::vector<int>& expF) {
    if (expG.size() != expF.size())
        return false;
    for (size_t i = 0; i < expG.size(); ++i) {
        if (expG[i] > expF[i])
            return false;
    }
    return true;
}

void assertSameRing(const Polynomial& a, const Polynomial& b) {
    if (a.variableCount() != b.variableCount())
        throw std::invalid_argument("dividePolynomialsMultivariate: разное число переменных");
    if (a.variableNames() != b.variableNames())
        throw std::invalid_argument("dividePolynomialsMultivariate: разные имена переменных");
}

} // namespace

PolynomialDivisionResult dividePolynomialsMultivariate(const Polynomial& f,
                                                       const std::vector<Polynomial>& divisors,
                                                       MonomialOrder ord) {
    if (divisors.empty())
        throw std::invalid_argument("dividePolynomialsMultivariate: пустой список делителей");

    for (const Polynomial& g : divisors)
        assertSameRing(f, g);

    const int n = f.variableCount();
    const std::vector<std::string>& names = f.variableNames();
    const int s = static_cast<int>(divisors.size());

    std::vector<Polynomial> quotients;
    quotients.reserve(s);
    for (int i = 0; i < s; ++i)
        quotients.emplace_back(n, names);

    Polynomial remainder(n, names);
    Polynomial dividend = f;

    while (!isZeroPoly(dividend)) {
        const auto mdP = dividend.multideg(ord);
        const auto lcP = dividend.lc(ord);
        if (!mdP || !lcP)
            break;

        bool stepDivided = false;

        for (int i = 0; i < s; ++i) {
            const Polynomial& fi = divisors[i];
            if (isZeroPoly(fi))
                continue;

            const auto mdI = fi.multideg(ord);
            const auto lcI = fi.lc(ord);
            if (!mdI || !lcI)
                continue;

            if (!leadingMonomialDivides(*mdI, *mdP))
                continue;

            if (std::abs(*lcI) < kLcEps)
                throw std::invalid_argument(
                    "dividePolynomialsMultivariate: нулевой ведущий коэффициент делителя");

            std::vector<int> uExp(static_cast<size_t>(n));
            for (int j = 0; j < n; ++j)
                uExp[static_cast<size_t>(j)] = (*mdP)[j] - (*mdI)[j];

            const double c = *lcP / *lcI;
            Polynomial monomialQuotient(n, names);
            monomialQuotient.addMonomial(uExp, c);

            quotients[static_cast<size_t>(i)] += monomialQuotient;
            dividend -= monomialQuotient * fi;
            stepDivided = true;
            break;
        }

        if (!stepDivided) {
            const Polynomial ltP = dividend.lt(ord);
            remainder += ltP;
            dividend -= ltP;
        }
    }

    return PolynomialDivisionResult{std::move(quotients), std::move(remainder)};
}
