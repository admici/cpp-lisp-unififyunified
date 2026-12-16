#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <stdexcept>
using namespace std;

struct Term {
    bool isAtom = true;
    string value;
    vector<Term> items;
    bool quoted = false;
};

Term atom(string s, bool quoted = false) {
    Term t;
    t.value = s;
    t.quoted = quoted;
    return t;
}

Term list(vector<Term> v = {}) {
    Term t;
    t.isAtom = false;
    t.items = v;
    return t;
}

bool named(const Term& t, const string& s) {
    return t.isAtom && t.value == s;
}
bool variable(const Term& t) {
    if (!t.isAtom || t.quoted || t.value.empty() ||
        t.value[0] < 'A' || t.value[0] > 'Z') return false;
    for (char c : t.value)
        if (!isalnum((unsigned char)c) && c != '_') return false;
    return true;
}
bool equal(const Term& a, const Term& b) {
    if (a.isAtom != b.isAtom) return false;
    if (a.isAtom) return a.value == b.value && variable(a) == variable(b);
    if (a.items.size() != b.items.size()) return false;
    for (size_t i = 0; i < a.items.size(); ++i)
        if (!equal(a.items[i], b.items[i])) return false;
    return true;
}
bool nil(const Term& t) { return (!t.isAtom && t.items.empty()) || named(t, "nil"); }
bool truth(const Term& t) { return !nil(t) && !named(t, "no"); }

void skip(const string& src, size_t& pos) {
    while (pos < src.size()) {
        if (isspace((unsigned char)src[pos])) ++pos;
        else if (src[pos] == ';') {
            while (pos < src.size() && src[pos] != '\n') ++pos;
        } else break;
    }
}
int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

char readEscape(const string& src, size_t& pos) {
    if (pos == src.size()) throw runtime_error("Missing closing quote");
    char c = src[pos++];
    switch (c) {
        case 'n': return '\n';
        case 't': return '\t';
        case 'r': return '\r';
        case 'a': return '\a';
        case 'b': return '\b';
        case 'f': return '\f';
        case 'v': return '\v';
        case '\\': case '"': case '\'': case '?': return c;
    }
    if (c == 'x') {
        if (pos == src.size() || hexDigit(src[pos]) == -1)
            throw runtime_error("Invalid hex escape");
        int n = 0;
        while (pos < src.size() && hexDigit(src[pos]) != -1) {
            n = (n * 16 + hexDigit(src[pos])) % 256;
            pos++;
        }
        return char(n);
    }
    if (c >= '0' && c <= '7') {
        int n = c - '0';
        for (int i = 0; i < 2 && pos < src.size(); i++) {
            if (src[pos] < '0' || src[pos] > '7') break;
            n = n * 8 + src[pos] - '0';
            pos++;
        }
        return char(n);
    }
    throw runtime_error("Invalid escape");
}

Term readString(const string& src, size_t& pos) {
    string value;
    while (pos < src.size()) {
        char c = src[pos++];
        if (c == '"') return atom(value, true);
        if (c == '\\') c = readEscape(src, pos);
        value += c;
    }
    throw runtime_error("Missing closing quote");
}

Term readTerm(const string& src, size_t& pos) {
    skip(src, pos);
    if (pos == src.size()) throw runtime_error("Unexpected end of input");
    char c = src[pos++];
    if (c == '(') {
        vector<Term> v;
        while (true) {
            skip(src, pos);
            if (pos == src.size()) throw runtime_error("Missing )");
            if (src[pos] == ')') {
                pos++;
                return list(v);
            }
            v.push_back(readTerm(src, pos));
        }
    }
    if (c == ')') throw runtime_error("Unexpected )");
    if (c == '\'') return list({atom("quote"), readTerm(src, pos)});
    if (c == '"') return readString(src, pos);
    string s(1, c);
    while (pos < src.size() && !isspace((unsigned char)src[pos]) &&
           string("()\"';").find(src[pos]) == string::npos) s += src[pos++];
    return atom(s);
}

void printTerm(const Term& t) {
    if (!t.isAtom) {
        cout << '(';
        for (size_t i = 0; i < t.items.size(); ++i) {
            if (i) cout << ' ';
            printTerm(t.items[i]);
        }
        cout << ')';
        return;
    }
    if (!t.quoted) {
        cout << t.value;
        return;
    }
    cout << '"';
    for (unsigned char c : t.value) {
        if (c == '"' || c == '\\') cout << '\\' << char(c);
        else if (c == '\n') cout << "\\n";
        else if (c == '\t') cout << "\\t";
        else if (c == '\r') cout << "\\r";
        else if (c < 32 || c == 127) {
            cout << '\\' << c / 64 << (c / 8) % 8 << c % 8;
        } else cout << char(c);
    }
    cout << '"';
}

