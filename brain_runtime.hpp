// ============================================================
// Brain Language v1.14b - Runtime Nativo (C++17)
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
// ============================================================

#ifndef BRAIN_RUNTIME_HPP
#define BRAIN_RUNTIME_HPP

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <climits>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace fs = std::filesystem;

namespace brain {

constexpr const char* BRAIN_VERSION = "v1.14b (C++17)";
constexpr const char* BRAIN_AUTHOR  = "Celso Bartolomeu";
constexpr const char* BRAIN_ID      = "BRAIN-CB-95F3EFD4F2E14FAA";

constexpr int64_t LIMITE_CICLOS_PADRAO = 1000000;
constexpr int     LIMITE_PROFUNDIDADE  = 200;
constexpr int     LIMITE_IMPORTACAO    = 10;
constexpr int     LIMITE_ERROS         = 100;
constexpr int64_t LIMITE_EXPOENTE      = 10000;
constexpr size_t  LIMITE_REPETICAO     = 1000000;
constexpr size_t  LIMITE_FICHEIRO      = 1024 * 1024;

struct ErroPrograma : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ErroAvaliacao : public std::runtime_error {
    bool mostrada;
    explicit ErroAvaliacao(const std::string& msg, bool ja_mostrada = false)
        : std::runtime_error(msg), mostrada(ja_mostrada) {}
};

// Expressão mal escrita ou não permitida (no Python: SyntaxError/ValueError).
// Não é um ErroAvaliacao: quem chama decide (ex.: guardar o texto tal como está).
struct ErroSintaxe : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ErroCapturado : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ProgramaParado : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Interromper {};
struct Continuar {};

// ---------------------------------------------------------------------------
// Inteiro de precisão arbitrária (o int do Python não tem limite).
// O motor usa int64_t sempre que o número cabe; só passa para BrainBigInt
// quando o resultado sai dos 64 bits.
// ---------------------------------------------------------------------------
constexpr size_t LIMITE_BITS_INTEIRO = size_t{1} << 20;   // ~315 mil algarismos
constexpr size_t LIMITE_DIGITOS_TEXTO = 4300;             // sys.get_int_max_str_digits() do Python

struct BrainBigInt {
    bool neg = false;
    std::vector<uint32_t> mag;   // base 2^32, menos significativo primeiro; zero = vazio

    using V = std::vector<uint32_t>;

    bool zero() const { return mag.empty(); }
    void trim() { while (!mag.empty() && mag.back() == 0) mag.pop_back(); if (mag.empty()) neg = false; }

    static BrainBigInt de_i64(int64_t v) {
        BrainBigInt r;
        uint64_t u;
        if (v < 0) { r.neg = true; u = static_cast<uint64_t>(-(v + 1)) + 1; } else u = static_cast<uint64_t>(v);
        while (u) { r.mag.push_back(static_cast<uint32_t>(u)); u >>= 32; }
        return r;
    }
    static BrainBigInt de_u64(uint64_t u) {
        BrainBigInt r;
        while (u) { r.mag.push_back(static_cast<uint32_t>(u)); u >>= 32; }
        return r;
    }

    bool cabe_i64(int64_t& out) const {
        if (mag.size() > 2) return false;
        uint64_t u = 0;
        if (mag.size() > 0) u = mag[0];
        if (mag.size() > 1) u |= static_cast<uint64_t>(mag[1]) << 32;
        if (!neg) { if (u > static_cast<uint64_t>(INT64_MAX)) return false; out = static_cast<int64_t>(u); return true; }
        if (u > static_cast<uint64_t>(INT64_MAX) + 1) return false;
        out = (u == static_cast<uint64_t>(INT64_MAX) + 1) ? INT64_MIN : -static_cast<int64_t>(u);
        return true;
    }

    size_t bits() const {
        if (mag.empty()) return 0;
        return (mag.size() - 1) * 32 + (32 - static_cast<size_t>(__builtin_clz(mag.back())));
    }

    static void verificar_tamanho(size_t nbits) {
        if (nbits > LIMITE_BITS_INTEIRO) throw ErroAvaliacao("número demasiado grande");
    }

    // ---- magnitudes ----
    static int cmp_mag(const V& a, const V& b) {
        if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
        for (size_t i = a.size(); i-- > 0;) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return 0;
    }
    static V add_mag(const V& a, const V& b) {
        const V& x = a.size() >= b.size() ? a : b;
        const V& y = a.size() >= b.size() ? b : a;
        V r(x.size() + 1);
        uint64_t c = 0;
        for (size_t i = 0; i < x.size(); ++i) {
            c += static_cast<uint64_t>(x[i]) + (i < y.size() ? y[i] : 0);
            r[i] = static_cast<uint32_t>(c); c >>= 32;
        }
        r[x.size()] = static_cast<uint32_t>(c);
        return r;
    }
    static V sub_mag(const V& a, const V& b) {   // a >= b
        V r(a.size());
        int64_t br = 0;
        for (size_t i = 0; i < a.size(); ++i) {
            int64_t t = static_cast<int64_t>(a[i]) - (i < b.size() ? b[i] : 0) - br;
            br = t < 0 ? 1 : 0;
            if (t < 0) t += (int64_t{1} << 32);
            r[i] = static_cast<uint32_t>(t);
        }
        return r;
    }
    static V mul_mag(const V& a, const V& b) {
        if (a.empty() || b.empty()) return V();
        V r(a.size() + b.size(), 0);
        for (size_t i = 0; i < a.size(); ++i) {
            uint64_t c = 0, ai = a[i];
            if (ai == 0) continue;
            for (size_t j = 0; j < b.size(); ++j) {
                c += ai * b[j] + r[i + j];
                r[i + j] = static_cast<uint32_t>(c); c >>= 32;
            }
            size_t k = i + b.size();
            while (c) { c += r[k]; r[k] = static_cast<uint32_t>(c); c >>= 32; ++k; }
        }
        return r;
    }
    static void trim_v(V& v) { while (!v.empty() && v.back() == 0) v.pop_back(); }

    // divisão de magnitudes (algoritmo D de Knuth)
    static void divmod_mag(const V& u0, const V& v0, V& q, V& r) {
        V u = u0, v = v0; trim_v(u); trim_v(v);
        if (cmp_mag(u, v) < 0) { q.clear(); r = u; return; }
        size_t n = v.size(), m = u.size();
        if (n == 1) {
            uint64_t rem = 0, d = v[0];
            q.assign(m, 0);
            for (size_t i = m; i-- > 0;) {
                uint64_t cur = (rem << 32) | u[i];
                q[i] = static_cast<uint32_t>(cur / d); rem = cur % d;
            }
            trim_v(q);
            r.clear(); if (rem) r.push_back(static_cast<uint32_t>(rem));
            return;
        }
        int s = __builtin_clz(v[n - 1]);
        V vn(n), un(m + 1);
        for (size_t i = n - 1; i > 0; --i) vn[i] = (v[i] << s) | (s ? static_cast<uint32_t>(static_cast<uint64_t>(v[i - 1]) >> (32 - s)) : 0);
        vn[0] = v[0] << s;
        un[m] = s ? static_cast<uint32_t>(static_cast<uint64_t>(u[m - 1]) >> (32 - s)) : 0;
        for (size_t i = m - 1; i > 0; --i) un[i] = (u[i] << s) | (s ? static_cast<uint32_t>(static_cast<uint64_t>(u[i - 1]) >> (32 - s)) : 0);
        un[0] = u[0] << s;
        q.assign(m - n + 1, 0);
        const uint64_t B = uint64_t{1} << 32;
        for (size_t jj = m - n + 1; jj-- > 0;) {
            size_t j = jj;
            uint64_t num = (static_cast<uint64_t>(un[j + n]) << 32) | un[j + n - 1];
            uint64_t qhat = num / vn[n - 1], rhat = num % vn[n - 1];
            while (qhat >= B || qhat * vn[n - 2] > ((rhat << 32) | un[j + n - 2])) {
                --qhat; rhat += vn[n - 1];
                if (rhat >= B) break;
            }
            int64_t k = 0, t;
            for (size_t i = 0; i < n; ++i) {
                uint64_t p = qhat * vn[i];
                t = static_cast<int64_t>(un[i + j]) - k - static_cast<int64_t>(p & 0xFFFFFFFFu);
                un[i + j] = static_cast<uint32_t>(t);
                k = static_cast<int64_t>(p >> 32) - (t >> 32);
            }
            t = static_cast<int64_t>(un[j + n]) - k;
            un[j + n] = static_cast<uint32_t>(t);
            q[j] = static_cast<uint32_t>(qhat);
            if (t < 0) {
                q[j] -= 1;
                uint64_t c = 0;
                for (size_t i = 0; i < n; ++i) {
                    c += static_cast<uint64_t>(un[i + j]) + vn[i];
                    un[i + j] = static_cast<uint32_t>(c); c >>= 32;
                }
                un[j + n] += static_cast<uint32_t>(c);
            }
        }
        r.assign(n, 0);
        for (size_t i = 0; i < n; ++i) {
            r[i] = (un[i] >> s) | (s ? static_cast<uint32_t>(static_cast<uint64_t>(un[i + 1]) << (32 - s)) : 0);
        }
        trim_v(q); trim_v(r);
    }

    // ---- operações com sinal ----
    static BrainBigInt mk(bool neg, V m) { BrainBigInt r; r.neg = neg; r.mag = std::move(m); r.trim(); return r; }

    BrainBigInt negado() const { BrainBigInt r = *this; if (!r.zero()) r.neg = !r.neg; return r; }
    BrainBigInt absoluto() const { BrainBigInt r = *this; r.neg = false; return r; }

