#include <bits/stdc++.h>
using namespace std;

struct Var {
    bool is_int; // true for int, false for string
    int i;
    string s;
};

static inline bool is_int_literal(const string &t) {
    if (t.empty()) return false;
    size_t i = 0;
    if (t[0] == '-' || t[0] == '+') {
        if (t.size() == 1) return false;
        i = 1;
    }
    for (; i < t.size(); ++i) if (!isdigit((unsigned char)t[i])) return false;
    return true;
}

struct Interpreter {
    vector<unordered_map<string, Var>> scopes;

    Interpreter() { scopes.emplace_back(); }

    // find variable from innermost to outermost; return pointer and scope index
    pair<Var*, int> lookup(const string &name) {
        for (int si = (int)scopes.size()-1; si >= 0; --si) {
            auto it = scopes[si].find(name);
            if (it != scopes[si].end()) return { &it->second, si };
        }
        return { nullptr, -1 };
    }

    bool do_indent() {
        scopes.emplace_back();
        return true;
    }
    bool do_dedent() {
        if (scopes.size() <= 1) return false; // cannot pop global
        scopes.pop_back();
        return true;
    }

    bool do_declare(const string &type, const string &name, const string &value_raw) {
        // cannot redeclare in current scope
        if (scopes.back().count(name)) return false;
        Var v;
        if (type == "int") {
            if (!is_int_literal(value_raw)) return false;
            long long val = stoll(value_raw);
            // guaranteed within int range per statement
            v.is_int = true; v.i = (int)val; v.s.clear();
        } else if (type == "string") {
            if (value_raw.size() < 2 || value_raw.front() != '"' || value_raw.back() != '"') return false;
            v.is_int = false; v.i = 0; v.s = value_raw.substr(1, value_raw.size()-2);
        } else {
            return false;
        }
        scopes.back().emplace(name, std::move(v));
        return true;
    }

    bool do_add(const string &res, const string &a, const string &b) {
        auto [pr, sri] = lookup(res);
        auto [pa, sai] = lookup(a);
        auto [pb, sbi] = lookup(b);
        if (!pr || !pa || !pb) return false;
        if (pr->is_int != pa->is_int || pr->is_int != pb->is_int) return false;
        if (pr->is_int) {
            long long sum = (long long)pa->i + (long long)pb->i;
            // assume no overflow per statement
            pr->i = (int)sum;
        } else {
            pr->s = pa->s + pb->s;
        }
        return true;
    }

    bool do_selfadd(const string &name, const string &value_raw) {
        auto [pv, si] = lookup(name);
        if (!pv) return false;
        if (pv->is_int) {
            if (!is_int_literal(value_raw)) return false;
            long long addv = stoll(value_raw);
            long long res = (long long)pv->i + addv; // assume safe
            pv->i = (int)res;
        } else {
            if (value_raw.size() < 2 || value_raw.front() != '"' || value_raw.back() != '"') return false;
            pv->s += value_raw.substr(1, value_raw.size()-2);
        }
        return true;
    }

    bool do_print(const string &name) {
        auto [pv, si] = lookup(name);
        if (!pv) return false;
        cout << name << ":";
        if (pv->is_int) cout << pv->i;
        else cout << pv->s;
        cout << '\n';
        return true;
    }
};

// parse a line into tokens while keeping quoted string as a single token (including quotes)
static vector<string> tokenize(const string &line) {
    vector<string> tok;
    const char *p = line.c_str();
    size_t n = line.size();
    size_t i = 0;
    while (i < n) {
        while (i < n && isspace((unsigned char)p[i])) ++i;
        if (i >= n) break;
        if (p[i] == '"') {
            size_t j = i+1;
            while (j < n && p[j] != '"') ++j;
            // if no closing quote, take till end (invalid, will be handled later)
            if (j >= n) {
                tok.emplace_back(line.substr(i));
                i = n;
            } else {
                tok.emplace_back(line.substr(i, j - i + 1));
                i = j + 1;
            }
        } else {
            size_t j = i;
            while (j < n && !isspace((unsigned char)p[j])) ++j;
            tok.emplace_back(line.substr(i, j - i));
            i = j;
        }
    }
    return tok;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    string dummy;
    getline(cin, dummy); // consume rest of line

    Interpreter itp;
    string line;
    for (int idx = 0; idx < n; ++idx) {
        if (!std::getline(cin, line)) break;
        auto tok = tokenize(line);
        if (tok.empty()) { cout << "Invalid operation\n"; continue; }
        const string &cmd = tok[0];
        bool ok = false;
        if (cmd == "Indent") {
            ok = (tok.size() == 1) && itp.do_indent();
        } else if (cmd == "Dedent") {
            ok = (tok.size() == 1) && itp.do_dedent();
        } else if (cmd == "Declare") {
            if (tok.size() >= 4) {
                // type, name, value (value may include spaces but tokenization keeps it)
                // If there are more than 4 tokens, it's invalid (unexpected)
                if (tok.size() == 4) ok = itp.do_declare(tok[1], tok[2], tok[3]);
            }
        } else if (cmd == "Add") {
            if (tok.size() == 4) ok = itp.do_add(tok[1], tok[2], tok[3]);
        } else if (cmd == "SelfAdd") {
            if (tok.size() == 3) ok = itp.do_selfadd(tok[1], tok[2]);
        } else if (cmd == "Print") {
            if (tok.size() == 2) ok = itp.do_print(tok[1]);
        } else {
            ok = false;
        }
        if (!ok) cout << "Invalid operation\n";
    }
    return 0;
}