struct Binding {
    string name;
    Term value;
};

struct Function {
    string name;
    vector<string> params;
    Term body;
};

struct Unifier {
    string type;
    string function;
};

vector<Function> functions;
vector<Unifier> unifiers = {
    {"list", "list-unifier"},
    {"associative-commutative-list", "ac-list-unifier"}
};

int findFunction(const string& name) {
    for (size_t i = 0; i < functions.size(); i++) {
        if (functions[i].name == name) return i;
    }
    return -1;
}

int findUnifier(const string& type) {
    for (size_t i = 0; i < unifiers.size(); i++) {
        if (unifiers[i].type == type) return i;
    }
    return -1;
}

const vector<string> builtins = {"quote", "if", "defun", "cons", "car", "cdr",
    "null", "eq", "unify", "unifier", "list-unifier", "ac-list-unifier"};

bool isBuiltin(const string& s) {
    for (size_t i = 0; i < builtins.size(); ++i) {
        if (builtins[i] == s) return true;
    }
    return false;
}

bool callable(const string& s) {
    return isBuiltin(s) || findFunction(s) != -1;
}
void checkArgs(const vector<Term>& args, size_t n) {
    if (args.size() != n) throw runtime_error("Wrong number of arguments");
}
string type(const Term& t) {
    if (t.isAtom) return "atom";
    if (t.items.empty() || !t.items[0].isAtom || variable(t.items[0])) return "";
    return t.items[0].value;
}
int entry(const Term& table, const string& name) {
    for (size_t i = 1; i < table.items.size(); ++i)
        if (table.items[i].items[0].value == name) return int(i);
    return -1;
}
bool contains(const vector<string>& v, const string& s) {
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i] == s) return true;
    }
    return false;
}

Term resolve(Term t, const Term& table, string* lastName = nullptr) {
    while (variable(t)) {
        if (lastName) *lastName = t.value;
        int i = entry(table, t.value);
        if (i == -1 || table.items[i].items.size() == 1) break;
        t = table.items[i].items[1];
    }
    return t;
}

bool occurs(const string& name, const Term& t, const Term& table,
            size_t depth = 0) {
    if (variable(t)) {
        if (t.value == name) return true;
        int i = entry(table, t.value);
        if (i == -1 || table.items[i].items.size() == 1) return false;
        if (depth >= table.items.size()) return true;
        return occurs(name, table.items[i].items[1], table, depth + 1);
    }
    if (!t.isAtom) {
        for (size_t i = 0; i < t.items.size(); i++) {
            if (occurs(name, t.items[i], table, depth)) return true;
        }
    }
    return false;
}
bool validTable(const Term& table) {
    if (table.isAtom || table.items.empty() || !named(table.items[0], "table")) return false;
    vector<string> names;
    for (size_t i = 1; i < table.items.size(); ++i) {
        const Term& e = table.items[i];
        if (e.isAtom || e.items.empty() || e.items.size() > 2 ||
            !variable(e.items[0]) || contains(names, e.items[0].value)) return false;
        names.push_back(e.items[0].value);
    }
    for (size_t i = 1; i < table.items.size(); ++i) {
        const vector<Term>& e = table.items[i].items;
        if (e.size() == 2 && occurs(e[0].value, e[1], table)) return false;
    }
    return true;
}
bool bindVariable(Term& table, const Term& var, const Term& value) {
    if (equal(var, value)) return true;
    if (occurs(var.value, value, table)) return false;
    int i = entry(table, var.value);
    if (i < 0) table.items.push_back(list({var, value}));
    else table.items[i].items.push_back(value);
    return true;
}

bool sameValue(Term a, Term b, const Term& table) {
    a = resolve(a, table);
    b = resolve(b, table);
    if (equal(a, b)) return true;
    if (a.isAtom || b.isAtom || a.items.size() != b.items.size()) return false;
    for (size_t i = 0; i < a.items.size(); ++i)
        if (!sameValue(a.items[i], b.items[i], table)) return false;
    return true;
}

bool preserves(const Term& before, const Term& after) {
    for (size_t i = 1; i < before.items.size(); ++i) {
        const vector<Term>& e = before.items[i].items;
        if (e.size() == 2 && !sameValue(e[0], e[1], after)) return false;
    }
    return true;
}

Term solve(Term table, vector<Term> groups);
Term call(const string& name, const vector<Term>& args);
Term eval(const Term& t, const vector<Binding>& env = {});

