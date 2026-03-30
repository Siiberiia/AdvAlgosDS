#include "monomial_order.h"
#include "polynomial.h"
#include "polynomial_division.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace {

const std::vector<std::string> kNames2 = {"x", "y"};
const std::vector<std::string> kNames3 = {"x", "y", "z"};

void printDivisionExample(const std::string& title,
                          const Polynomial& f,
                          const std::vector<Polynomial>& divisors,
                          MonomialOrder ord) {
    std::cout << "─── " << title << " ───\n";
    std::cout << "Порядок: " << monomialOrderName(ord) << " (x > y";
    if (f.variableCount() > 2)
        std::cout << " > z";
    std::cout << ")\n";
    std::cout << "f = " << f.toString() << "\n";
    for (size_t i = 0; i < divisors.size(); ++i)
        std::cout << "f_" << (i + 1) << " = " << divisors[i].toString() << "\n";

    PolynomialDivisionResult res = dividePolynomialsMultivariate(f, divisors, ord);

    for (size_t i = 0; i < res.quotients.size(); ++i)
        std::cout << "q_" << (i + 1) << " = " << res.quotients[i].toString() << "\n";
    std::cout << "r  = " << res.remainder.toString() << "\n";

    Polynomial sum(f.variableCount(), f.variableNames());
    for (size_t i = 0; i < divisors.size(); ++i)
        sum += res.quotients[i] * divisors[i];
    sum += res.remainder;
    std::cout << "Проверка: sum_i q_i*f_i + r = " << sum.toString() << "\n";
    std::cout << "f == сумма: " << (f == sum ? "да" : "нет") << "\n\n";
}

} // namespace

int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "Деление многочленов — примеры из учебных заданий.\n\n";

    try {
        const int n2 = static_cast<int>(kNames2.size());
        const int n3 = static_cast<int>(kNames3.size());

        // ── Задача 1: f и F в k[x,y]; остаток при grlex и lex ──
        const Polynomial f1("x^7*y^2 + x^3*y^2 - y + 1", n2, kNames2);
        const Polynomial f1_g1("x*y^2 - x", n2, kNames2);
        const Polynomial f1_g2("x - y^3", n2, kNames2);

        std::cout << "════════ Задача 1 ════════\n";
        std::cout << "f = x^7*y^2 + x^3*y^2 - y + 1\n";
        std::cout << "Найти остаток при grlex и lex (вручную в задании; здесь — программа).\n\n";

        {
            std::vector<Polynomial> F = {f1_g1, f1_g2};
            printDivisionExample("1(a): F = (f_1, f_2) = (x*y^2 - x, x - y^3), grlex", f1, F,
                                 MonomialOrder::GrLex);
            printDivisionExample("1(a): те же F, lex", f1, F, MonomialOrder::Lex);
        }
        {
            std::vector<Polynomial> F = {f1_g2, f1_g1};
            printDivisionExample("1(b): F = (f_2, f_1) = (x - y^3, x*y^2 - x), grlex", f1, F,
                                 MonomialOrder::GrLex);
            printDivisionExample("1(b): те же F, lex", f1, F, MonomialOrder::Lex);
        }

        // ── Задача 2: k[x,y,z]; циклические перестановки делителей ──
        const Polynomial f2("x*y^2*z^2 + x*y - y*z", n3, kNames3);
        const Polynomial f2_h1("x - y^2", n3, kNames3);
        const Polynomial f2_h2("y - z^3", n3, kNames3);
        const Polynomial f2_h3("z^2 - 1", n3, kNames3);

        std::cout << "════════ Задача 2 ════════\n";
        std::cout << "f = x*y^2*z^2 + x*y - y*z\n";
        std::cout << "Остаток при делении на упорядоченный набор F (lex x > y > z).\n\n";

        {
            std::vector<Polynomial> F = {f2_h1, f2_h2, f2_h3};
            printDivisionExample("2(a): F = (x - y^2, y - z^3, z^2 - 1)", f2, F, MonomialOrder::Lex);
        }
        {
            std::vector<Polynomial> F = {f2_h2, f2_h3, f2_h1};
            printDivisionExample("2(b): циклический сдвиг — (y - z^3, z^2 - 1, x - y^2)", f2, F,
                                 MonomialOrder::Lex);
        }
        {
            std::vector<Polynomial> F = {f2_h3, f2_h1, f2_h2};
            printDivisionExample("2(b): второй цикл — (z^2 - 1, x - y^2, y - z^3)", f2, F,
                                 MonomialOrder::Lex);
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