    static BrainBigInt somar(const BrainBigInt& a, const BrainBigInt& b) {
        if (a.neg == b.neg) return mk(a.neg, add_mag(a.mag, b.mag));
        int c = cmp_mag(a.mag, b.mag);
        if (c == 0) return BrainBigInt();
        if (c > 0) return mk(a.neg, sub_mag(a.mag, b.mag));
        return mk(b.neg, sub_mag(b.mag, a.mag));
    }
    static BrainBigInt subtrair(const BrainBigInt& a, const BrainBigInt& b) { return somar(a, b.negado()); }
    static BrainBigInt multiplicar(const BrainBigInt& a, const BrainBigInt& b) {
        if (a.zero() || b.zero()) return BrainBigInt();
        verificar_tamanho(a.bits() + b.bits());
        return mk(a.neg != b.neg, mul_mag(a.mag, b.mag));
    }
    static int comparar(const BrainBigInt& a, const BrainBigInt& b) {
        if (a.neg != b.neg) return a.neg ? -1 : 1;
        int c = cmp_mag(a.mag, b.mag);
        return a.neg ? -c : c;
    }
    // // e % do Python (arredonda para baixo; o resto tem o sinal do divisor)
    static void divmod_floor(const BrainBigInt& a, const BrainBigInt& b, BrainBigInt& q, BrainBigInt& r) {
        if (b.zero()) throw ErroAvaliacao("Divisão por zero");
        V qm, rm;
        divmod_mag(a.mag, b.mag, qm, rm);
        q = mk(a.neg != b.neg, qm);
        r = mk(a.neg, rm);
        if (!r.zero() && (a.neg != b.neg)) {
            q = subtrair(q, de_i64(1));
            r = somar(r, b);
        }
    }
    static BrainBigInt potencia(BrainBigInt base, uint64_t e) {
        if (e == 0) return de_i64(1);
        if (base.zero()) return BrainBigInt();
        if (base.mag.size() == 1 && base.mag[0] == 1) return (base.neg && (e & 1)) ? de_i64(-1) : de_i64(1);
        verificar_tamanho(static_cast<size_t>(static_cast<double>(base.bits() - 1) * static_cast<double>(e)));
        BrainBigInt r = de_i64(1);
        while (true) {
            if (e & 1) r = multiplicar(r, base);
            e >>= 1;
            if (!e) break;
            base = multiplicar(base, base);
        }
        return r;
    }
    static V shl_mag(const V& a, size_t n) {
        if (a.empty()) return V();
        size_t w = n / 32, b = n % 32;
        V r(a.size() + w + 1, 0);
        for (size_t i = 0; i < a.size(); ++i) {
            uint64_t x = static_cast<uint64_t>(a[i]) << b;
            r[i + w] |= static_cast<uint32_t>(x);
            r[i + w + 1] |= static_cast<uint32_t>(x >> 32);
        }
        return r;
    }
    static V shr_mag(const V& a, size_t n) {
        size_t w = n / 32, b = n % 32;
        if (w >= a.size()) return V();
        V r(a.size() - w, 0);
        for (size_t i = 0; i < r.size(); ++i) {
            uint64_t x = a[i + w];
            if (i + w + 1 < a.size()) x |= static_cast<uint64_t>(a[i + w + 1]) << 32;
            r[i] = static_cast<uint32_t>(x >> b);
        }
        return r;
    }
    static BrainBigInt shl(const BrainBigInt& a, uint64_t n) {
        if (a.zero()) return BrainBigInt();
        if (n > LIMITE_BITS_INTEIRO) throw ErroAvaliacao("número demasiado grande");
        verificar_tamanho(a.bits() + static_cast<size_t>(n));
        return mk(a.neg, shl_mag(a.mag, static_cast<size_t>(n)));
    }
    static BrainBigInt shr(const BrainBigInt& a, uint64_t n) {   // arredonda para baixo, como no Python
        if (n >= a.bits()) return a.neg ? de_i64(-1) : BrainBigInt();
        if (!a.neg) return mk(false, shr_mag(a.mag, static_cast<size_t>(n)));
        // -((|a| - 1) >> n) - 1
        BrainBigInt t = mk(false, shr_mag(subtrair(a.absoluto(), de_i64(1)).mag, static_cast<size_t>(n)));
        return somar(t, de_i64(1)).negado();
    }
    // &, |, ^ em complemento para dois (como no Python)
    static V complemento(const BrainBigInt& a, size_t n) {
        V r(n, 0);
        for (size_t i = 0; i < a.mag.size() && i < n; ++i) r[i] = a.mag[i];
        if (a.neg) {
            for (auto& x : r) x = ~x;
            for (size_t i = 0; i < n; ++i) { if (++r[i] != 0) break; }
        }
        return r;
    }
    static BrainBigInt bits_op(char op, const BrainBigInt& a, const BrainBigInt& b) {
        size_t n = std::max(a.mag.size(), b.mag.size()) + 1;
        V x = complemento(a, n), y = complemento(b, n), r(n);
        for (size_t i = 0; i < n; ++i) r[i] = op == '&' ? (x[i] & y[i]) : op == '|' ? (x[i] | y[i]) : (x[i] ^ y[i]);
        bool negativo = (r[n - 1] & 0x80000000u) != 0;
        if (negativo) {
            for (auto& v : r) v = ~v;
            for (size_t i = 0; i < n; ++i) { if (++r[i] != 0) break; }
        }
        return mk(negativo, r);
    }

    // ---- conversões ----
    static bool de_texto_base(const std::string& dig, int base, BrainBigInt& out) {
        BrainBigInt r;
        for (char c : dig) {
            int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : std::tolower(c) - 'a' + 10;
            if (d < 0 || d >= base) return false;
            uint64_t carry = static_cast<uint64_t>(d);
            for (auto& limb : r.mag) {
                uint64_t t = static_cast<uint64_t>(limb) * static_cast<uint64_t>(base) + carry;
                limb = static_cast<uint32_t>(t); carry = t >> 32;
            }
            if (carry) r.mag.push_back(static_cast<uint32_t>(carry));
            if (r.mag.size() * 32 > LIMITE_BITS_INTEIRO + 64) throw ErroAvaliacao("número demasiado grande");
        }
        r.trim();
        out = r;
        return true;
    }
    // algarismos decimais (sem sinal); 9 de cada vez
    static BrainBigInt de_decimal(const std::string& dig) {
        BrainBigInt r;
        size_t i = 0, primeiro = dig.size() % 9;
        if (primeiro == 0) primeiro = 9;
        while (i < dig.size()) {
            size_t n = (i == 0) ? primeiro : 9;
            uint32_t bloco = static_cast<uint32_t>(std::stoul(dig.substr(i, n)));
            uint64_t mult = 1;
            for (size_t k = 0; k < n; ++k) mult *= 10;
            uint64_t carry = bloco;
            for (auto& limb : r.mag) {
                uint64_t t = static_cast<uint64_t>(limb) * mult + carry;
                limb = static_cast<uint32_t>(t); carry = t >> 32;
            }
            if (carry) r.mag.push_back(static_cast<uint32_t>(carry));
            i += n;
        }
        r.trim();
        return r;
    }
    std::string decimal_sem_limite() const {
        if (zero()) return "0";
        V cur = mag;
        std::vector<uint32_t> blocos;
        while (!cur.empty()) {
            uint64_t rem = 0;
            for (size_t i = cur.size(); i-- > 0;) {
                uint64_t x = (rem << 32) | cur[i];
                cur[i] = static_cast<uint32_t>(x / 1000000000u); rem = x % 1000000000u;
            }
            trim_v(cur);
            blocos.push_back(static_cast<uint32_t>(rem));
        }
        std::string s = neg ? "-" : "";
        s += std::to_string(blocos.back());
        char buf[16];
        for (size_t i = blocos.size() - 1; i-- > 0;) { std::snprintf(buf, sizeof(buf), "%09u", blocos[i]); s += buf; }
        return s;
    }
    // str(n) do Python 3.11+: recusa números com mais de 4300 algarismos
    std::string decimal() const {
        const char* msg = "Exceeds the limit (4300 digits) for integer string conversion; use sys.set_int_max_str_digits() to increase the limit";
        if (bits() > 14300) throw ErroAvaliacao(msg);
        std::string s = decimal_sem_limite();
        if (s.size() - (neg ? 1 : 0) > LIMITE_DIGITOS_TEXTO) throw ErroAvaliacao(msg);
        return s;
    }
    // float(n) arredondado corretamente; inf se não couber
    double para_double() const {
        size_t L = bits();
        if (L == 0) return 0.0;
        double d;
        if (L <= 64) {
            uint64_t u = mag[0];
            if (mag.size() > 1) u |= static_cast<uint64_t>(mag[1]) << 32;
            d = static_cast<double>(u);
        } else {
            size_t sh = L - 64;
            V top = shr_mag(mag, sh);
            uint64_t u = top[0] | (top.size() > 1 ? static_cast<uint64_t>(top[1]) << 32 : 0);
            bool sticky = false;
            size_t w = sh / 32, b = sh % 32;
            for (size_t i = 0; i < w && !sticky; ++i) if (mag[i]) sticky = true;
            if (!sticky && b && (mag[w] & ((1u << b) - 1))) sticky = true;
            if (sticky) u |= 1;
            if (sh > 2000) d = HUGE_VAL; else d = std::ldexp(static_cast<double>(u), static_cast<int>(sh));
        }
        return neg ? -d : d;
    }
    // int(d) do Python para um decimal finito (corta a parte decimal)
    static BrainBigInt de_double(double d) {
        d = std::trunc(d);
        if (std::fabs(d) < 9.2e18) return de_i64(static_cast<int64_t>(d));
        int e;
        double m = std::frexp(std::fabs(d), &e);
        uint64_t mant = static_cast<uint64_t>(std::ldexp(m, 53));
        BrainBigInt r = shl(de_u64(mant), static_cast<uint64_t>(e - 53));
        if (d < 0) r.neg = true;
        return r;
    }
    // compara exatamente com um decimal (-1, 0, 1); d não pode ser nan
    int comparar_double(double d) const {
        if (std::isinf(d)) return d > 0 ? -1 : 1;
        double fl = std::floor(d);
        int c = comparar(*this, de_double(fl));
        if (c != 0) return c;
        return d > fl ? -1 : 0;
    }
};
using BigPtr = std::shared_ptr<const BrainBigInt>;

struct BrainValor;
using BrainLista = std::vector<BrainValor>;
using ListaPtr   = std::shared_ptr<BrainLista>;

struct BrainDict;
using DictPtr = std::shared_ptr<BrainDict>;

// Tuplo do Python: (1, 2). Não se altera depois de criado.
struct BrainTupla { BrainLista itens; };
using TuplaPtr = std::shared_ptr<const BrainTupla>;

struct BrainValor {
    using Storage = std::variant<
        std::nullptr_t,
        bool,
        int64_t,
        double,
        std::string,
        ListaPtr,
        DictPtr,
        TuplaPtr,
        BigPtr
    >;