Term compareLists(Term table, const vector<Term>& lists,
                  const vector<Term>& rest) {
    vector<Term> groups;
    for (size_t j = 1; j < lists[0].items.size(); j++) {
        Term group = list();
        for (size_t i = 0; i < lists.size(); i++) {
            group.items.push_back(lists[i].items[j]);
        }
        groups.push_back(group);
    }
    for (size_t i = 0; i < rest.size(); i++) {
        groups.push_back(rest[i]);
    }
    return solve(table, groups);
}
Term tryOrders(Term table, vector<Term> lists, const vector<Term>& rest,
               size_t row, size_t pos) {
    if (row == lists.size()) {
        return compareLists(table, lists, rest);
    }
    if (pos == lists[row].items.size()) {
        return tryOrders(table, lists, rest, row + 1, 1);
    }
    for (size_t i = pos; i < lists[row].items.size(); i++) {
        vector<Term> next = lists;
        Term selected = next[row].items[i];
        for (size_t j = i; j > pos; j--) {
            next[row].items[j] = next[row].items[j - 1];
        }
        next[row].items[pos] = selected;
        Term result = tryOrders(table, next, rest, row, pos + 1);
        if (!named(result, "no")) return result;
    }
    return atom("no");
}

Term listUnifier(Term table, const vector<Term>& lists,
                 const vector<Term>& rest, bool ac, string expected) {
    if (lists.empty()) return solve(table, rest);
    for (size_t i = 0; i < lists.size(); i++) {
        if (lists[i].isAtom || type(lists[i]) != expected ||
            lists[i].items.size() != lists[0].items.size()) {
            return atom("no");
        }
    }
    if (ac) return tryOrders(table, lists, rest, 1, 1);
    return compareLists(table, lists, rest);
}

Term solve(Term table, vector<Term> groups) {
    if (groups.empty()) return table;

    vector<Term> terms = groups[0].items;
    vector<Term> rest;
    for (size_t i = 1; i < groups.size(); i++) {
        rest.push_back(groups[i]);
    }
    if (terms.empty()) return solve(table, rest);

    vector<string> seen;
    vector<Term> uniqueTerms;
    for (const Term& t : terms) {
        string lastName;
        Term resolved = resolve(t, table, &lastName);
        if (!lastName.empty()) {
            if (contains(seen, lastName)) continue;
            seen.push_back(lastName);
        }
        uniqueTerms.push_back(resolved);
    }
    terms = uniqueTerms;

    Term base = terms.back();
    for (size_t i = 0; i < terms.size(); i++) {
        if (!variable(terms[i])) {
            base = terms[i];
            break;
        }
    }

    vector<Term> values;
    for (size_t i = 0; i < terms.size(); i++) {
        const Term& t = terms[i];
        if (!variable(t)) values.push_back(t);
        else {
            Term freeVar = resolve(t, table);
            if (variable(freeVar) && !bindVariable(table, freeVar, base))
                return atom("no");
        }
    }
    if (values.empty()) return solve(table, rest);

    string kind = type(values[0]);
    if (kind.empty()) return atom("no");
    for (size_t i = 1; i < values.size(); i++) {
        if (type(values[i]) != kind || values[i].isAtom != values[0].isAtom) {
            return atom("no");
        }
    }
    if (values.size() == 1) return solve(table, rest);

    if (values[0].isAtom) {
        for (size_t i = 1; i < values.size(); i++) {
            if (!equal(values[i], values[0])) return atom("no");
        }
        return solve(table, rest);
    }

    int i = findUnifier(kind);
    if (i == -1) return atom("no");
    string name = unifiers[i].function;
    if (name == "list-unifier") return listUnifier(table, values, rest, false, kind);
    if (name == "ac-list-unifier") return listUnifier(table, values, rest, true, kind);

    Term result = call(name, {table, list(values)});
    if (!validTable(result) || !preserves(table, result)) return atom("no");
    return solve(result, rest);
}

Term dataArg(const Term& t, const vector<Binding>& env) {
    if (t.isAtom) return eval(t, env);
    if (!t.items.empty() && t.items[0].isAtom && !t.items[0].quoted &&
        callable(t.items[0].value)) {
        return eval(t, env);
    }
    return t;
}

