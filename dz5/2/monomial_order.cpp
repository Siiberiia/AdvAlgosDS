#include "monomial_order.h"

#include <sstream>

namespace {

int sumExp(const std::vector<int>& v) {
    int s = 0;
    for (int x : v)
        s += x;
    return s;
}

bool lexGreater(const std::vector<int>& a, const std::vector<int>& b) {
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i] != b[i])
            return a[i] > b[i];
    }
    return false;
}

bool invlexGreater(const std::vector<int>& a, const std::vector<int>& b) {
    for (int i = static_cast<int>(a.size()) - 1; i >= 0; --i) {
        if (a[i] != b[i])
            return a[i] > b[i];
    }
    return false;
}

bool grevlexGreater(const std::vector<int>& a, const std::vector<int>& b) {
    int da = sumExp(a);
    int db = sumExp(b);
    if (da != db)
        return da > db;
    for (int i = static_cast<int>(a.size()) - 1; i >= 0; --i) {
        if (a[i] != b[i])
            return a[i] < b[i];
    }
    return false;
}

bool grlexGreater(const std::vector<int>& a, const std::vector<int>& b) {
    int da = sumExp(a);
    int db = sumExp(b);
    if (da != db)
        return da > db;
    return lexGreater(a, b);
}

bool rinvlexGreater(const std::vector<int>& a, const std::vector<int>& b) {
    int da = sumExp(a);
    int db = sumExp(b);
    if (da != db)
        return da > db;
    return invlexGreater(a, b);
}

} // namespace

const char* monomialOrderName(MonomialOrder o) {
    switch (o) {
    case MonomialOrder::Lex:
        return "lex";
    case MonomialOrder::GrLex:
        return "grlex";
    case MonomialOrder::GrevLex:
        return "grevlex";
    case MonomialOrder::InvLex:
        return "invlex";
    case MonomialOrder::RInvLex:
        return "rinvlex";
    }
    return "?";
}

bool monomialGreater(const std::vector<int>& a, const std::vector<int>& b, MonomialOrder ord) {
    switch (ord) {
    case MonomialOrder::Lex:
        return lexGreater(a, b);
    case MonomialOrder::GrLex:
        return grlexGreater(a, b);
    case MonomialOrder::GrevLex:
        return grevlexGreater(a, b);
    case MonomialOrder::InvLex:
        return invlexGreater(a, b);
    case MonomialOrder::RInvLex:
        return rinvlexGreater(a, b);
    }
    return false;
}

std::string formatMonomialPure(const std::vector<std::string>& varNames, const std::vector<int>& exp) {
    bool any = false;
    std::ostringstream os;
    for (size_t i = 0; i < exp.size(); ++i) {
        if (exp[i] == 0)
            continue;
        if (any)
            os << "*";
        os << varNames[i];
        if (exp[i] != 1)
            os << "^" << exp[i];
        any = true;
    }
    if (!any)
        return "1";
    return os.str();
}