    Storage dado;

    BrainValor() : dado(nullptr) {}
    BrainValor(std::nullptr_t) : dado(nullptr) {}
    BrainValor(bool b) : dado(b) {}
    BrainValor(int v) : dado(static_cast<int64_t>(v)) {}
    BrainValor(int64_t v) : dado(v) {}
    BrainValor(double v) : dado(v) {}
    BrainValor(const char* s) : dado(std::string(s)) {}
    BrainValor(std::string s) : dado(std::move(s)) {}
    BrainValor(ListaPtr l) : dado(std::move(l)) {}
    BrainValor(DictPtr d) : dado(std::move(d)) {}
    BrainValor(TuplaPtr t) : dado(std::move(t)) {}
    BrainValor(BigPtr b) : dado(std::move(b)) {}

    bool is_null()  const { return std::holds_alternative<std::nullptr_t>(dado); }
    bool is_bool()  const { return std::holds_alternative<bool>(dado); }
    bool is_int()   const { return std::holds_alternative<int64_t>(dado); }
    bool is_float() const { return std::holds_alternative<double>(dado); }
    bool is_big()   const { return std::holds_alternative<BigPtr>(dado); }
    // inteiro de qualquer tamanho (int64_t ou BrainBigInt)
    bool is_inteiro() const { return is_int() || is_big(); }
    bool is_num()   const { return is_int() || is_float() || is_big(); }
    const BrainBigInt& big() const { return *std::get<BigPtr>(dado); }
    bool is_str()   const { return std::holds_alternative<std::string>(dado); }
    bool is_lista() const { return std::holds_alternative<ListaPtr>(dado); }
    bool is_dict()  const { return std::holds_alternative<DictPtr>(dado); }
    bool is_tupla() const { return std::holds_alternative<TuplaPtr>(dado); }
    // lista ou tuplo (para ler, percorrer, procurar)
    bool is_sequencia() const { return is_lista() || is_tupla(); }
    const BrainLista& itens_seq() const {
        if (is_lista()) return *std::get<ListaPtr>(dado);
        return std::get<TuplaPtr>(dado)->itens;
    }
    // número, contando True/False como 1/0 (como no Python)
    bool is_num_ou_bool() const { return is_num() || is_bool(); }

    double as_double() const {
        if (is_int()) return static_cast<double>(std::get<int64_t>(dado));
        if (is_float()) return std::get<double>(dado);
        if (is_bool()) return std::get<bool>(dado) ? 1.0 : 0.0;
        if (is_big()) {
            double d = big().para_double();
            if (std::isinf(d)) throw ErroAvaliacao("número demasiado grande");   // OverflowError do Python
            return d;
        }
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }

    int64_t as_int() const {
        if (is_int()) return std::get<int64_t>(dado);
        if (is_float()) return static_cast<int64_t>(std::get<double>(dado));
        if (is_bool()) return std::get<bool>(dado) ? 1 : 0;
        if (is_big()) throw ErroAvaliacao("número demasiado grande");
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }

    // posição numa lista/texto: só inteiros (ou True/False), como no Python
    int64_t as_indice() const {
        if (is_int()) return std::get<int64_t>(dado);
        if (is_bool()) return std::get<bool>(dado) ? 1 : 0;
        if (is_big()) throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }

    bool truthy() const {
        if (is_null())  return false;
        if (is_bool())  return std::get<bool>(dado);
        if (is_int())   return std::get<int64_t>(dado) != 0;
        if (is_float()) return std::get<double>(dado) != 0.0;
        if (is_str())   return !std::get<std::string>(dado).empty();
        if (is_lista()) return !std::get<ListaPtr>(dado)->empty();
        if (is_dict())  return dict_nao_vazio();
        if (is_tupla()) return !std::get<TuplaPtr>(dado)->itens.empty();
        if (is_big())   return true;
        return false;
    }
    bool dict_nao_vazio() const;

    std::string to_string(bool repr_str = false) const;

    bool equals(const BrainValor& o) const {
        if (is_null() && o.is_null()) return true;
        if (is_bool() && o.is_bool()) return std::get<bool>(dado) == std::get<bool>(o.dado);
        if (is_int() && o.is_int()) return std::get<int64_t>(dado) == std::get<int64_t>(o.dado);
        if (is_num_ou_bool() && o.is_num_ou_bool()) return comparar_numeros(*this, o, true) == 0;
        if (is_str() && o.is_str())   return std::get<std::string>(dado) == std::get<std::string>(o.dado);
        if ((is_lista() && o.is_lista()) || (is_tupla() && o.is_tupla())) {
            const auto& a = itens_seq();
            const auto& b = o.itens_seq();
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i) {
                if (!a[i].equals(b[i])) return false;
            }
            return true;
        }
        if (is_dict() && o.is_dict()) return dict_igual(o);
        return false;
    }
    bool dict_igual(const BrainValor& o) const;
    // compara dois números exatamente como o Python (-1, 0, 1; 2 = nan)
    static int comparar_numeros(const BrainValor& a, const BrainValor& b, bool igualdade);

    // a < b como no Python (listas e tuplos comparam elemento a elemento)
    bool less_than(const BrainValor& o) const {
        if (is_int() && o.is_int()) return std::get<int64_t>(dado) < std::get<int64_t>(o.dado);
        if (is_num_ou_bool() && o.is_num_ou_bool()) return comparar_numeros(*this, o, false) == -1;
        if (is_str() && o.is_str()) return std::get<std::string>(dado) < std::get<std::string>(o.dado);
        if ((is_lista() && o.is_lista()) || (is_tupla() && o.is_tupla())) {
            const auto& a = itens_seq();
            const auto& b = o.itens_seq();
            size_t n = std::min(a.size(), b.size());
            for (size_t i = 0; i < n; ++i) {
                if (!a[i].equals(b[i])) return a[i].less_than(b[i]);
            }
            return a.size() < b.size();
        }
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }
};

