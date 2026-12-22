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

struct ErroCapturado : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ProgramaParado : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Interromper {};
struct Continuar {};

struct BrainValor;
using BrainLista = std::vector<BrainValor>;
using ListaPtr   = std::shared_ptr<BrainLista>;

// Dicionário ordenado por inserção (igual ao dict do Python 3.7+)
struct BrainDict {
    std::vector<std::pair<std::string, BrainValor>> itens;
    std::unordered_map<std::string, size_t> indice;

    size_t size() const { return itens.size(); }
    bool empty() const { return itens.empty(); }
    bool contains(const std::string& k) const { return indice.find(k) != indice.end(); }

    void set(const std::string& k, const BrainValor& v) {
        auto it = indice.find(k);
        if (it != indice.end()) {
            itens[it->second].second = v;
        } else {
            indice[k] = itens.size();
            itens.emplace_back(k, v);
        }
    }

    const BrainValor* get_ptr(const std::string& k) const {
        auto it = indice.find(k);
        if (it == indice.end()) return nullptr;
        return &itens[it->second].second;
    }

    BrainValor* get_mut(const std::string& k) {
        auto it = indice.find(k);
        if (it == indice.end()) return nullptr;
        return &itens[it->second].second;
    }

    bool erase(const std::string& k) {
        auto it = indice.find(k);
        if (it == indice.end()) return false;
        size_t pos = it->second;
        itens.erase(itens.begin() + static_cast<ptrdiff_t>(pos));
        indice.erase(it);
        for (size_t i = pos; i < itens.size(); ++i) {
            indice[itens[i].first] = i;
        }
        return true;
    }

    void clear() {
        itens.clear();
        indice.clear();
    }
};
using DictPtr = std::shared_ptr<BrainDict>;

  struct BrainValor {
    using Storage = std::variant<
        std::nullptr_t,
        bool,
        int64_t,
        double,
        std::string,
        ListaPtr,
        DictPtr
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

    bool is_null()  const { return std::holds_alternative<std::nullptr_t>(dado); }
    bool is_bool()  const { return std::holds_alternative<bool>(dado); }
    bool is_int()   const { return std::holds_alternative<int64_t>(dado); }
    bool is_float() const { return std::holds_alternative<double>(dado); }
    bool is_num()   const { return is_int() || is_float(); }
    bool is_str()   const { return std::holds_alternative<std::string>(dado); }
    bool is_lista() const { return std::holds_alternative<ListaPtr>(dado); }
    bool is_dict()  const { return std::holds_alternative<DictPtr>(dado); }

    double as_double() const {
        if (is_int()) return static_cast<double>(std::get<int64_t>(dado));
        if (is_float()) return std::get<double>(dado);
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }

    int64_t as_int() const {
        if (is_int()) return std::get<int64_t>(dado);
        if (is_float()) return static_cast<int64_t>(std::get<double>(dado));
        throw ErroAvaliacao("tipos incompatíveis na operação");
    }

    bool truthy() const {
        if (is_null())  return false;
        if (is_bool())  return std::get<bool>(dado);
        if (is_int())   return std::get<int64_t>(dado) != 0;
        if (is_float()) return std::get<double>(dado) != 0.0;
        if (is_str())   return !std::get<std::string>(dado).empty();
        if (is_lista()) return !std::get<ListaPtr>(dado)->empty();
        if (is_dict())  return !std::get<DictPtr>(dado)->empty();
        return false;
    }

    std::string to_string(bool repr_str = false) const {
        if (is_null()) return "None";
        if (is_bool()) return std::get<bool>(dado) ? "True" : "False";
        if (is_int())  return std::to_string(std::get<int64_t>(dado));
        if (is_float()) {
            double v = std::get<double>(dado);
            std::ostringstream oss;
            oss << std::setprecision(16) << v;
            std::string s = oss.str();
            if (std::isfinite(v) && s.find('.') == std::string::npos &&
                s.find('e') == std::string::npos && s.find('E') == std::string::npos) {
                s += ".0";
            }
            return s;
        }
        if (is_str()) {
            const auto& s = std::get<std::string>(dado);
            if (!repr_str) return s;
            return "'" + s + "'";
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
        if (is_dict()) {
            const auto& d = *std::get<DictPtr>(dado);
            std::string out = "{";
            for (size_t i = 0; i < d.itens.size(); ++i) {
                if (i > 0) out += ", ";
                out += "'" + d.itens[i].first + "': " + d.itens[i].second.to_string(true);
            }
            return out + "}";
        }
        return "";
    }

    bool equals(const BrainValor& o) const {
        if (is_null() && o.is_null()) return true;
        if (is_bool() && o.is_bool()) return std::get<bool>(dado) == std::get<bool>(o.dado);
        if (is_num() && o.is_num())   return as_double() == o.as_double();
        if (is_str() && o.is_str())   return std::get<std::string>(dado) == std::get<std::string>(o.dado);
        if (is_lista() && o.is_lista()) {
            const auto& a = *std::get<ListaPtr>(dado);
            const auto& b = *std::get<ListaPtr>(o.dado);
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i) {
                if (!a[i].equals(b[i])) return false;
            }
            return true;
        }
        return false;
    }

    bool less_than(const BrainValor& o) const {
        if (is_num() && o.is_num()) return as_double() < o.as_double();
        if (is_str() && o.is_str()) return std::get<std::string>(dado) < std::get<std::string>(o.dado);
        throw ErroAvaliacao("não dá para ordenar valores de tipos diferentes");
    }
};

