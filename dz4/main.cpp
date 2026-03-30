#include "polynomial.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace {

void printSupport(const std::string& label, const Polynomial& f) {
    std::cout << "supp(" << label << ") — число мономов: ";
    const auto sup = f.getSupport();
    std::cout << sup.size() << "\n";
    for (const auto& m : sup) {
        std::cout << "  (";
        for (size_t i = 0; i < m.first.size(); ++i) {
            if (i)
                std::cout << ", ";
            std::cout << m.first[i];
        }
        std::cout << ")  coeff = " << std::setprecision(12) << m.second << "\n";
    }
}

void printHomogeneity(const std::string& label, const Polynomial& f) {
    std::cout << "степень однородности " << label << ": ";
    auto h = f.homogeneityDegree();
    if (h)
        std::cout << *h << "\n";
    else
        std::cout << "не однороден (или нуль)\n";
}

void printMenu() {
    std::cout << "Выберите пункт задания (введите букву a–f):\n"
              << "  a) Стандартные операции: сложение, вычитание, умножение в кольце k[name_1,…,name_n]\n"
              << "  b) Для многочлена f — найти supp(f) (векторы показателей ненулевых мономов)\n"
              << "  c) Проверка равенства / неравенства двух многочленов\n"
              << "  d) Значение многочлена в точке A ∈ k^n\n"
              << "  e) Степень однородности заданного многочлена\n"
              << "  f) Выделить однородную компоненту h заданной степени: f = h + g\n";
}

char askChoice() {
    while (true) {
        std::cout << "\nВаш выбор (a–f): ";
        std::string line;
        if (!std::getline(std::cin, line))
            return '\0';
        if (line.empty())
            continue;
        char c = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
        if (c >= 'a' && c <= 'f')
            return c;
        std::cout << "Неверный ввод. Нужна одна из букв a, b, c, d, e, f.\n";
    }
}

Polynomial makeF(int n, const std::vector<std::string>& names) {
    Polynomial f(n, names);
    f.addMonomial({2, 1, 0}, 3.0);
    f.addMonomial({0, 0, 1}, -2.5);
    f.addMonomial({1, 0, 0}, 1.0);
    return f;
}

Polynomial makeG(int n, const std::vector<std::string>& names) {
    return Polynomial("2*x*z - y^2 + 1", n, names);
}

} 

int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const std::vector<std::string> names = {"x", "y", "z"};
    const int n = static_cast<int>(names.size());

    std::cout << "=== Многочлены над ℝ, переменные: x, y, z ===\n";
    std::cout << "=== Представление: префиксное дерево (trie) по показателям ===\n";

    printMenu();
    const char choice = askChoice();
    if (choice == '\0')
        return 0;

    const Polynomial f = makeF(n, names);
    const Polynomial g = makeG(n, names);

    std::cout << "\n--- Результат ---\n";

    switch (choice) {
    case 'a': {
        std::cout << "f = " << f.toString() << "\ng = " << g.toString() << "\n\n";
        Polynomial sum = f + g;
        Polynomial diff = f - g;
        Polynomial prod = f * g;
        std::cout << "f + g = " << sum.toString() << "\n";
        std::cout << "f - g = " << diff.toString() << "\n";
        std::cout << "f * g = " << prod.toString() << "\n\n";
        Polynomial h = f;
        h += g;
        h -= Polynomial(n, names);
        h *= Polynomial("1", n, names);
        std::cout << "Операторы +=, -=, *= (пример): после f += g, -= 0, *= 1 → " << h.toString() << "\n";
        break;
    }

    case 'b':
        std::cout << "f = " << f.toString() << "\n";
        printSupport("f", f);
        std::cout << "\ng = " << g.toString() << " (для сравнения)\n";
        printSupport("g", g);
        break;

    case 'c': {
        Polynomial fCopy = f;
        std::cout << "f == f_copy: " << (f == fCopy ? "да" : "нет") << "\n";
        std::cout << "f != g: " << (f != g ? "да" : "нет") << "\n";
        break;
    }

    case 'd': {
        std::vector<double> point = {1.0, 2.0, -0.5};
        std::cout << "Точка A = (x,y,z) = (" << point[0] << ", " << point[1] << ", " << point[2] << ") ∈ ℝ³\n";
        std::cout << "f(A) = " << std::setprecision(12) << f.evaluate(point) << "\n";
        std::cout << "g(A) = " << g.evaluate(point) << "\n";
        break;
    }

    case 'e':
        std::cout << "f = " << f.toString() << "\n";
        printHomogeneity("f", f);
        std::cout << "g = " << g.toString() << "\n";
        printHomogeneity("g", g);
        std::cout << "\nОднородный пример: ";
        {
            Polynomial hom("x^2*y + 2*x*y^2", n, names);
            std::cout << hom.toString() << "\n";
            printHomogeneity("hom", hom);
        }
        break;

    case 'f':
        std::cout << "f = " << f.toString() << "\n\n";
        for (int d = 0; d <= 4; ++d) {
            Polynomial h = f.homogeneousPart(d);
            if (h.degree() < 0)
                continue;
            Polynomial grest = f - h;
            std::cout << "Степень однородности компоненты: " << d << "\n";
            std::cout << "  h (однородная часть) = " << h.toString() << "\n";
            std::cout << "  g (остальные слагаемые) = " << grest.toString() << "\n";
            std::cout << "  проверка f == h + g: " << (f == h + grest ? "да" : "нет") << "\n\n";
        }
        break;

    default:
        break;
    }

    std::cout << "\n";
    return 0;
}