// BrainBigInt -> valor (volta a int64_t quando cabe)
inline BrainValor valor_inteiro(BrainBigInt b) {
    int64_t x;
    if (b.cabe_i64(x)) return BrainValor(x);
    return BrainValor(BigPtr(std::make_shared<const BrainBigInt>(std::move(b))));
}
inline BrainBigInt big_de(const BrainValor& v) {
    if (v.is_big()) return v.big();
    if (v.is_int()) return BrainBigInt::de_i64(std::get<int64_t>(v.dado));
    if (v.is_bool()) return BrainBigInt::de_i64(std::get<bool>(v.dado) ? 1 : 0);
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline int BrainValor::comparar_numeros(const BrainValor& a, const BrainValor& b, bool) {
    bool fa = a.is_float(), fb = b.is_float();
    if (!fa && !fb) {
        if (!a.is_big() && !b.is_big()) {
            int64_t x = a.as_int(), y = b.as_int();
            return x < y ? -1 : (x > y ? 1 : 0);
        }
        return BrainBigInt::comparar(big_de(a), big_de(b));
    }
    if (fa && fb) {
        double x = std::get<double>(a.dado), y = std::get<double>(b.dado);
        if (std::isnan(x) || std::isnan(y)) return 2;
        return x < y ? -1 : (x > y ? 1 : 0);
    }
    const BrainValor& iv = fa ? b : a;
    double d = std::get<double>((fa ? a : b).dado);
    if (std::isnan(d)) return 2;
    int c;
    if (!iv.is_big()) {
        int64_t x = iv.as_int();
        if (x >= -(int64_t{1} << 53) && x <= (int64_t{1} << 53)) {
            double xd = static_cast<double>(x);
            c = xd < d ? -1 : (xd > d ? 1 : 0);
        } else {
            c = BrainBigInt::de_i64(x).comparar_double(d);
        }
    } else {
        c = iv.big().comparar_double(d);
    }
    return fa ? -c : c;
}

// Chave interna de um dicionário: 1, 1.0 e True são a mesma chave (como no Python)
inline std::string chave_hash(const BrainValor& k) {
    if (k.is_null()) return "N";
    if (k.is_bool()) return std::get<bool>(k.dado) ? "n1" : "n0";
    if (k.is_int()) return "n" + std::to_string(std::get<int64_t>(k.dado));
    if (k.is_big()) return "n" + k.big().decimal_sem_limite();
    if (k.is_float()) {
        double v = std::get<double>(k.dado);
        if (std::isfinite(v) && std::floor(v) == v && std::abs(v) < 9e18) return "n" + std::to_string(static_cast<int64_t>(v));
        if (std::isfinite(v) && std::floor(v) == v) return "n" + BrainBigInt::de_double(v).decimal_sem_limite();
        char b[40]; std::snprintf(b, sizeof(b), "f%.17g", v); return b;
    }
    if (k.is_str()) return "s" + std::get<std::string>(k.dado);
    if (k.is_tupla()) {
        std::string out = "t(";
        for (const auto& x : std::get<TuplaPtr>(k.dado)->itens) { std::string h = chave_hash(x); out += std::to_string(h.size()) + ":" + h; }
        return out + ")";
    }
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

// Dicionário ordenado por inserção (igual ao dict do Python 3.7+); as chaves podem ser
// textos, números, True/False, None ou tuplos.
struct BrainDict {
    std::vector<std::pair<BrainValor, BrainValor>> itens;
    std::unordered_map<std::string, size_t> indice;

    size_t size() const { return itens.size(); }
    bool empty() const { return itens.empty(); }
    bool contains(const BrainValor& k) const { return indice.find(chave_hash(k)) != indice.end(); }

    void set(const BrainValor& k, const BrainValor& v) {
        std::string h = chave_hash(k);
        auto it = indice.find(h);
        if (it != indice.end()) {
            itens[it->second].second = v;   // como no Python, a chave original mantém-se
        } else {
            indice[h] = itens.size();
            itens.emplace_back(k, v);
        }
    }

    const BrainValor* get_ptr(const BrainValor& k) const {
        auto it = indice.find(chave_hash(k));
        if (it == indice.end()) return nullptr;
        return &itens[it->second].second;
    }

    BrainValor* get_mut(const BrainValor& k) {
        auto it = indice.find(chave_hash(k));
        if (it == indice.end()) return nullptr;
        return &itens[it->second].second;
    }

    bool erase(const BrainValor& k) {
        auto it = indice.find(chave_hash(k));
        if (it == indice.end()) return false;
        size_t pos = it->second;
        itens.erase(itens.begin() + static_cast<ptrdiff_t>(pos));
        indice.erase(it);
        for (size_t i = pos; i < itens.size(); ++i) {
            indice[chave_hash(itens[i].first)] = i;
        }
        return true;
    }

    void clear() {
        itens.clear();
        indice.clear();
    }
};

// Igual ao repr() do Python para float: o número mais curto que volta ao mesmo valor
inline std::string float_repr(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v < 0 ? "-inf" : "inf";
    if (v == 0.0) return std::signbit(v) ? "-0.0" : "0.0";
    char buf[64];
    int prec = 1;
    for (; prec <= 17; ++prec) {
        std::snprintf(buf, sizeof(buf), "%.*e", prec - 1, v);
        if (std::strtod(buf, nullptr) == v) break;
    }
    std::string t(buf);
    bool neg = false;
    if (t[0] == '-') { neg = true; t = t.substr(1); }
    size_t epos = t.find('e');
    int expo = std::atoi(t.c_str() + epos + 1);
    std::string dig;
    for (size_t i = 0; i < epos; ++i) if (t[i] != '.') dig.push_back(t[i]);
    while (dig.size() > 1 && dig.back() == '0') dig.pop_back();
    int decpt = expo + 1;
    std::string out;
    if (decpt > -4 && decpt <= 16) {
        if (decpt <= 0) out = "0." + std::string(static_cast<size_t>(-decpt), '0') + dig;
        else if (static_cast<size_t>(decpt) >= dig.size()) out = dig + std::string(static_cast<size_t>(decpt) - dig.size(), '0') + ".0";
        else out = dig.substr(0, static_cast<size_t>(decpt)) + "." + dig.substr(static_cast<size_t>(decpt));
    } else {
        out = dig.substr(0, 1);
        if (dig.size() > 1) out += "." + dig.substr(1);
        int e = decpt - 1;
        char eb[16];
        std::snprintf(eb, sizeof(eb), "e%c%02d", e < 0 ? '-' : '+', e < 0 ? -e : e);
        out += eb;
    }
    return neg ? "-" + out : out;
}

// Igual ao repr() do Python para textos: 'abc', "it's", com \n \t \\ escapados
inline std::string str_repr(const std::string& s) {
    char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
    std::string out(1, q);
    for (unsigned char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else if (c == '\r') out += "\\r";
        else if (c == static_cast<unsigned char>(q)) { out.push_back('\\'); out.push_back(static_cast<char>(c)); }
        else if (c < 0x20 || c == 0x7f) { char b[8]; std::snprintf(b, sizeof(b), "\\x%02x", c); out += b; }
        else out.push_back(static_cast<char>(c));
    }
    out.push_back(q);
    return out;
}

// Igual ao Python: dois dicionários são iguais se têm as mesmas chaves e valores (a ordem não conta)
inline bool BrainValor::dict_igual(const BrainValor& o) const {
    const auto& a = *std::get<DictPtr>(dado);
    const auto& b = *std::get<DictPtr>(o.dado);
    if (a.size() != b.size()) return false;
    for (const auto& kv : a.itens) {
        const BrainValor* pv = b.get_ptr(kv.first);  // chave BrainValor
        if (pv == nullptr || !kv.second.equals(*pv)) return false;
    }
    return true;
}

inline bool BrainValor::dict_nao_vazio() const { return !std::get<DictPtr>(dado)->empty(); }

inline std::string BrainValor::to_string(bool repr_str) const {
        if (is_null()) return "None";
        if (is_bool()) return std::get<bool>(dado) ? "True" : "False";
        if (is_int())  return std::to_string(std::get<int64_t>(dado));
        if (is_big())  return big().decimal();
        if (is_float()) return float_repr(std::get<double>(dado));
        if (is_str()) {
            const auto& s = std::get<std::string>(dado);
            if (!repr_str) return s;
            return str_repr(s);
        }
        if (is_lista()) {
            const auto& l = *std::get<ListaPtr>(dado);
            std::string out = "[";
            for (size_t i = 0; i < l.size(); ++i) {
                if (i > 0) out += ", ";
                out += l[i].to_string(true);
            }
            return out + "]";
        }
        if (is_tupla()) {
            const auto& l = std::get<TuplaPtr>(dado)->itens;
            std::string out = "(";
            for (size_t i = 0; i < l.size(); ++i) {
                if (i > 0) out += ", ";
                out += l[i].to_string(true);
            }
            if (l.size() == 1) out += ",";
            return out + ")";
        }
        if (is_dict()) {
            const auto& d = *std::get<DictPtr>(dado);
            std::string out = "{";
            for (size_t i = 0; i < d.itens.size(); ++i) {
                if (i > 0) out += ", ";
                out += d.itens[i].first.to_string(true) + ": " + d.itens[i].second.to_string(true);
            }
            return out + "}";
        }
        return "";
    }


// Mapa de variáveis ordenado por inserção (como o dict do Python):
// show.vars mostra as variáveis pela ordem em que foram criadas.
template <typename V>
class MapaOrdenado {
public:
    using Par = std::pair<std::string, V>;
    using iterator = typename std::vector<Par>::iterator;
    using const_iterator = typename std::vector<Par>::const_iterator;

    iterator begin() { return itens_.begin(); }
    iterator end() { return itens_.end(); }
    const_iterator begin() const { return itens_.begin(); }
    const_iterator end() const { return itens_.end(); }
    bool empty() const { return itens_.empty(); }
    size_t size() const { return itens_.size(); }

    iterator find(const std::string& k) {
        auto it = indice_.find(k);
        return it == indice_.end() ? itens_.end() : itens_.begin() + static_cast<ptrdiff_t>(it->second);
    }
    const_iterator find(const std::string& k) const {
        auto it = indice_.find(k);
        return it == indice_.end() ? itens_.end() : itens_.begin() + static_cast<ptrdiff_t>(it->second);
    }
    size_t count(const std::string& k) const { return indice_.count(k); }

    V& operator[](const std::string& k) {
        auto it = indice_.find(k);
        if (it != indice_.end()) return itens_[it->second].second;
        indice_[k] = itens_.size();
        itens_.emplace_back(k, V{});
        return itens_.back().second;
    }

    size_t erase(const std::string& k) {
        auto it = indice_.find(k);
        if (it == indice_.end()) return 0;
        size_t pos = it->second;
        itens_.erase(itens_.begin() + static_cast<ptrdiff_t>(pos));
        indice_.erase(it);
        for (size_t i = pos; i < itens_.size(); ++i) indice_[itens_[i].first] = i;
        return 1;
    }

private:
    std::vector<Par> itens_;
    std::unordered_map<std::string, size_t> indice_;
};

struct RetornoFuncao {
    BrainValor valor;
};

// ---------- Texto UTF-8 (para contar e mudar letras com acento como o Python) ----------
inline std::u32string utf8_para_u32(const std::string& s) {
    std::u32string out;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp;
        size_t n;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c >> 5) == 0x6) { cp = c & 0x1F; n = 2; }
        else if ((c >> 4) == 0xE) { cp = c & 0x0F; n = 3; }
        else if ((c >> 3) == 0x1E) { cp = c & 0x07; n = 4; }
        else { out.push_back(c); ++i; continue; } // byte inválido: guarda tal como está
        if (i + n > s.size()) { out.push_back(c); ++i; continue; }
        bool ok = true;
        for (size_t k = 1; k < n; ++k) {
            unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc >> 6) != 0x2) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok) { out.push_back(c); ++i; continue; }
        out.push_back(cp);
        i += n;
    }
    return out;
}

inline std::string u32_para_utf8(const std::u32string& u) {
    std::string out;
    for (char32_t cp : u) {
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

inline size_t utf8_tamanho(const std::string& s) { return utf8_para_u32(s).size(); }

inline char32_t letra_maiuscula(char32_t c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;            // à..þ
    if (c == 0xFF) return 0x178;                                        // ÿ
    if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) return (c % 2 == 1) ? c - 1 : c;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return (c % 2 == 0) ? c - 1 : c;
    return c;
}

inline char32_t letra_minuscula(char32_t c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;            // À..Þ
    if (c == 0x178) return 0xFF;
    if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) return (c % 2 == 0) ? c + 1 : c;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return (c % 2 == 1) ? c + 1 : c;
    return c;
}

inline std::string utf8_maiusculas(const std::string& s) {
    std::u32string u = utf8_para_u32(s), out;
    for (char32_t c : u) {
        if (c == 0xDF) { out += U"SS"; continue; }   // ß -> SS, como no Python
        out.push_back(letra_maiuscula(c));
    }
    return u32_para_utf8(out);
}

inline std::string utf8_minusculas(const std::string& s) {
    std::u32string u = utf8_para_u32(s);
    for (auto& c : u) c = letra_minuscula(c);
    return u32_para_utf8(u);
}

// posição em letras (não em bytes) de um trecho; -1 se não existir
inline int64_t utf8_procurar(const std::string& s, const std::string& trecho) {
    size_t p = s.find(trecho);
    if (p == std::string::npos) return -1;
    return static_cast<int64_t>(utf8_tamanho(s.substr(0, p)));
}

inline std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

inline BrainValor normaliza_resultado(const BrainValor& r) {
    if (r.is_float()) {
        double v = std::get<double>(r.dado);
        if (std::isfinite(v) && std::floor(v) == v) {
            if (std::abs(v) < 9e18) return BrainValor(static_cast<int64_t>(v));
            return valor_inteiro(BrainBigInt::de_double(v));
        }
    }
    return r;
}

