#ifndef POLYNOMIAL_H
#define POLYNOMIAL_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "monomial_order.h"

/**
 * Многочлен над ℝ от n переменных.
 * Ненулевые мономы хранятся в префиксном дереве (trie):
 * на глубине i ребро помечено показателем переменной i,
 * на глубине n в листе хранится коэффициент.
 */
class Polynomial {
public:
    Polynomial(int varCount, const std::vector<std::string>& varNames);

    Polynomial(const Polynomial& other);
    Polynomial& operator=(const Polynomial& other);

    Polynomial(Polynomial&&) noexcept = default;
    Polynomial& operator=(Polynomial&&) noexcept = default;

    Polynomial(const std::string& expression, int varCount,
               const std::vector<std::string>& varNames);

    Polynomial operator+(const Polynomial& other) const;
    Polynomial operator-(const Polynomial& other) const;
    Polynomial operator*(const Polynomial& other) const;

    Polynomial& operator+=(const Polynomial& other);
    Polynomial& operator-=(const Polynomial& other);
    Polynomial& operator*=(const Polynomial& other);

    void addMonomial(const std::vector<int>& exponents, double coeff);

    std::vector<std::pair<std::vector<int>, double>> getSupport() const;

    bool operator==(const Polynomial& other) const;
    bool operator!=(const Polynomial& other) const;

    double evaluate(const std::vector<double>& point) const;

    /// Максимальная сумма показателей по мономам; для нулевого многочлена — -1.
    int degree() const;

    /**
     * Если все ненулевые мономы имеют одну и ту же суммарную степень — возвращает её.
     * Иначе — std::nullopt (многочлен не однороден).
     */
    std::optional<int> homogeneityDegree() const;

    Polynomial homogeneousPart(int d) const;

    std::string toString() const;

    int variableCount() const { return varCount_; }
    const std::vector<std::string>& variableNames() const { return varNames_; }

    static bool tryParse(const std::string& expression, int varCount,
                         const std::vector<std::string>& varNames,
                         Polynomial& out, std::string& errorMessage);

    /// multideg(f) — показатели ведущего монома; для 0 — nullopt.
    std::optional<std::vector<int>> multideg(MonomialOrder ord) const;
    /// LM(f) — ведущий моном (строка без коэффициента).
    std::optional<std::string> lm(MonomialOrder ord) const;
    /// LC(f).
    std::optional<double> lc(MonomialOrder ord) const;
    /// LT(f) — одночлен с ведущим коэффициентом и ведущим мономом.
    Polynomial lt(MonomialOrder ord) const;

private:
    struct TrieNode {
        std::map<int, std::unique_ptr<TrieNode>> children;
        double coeff = 0.0;
    };

    int varCount_;
    std::vector<std::string> varNames_;
    TrieNode root_;

    static bool nearlyEqual(double a, double b);
    static int totalDegree(const std::vector<int>& exp);

    void normalizeKey(std::vector<int>& exp) const;

    static void cloneTrie(const TrieNode& src, TrieNode& dst, int depth, int nvars);
    static bool pruneEmpty(TrieNode& node, int depth, int nvars);

    void mergeAddTrie(const TrieNode& src, TrieNode& dst, int depth) const;
    void negateTrie(TrieNode& node, int depth);

    void collectSupport(const TrieNode& node, int depth, std::vector<int>& cur,
                        std::vector<std::pair<std::vector<int>, double>>& out) const;

    bool trieEqual(const TrieNode& a, const TrieNode& b, int depth) const;

    double evalTrie(const TrieNode& node, int depth, const std::vector<double>& point) const;

    std::optional<std::pair<std::vector<int>, double>> leadingMonomialAndCoeff(MonomialOrder ord) const;
};

#endif
