#include "polynomial.h"

#include "monomial_order.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace {

constexpr double kEps = 1e-9;

bool isZeroCoeff(double c) { return std::abs(c) < kEps; }

std::vector<std::string> sortedNamesLongestFirst(const std::vector<std::string>& names) {
    std::vector<std::string> sorted = names;
    std::sort(sorted.begin(), sorted.end(),
              [](const std::string& a, const std::string& b) {
                  if (a.size() != b.size())
                      return a.size() > b.size();
                  return a < b;
              });
    return sorted;
}

class Parser {
public:
    Parser(const std::string& input, int varCount,
           const std::vector<std::string>& varNames)
        : s_(input), pos_(0), varCount_(varCount), varNames_(varNames) {
        for (int i = 0; i < varCount_; ++i)
            nameToIndex_[varNames_[i]] = i;
        sortedForLex_ = sortedNamesLongestFirst(varNames_);
    }

    Polynomial parse() {
        skipSpaces();
        Polynomial p(varCount_, varNames_);
        if (atEnd()) {
            return p;
        }

        int sign = 1;
        if (peek() == '+') {
            ++pos_;
            skipSpaces();
        } else if (peek() == '-') {
            ++pos_;
            sign = -1;
            skipSpaces();
        }

        auto term = parseTerm();
        p.addMonomial(term.second, sign * term.first);

        while (!atEnd()) {
            skipSpaces();
            if (atEnd())
                break;
            if (peek() != '+' && peek() != '-')
                throw std::invalid_argument("Ожидался знак + или - между слагаемыми");
            sign = (peek() == '+') ? 1 : -1;
            ++pos_;
            skipSpaces();
            term = parseTerm();
            p.addMonomial(term.second, sign * term.first);
        }
        return p;
    }

private:
    std::string s_;
    size_t pos_;
    int varCount_;
    std::vector<std::string> varNames_;
    std::unordered_map<std::string, int> nameToIndex_;
    std::vector<std::string> sortedForLex_;

    bool atEnd() const { return pos_ >= s_.size(); }
    char peek() const { return atEnd() ? '\0' : s_[pos_]; }

    void skipSpaces() {
        while (!atEnd() && std::isspace(static_cast<unsigned char>(s_[pos_])))
            ++pos_;
    }

    double parseNumber() {
        skipSpaces();
        size_t start = pos_;
        if (peek() == '+' || peek() == '-')
            ++pos_;
        bool hasDot = false;
        while (!atEnd()) {
            char c = peek();
            if (std::isdigit(static_cast<unsigned char>(c))) {
                ++pos_;
            } else if (c == '.' && !hasDot) {
                hasDot = true;
                ++pos_;
            } else {
                break;
            }
        }
        if (pos_ == start || (pos_ == start + 1 && (s_[start] == '+' || s_[start] == '-')))
            throw std::invalid_argument("Ожидалось число");
        std::string numStr = s_.substr(start, pos_ - start);
        try {
            size_t idx = 0;
            double v = std::stod(numStr, &idx);
            if (idx != numStr.size())
                throw std::invalid_argument("Некорректное число");
            return v;
        } catch (const std::exception&) {
            throw std::invalid_argument("Некорректное число");
        }
    }

    int matchVariable() {
        skipSpaces();
        for (const std::string& name : sortedForLex_) {
            if (s_.compare(pos_, name.size(), name) == 0) {
                size_t after = pos_ + name.size();
                if (after < s_.size()) {
                    char n = s_[after];
                    if (std::isalnum(static_cast<unsigned char>(n)) || n == '_')
                        continue;
                }
                pos_ = after;
                return nameToIndex_.at(name);
            }
        }
        throw std::invalid_argument("Неизвестный идентификатор или переменная не из списка");
    }