Term call(const string& name, const vector<Term>& args) {
    if (name == "cons") {
        checkArgs(args, 2);
        if (args[1].isAtom && !nil(args[1])) throw runtime_error("cons requires a list");
        vector<Term> v;
        v.push_back(args[0]);
        for (size_t i = 0; i < args[1].items.size(); ++i) v.push_back(args[1].items[i]);
        return list(v);
    }
    if (name == "car" || name == "cdr") {
        checkArgs(args, 1);
        if (nil(args[0])) return list();
        if (args[0].isAtom) throw runtime_error("car/cdr requires a list");
        if (name == "car") return args[0].items[0];
        vector<Term> v;
        for (size_t i = 1; i < args[0].items.size(); ++i) v.push_back(args[0].items[i]);
        return list(v);
    }
    if (name == "null") {
        checkArgs(args, 1);
        if (nil(args[0])) return atom("t");
        return atom("nil");
    }
    if (name == "eq") {
        checkArgs(args, 2);
        if (equal(args[0], args[1])) return atom("t");
        return atom("nil");
    }
    if (name == "list-unifier" || name == "ac-list-unifier") {
        checkArgs(args, 2);
        if (!validTable(args[0]) || args[1].isAtom) return atom("no");
        bool ac = name == "ac-list-unifier";
        return listUnifier(args[0], args[1].items, {}, ac,
                           ac ? "associative-commutative-list" : "list");
    }
    int index = findFunction(name);
    if (index == -1) throw runtime_error("Unknown function: " + name);
    Function f = functions[index];
    checkArgs(args, f.params.size());
    vector<Binding> local;
    for (size_t i = 0; i < args.size(); i++) {
        Binding b;
        b.name = f.params[i];
        b.value = args[i];
        local.push_back(b);
    }
    return eval(f.body, local);
}

Term eval(const Term& t, const vector<Binding>& env) {
    if (t.isAtom) {
        if (!t.quoted) {
            for (size_t i = 0; i < env.size(); i++) {
                if (env[i].name == t.value) return env[i].value;
            }
        }
        return t;
    }
    if (t.items.empty()) return t;
    if (!t.items[0].isAtom || t.items[0].quoted) throw runtime_error("Invalid function name");
    string name = t.items[0].value;
    vector<Term> args;
    for (size_t i = 1; i < t.items.size(); ++i) args.push_back(t.items[i]);
    if (name == "quote") { checkArgs(args, 1); return args[0]; }
    if (name == "if") {
        checkArgs(args, 3);
        Term condition = eval(args[0], env);
        if (truth(condition)) return eval(args[1], env);
        return eval(args[2], env);
    }
    if (name == "defun") {
        checkArgs(args, 3);
        if (!args[0].isAtom || args[0].quoted || isBuiltin(args[0].value) || args[1].isAtom)
            throw runtime_error("Invalid defun");
        Function f;
        f.name = args[0].value;
        for (const Term& p : args[1].items) {
            if (!p.isAtom || p.quoted || contains(f.params, p.value))
                throw runtime_error("Invalid parameter");
            f.params.push_back(p.value);
        }
        f.body = args[2];
        int i = findFunction(f.name);
        if (i == -1) functions.push_back(f);
        else functions[i] = f;
        return args[0];
    }
    if (name == "unifier") {
        checkArgs(args, 2);
        Term kind = eval(args[0], env), fun = eval(args[1], env);
        if (!kind.isAtom || !fun.isAtom || kind.value.empty() || kind.value == "atom" ||
            (findFunction(fun.value) == -1 && fun.value != "list-unifier" && fun.value != "ac-list-unifier"))
            throw runtime_error("Invalid unifier");
        int f = findFunction(fun.value);
        if (f != -1 && functions[f].params.size() != 2)
            throw runtime_error("A unifier must have two parameters");
        int i = findUnifier(kind.value);
        if (i == -1) {
            Unifier u;
            u.type = kind.value;
            u.function = fun.value;
            unifiers.push_back(u);
        } else {
            unifiers[i].function = fun.value;
        }
        return atom("t");
    }
    if (name == "unify") {
        if (args.empty()) throw runtime_error("unify requires a table");
        Term table = dataArg(args[0], env);
        if (!validTable(table)) return atom("no");
        vector<Term> groups;
        for (size_t i = 1; i < args.size(); ++i) {
            Term g = dataArg(args[i], env);
            if (g.isAtom) return atom("no");
            groups.push_back(g);
        }
        return solve(table, groups);
    }
    if (name == "list-unifier" || name == "ac-list-unifier") {
        checkArgs(args, 2);
        return call(name, {dataArg(args[0], env), dataArg(args[1], env)});
    }
    for (Term& a : args) a = eval(a, env);
    return call(name, args);
}

int main() {
    string input;
    char c;
    while (cin.get(c)) {
        input += c;
    }
    size_t pos = 0;
    skip(input, pos);
    while (pos < input.size()) {
        Term expression;
        try {
            expression = readTerm(input, pos);
        } catch (const exception& e) {
            cerr << "Parse error: " << e.what() << '\n';
            return 1;
        }
        try {
            Term result = eval(expression);
            printTerm(result);
            cout << '\n';
        } catch (const exception& e) {
            cout << "error: " << e.what() << '\n';
        }
        skip(input, pos);
    }
    return 0;
}