// int("...") do Python: espaços à volta, sinal, dígitos com _ entre eles
inline bool py_int_texto_valor(const std::string& raw, BrainValor& out) {
    std::string s = trim(raw);
    size_t i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) { neg = s[i] == '-'; ++i; }
    if (i >= s.size()) return false;
    std::string dig;
    bool ultimo_digito = false;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (std::isdigit(static_cast<unsigned char>(c))) { dig.push_back(c); ultimo_digito = true; }
        else if (c == '_' && ultimo_digito && i + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[i + 1]))) ultimo_digito = false;
        else return false;
    }
    if (dig.empty()) return false;
    if (dig.size() <= 18) {
        int64_t v = static_cast<int64_t>(std::strtoll(dig.c_str(), nullptr, 10));
        out = BrainValor(neg ? -v : v);
        return true;
    }
    size_t z = dig.find_first_not_of('0');
    if (z == std::string::npos) { out = BrainValor(int64_t{0}); return true; }
    if (dig.size() - z > LIMITE_DIGITOS_TEXTO) return false;   // ValueError no Python 3.11+
    BrainBigInt b = BrainBigInt::de_decimal(dig.substr(z));
    if (neg) b = b.negado();
    out = valor_inteiro(std::move(b));
    return true;
}

// versão que só aceita inteiros de 64 bits
inline bool py_int_texto(const std::string& raw, int64_t& out) {
    BrainValor v;
    if (!py_int_texto_valor(raw, v)) return false;
    if (v.is_big()) throw ErroAvaliacao("número demasiado grande");
    out = std::get<int64_t>(v.dado);
    return true;
}

// float("...") do Python: aceita 1.5, 1e3, .5, inf, nan (sem hexadecimal)
inline bool py_float_texto(const std::string& raw, double& out) {
    std::string s = trim(raw);
    if (s.empty()) return false;
    std::string t;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '_') {
            if (i == 0 || i + 1 >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i - 1])) || !std::isdigit(static_cast<unsigned char>(s[i + 1]))) return false;
            continue;
        }
        t.push_back(c);
    }
    std::string low = t;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    size_t k = (!low.empty() && (low[0] == '+' || low[0] == '-')) ? 1 : 0;
    std::string corpo = low.substr(k);
    if (corpo == "inf" || corpo == "infinity" || corpo == "nan") {
        double v = corpo == "nan" ? std::nan("") : HUGE_VAL;
        out = (k && low[0] == '-') ? -v : v;
        return true;
    }
    for (char c : corpo) {
        if (!(std::isdigit(static_cast<unsigned char>(c)) || c == '.' || c == 'e' || c == '+' || c == '-')) return false;
    }
    char* fim = nullptr;
    double v = std::strtod(t.c_str(), &fim);
    if (fim == t.c_str() || *fim != '\0') return false;
    out = v;
    return true;
}

// para_numero / converter.numero do Python: inteiro se der, senão decimal (sem arredondar 3.0 para 3)
inline BrainValor parse_numero_texto(const std::string& raw) {
    BrainValor iv;
    if (py_int_texto_valor(raw, iv)) return iv;
    double dv;
    if (py_float_texto(raw, dv)) return BrainValor(dv);
    throw ErroAvaliacao("não consegui converter " + str_repr(raw) + " em número");
}

// para_numero do Python: None (aqui false) para True/False, listas, textos que não são números
inline bool para_numero(const BrainValor& v, BrainValor& out) {
    if (v.is_bool()) return false;
    if (v.is_num()) { out = v; return true; }
    std::string t = v.to_string();
    try {
        BrainValor iv;
        if (py_int_texto_valor(t, iv)) { out = iv; return true; }
        double dv;
        if (py_float_texto(t, dv)) { out = BrainValor(dv); return true; }
    } catch (const ErroAvaliacao&) {
        double dv;
        if (py_float_texto(t, dv)) { out = BrainValor(dv); return true; }
    }
    return false;
}

inline BrainValor num_de_bool(const BrainValor& v) {
    if (v.is_bool()) return BrainValor(static_cast<int64_t>(std::get<bool>(v.dado) ? 1 : 0));
    return v;
}

[[noreturn]] inline void erro_inteiro_grande() {
    throw ErroAvaliacao("número demasiado grande");
}

inline BrainValor verificar_float(double r) {
    if (std::isinf(r)) throw ErroAvaliacao("número demasiado grande");
    return BrainValor(r);
}