    std::pair<double, std::vector<int>> parseTerm() {
        double coeff = 1.0;
        std::vector<int> exp(varCount_, 0);
        bool gotSomething = false;

        while (true) {
            skipSpaces();
            if (atEnd() || peek() == '+' || peek() == '-')
                break;

            if (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.') {
                coeff *= parseNumber();
                gotSomething = true;
            } else if (std::isalpha(static_cast<unsigned char>(peek())) ||
                       peek() == '_') {
                int vi = matchVariable();
                int power = 1;
                skipSpaces();
                if (peek() == '^') {
                    ++pos_;
                    skipSpaces();
                    double pw = parseNumber();
                    if (pw < 0 || std::abs(pw - std::round(pw)) > 1e-6)
                        throw std::invalid_argument("Показатель степени должен быть неотрицательным целым");
                    power = static_cast<int>(std::lround(pw));
                }
                exp[vi] += power;
                gotSomething = true;
            } else if (peek() == '*') {
                ++pos_;
                continue;
            } else {
                throw std::invalid_argument("Неожиданный символ в слагаемом");
            }

            skipSpaces();
            if (!atEnd() && peek() == '*') {
                ++pos_;
                continue;
            }
            if (!atEnd() && (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_'))
                continue;
            break;
        }

        if (!gotSomething)
            throw std::invalid_argument("Пустое слагаемое");
        return {coeff, exp};
    }
};

} // namespace

bool Polynomial::nearlyEqual(double a, double b) {
    return std::abs(a - b) < kEps;
}

void Polynomial::normalizeKey(std::vector<int>& exp) const {
    if (static_cast<int>(exp.size()) != varCount_)
        throw std::invalid_argument("Длина вектора показателей не совпадает с числом переменных");
    for (int e : exp) {
        if (e < 0)
            throw std::invalid_argument("Показатели не могут быть отрицательными");
    }
}

void Polynomial::cloneTrie(const TrieNode& src, TrieNode& dst, int depth, int nvars) {
    if (depth == nvars) {
        dst.coeff = src.coeff;
        return;
    }
    for (const auto& [e, child] : src.children) {
        auto nc = std::make_unique<TrieNode>();
        cloneTrie(*child, *nc, depth + 1, nvars);
        dst.children[e] = std::move(nc);
    }
}

bool Polynomial::pruneEmpty(TrieNode& node, int depth, int nvars) {
    if (depth == nvars) {
        return isZeroCoeff(node.coeff);
    }
    for (auto it = node.children.begin(); it != node.children.end();) {
        if (pruneEmpty(*it->second, depth + 1, nvars))
            it = node.children.erase(it);
        else
            ++it;
    }
    return node.children.empty();
}

Polynomial::Polynomial(int varCount, const std::vector<std::string>& varNames)
    : varCount_(varCount), varNames_(varNames) {
    if (varCount_ < 0)
        throw std::invalid_argument("Число переменных не может быть отрицательным");
    if (static_cast<int>(varNames_.size()) != varCount_)
        throw std::invalid_argument("Число имён переменных должно совпадать с varCount");
    std::unordered_set<std::string> seen;
    for (const auto& n : varNames_) {
        if (n.empty())
            throw std::invalid_argument("Имя переменной не может быть пустым");
        if (!seen.insert(n).second)
            throw std::invalid_argument("Имена переменных должны быть уникальными");
    }
}

Polynomial::Polynomial(const Polynomial& other)
    : varCount_(other.varCount_), varNames_(other.varNames_) {
    cloneTrie(other.root_, root_, 0, varCount_);
}

Polynomial& Polynomial::operator=(const Polynomial& other) {
    if (this == &other)
        return *this;
    Polynomial tmp(other);
    *this = std::move(tmp);
    return *this;
}

Polynomial::Polynomial(const std::string& expression, int varCount,
                       const std::vector<std::string>& varNames)
    : Polynomial(varCount, varNames) {
    std::string err;
    Polynomial tmp(varCount, varNames);
    if (!tryParse(expression, varCount, varNames, tmp, err))
        throw std::invalid_argument(err);
    *this = std::move(tmp);
}

bool Polynomial::tryParse(const std::string& expression, int varCount,
                          const std::vector<std::string>& varNames,
                          Polynomial& out, std::string& errorMessage) {
    try {
        Parser p(expression, varCount, varNames);
        out = p.parse();
        return true;
    } catch (const std::invalid_argument& e) {
        errorMessage = e.what();
        out = Polynomial(varCount, varNames);
        return false;
    } catch (const std::exception& e) {
        errorMessage = e.what();
        out = Polynomial(varCount, varNames);
        return false;
    }
}

void Polynomial::addMonomial(const std::vector<int>& exponents, double coeff) {
    std::vector<int> key = exponents;
    normalizeKey(key);
    if (isZeroCoeff(coeff)) {
        pruneEmpty(root_, 0, varCount_);
        return;
    }

    TrieNode* cur = &root_;
    for (int d = 0; d < varCount_; ++d) {
        int e = key[d];
        if (!cur->children[e])
            cur->children[e] = std::make_unique<TrieNode>();
        cur = cur->children[e].get();
    }
    cur->coeff += coeff;
    if (isZeroCoeff(cur->coeff))
        cur->coeff = 0;
    pruneEmpty(root_, 0, varCount_);
}

void Polynomial::mergeAddTrie(const TrieNode& src, TrieNode& dst, int depth) const {
    if (depth == varCount_) {
        dst.coeff += src.coeff;
        return;
    }
    for (const auto& [e, child] : src.children) {
        if (!dst.children[e])
            dst.children[e] = std::make_unique<TrieNode>();
        mergeAddTrie(*child, *dst.children[e], depth + 1);
    }
}

void Polynomial::negateTrie(TrieNode& node, int depth) {
    if (depth == varCount_) {
        node.coeff = -node.coeff;
        return;
    }
    for (auto& [e, child] : node.children)
        negateTrie(*child, depth + 1);
}

void Polynomial::collectSupport(const TrieNode& node, int depth, std::vector<int>& cur,
                                std::vector<std::pair<std::vector<int>, double>>& out) const {
    if (depth == varCount_) {
        if (!isZeroCoeff(node.coeff))
            out.emplace_back(cur, node.coeff);
        return;
    }
    for (const auto& [e, child] : node.children) {
        cur[depth] = e;
        collectSupport(*child, depth + 1, cur, out);
    }
}

std::vector<std::pair<std::vector<int>, double>> Polynomial::getSupport() const {
    std::vector<std::pair<std::vector<int>, double>> out;
    if (varCount_ == 0) {
        if (!isZeroCoeff(root_.coeff))
            out.emplace_back(std::vector<int>{}, root_.coeff);
        return out;
    }
    std::vector<int> cur(varCount_, 0);
    collectSupport(root_, 0, cur, out);
    return out;
}

std::optional<std::pair<std::vector<int>, double>> Polynomial::leadingMonomialAndCoeff(
    MonomialOrder ord) const {
    auto sup = getSupport();
    if (sup.empty())
        return std::nullopt;
    size_t best = 0;
    for (size_t i = 1; i < sup.size(); ++i) {
        if (monomialGreater(sup[i].first, sup[best].first, ord))
            best = i;
    }
    return sup[best];
}

std::optional<std::vector<int>> Polynomial::multideg(MonomialOrder ord) const {
    auto p = leadingMonomialAndCoeff(ord);
    if (!p)
        return std::nullopt;
    return p->first;
}

std::optional<std::string> Polynomial::lm(MonomialOrder ord) const {
    auto p = leadingMonomialAndCoeff(ord);
    if (!p)
        return std::nullopt;
    return formatMonomialPure(varNames_, p->first);
}

std::optional<double> Polynomial::lc(MonomialOrder ord) const {
    auto p = leadingMonomialAndCoeff(ord);
    if (!p)
        return std::nullopt;
    return p->second;
}

Polynomial Polynomial::lt(MonomialOrder ord) const {
    auto p = leadingMonomialAndCoeff(ord);
    if (!p)
        return Polynomial(varCount_, varNames_);
    Polynomial r(varCount_, varNames_);
    r.addMonomial(p->first, p->second);
    return r;
}

bool Polynomial::trieEqual(const TrieNode& a, const TrieNode& b, int depth) const {
    if (depth == varCount_) {
        return nearlyEqual(a.coeff, b.coeff);
    }
    if (a.children.size() != b.children.size())
        return false;
    for (const auto& [e, child] : a.children) {
        auto it = b.children.find(e);
        if (it == b.children.end())
            return false;
        if (!trieEqual(*child, *it->second, depth + 1))
            return false;
    }
    return true;
}

bool Polynomial::operator==(const Polynomial& other) const {
    if (varCount_ != other.varCount_ || varNames_ != other.varNames_)
        return false;
    return trieEqual(root_, other.root_, 0);
}

bool Polynomial::operator!=(const Polynomial& other) const { return !(*this == other); }

double Polynomial::evalTrie(const TrieNode& node, int depth,
                              const std::vector<double>& point) const {
    if (depth == varCount_) {
        return node.coeff;
    }
    double sum = 0.0;
    for (const auto& [e, child] : node.children) {
        double factor = std::pow(point[depth], static_cast<double>(e));
        sum += factor * evalTrie(*child, depth + 1, point);
    }
    return sum;
}

double Polynomial::evaluate(const std::vector<double>& point) const {
    if (static_cast<int>(point.size()) != varCount_)
        throw std::invalid_argument("Размер вектора значений должен совпадать с числом переменных");
    if (varCount_ == 0)
        return root_.coeff;
    return evalTrie(root_, 0, point);
}

int Polynomial::totalDegree(const std::vector<int>& exp) {
    int s = 0;
    for (int e : exp)
        s += e;
    return s;
}

int Polynomial::degree() const {
    auto sup = getSupport();
    if (sup.empty())
        return -1;
    int d = -1;
    for (const auto& m : sup) {
        int td = totalDegree(m.first);
        if (td > d)
            d = td;
    }
    return d;
}

std::optional<int> Polynomial::homogeneityDegree() const {
    auto sup = getSupport();
    if (sup.empty())
        return std::nullopt;
    int d0 = totalDegree(sup[0].first);
    for (size_t i = 1; i < sup.size(); ++i) {
        if (totalDegree(sup[i].first) != d0)
            return std::nullopt;
    }
    return d0;
}

Polynomial Polynomial::homogeneousPart(int d) const {
    Polynomial h(varCount_, varNames_);
    for (const auto& kv : getSupport()) {
        if (totalDegree(kv.first) == d)
            h.addMonomial(kv.first, kv.second);
    }
    return h;
}

Polynomial Polynomial::operator+(const Polynomial& other) const {
    if (varCount_ != other.varCount_ || varNames_ != other.varNames_)
        throw std::invalid_argument("Разные наборы переменных");
    Polynomial r(*this);
    mergeAddTrie(other.root_, r.root_, 0);
    pruneEmpty(r.root_, 0, varCount_);
    return r;
}

Polynomial Polynomial::operator-(const Polynomial& other) const {
    if (varCount_ != other.varCount_ || varNames_ != other.varNames_)
        throw std::invalid_argument("Разные наборы переменных");
    Polynomial r(*this);
    Polynomial neg = other;
    neg.negateTrie(neg.root_, 0);
    mergeAddTrie(neg.root_, r.root_, 0);
    pruneEmpty(r.root_, 0, varCount_);
    return r;
}

Polynomial Polynomial::operator*(const Polynomial& other) const {
    if (varCount_ != other.varCount_ || varNames_ != other.varNames_)
        throw std::invalid_argument("Разные наборы переменных");
    Polynomial r(varCount_, varNames_);
    const auto sa = getSupport();
    const auto sb = other.getSupport();
    for (const auto& a : sa) {
        for (const auto& b : sb) {
            std::vector<int> exp(varCount_);
            for (int i = 0; i < varCount_; ++i)
                exp[i] = a.first[i] + b.first[i];
            r.addMonomial(exp, a.second * b.second);
        }
    }
    return r;
}

Polynomial& Polynomial::operator+=(const Polynomial& other) {
    *this = *this + other;
    return *this;
}

Polynomial& Polynomial::operator-=(const Polynomial& other) {
    *this = *this - other;
    return *this;
}

Polynomial& Polynomial::operator*=(const Polynomial& other) {
    *this = *this * other;
    return *this;
}

namespace {

bool nearlyEq(double a, double b) { return std::abs(a - b) < kEps; }

std::string formatOneMonomial(const std::vector<std::string>& names,
                              const std::vector<int>& exp, double coeff, bool isFirst) {
    std::ostringstream os;
    double c = coeff;
    if (!isFirst) {
        if (c >= 0)
            os << " + ";
        else {
            os << " - ";
            c = -c;
        }
    } else if (c < 0) {
        os << "-";
        c = -c;
    }

    int totalDeg = 0;
    for (int e : exp)
        totalDeg += e;

    const bool omitUnitCoeff = nearlyEq(c, 1.0) && totalDeg > 0;

    bool printed = false;
    if (!omitUnitCoeff) {
        if (nearlyEq(c, std::round(c)) && std::abs(c) < 1e15)
            os << static_cast<long long>(std::llround(c));
        else
            os << c;
        printed = true;
    }

    for (size_t i = 0; i < exp.size(); ++i) {
        if (exp[i] == 0)
            continue;
        if (printed)
            os << "*";
        os << names[i];
        if (exp[i] != 1)
            os << "^" << exp[i];
        printed = true;
    }

    if (!printed)
        os << "0";
    return os.str();
}

} // namespace

std::string Polynomial::toString() const {
    auto sup = getSupport();
    if (sup.empty())
        return "0";

    std::sort(sup.begin(), sup.end(),
              [](const auto& a, const auto& b) {
                  int da = totalDegree(a.first);
                  int db = totalDegree(b.first);
                  if (da != db)
                      return da > db;
                  return a.first > b.first;
              });

    std::string out;
    for (size_t i = 0; i < sup.size(); ++i)
        out += formatOneMonomial(varNames_, sup[i].first, sup[i].second, i == 0);
    return out;
}