struct RetornoFuncao {
    BrainValor valor;
};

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
        if (std::isfinite(v) && std::floor(v) == v && std::abs(v) < 9e18) {
            return BrainValor(static_cast<int64_t>(v));
        }
    }
    return r;
}

inline BrainValor parse_numero_texto(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) throw ErroAvaliacao("não consegui converter '' em número");
    try {
        size_t idx = 0;
        long long iv = std::stoll(s, &idx);
        if (idx == s.size()) return BrainValor(static_cast<int64_t>(iv));
    } catch (...) {}
    try {
        size_t idx = 0;
        double dv = std::stod(s, &idx);
        if (idx == s.size()) {
            if (std::isfinite(dv) && std::floor(dv) == dv && std::abs(dv) < 9e18) {
                return BrainValor(static_cast<int64_t>(dv));
            }
            return BrainValor(dv);
        }
    } catch (...) {}
    throw ErroAvaliacao("não consegui converter '" + raw + "' em número");
}

inline BrainValor op_somar(const BrainValor& a, const BrainValor& b) {
    if (a.is_str() && b.is_num()) {
        return BrainValor(std::get<std::string>(a.dado) + normaliza_resultado(b).to_string());
    }
    if (b.is_str() && a.is_num()) {
        return BrainValor(normaliza_resultado(a).to_string() + std::get<std::string>(b.dado));
    }
    if (a.is_str() && b.is_str()) {
        return BrainValor(std::get<std::string>(a.dado) + std::get<std::string>(b.dado));
    }
    if (a.is_lista() && b.is_lista()) {
        auto res = std::make_shared<BrainLista>(*std::get<ListaPtr>(a.dado));
        const auto& rb = *std::get<ListaPtr>(b.dado);
        res->insert(res->end(), rb.begin(), rb.end());
        return BrainValor(res);
    }
    if (a.is_int() && b.is_int()) {
        return BrainValor(std::get<int64_t>(a.dado) + std::get<int64_t>(b.dado));
    }
    if (a.is_num() && b.is_num()) {
        return BrainValor(a.as_double() + b.as_double());
    }
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline BrainValor op_sub(const BrainValor& a, const BrainValor& b) {
    if (a.is_int() && b.is_int()) {
        return BrainValor(std::get<int64_t>(a.dado) - std::get<int64_t>(b.dado));
    }
    if (a.is_num() && b.is_num()) {
        return BrainValor(a.as_double() - b.as_double());
    }
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline BrainValor op_mult(const BrainValor& a, const BrainValor& b) {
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
    if (a.is_int() && b.is_str()) return op_mult(b, a);
    if (a.is_lista() && b.is_int()) {
        int64_t n = std::get<int64_t>(b.dado);
        const auto& l = *std::get<ListaPtr>(a.dado);
        if (n > 0 && l.size() * static_cast<size_t>(n) > LIMITE_REPETICAO) {
            throw ErroAvaliacao("resultado demasiado grande");
        }
        auto res = std::make_shared<BrainLista>();
        for (int64_t i = 0; i < n; ++i) res->insert(res->end(), l.begin(), l.end());
        return BrainValor(res);
    }
    if (a.is_int() && b.is_lista()) return op_mult(b, a);
    if (a.is_int() && b.is_int()) {
        return BrainValor(std::get<int64_t>(a.dado) * std::get<int64_t>(b.dado));
    }
    if (a.is_num() && b.is_num()) {
        return BrainValor(a.as_double() * b.as_double());
    }
    throw ErroAvaliacao("tipos incompatíveis na operação");
}

inline BrainValor op_div(const BrainValor& a, const BrainValor& b) {
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    double db = b.as_double();
    if (db == 0.0) throw ErroAvaliacao("Divisão por zero");
    return BrainValor(a.as_double() / db);
}

inline BrainValor op_div_int(const BrainValor& a, const BrainValor& b) {
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    double db = b.as_double();
    if (db == 0.0) throw ErroAvaliacao("Divisão por zero");
    double q = std::floor(a.as_double() / db);
    if (a.is_int() && b.is_int()) return BrainValor(static_cast<int64_t>(q));
    return BrainValor(q);
}

inline BrainValor op_mod(const BrainValor& a, const BrainValor& b) {
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    if (a.is_int() && b.is_int()) {
        int64_t ib = std::get<int64_t>(b.dado);
        if (ib == 0) throw ErroAvaliacao("Divisão por zero");
        int64_t r = std::get<int64_t>(a.dado) % ib;
        if (r != 0 && ((r < 0) != (ib < 0))) r += ib;
        return BrainValor(r);
    }
    double db = b.as_double();
    if (db == 0.0) throw ErroAvaliacao("Divisão por zero");
    return BrainValor(std::fmod(a.as_double(), db));
}

inline BrainValor op_pot(const BrainValor& a, const BrainValor& b) {
    if (!a.is_num() || !b.is_num()) throw ErroAvaliacao("tipos incompatíveis na operação");
    double da = a.as_double();
    double db = b.as_double();
    if (std::abs(db) > LIMITE_EXPOENTE && std::abs(da) > 1.0) {
        throw ErroAvaliacao("potência demasiado grande");
    }
    double r = std::pow(da, db);
    if (!std::isfinite(r)) throw ErroAvaliacao("número demasiado grande");
    if (a.is_int() && b.is_int() && std::get<int64_t>(b.dado) >= 0) {
        return BrainValor(static_cast<int64_t>(std::llround(r)));
    }
    return BrainValor(r);
}

inline BrainValor converter_tipo_declarado(const std::string& tipo, const BrainValor& v) {
    if (tipo == "int") {
        if (v.is_int()) return v;
        if (v.is_float()) {
            double d = std::get<double>(v.dado);
            if (std::isfinite(d) && std::floor(d) == d) return BrainValor(static_cast<int64_t>(d));
        }
        if (v.is_str()) {
            std::string s = trim(std::get<std::string>(v.dado));
            try {
                size_t idx = 0;
                long long iv = std::stoll(s, &idx);
                if (idx == s.size()) return BrainValor(static_cast<int64_t>(iv));
            } catch (...) {}
        }
        throw ErroAvaliacao("Valor inválido para int");
    }
    if (tipo == "float") {
        if (v.is_num()) return BrainValor(v.as_double());
        if (v.is_str()) {
            std::string s = trim(std::get<std::string>(v.dado));
            try {
                size_t idx = 0;
                double dv = std::stod(s, &idx);
                if (idx == s.size()) return BrainValor(dv);
            } catch (...) {}
        }
        throw ErroAvaliacao("Valor inválido para float");
    }
    if (tipo == "char") {
        if (v.is_str() && std::get<std::string>(v.dado).size() == 1) return v;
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
        throw ErroAvaliacao("Valor inválido para bool");
    }
    throw ErroAvaliacao("Tipo de dado desconhecido");
}

struct RuntimeContext {
    std::string pasta_brain = "Brain";
    std::string pasta_dados = "Brain/dados";
    std::mt19937_64 rng{std::random_device{}()};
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
            if (args[0].is_int()) return BrainValor(std::abs(std::get<int64_t>(args[0].dado)));
            return BrainValor(std::abs(args[0].as_double()));
        }
        if (cmd == "fatorial" || cmd == "fact") {
            exigir(1, "fatorial 5");
            double v = args[0].as_double();
            if (std::floor(v) != v) throw ErroAvaliacao("fatorial precisa de um número inteiro");
            if (v < 0.0) throw ErroAvaliacao("factorial() not defined for negative values");
            int64_t n = static_cast<int64_t>(v);
            if (n > 20) throw ErroAvaliacao("número demasiado grande");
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
                int64_t pos = (args.size() == 2) ? args[1].as_int() : -1;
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
                std::sort(l.begin(), l.end(), [](const BrainValor& a, const BrainValor& b) { return a.less_than(b); });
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
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                return {BrainValor(static_cast<int64_t>(std::get<ListaPtr>(args[0].dado)->size())), true, true};
            }
            if (fn == "procurar") {
                exigir(2, 2, "lista.procurar nome valor");
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                const auto& l = *std::get<ListaPtr>(args[0].dado);
                for (size_t i = 0; i < l.size(); ++i) {
                    if (l[i].equals(args[1])) return {BrainValor(static_cast<int64_t>(i)), true, true};
                }
                return {BrainValor(int64_t{-1}), true, true};
            }
        }

              else if (lib == "texto") {
            if (fn == "tamanho") {
                exigir(1, 1, "texto.tamanho texto");
                return {BrainValor(static_cast<int64_t>(args[0].to_string().size())), true, true};
            }
            if (fn == "maiusculas") {
                exigir(1, 1, "texto.maiusculas texto");
                std::string s = args[0].to_string();
                std::transform(s.begin(), s.end(), s.begin(), ::toupper);
                return {BrainValor(s), true, true};
            }
            if (fn == "minusculas") {
                exigir(1, 1, "texto.minusculas texto");
                std::string s = args[0].to_string();
                std::transform(s.begin(), s.end(), s.begin(), ::tolower);
                return {BrainValor(s), true, true};
            }
            if (fn == "aparar") {
                exigir(1, 1, "texto.aparar texto");
                return {BrainValor(trim(args[0].to_string())), true, true};
            }
            if (fn == "procurar") {
                exigir(2, 2, "texto.procurar texto trecho");
                size_t p = args[0].to_string().find(args[1].to_string());
                return {BrainValor(p == std::string::npos ? int64_t{-1} : static_cast<int64_t>(p)), true, true};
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
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                std::string sep = (args.size() == 2) ? args[1].to_string() : " ";
                const auto& l = *std::get<ListaPtr>(args[0].dado);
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
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário");
                auto& d = *std::get<DictPtr>(args[0].dado);
                if (fn == "tamanho") return {BrainValor(static_cast<int64_t>(d.size())), true, true};
                if (fn == "limpar") { d.clear(); return {}; }
                auto res = std::make_shared<BrainLista>();
                for (const auto& kv : d.itens) {
                    res->push_back(fn == "chaves" ? BrainValor(kv.first) : kv.second);
                }
                return {BrainValor(res), true, true};
            }
            if (fn == "existe") {
                exigir(2, 2, "dicionario.existe nome chave");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário");
                const auto& d = *std::get<DictPtr>(args[0].dado);
                return {BrainValor(d.contains(args[1].to_string())), true, true};
            }
            if (fn == "obter") {
                exigir(2, 3, "dicionario.obter nome chave [valor_se_faltar]");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário");
                const auto& d = *std::get<DictPtr>(args[0].dado);
                std::string k = args[1].to_string();
                const BrainValor* ptr = d.get_ptr(k);
                if (ptr != nullptr) return {*ptr, true, true};
                if (args.size() == 3) return {args[2], true, true};
                throw ErroAvaliacao("a chave '" + k + "' não existe");
            }
            if (fn == "remover") {
                exigir(2, 2, "dicionario.remover nome chave");
                if (!args[0].is_dict()) throw ErroAvaliacao("o valor indicado não é um dicionário");
                auto& d = *std::get<DictPtr>(args[0].dado);
                std::string k = args[1].to_string();
                if (!d.erase(k)) throw ErroAvaliacao("a chave '" + k + "' não existe");
                return {};
            }
        }

        else if (lib == "converter") {
            exigir(1, 1, "converter." + fn + " valor");
            if (fn == "texto") return {BrainValor(args[0].to_string()), true, true};
            if (args[0].is_lista() || args[0].is_dict()) {
                throw ErroAvaliacao("não dá para converter uma lista em número");
            }
            BrainValor n = args[0].is_num() ? args[0] : parse_numero_texto(args[0].to_string());
            if (fn == "inteiro") return {BrainValor(n.as_int()), true, true};
            if (fn == "decimal") return {BrainValor(n.as_double()), true, true};
            if (fn == "numero")  return {n, true, true};
        } else if (lib == "aleatorio") {
            if (fn == "inteiro") {
                exigir(2, 2, "aleatorio.inteiro minimo maximo");
                int64_t a = args[0].as_int(), b = args[1].as_int();
                if (a > b) throw ErroAvaliacao("o mínimo não pode ser maior que o máximo");
                std::uniform_int_distribution<int64_t> dist(a, b);
                return {BrainValor(dist(rng)), true, true};
            }
            if (fn == "decimal") {
                exigir(0, 0, "aleatorio.decimal");
                std::uniform_real_distribution<double> dist(0.0, 1.0);
                double r = std::round(dist(rng) * 1000000.0) / 1000000.0;
                return {BrainValor(r), true, true};
            }
            if (fn == "escolher") {
                exigir(1, 1, "aleatorio.escolher lista");
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                const auto& l = *std::get<ListaPtr>(args[0].dado);
                if (l.empty()) throw ErroAvaliacao("a lista está vazia");
                std::uniform_int_distribution<size_t> dist(0, l.size() - 1);
                return {l[dist(rng)], true, true};
            }
            if (fn == "misturar") {
                exigir(1, 1, "aleatorio.misturar nome");
                if (!args[0].is_lista()) throw ErroAvaliacao("o valor indicado não é uma lista");
                auto& l = *std::get<ListaPtr>(args[0].dado);
                std::shuffle(l.begin(), l.end(), rng);
                return {};
            }
            if (fn == "semente") {
                exigir(1, 1, "aleatorio.semente numero");
                rng.seed(static_cast<uint64_t>(args[0].as_int()));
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