inline BrainValor op_somar(const BrainValor& a0, const BrainValor& b0) {
    if (a0.is_str() && b0.is_num()) {
        return BrainValor(std::get<std::string>(a0.dado) + normaliza_resultado(b0).to_string());
    }
    if (b0.is_str() && a0.is_num()) {
        return BrainValor(normaliza_resultado(a0).to_string() + std::get<std::string>(b0.dado));
    }
    if (a0.is_str() && b0.is_str()) {
        return BrainValor(std::get<std::string>(a0.dado) + std::get<std::string>(b0.dado));
    }
    if (a0.is_lista() && b0.is_lista()) {
        auto res = std::make_shared<BrainLista>(*std::get<ListaPtr>(a0.dado));
        const auto& rb = *std::get<ListaPtr>(b0.dado);
        res->insert(res->end(), rb.begin(), rb.end());
        return BrainValor(res);
    }
    if (a0.is_tupla() && b0.is_tupla()) {
        auto res = std::make_shared<BrainTupla>();
        res->itens = a0.itens_seq();
        const auto& rb = b0.itens_seq();
        res->itens.insert(res->itens.end(), rb.begin(), rb.end());
        return BrainValor(TuplaPtr(res));
    }
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (a.is_int() && b.is_int()) {
        int64_t r;
        if (!__builtin_add_overflow(std::get<int64_t>(a.dado), std::get<int64_t>(b.dado), &r)) return BrainValor(r);
    }
    if (a.is_inteiro() && b.is_inteiro()) return valor_inteiro(BrainBigInt::somar(big_de(a), big_de(b)));
    if (a.is_num() && b.is_num()) return BrainValor(a.as_double() + b.as_double());
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline BrainValor op_sub(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (a.is_int() && b.is_int()) {
        int64_t r;
        if (!__builtin_sub_overflow(std::get<int64_t>(a.dado), std::get<int64_t>(b.dado), &r)) return BrainValor(r);
    }
    if (a.is_inteiro() && b.is_inteiro()) return valor_inteiro(BrainBigInt::subtrair(big_de(a), big_de(b)));
    if (a.is_num() && b.is_num()) return BrainValor(a.as_double() - b.as_double());
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline BrainValor op_mult(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = a0.is_bool() && (b0.is_str() || b0.is_sequencia()) ? num_de_bool(a0) : a0;
    BrainValor b = b0.is_bool() && (a0.is_str() || a0.is_sequencia()) ? num_de_bool(b0) : b0;
    if (a.is_str() && b.is_int()) {
        int64_t n = std::get<int64_t>(b.dado);
        const auto& s = std::get<std::string>(a.dado);
        if (n > 0 && s.size() * static_cast<size_t>(n) > LIMITE_REPETICAO) {
            throw ErroAvaliacao("resultado demasiado grande");
        }
        std::string out;
        for (int64_t i = 0; i < n; ++i) out += s;
        return BrainValor(out);
    }
    if ((a.is_str() || a.is_sequencia()) && b.is_big()) {
        if (b.big().neg) throw ErroAvaliacao("número demasiado grande");   // OverflowError do Python
        throw ErroAvaliacao("resultado demasiado grande");
    }
    if (a.is_big() && (b.is_str() || b.is_sequencia())) return op_mult(b, a);
    if (a.is_int() && b.is_str()) return op_mult(b, a);
    if (a.is_sequencia() && b.is_int()) {
        int64_t n = std::get<int64_t>(b.dado);
        const auto& l = a.itens_seq();
        if (n > 0 && l.size() * static_cast<size_t>(n) > LIMITE_REPETICAO) {
            throw ErroAvaliacao("resultado demasiado grande");
        }
        BrainLista res;
        for (int64_t i = 0; i < n; ++i) res.insert(res.end(), l.begin(), l.end());
        if (a.is_tupla()) { auto t = std::make_shared<BrainTupla>(); t->itens = std::move(res); return BrainValor(TuplaPtr(t)); }
        return BrainValor(std::make_shared<BrainLista>(std::move(res)));
    }
    if (a.is_int() && b.is_sequencia()) return op_mult(b, a);
    a = num_de_bool(a); b = num_de_bool(b);
    if (a.is_int() && b.is_int()) {
        int64_t r;
        if (!__builtin_mul_overflow(std::get<int64_t>(a.dado), std::get<int64_t>(b.dado), &r)) return BrainValor(r);
    }
    if (a.is_inteiro() && b.is_inteiro()) return valor_inteiro(BrainBigInt::multiplicar(big_de(a), big_de(b)));
    if (a.is_num() && b.is_num()) return BrainValor(a.as_double() * b.as_double());
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

// a / b do Python para inteiros grandes: arredondado corretamente
inline double divisao_inteiros(const BrainBigInt& a, const BrainBigInt& b) {
    if (b.zero()) throw ErroAvaliacao("Divisão por zero");
    if (a.zero()) return (b.neg) ? -0.0 : 0.0;
    long long k = 66 + static_cast<long long>(b.bits()) - static_cast<long long>(a.bits());
    BrainBigInt x = a.absoluto(), y = b.absoluto();
    if (k > 0) x = BrainBigInt::shl(x, static_cast<uint64_t>(k));
    else if (k < 0) y = BrainBigInt::shl(y, static_cast<uint64_t>(-k));
    BrainBigInt q, r;
    BrainBigInt::divmod_floor(x, y, q, r);
    if (!r.zero()) q.mag[0] |= 1;   // bit "pegajoso" para arredondar bem
    double d = q.para_double();
    if (std::isinf(d)) return d;
    d = std::ldexp(d, static_cast<int>(-k));
    return (a.neg != b.neg) ? -d : d;
}

inline BrainValor op_div(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    if (b.is_int() ? std::get<int64_t>(b.dado) == 0 : (b.is_big() ? false : b.as_double() == 0.0)) throw ErroAvaliacao("Divisão por zero");
    if (a.is_inteiro() && b.is_inteiro()) {
        const int64_t L53 = int64_t{1} << 53;
        bool pequenos = a.is_int() && b.is_int() &&
            std::llabs(std::get<int64_t>(a.dado)) <= L53 && std::llabs(std::get<int64_t>(b.dado)) <= L53;
        if (!pequenos) return verificar_float(divisao_inteiros(big_de(a), big_de(b)));
    }
    return verificar_float(a.as_double() / b.as_double());
}

// divisão e resto do Python para decimais (float_divmod do CPython)
inline void py_divmod_float(double vx, double wx, double& floordiv, double& mod) {
    mod = std::fmod(vx, wx);
    double div = (vx - mod) / wx;
    if (mod != 0.0) {
        if ((wx < 0) != (mod < 0)) { mod += wx; div -= 1.0; }
    } else {
        mod = std::copysign(0.0, wx);
    }
    if (div != 0.0) {
        floordiv = std::floor(div);
        if (div - floordiv > 0.5) floordiv += 1.0;
    } else {
        floordiv = std::copysign(0.0, vx / wx);
    }
}

inline BrainValor op_div_int(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    if (a.is_int() && b.is_int()) {
        int64_t x = std::get<int64_t>(a.dado), y = std::get<int64_t>(b.dado);
        if (y == 0) throw ErroAvaliacao("Divisão por zero");
        if (!(x == INT64_MIN && y == -1)) {
            int64_t q = x / y;
            if ((x % y != 0) && ((x < 0) != (y < 0))) --q;
            return BrainValor(q);
        }
    }
    if (a.is_inteiro() && b.is_inteiro()) {
        BrainBigInt q, r;
        BrainBigInt::divmod_floor(big_de(a), big_de(b), q, r);
        return valor_inteiro(std::move(q));
    }
    double db = b.as_double();
    if (db == 0.0) throw ErroAvaliacao("Divisão por zero");
    double q, m;
    py_divmod_float(a.as_double(), db, q, m);
    return BrainValor(q);
}

inline BrainValor op_mod(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    if (a.is_int() && b.is_int()) {
        int64_t ib = std::get<int64_t>(b.dado);
        if (ib == 0) throw ErroAvaliacao("Divisão por zero");
        if (ib == -1) return BrainValor(int64_t{0});
        int64_t r = std::get<int64_t>(a.dado) % ib;
        if (r != 0 && ((r < 0) != (ib < 0))) r += ib;
        return BrainValor(r);
    }
    if (a.is_inteiro() && b.is_inteiro()) {
        BrainBigInt q, r;
        BrainBigInt::divmod_floor(big_de(a), big_de(b), q, r);
        return valor_inteiro(std::move(r));
    }
    double db = b.as_double();
    if (db == 0.0) throw ErroAvaliacao("Divisão por zero");
    double q, m;
    py_divmod_float(a.as_double(), db, q, m);
    return BrainValor(m);
}

inline BrainValor op_pot(const BrainValor& a0, const BrainValor& b0) {
    BrainValor a = num_de_bool(a0), b = num_de_bool(b0);
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    // |b| > 10000 e |a| > 1 (um BrainBigInt é sempre maior que estes limites)
    auto abs_maior = [](const BrainValor& v, double lim) { return v.is_big() ? true : std::abs(v.as_double()) > lim; };
    if (abs_maior(b, LIMITE_EXPOENTE) && abs_maior(a, 1.0)) {
        throw ErroAvaliacao("potência demasiado grande");
    }
    if (a.is_inteiro() && b.is_inteiro() && !(b.is_big() ? b.big().neg : std::get<int64_t>(b.dado) < 0)) {
        if (b.is_big()) {   // só chega aqui com a = 0, 1 ou -1
            int64_t x = std::get<int64_t>(a.dado);
            if (x == -1) return BrainValor(int64_t{(b.big().mag[0] & 1) ? -1 : 1});
            return BrainValor(x);
        }
        if (a.is_int()) {
            // caminho rápido de 64 bits
            int64_t base = std::get<int64_t>(a.dado), e = std::get<int64_t>(b.dado), r = 1;
            bool ok = true;
            while (e > 0) {
                if (e & 1) { if (__builtin_mul_overflow(r, base, &r)) { ok = false; break; } }
                e >>= 1;
                if (e > 0 && __builtin_mul_overflow(base, base, &base)) { ok = false; break; }
            }
            if (ok) return BrainValor(r);
        }
        return valor_inteiro(BrainBigInt::potencia(big_de(a), static_cast<uint64_t>(std::get<int64_t>(b.dado))));
    }
    double da = a.as_double();
    double db = b.as_double();
    if (da == 0.0 && db < 0.0) throw ErroAvaliacao("Divisão por zero");
    if (da < 0.0 && std::floor(db) != db) throw ErroAvaliacao("o resultado seria um número complexo (não suportado)");
    return verificar_float(std::pow(da, db));
}

inline BrainValor converter_tipo_declarado(const std::string& tipo, const BrainValor& v) {
    if (tipo == "int") {
        if (v.is_bool()) throw ErroAvaliacao("Valor inválido para int");
        if (v.is_inteiro()) return v;
        if (v.is_float()) {
            double d = std::get<double>(v.dado);
            if (std::isfinite(d) && std::floor(d) == d) return valor_inteiro(BrainBigInt::de_double(d));
        }
        if (v.is_str()) {
            std::string s = trim(std::get<std::string>(v.dado));
            try {
                size_t idx = 0;
                long long iv = std::stoll(s, &idx);
                if (idx == s.size()) return BrainValor(static_cast<int64_t>(iv));
            } catch (const std::out_of_range&) {
                size_t k = (!s.empty() && (s[0] == '+' || s[0] == '-')) ? 1 : 0;
                if (s.size() > k && s.find_first_not_of("0123456789", k) == std::string::npos) {
                    BrainBigInt b = BrainBigInt::de_decimal(s.substr(k));
                    return valor_inteiro(s[0] == '-' ? b.negado() : b);
                }
            } catch (...) {}
        }
        throw ErroAvaliacao("Valor inválido para int (precisa de um número inteiro)");
    }
    if (tipo == "float") {
        if (v.is_num()) return BrainValor(v.as_double());
        if (v.is_str()) {
            double dv;
            if (py_float_texto(std::get<std::string>(v.dado), dv)) return BrainValor(dv);
        }
        throw ErroAvaliacao("Valor inválido para float");
    }
    if (tipo == "char") {
        if (v.is_str() && utf8_tamanho(std::get<std::string>(v.dado)) == 1) return v;
        throw ErroAvaliacao("char aceita apenas 1 caractere");
    }
    if (tipo == "bool") {
        if (v.is_bool()) return v;
        if (v.is_int()) {
            int64_t iv = std::get<int64_t>(v.dado);
            if (iv == 0 || iv == 1) return BrainValor(iv == 1);
        }
        if (v.is_str()) {
            const auto& s = std::get<std::string>(v.dado);
            if (s == "true" || s == "True") return BrainValor(true);
            if (s == "false" || s == "False") return BrainValor(false);
        }
        throw ErroAvaliacao("Valor inválido para bool (precisa de True/False, 0/1 ou uma comparação)");
    }
    throw ErroAvaliacao("Tipo de dado desconhecido");
}

// Gerador Mersenne Twister igual ao módulo random do Python: com a mesma
// aleatorio.semente, os números saem iguais aos do motor Python.
class PyRandom {
public:
    PyRandom() {
        std::random_device rd;
        std::vector<uint32_t> k;
        for (int i = 0; i < 8; ++i) k.push_back(rd());
        init_by_array(k);
    }
    void seed(int64_t a) {
        uint64_t x = a < 0 ? static_cast<uint64_t>(-(a + 1)) + 1 : static_cast<uint64_t>(a);
        std::vector<uint32_t> k;
        if (x == 0) k.push_back(0);
        while (x > 0) { k.push_back(static_cast<uint32_t>(x & 0xffffffffu)); x >>= 32; }
        init_by_array(k);
    }
    uint32_t genrand() {
        static const uint32_t mag01[2] = {0x0u, 0x9908b0dfu};
        if (mti >= N) {
            int kk;
            uint32_t y;
            for (kk = 0; kk < N - M; kk++) {
                y = (mt[kk] & 0x80000000u) | (mt[kk + 1] & 0x7fffffffu);
                mt[kk] = mt[kk + M] ^ (y >> 1) ^ mag01[y & 0x1u];
            }
            for (; kk < N - 1; kk++) {
                y = (mt[kk] & 0x80000000u) | (mt[kk + 1] & 0x7fffffffu);
                mt[kk] = mt[kk + (M - N)] ^ (y >> 1) ^ mag01[y & 0x1u];
            }
            y = (mt[N - 1] & 0x80000000u) | (mt[0] & 0x7fffffffu);
            mt[N - 1] = mt[M - 1] ^ (y >> 1) ^ mag01[y & 0x1u];
            mti = 0;
        }
        uint32_t y = mt[mti++];
        y ^= (y >> 11);
        y ^= (y << 7) & 0x9d2c5680u;
        y ^= (y << 15) & 0xefc60000u;
        y ^= (y >> 18);
        return y;
    }
    double random() {
        uint32_t a = genrand() >> 5, b = genrand() >> 6;
        return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
    }
    uint64_t getrandbits(int k) {
        if (k <= 32) return genrand() >> (32 - k);
        uint64_t lo = genrand();
        uint64_t hi = genrand() >> (64 - k);
        return lo | (hi << 32);
    }
    uint64_t randbelow(uint64_t n) {
        if (n == 0) return 0;
        int k = 64 - __builtin_clzll(n);
        uint64_t r = getrandbits(k);
        while (r >= n) r = getrandbits(k);
        return r;
    }
private:
    static constexpr int N = 624, M = 397;
    uint32_t mt[N];
    int mti = N + 1;
    void init_genrand(uint32_t s) {
        mt[0] = s;
        for (mti = 1; mti < N; mti++) mt[mti] = 1812433253u * (mt[mti - 1] ^ (mt[mti - 1] >> 30)) + static_cast<uint32_t>(mti);
    }
    void init_by_array(const std::vector<uint32_t>& key) {
        init_genrand(19650218u);
        size_t i = 1, j = 0, len = key.size();
        size_t k = (N > len ? N : len);
        for (; k; k--) {
            mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1664525u)) + key[j] + static_cast<uint32_t>(j);
            i++; j++;
            if (i >= static_cast<size_t>(N)) { mt[0] = mt[N - 1]; i = 1; }
            if (j >= len) j = 0;
        }
        for (k = N - 1; k; k--) {
            mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1566083941u)) - static_cast<uint32_t>(i);
            i++;
            if (i >= static_cast<size_t>(N)) { mt[0] = mt[N - 1]; i = 1; }
        }
        mt[0] = 0x80000000u;
        mti = N;
    }
};

struct RuntimeContext {
    std::string pasta_brain = "Brain";
    std::string pasta_dados = "Brain/dados";
    PyRandom rng;
    std::chrono::steady_clock::time_point tempo_inicio;
    bool tempo_ativo = false;
    bool cmaths_carregada = false;

    fs::path caminho_dados_seguro(const std::string& nome_bruto) const {
        std::string nome = trim(nome_bruto);
        if (nome.empty() || nome[0] == '.' || nome.find("..") != std::string::npos) {
            throw ErroAvaliacao("nome de ficheiro inválido (só letras, números, espaço, - _ e .; sem pastas)");
        }
        if (nome.size() > 80) {
            throw ErroAvaliacao("nome de ficheiro demasiado longo");
        }
        for (unsigned char c : nome) {
            if (!std::isalnum(c) && c != '_' && c != '-' && c != '.' && c != ' ') {
                throw ErroAvaliacao("nome de ficheiro inválido (só letras, números, espaço, - _ e .; sem pastas)");
            }
        }
        if (nome.find('.') == std::string::npos) nome += ".txt";
        size_t dot = nome.find_last_of('.');
        std::string ext = nome.substr(dot + 1);
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext != "txt" && ext != "csv" && ext != "dat") {
            throw ErroAvaliacao("só são permitidos ficheiros .txt, .csv e .dat");
        }
        return fs::path(pasta_dados) / nome;
    }

    BrainValor executar_cmaths_valor(const std::string& cmd, const std::vector<BrainValor>& args) {
        constexpr double PI = 3.14159265358979323846;
        constexpr double E  = 2.71828182845904523536;
        if (cmd == "pi") return BrainValor(PI);
        if (cmd == "e")  return BrainValor(E);

        auto exigir = [&](size_t n, const std::string& uso) {
            if (args.size() != n) throw ErroAvaliacao("Use: " + uso);
        };

        if (cmd == "raiz" || cmd == "sqrt") {
            exigir(1, "raiz 25");
            double v = args[0].as_double();
            if (v < 0.0) throw ErroAvaliacao("math domain error");
            return BrainValor(std::sqrt(v));
        }
        if (cmd == "potencia" || cmd == "pow" || cmd == "pot") {
            exigir(2, "potencia 2 3");
            return BrainValor(std::pow(args[0].as_double(), args[1].as_double()));
        }
        if (cmd == "sin" || cmd == "sen") {
            exigir(1, "sin 90");
            return BrainValor(std::sin(args[0].as_double() * PI / 180.0));
        }
        if (cmd == "cos") {
            exigir(1, "cos 0");
            return BrainValor(std::cos(args[0].as_double() * PI / 180.0));
        }
        if (cmd == "tan") {
            exigir(1, "tan 45");
            return BrainValor(std::tan(args[0].as_double() * PI / 180.0));
        }
        if (cmd == "angulo") {
            exigir(1, "angulo 90");
            return BrainValor(args[0].as_double() * PI / 180.0);
        }
        if (cmd == "angulo_graus") {
            exigir(1, "angulo_graus 1.57");
            return BrainValor(args[0].as_double() * 180.0 / PI);
        }
        if (cmd == "log") {
            exigir(1, "log 10");
            double v = args[0].as_double();
            if (v <= 0.0) throw ErroAvaliacao("math domain error");
            return BrainValor(std::log(v));
        }
        if (cmd == "log10") {
            exigir(1, "log10 100");
            double v = args[0].as_double();
            if (v <= 0.0) throw ErroAvaliacao("math domain error");
            return BrainValor(std::log10(v));
        }
        if (cmd == "exp") {
            exigir(1, "exp 1");
            return BrainValor(std::exp(args[0].as_double()));
        }
        if (cmd == "abs" || cmd == "modulo") {
            exigir(1, "abs -5");
            // Igual ao math.fabs do Python: devolve sempre decimal (abs -5 -> 5.0)
            return BrainValor(std::fabs(args[0].as_double()));
        }
        if (cmd == "fatorial" || cmd == "fact") {
            exigir(1, "fatorial 5");
            double v = args[0].as_double();
            if (std::floor(v) != v) throw ErroAvaliacao("fatorial precisa de um número inteiro");
            if (v < 0.0) throw ErroAvaliacao("factorial() not defined for negative values");
            if (v > 20.0) {
                // o Python calcula o número exato, mas só o consegue escrever até 4300 algarismos
                double algarismos = std::lgamma(v + 1.0) / std::log(10.0) + 1.0;
                if (algarismos > static_cast<double>(LIMITE_DIGITOS_TEXTO) + 1.0)
                    throw ErroAvaliacao("Exceeds the limit (4300 digits) for integer string conversion; use sys.set_int_max_str_digits() to increase the limit");
                int64_t n = static_cast<int64_t>(v);
                BrainBigInt res = BrainBigInt::de_i64(1);
                for (int64_t i = 2; i <= n; ++i) {
                    BrainBigInt::V& m = res.mag;   // multiplicar por um número pequeno
                    uint64_t c = 0;
                    for (auto& limb : m) { c += static_cast<uint64_t>(limb) * static_cast<uint64_t>(i); limb = static_cast<uint32_t>(c); c >>= 32; }
                    if (c) m.push_back(static_cast<uint32_t>(c));
                }
                return valor_inteiro(std::move(res));
            }
            int64_t n = static_cast<int64_t>(v);
            int64_t res = 1;
            for (int64_t i = 2; i <= n; ++i) res *= i;
            return BrainValor(res);
        }
        throw ErroAvaliacao("comando c.maths desconhecido: " + cmd);
    }

    struct ResultadoLib {
        BrainValor valor;
        bool tem_valor = false;
        bool mostrar_direto = false;
    };

    ResultadoLib chamar_biblioteca(const std::string& lib, const std::string& fn, std::vector<BrainValor>& args) {
        auto exigir = [&](size_t min_a, size_t max_a, const std::string& uso) {
            if (args.size() < min_a || args.size() > max_a) throw ErroAvaliacao("Use: " + uso);
        };

        if (lib == "lista") {
            if (fn == "add") {
                exigir(2, 2, "lista.add nome valor");
                if (!args[0].is_lista()) throw ErroAvaliacao("o primeiro argumento não é uma lista");
                std::get<ListaPtr>(args[0].dado)->push_back(args[1]);
                return {};
            }
            if (fn == "inserir") {
                exigir(3, 3, "lista.inserir nome posição valor");
                if (!args[0].is_lista()) throw ErroAvaliacao("o primeiro argumento não é uma lista");
                if (!args[1].is_int()) throw ErroAvaliacao("a posição tem de ser um número inteiro");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                int64_t pos = std::get<int64_t>(args[1].dado);
                if (pos < 0) pos = std::max<int64_t>(0, static_cast<int64_t>(l.size()) + pos);
                if (pos > static_cast<int64_t>(l.size())) pos = static_cast<int64_t>(l.size());
                l.insert(l.begin() + pos, args[2]);
                return {};
            }
            if (fn == "remover") {
                exigir(2, 2, "lista.remover nome valor");
                if (!args[0].is_lista()) throw ErroAvaliacao("o primeiro argumento não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                auto it = std::find_if(l.begin(), l.end(), [&](const BrainValor& x) { return x.equals(args[1]); });
                if (it == l.end()) throw ErroAvaliacao("o valor não está na lista");
                l.erase(it);
                return {};
            }
            if (fn == "tirar") {
                exigir(1, 2, "lista.tirar nome [posição]");
                if (!args[0].is_lista()) throw ErroAvaliacao("o primeiro argumento não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                if (l.empty()) throw ErroAvaliacao("posição inválida ou lista vazia");
                if (args.size() == 2 && !args[1].is_int()) throw ErroAvaliacao("a posição tem de ser um número inteiro");
                int64_t pos = (args.size() == 2) ? std::get<int64_t>(args[1].dado) : -1;
                if (pos < 0) pos += static_cast<int64_t>(l.size());
                if (pos < 0 || pos >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição inválida ou lista vazia");
                BrainValor val = l[static_cast<size_t>(pos)];
                l.erase(l.begin() + pos);
                return {val, true, false};
            }
            if (fn == "ordenar") {
                exigir(1, 1, "lista.ordenar nome");
                if (!args[0].is_lista()) throw ErroAvaliacao("o argumento não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                try {
                    BrainLista copia = l;
                    std::stable_sort(copia.begin(), copia.end(), [](const BrainValor& a, const BrainValor& b) { return a.less_than(b); });
                    l = std::move(copia);
                } catch (const ErroAvaliacao&) {
                    throw ErroAvaliacao("não dá para ordenar valores de tipos diferentes");
                }
                return {};
            }
            if (fn == "inverter") {
                exigir(1, 1, "lista.inverter nome");
                if (!args[0].is_lista()) throw ErroAvaliacao("o argumento não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                std::reverse(l.begin(), l.end());
                return {};
            }
            if (fn == "limpar") {
                exigir(1, 1, "lista.limpar nome");
                if (!args[0].is_lista()) throw ErroAvaliacao("o argumento não é uma lista");
                std::get<ListaPtr>(args[0].dado)->clear();
                return {};
            }
            if (fn == "tamanho") {
                exigir(1, 1, "lista.tamanho nome");
                if (!args[0].is_sequencia()) throw ErroAvaliacao("o valor indicado não é uma lista");
                return {BrainValor(static_cast<int64_t>(args[0].itens_seq().size())), true, true};
            }
            if (fn == "procurar") {
                exigir(2, 2, "lista.procurar nome valor");
                if (!args[0].is_sequencia()) throw ErroAvaliacao("o valor indicado não é uma lista");
                const auto& l = args[0].itens_seq();
                for (size_t i = 0; i < l.size(); ++i) {
                    if (l[i].equals(args[1])) return {BrainValor(static_cast<int64_t>(i)), true, true};
                }
                return {BrainValor(int64_t{-1}), true, true};
            }
        }

              else if (lib == "texto") {
            if (fn == "tamanho") {
                exigir(1, 1, "texto.tamanho texto");
                return {BrainValor(static_cast<int64_t>(utf8_tamanho(args[0].to_string()))), true, true};
            }
            if (fn == "maiusculas") {
                exigir(1, 1, "texto.maiusculas texto");
                return {BrainValor(utf8_maiusculas(args[0].to_string())), true, true};
            }
            if (fn == "minusculas") {
                exigir(1, 1, "texto.minusculas texto");
                return {BrainValor(utf8_minusculas(args[0].to_string())), true, true};
            }
            if (fn == "aparar") {
                exigir(1, 1, "texto.aparar texto");
                return {BrainValor(trim(args[0].to_string())), true, true};
            }
            if (fn == "procurar") {
                exigir(2, 2, "texto.procurar texto trecho");
                return {BrainValor(utf8_procurar(args[0].to_string(), args[1].to_string())), true, true};
            }
            if (fn == "trocar") {
                exigir(3, 3, "texto.trocar texto velho novo");
                std::string s = args[0].to_string();
                std::string old_s = args[1].to_string();
                std::string new_s = args[2].to_string();
                if (!old_s.empty()) {
                    size_t pos = 0;
                    while ((pos = s.find(old_s, pos)) != std::string::npos) {
                        s.replace(pos, old_s.size(), new_s);
                        pos += new_s.size();
                    }
                }
                return {BrainValor(s), true, true};
            }
            if (fn == "separar") {
                exigir(1, 2, "texto.separar texto [separador]");
                std::string s = args[0].to_string();
                auto res = std::make_shared<BrainLista>();
                if (args.size() == 1) {
                    std::istringstream iss(s);
                    std::string tok;
                    while (iss >> tok) res->emplace_back(tok);
                } else {
                    std::string sep = args[1].to_string();
                    if (sep.empty()) throw ErroAvaliacao("separador vazio");
                    size_t start = 0, end;
                    while ((end = s.find(sep, start)) != std::string::npos) {
                        res->emplace_back(s.substr(start, end - start));
                        start = end + sep.size();
                    }
                    res->emplace_back(s.substr(start));
                }
                return {BrainValor(res), true, true};
            }
            if (fn == "juntar") {
                exigir(1, 2, "texto.juntar lista [separador]");
                if (!args[0].is_sequencia()) throw ErroAvaliacao("o valor indicado não é uma lista");
                std::string sep = (args.size() == 2) ? args[1].to_string() : " ";
                const auto& l = args[0].itens_seq();
                std::string out;
                for (size_t i = 0; i < l.size(); ++i) {
                    if (i > 0) out += sep;
                    out += l[i].to_string();
                }
                return {BrainValor(out), true, true};
            }
        } else if (lib == "dicionario") {
            if (fn == "tamanho" || fn == "chaves" || fn == "valores" || fn == "limpar") {
                exigir(1, 1, "dicionario." + fn + " nome");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário (crie com nome = {\"chave\": valor})");
                auto& d = *std::get<DictPtr>(args[0].dado);
                if (fn == "tamanho") return {BrainValor(static_cast<int64_t>(d.size())), true, true};
                if (fn == "limpar") { d.clear(); return {}; }
                auto res = std::make_shared<BrainLista>();
                for (const auto& kv : d.itens) {
                    res->push_back(fn == "chaves" ? kv.first : kv.second);
                }
                return {BrainValor(res), true, true};
            }
            if (fn == "existe") {
                exigir(2, 2, "dicionario.existe nome chave");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário (crie com nome = {\"chave\": valor})");
                const auto& d = *std::get<DictPtr>(args[0].dado);
                return {BrainValor(d.contains(args[1])), true, true};
            }
            if (fn == "obter") {
                exigir(2, 3, "dicionario.obter nome chave [valor_se_faltar]");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário (crie com nome = {\"chave\": valor})");
                const auto& d = *std::get<DictPtr>(args[0].dado);
                const BrainValor& k = args[1];
                const BrainValor* ptr = d.get_ptr(k);
                if (ptr != nullptr) return {*ptr, true, true};
                if (args.size() == 3) return {args[2], true, true};
                throw ErroAvaliacao("a chave " + k.to_string(true) + " não existe");
            }
            if (fn == "remover") {
                exigir(2, 2, "dicionario.remover nome chave");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário (crie com nome = {\"chave\": valor})");
                auto& d = *std::get<DictPtr>(args[0].dado);
                const BrainValor& k = args[1];
                if (!d.erase(k)) throw ErroAvaliacao("a chave " + k.to_string(true) + " não existe");
                return {};
            }
        }

        else if (lib == "converter") {
            exigir(1, 1, "converter." + fn + " valor");
            if (fn == "texto") {
                if (args[0].is_bool()) return {BrainValor(args[0].to_string()), true, true};
                return {BrainValor(normaliza_resultado(args[0]).to_string()), true, true};
            }
            if (args[0].is_sequencia()) {
                throw ErroAvaliacao("não dá para converter uma lista em número");
            }
            BrainValor n;
            BrainValor v = args[0].is_str() ? BrainValor(trim(std::get<std::string>(args[0].dado))) : args[0];
            if (!para_numero(v, n)) throw ErroAvaliacao("não consegui converter " + args[0].to_string(true) + " em número");
            if (fn == "inteiro") {
                if (n.is_float()) {
                    double d = std::get<double>(n.dado);
                    if (std::isnan(d) || std::isinf(d)) throw ErroAvaliacao("número inválido");
                    return {valor_inteiro(BrainBigInt::de_double(d)), true, true};
                }
                return {n, true, true};
            }
            if (fn == "decimal") return {BrainValor(n.as_double()), true, true};
            if (fn == "numero")  return {n, true, true};
        } else if (lib == "aleatorio") {
            auto inteiro = [](const BrainValor& v) {
                if (!v.is_int()) throw ErroAvaliacao("a posição tem de ser um número inteiro");
                return std::get<int64_t>(v.dado);
            };
            if (fn == "inteiro") {
                exigir(2, 2, "aleatorio.inteiro minimo maximo");
                int64_t a = inteiro(args[0]), b = inteiro(args[1]);
                if (a > b) throw ErroAvaliacao("o mínimo não pode ser maior que o máximo");
                uint64_t largura = static_cast<uint64_t>(b) - static_cast<uint64_t>(a) + 1;
                return {BrainValor(static_cast<int64_t>(static_cast<uint64_t>(a) + rng.randbelow(largura))), true, true};
            }
            if (fn == "decimal") {
                exigir(0, 0, "aleatorio.decimal");
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%.6f", rng.random());   // round(x, 6) do Python
                return {BrainValor(std::strtod(buf, nullptr)), true, true};
            }
            if (fn == "escolher") {
                exigir(1, 1, "aleatorio.escolher lista");
                if (!args[0].is_sequencia()) throw ErroAvaliacao("o valor indicado não é uma lista");
                const auto& l = args[0].itens_seq();
                if (l.empty()) throw ErroAvaliacao("a lista está vazia");
                return {l[static_cast<size_t>(rng.randbelow(l.size()))], true, true};
            }
            if (fn == "misturar") {
                exigir(1, 1, "aleatorio.misturar nome");
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                for (size_t i = l.size(); i-- > 1;) {
                    size_t j = static_cast<size_t>(rng.randbelow(i + 1));
                    std::swap(l[i], l[j]);
                }
                return {};
            }
            if (fn == "semente") {
                exigir(1, 1, "aleatorio.semente numero");
                rng.seed(inteiro(args[0]));
                return {};
            }
        } else if (lib == "ficheiro") {
            if (fn == "escrever" || fn == "acrescentar") {
                exigir(2, 2, "ficheiro." + fn + " nome texto");
                fs::path c = caminho_dados_seguro(args[0].to_string());
                std::string conteudo = args[1].to_string();
                size_t atual = (fn == "acrescentar" && fs::exists(c)) ? fs::file_size(c) : 0;
                if (conteudo.size() + atual > LIMITE_FICHEIRO) {
                    throw ErroAvaliacao("o ficheiro ficaria maior que 1 MB");
                }
                fs::create_directories(pasta_dados);
                std::ofstream f(c, fn == "escrever" ? std::ios::trunc : std::ios::app);
                if (!f) throw ErroAvaliacao("erro ao abrir ficheiro");
                f << conteudo << "\n";
                return {};
            }
            if (fn == "ler" || fn == "linhas") {
                exigir(1, 1, "ficheiro." + fn + " nome");
                fs::path c = caminho_dados_seguro(args[0].to_string());
                if (!fs::is_regular_file(c)) throw ErroAvaliacao("o ficheiro não existe");
                if (fs::file_size(c) > LIMITE_FICHEIRO) throw ErroAvaliacao("o ficheiro é maior que 1 MB");
                std::ifstream f(c);
                if (fn == "ler") {
                    std::ostringstream ss;
                    ss << f.rdbuf();
                    std::string t = ss.str();
                    while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
                    return {BrainValor(t), true, true};
                }
                auto res = std::make_shared<BrainLista>();
                std::string linha;
                while (std::getline(f, linha)) {
                    if (!linha.empty() && linha.back() == '\r') linha.pop_back();
                    res->emplace_back(linha);
                }
                return {BrainValor(res), true, true};
            }
            if (fn == "existe") {
                exigir(1, 1, "ficheiro.existe nome");
                return {BrainValor(fs::is_regular_file(caminho_dados_seguro(args[0].to_string()))), true, true};
            }
            if (fn == "apagar") {
                exigir(1, 1, "ficheiro.apagar nome");
                fs::path c = caminho_dados_seguro(args[0].to_string());
                if (!fs::is_regular_file(c)) throw ErroAvaliacao("o ficheiro não existe");
                fs::remove(c);
                return {};
            }
            if (fn == "listar") {
                exigir(0, 0, "ficheiro.listar");
                std::vector<std::string> nomes;
                if (fs::is_directory(pasta_dados)) {
                    for (const auto& entry : fs::directory_iterator(pasta_dados)) {
                        if (entry.is_regular_file()) nomes.push_back(entry.path().filename().string());
                    }
                }
                std::sort(nomes.begin(), nomes.end());
                auto res = std::make_shared<BrainLista>();
                for (const auto& n : nomes) res->emplace_back(n);
                return {BrainValor(res), true, true};
            }
        }
        throw ErroAvaliacao("comando desconhecido: " + lib + "." + fn);
    }
};

} // namespace brain

#endif // BRAIN_RUNTIME_HPP
