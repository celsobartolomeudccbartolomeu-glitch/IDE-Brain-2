// ============================================================
// Brain Language v1.14b - Motor Interpretador C++17
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
// ============================================================

#include "brain_interp.hpp"
#include <cstring>
#include <mutex>

namespace brain {

namespace {

std::mutex g_bloqueio_nucleo;

// --- Tabelas de Tradução Bilingue (PT <-> EN -> Canónico) ---
const std::unordered_map<std::string, std::string> ALIAS_BIB = {
    {"list", "lista"}, {"text", "texto"}, {"convert", "converter"},
    {"random", "aleatorio"}, {"file", "ficheiro"}, {"dict", "dicionario"},
    {"time", "tempo"}
};

const std::unordered_map<std::string, std::unordered_map<std::string, std::string>> ALIAS_SUB = {
    {"lista", {
        {"append", "add"}, {"adicionar", "add"}, {"insert", "inserir"},
        {"remove", "remover"}, {"pop", "tirar"}, {"take", "tirar"},
        {"sort", "ordenar"}, {"reverse", "inverter"}, {"clear", "limpar"},
        {"size", "tamanho"}, {"length", "tamanho"}, {"len", "tamanho"},
        {"find", "procurar"}, {"index", "procurar"}, {"search", "procurar"}
    }},
    {"texto", {
        {"size", "tamanho"}, {"length", "tamanho"}, {"len", "tamanho"},
        {"upper", "maiusculas"}, {"uppercase", "maiusculas"},
        {"lower", "minusculas"}, {"lowercase", "minusculas"},
        {"trim", "aparar"}, {"strip", "aparar"}, {"find", "procurar"},
        {"search", "procurar"}, {"replace", "trocar"}, {"split", "separar"},
        {"join", "juntar"}
    }},
    {"converter", {
        {"number", "numero"}, {"integer", "inteiro"}, {"int", "inteiro"},
        {"float", "decimal"}, {"text", "texto"}, {"string", "texto"}
    }},
    {"aleatorio", {
        {"int", "inteiro"}, {"integer", "inteiro"}, {"float", "decimal"},
        {"choice", "escolher"}, {"choose", "escolher"}, {"pick", "escolher"},
        {"shuffle", "misturar"}, {"seed", "semente"}
    }},
    {"ficheiro", {
        {"write", "escrever"}, {"append", "acrescentar"}, {"read", "ler"},
        {"lines", "linhas"}, {"exists", "existe"}, {"exist", "existe"},
        {"delete", "apagar"}, {"remove", "apagar"}, {"list", "listar"}
    }},
    {"dicionario", {
        {"size", "tamanho"}, {"length", "tamanho"}, {"len", "tamanho"},
        {"keys", "chaves"}, {"values", "valores"}, {"has", "existe"},
        {"exists", "existe"}, {"contains", "existe"}, {"get", "obter"},
        {"remove", "remover"}, {"delete", "remover"}, {"clear", "limpar"}
    }},
    {"tempo", {
        {"start", "inicio"}, {"end", "fim"}
    }}
};

const std::unordered_map<std::string, std::string> ALIAS_PALAVRA = {
    {"se", "if"}, {"senao_se", "elif"}, {"senao", "else"}, {"fimse", "endif"},
    {"enquanto", "while"}, {"fimenquanto", "endwhile"},
    {"para", "for"}, {"fimpara", "endfor"},
    {"repetir", "do"}, {"ate", "until"},
    {"funcao", "func"}, {"fimfuncao", "endfunc"}, {"chamar", "call"}, {"retornar", "return"},
    {"parar", "break"}, {"continuar", "continue"},
    {"tentar", "try"}, {"capturar", "catch"}, {"fimtentar", "endtry"}, {"lancar", "throw"},
    {"escolher", "switch"}, {"caso", "case"}, {"padrao", "default"}, {"fimescolher", "endswitch"},
    {"import", "importar"},
    {"add", "soma"}, {"sum", "soma"}, {"subtract", "sub"}, {"subtrai", "sub"},
    {"multiply", "multiplica"}, {"divide", "div"}, {"silent_sum", "soma_silencio"}
};

const std::unordered_set<std::string> ALIAS_SO_SOZINHAS = {
    "senao", "fimse", "fimenquanto", "fimpara", "repetir", "fimfuncao",
    "parar", "continuar", "tentar", "fimtentar", "padrao", "fimescolher"
};

const std::unordered_map<std::string, std::string> ALIAS_TIPO = {
    {"inteiro", "int"}, {"decimal", "float"}, {"caractere", "char"}, {"logico", "bool"}
};

const std::unordered_map<std::string, std::string> ALIAS_PONTO = {
    {".exit_prog", ".sair_prog"}, {".exit_edit", ".sair_edit"}, {".author", ".autor"},
    {".screenclear", ".screnclear"}, {".clearscreen", ".screnclear"}, {".limpar_ecra", ".screnclear"},
    {".loop_limit", ".limite_ciclos"}, {".apagar_var", ".clear_var"}, {".delete_var", ".clear_var"},
    {".escrever.linha", ".write.line"}, {".ler.linha", ".scanln.Br"},
    {"ver.linhas", "see.lines"}, {"mostrar.vars", "show.vars"},
    {".executar", ".run"}, {".guardar", ".save"}, {".guardar_como", ".saveas"},
    {".carregar", ".load"}, {".editar", ".edit"}, {".listar", ".list"},
    {".ajuda", ".help"}, {".versao", ".version"}, {".apagar_linha", ".del"},
    {".adicionar", ".add"}, {"IA.program", "IA.programa"}
};

const std::unordered_map<std::string, std::string> ALIAS_CMATHS = {
    {"power", "potencia"}, {"root", "raiz"}, {"factorial", "fatorial"},
    {"angle", "angulo"}, {"angle_degrees", "angulo_graus"}, {"mod", "modulo"},
    {"seno", "sin"}, {"cosseno", "cos"}, {"tangente", "tan"}
};

// letras acentuadas (UTF-8, bytes >= 0x80) também contam, como nos nomes do Python
bool is_ident_start(char c) {
    unsigned char u = static_cast<unsigned char>(c);
    return std::isalpha(u) || c == '_' || u >= 0x80;
}

bool is_ident_char(char c) {
    unsigned char u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || u >= 0x80;
}

bool is_valid_ident(const std::string& s) {
    if (s.empty() || !is_ident_start(s[0])) return false;
    for (size_t i = 1; i < s.size(); ++i) {
        if (!is_ident_char(s[i])) return false;
    }
    return true;
}

std::vector<std::string> split_lines(const std::string& code) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : code) {
        if (c == '\r') continue;
        if (c == '\n') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

std::vector<std::string> dividir_topo(const std::string& texto, char separador = '\0') {
    std::vector<std::string> partes;
    std::string atual;
    int nivel = 0;
    bool aspas = false;
    for (size_t i = 0; i < texto.size(); ++i) {
        char c = texto[i];
        if (c == '"' && (i == 0 || texto[i - 1] != '\\')) {
            aspas = !aspas;
            atual.push_back(c);
            continue;
        }
        if (!aspas) {
            if (c == '(' || c == '[' || c == '{') nivel++;
            else if (c == ')' || c == ']' || c == '}') nivel--;
        }
        bool corta = false;
        if (!aspas && nivel == 0 && c != '"') {
            corta = (separador != '\0') ? (c == separador) : (std::isspace(static_cast<unsigned char>(c)) || c == ',');
        }
        if (corta) {
            std::string t = trim(atual);
            if (!t.empty()) partes.push_back(t);
            atual.clear();
        } else {
            atual.push_back(c);
        }
    }
    std::string t = trim(atual);
    if (!t.empty()) partes.push_back(t);
    return partes;
}

std::string normalizar_ponto(const std::string& linha) {
    std::string s = trim(linha);
    size_t sp = 0;
    while (sp < s.size() && !std::isspace(static_cast<unsigned char>(s[sp]))) ++sp;
    std::string cmd = s.substr(0, sp);
    auto it = ALIAS_PONTO.find(cmd);
    if (it != ALIAS_PONTO.end()) {
        return it->second + (sp < s.size() ? s.substr(sp) : "");
    }
    return s;
}

std::string traduzir_bib_fora_aspas(const std::string& texto) {
    std::string out;
    bool aspas = false;
    size_t i = 0;
    while (i < texto.size()) {
        char c = texto[i];
        if (c == '"' && (i == 0 || texto[i - 1] != '\\')) {
            aspas = !aspas;
            out.push_back(c);
            ++i;
            continue;
        }
        if (aspas) {
            out.push_back(c);
            ++i;
            continue;
        }
        if (is_ident_start(c) && (i == 0 || (!is_ident_char(texto[i - 1]) && texto[i - 1] != '.'))) {
            size_t j = i;
            while (j < texto.size() && is_ident_char(texto[j])) ++j;
            std::string tok = texto.substr(i, j - i);

            if (j < texto.size() && texto[j] == '.') {
                size_t k = j + 1;
                size_t m = k;
                while (m < texto.size() && is_ident_char(texto[m])) ++m;
                if (m > k) {
                    std::string sub = texto.substr(k, m - k);
                    std::string lib_canon = tok;
                    auto it_b = ALIAS_BIB.find(tok);
                    if (it_b != ALIAS_BIB.end()) lib_canon = it_b->second;
                    auto it_sub_map = ALIAS_SUB.find(lib_canon);
                    if (it_sub_map != ALIAS_SUB.end()) {
                        auto it_s = it_sub_map->second.find(sub);
                        std::string sub_canon = (it_s != it_sub_map->second.end()) ? it_s->second : sub;
                        out += lib_canon + "." + sub_canon;
                        i = m;
                        continue;
                    }
                }
            }

            if (tok == "chamar") {
                size_t sp = j;
                while (sp < texto.size() && std::isspace(static_cast<unsigned char>(texto[sp]))) ++sp;
                if (sp > j && sp < texto.size() && is_ident_start(texto[sp])) {
                    out += "call";
                    i = j;
                    continue;
                }
            }
            out += tok;
            i = j;
            continue;
        }
        out.push_back(c);
        ++i;
    }
    return out;
}

  std::string traduzir_for_palavras(const std::string& texto) {
    std::string out;
    bool aspas = false;
    size_t i = 0;
    while (i < texto.size()) {
        char c = texto[i];
        if (c == '"' && (i == 0 || texto[i - 1] != '\\')) {
            aspas = !aspas;
            out.push_back(c);
            ++i;
            continue;
        }
        if (!aspas && is_ident_start(c) && (i == 0 || !is_ident_char(texto[i - 1]))) {
            size_t j = i;
            while (j < texto.size() && is_ident_char(texto[j])) ++j;
            std::string w = texto.substr(i, j - i);
            if (w == "ate") out += "to";
            else if (w == "em") out += "in";
            else if (w == "passo") out += "step";
            else out += w;
            i = j;
            continue;
        }
        out.push_back(c);
        ++i;
    }
    return out;
}

std::string cm_canon(const std::string& texto) {
    std::string s = trim(texto);
    size_t sp = 0;
    while (sp < s.size() && is_ident_char(s[sp])) ++sp;
    if (sp > 0) {
        std::string w = s.substr(0, sp);
        auto it = ALIAS_CMATHS.find(w);
        if (it != ALIAS_CMATHS.end()) {
            return it->second + s.substr(sp);
        }
    }
    return s;
}

bool parece_atribuicao(const std::string& s) {
    bool aspas = false;
    int nivel = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"' && (i == 0 || s[i - 1] != '\\')) { aspas = !aspas; continue; }
        if (aspas) continue;
        if (c == '(' || c == '[' || c == '{') nivel++;
        else if (c == ')' || c == ']' || c == '}') nivel--;
        else if (c == '=' && nivel == 0) {
            if (i + 1 < s.size() && s[i + 1] == '=') return false;
            if (i > 0 && (s[i - 1] == '!' || s[i - 1] == '<' || s[i - 1] == '>' || s[i - 1] == '=')) return false;
            return true;
        }
    }
    return false;
}

} // namespace

std::string normalizar_linha(const std::string& linha) {
    std::string s = trim(linha);
    if (s.empty() || s[0] == '#' || (s.size() >= 2 && s[0] == '/' && s[1] == '/')) {
        return linha;
    }
    s = normalizar_ponto(s);
    size_t sp = 0;
    while (sp < s.size() && !std::isspace(static_cast<unsigned char>(s[sp]))) ++sp;
    std::string primeira = s.substr(0, sp);
    std::string resto = (sp < s.size()) ? trim(s.substr(sp)) : "";

    // Só não se traduz quando a própria primeira palavra é o alvo de uma
    // atribuição (ex.: "para = 3" ou "se[0] = 1"). Assim "inteiro a = 5" e
    // "para i = 1 ate 3" são traduzidos, mesmo tendo um '='.
    bool primeira_e_alvo = false;
    if (parece_atribuicao(s)) {
        std::string r = resto;
        if (!r.empty() && r[0] == '[') primeira_e_alvo = true;
        else if (!r.empty() && r[0] == '=' && !(r.size() > 1 && r[1] == '=')) primeira_e_alvo = true;
        else {
            for (const char* op : {"+=", "-=", "*=", "/=", "%=", "//=", "**="}) {
                if (r.rfind(op, 0) == 0) { primeira_e_alvo = true; break; }
            }
        }
    }
    if (!primeira_e_alvo) {
        auto it_tipo = ALIAS_TIPO.find(primeira);
        if (it_tipo != ALIAS_TIPO.end() && !resto.empty()) {
            s = it_tipo->second + " " + resto;
        } else {
            auto it_pal = ALIAS_PALAVRA.find(primeira);
            if (it_pal != ALIAS_PALAVRA.end()) {
                const std::string& novo = it_pal->second;
                if (!resto.empty() || ALIAS_SO_SOZINHAS.count(primeira) || novo == "else" || novo == "endif") {
                    s = novo + (resto.empty() ? "" : " " + resto);
                    if (novo == "for") {
                        s = traduzir_for_palavras(s);
                    }
                }
            } else if (primeira == "c.maths") {
                s = "c.maths " + cm_canon(resto);
            } else if (primeira == "time.start" || primeira == "tempo.start") {
                s = "tempo.inicio";
            } else if (primeira == "time.end" || primeira == "tempo.end") {
                s = "tempo.fim";
            }
        }
    }
    return traduzir_bib_fora_aspas(s);
}

std::vector<ProblemaValidacao> validar_codigo(const std::string& codigo) {
    std::vector<ProblemaValidacao> problemas;
    struct Bloco { std::string tipo; int linha; };
    std::vector<Bloco> pilha;

    const std::unordered_map<std::string, std::string> fecho = {
        {"endfunc", "func"}, {"endfor", "for"}, {"endwhile", "while"},
        {"endif", "if"}, {"endtry", "try"}, {"endswitch", "switch"}
    };

    auto linhas = split_lines(codigo);
    for (size_t idx = 0; idx < linhas.size(); ++idx) {
        int n = static_cast<int>(idx + 1);
        std::string l = trim(normalizar_linha(linhas[idx]));
        if (l.empty() || l[0] == '#' || (l.size() >= 2 && l[0] == '/' && l[1] == '/')) continue;

        size_t sp = 0;
        while (sp < l.size() && !std::isspace(static_cast<unsigned char>(l[sp]))) ++sp;
        std::string palavra = l.substr(0, sp);
        std::string topo = pilha.empty() ? "" : pilha.back().tipo;

        if (palavra == "func" && l.size() > 4) pilha.push_back({"func", n});
        else if (palavra == "for" && l.size() > 3) pilha.push_back({"for", n});
        else if (palavra == "while" && l.size() > 5) pilha.push_back({"while", n});
        else if (palavra == "if" && l.size() > 2) pilha.push_back({"if", n});
        else if (l == "try") pilha.push_back({"try", n});
        else if (palavra == "switch" && l.size() > 6) pilha.push_back({"switch", n});
        else if (l == "do") pilha.push_back({"do", n});
        else if (palavra == "until") {
            if (topo == "do") pilha.pop_back();
            else problemas.push_back({n, "until sem do"});
        } else if (palavra == "elif" || palavra == "else") {
            if (topo != "if") problemas.push_back({n, palavra + " sem if"});
        } else if (palavra == "catch") {
            if (topo != "try") problemas.push_back({n, "catch sem try"});
        } else if (palavra == "case" || palavra == "default") {
            if (topo != "switch") problemas.push_back({n, palavra + " sem switch"});
        } else if (fecho.count(l)) {
            const std::string& esperado = fecho.at(l);
            if (topo == esperado) {
                pilha.pop_back();
            } else if (pilha.empty()) {
                problemas.push_back({n, l + " sem " + esperado});
            } else {
                problemas.push_back({n, l + " não corresponde ao " + topo + " aberto na linha " + std::to_string(pilha.back().linha)});
                for (int k = static_cast<int>(pilha.size()) - 1; k >= 0; --k) {
                    if (pilha[k].tipo == esperado) {
                        pilha.erase(pilha.begin() + k, pilha.end());
                        break;
                    }
                }
            }
        }
    }

    for (const auto& b : pilha) {
        std::string f = (b.tipo == "do") ? "until" : ("end" + b.tipo);
        problemas.push_back({b.linha, b.tipo + " sem " + f});
    }
    std::sort(problemas.begin(), problemas.end(), [](const ProblemaValidacao& a, const ProblemaValidacao& b) {
        return a.linha < b.linha;
    });
    return problemas;
}

namespace {

struct FuncaoDef {
    std::vector<std::string> params;
    std::vector<std::string> corpo;
    int linha_inicio = 1;
    std::string ficheiro;
};

struct QuadroFuncao {
    MapaOrdenado<BrainValor> antes;
    std::unordered_set<std::string> globais;
    std::vector<std::string> params;
};

struct InterpretadorBrain {
    RuntimeContext rt;
    OpcoesExecucao opts;
    std::ostringstream saida_buf;
    std::string pendente_linha;
    size_t idx_entrada = 0;

    MapaOrdenado<BrainValor> variaveis;
    std::unordered_map<std::string, FuncaoDef> funcoes;
    std::vector<QuadroFuncao> quadros;
    std::vector<std::string> pilha_funcoes;
    std::vector<std::string> contexto_ficheiro;
    std::unordered_set<std::string> modulos_importados;

    int linha_atual = 0;
    int profundidade_funcoes = 0;
    int profundidade_ciclos = 0;
    int profundidade_importacao = 0;
    int capturas = 0;
    int contador_erros = 0;
    int64_t limite_ciclos = LIMITE_CICLOS_PADRAO;

    bool tem_prazo = false;
    std::chrono::steady_clock::time_point prazo;
    std::string motivo_parada;

    explicit InterpretadorBrain(const OpcoesExecucao& o) : opts(o) {
        if (!opts.pasta_base.empty()) {
            rt.pasta_brain = opts.pasta_base;
            rt.pasta_dados = (fs::path(opts.pasta_base) / "dados").string();
        }
        if (opts.limite_segundos > 0.0) {
            tem_prazo = true;
            prazo = std::chrono::steady_clock::now() +
                    std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                        std::chrono::duration<double>(opts.limite_segundos));
        }
    }

    void escrever_saida(const std::string& texto) {
        saida_buf << texto;
        if (opts.saida_fn) {
            pendente_linha += texto;
            size_t pos;
            while ((pos = pendente_linha.find('\n')) != std::string::npos) {
                opts.saida_fn(pendente_linha.substr(0, pos));
                pendente_linha.erase(0, pos + 1);
            }
        }
    }

    void escrever_linha(const std::string& texto = "") {
        escrever_saida(texto + "\n");
    }

    void fechar_saida() {
        if (opts.saida_fn && !pendente_linha.empty()) {
            opts.saida_fn(pendente_linha);
            pendente_linha.clear();
        }
    }

    void verificar_parar() {
        if (tem_prazo && std::chrono::steady_clock::now() > prazo) {
            throw ProgramaParado("limite de tempo excedido");
        }
        if (opts.parar != nullptr && opts.parar->load()) {
            throw ProgramaParado("pedido de paragem");
        }
    }

    std::string com_linha(const std::string& msg) const {
        if (linha_atual > 0 && msg.rfind("Linha ", 0) != 0) {
            std::string onde = "Linha " + std::to_string(linha_atual);
            std::vector<std::string> partes;
            if (!contexto_ficheiro.empty() && !contexto_ficheiro.back().empty()) {
                partes.push_back(contexto_ficheiro.back());
            }
            if (!pilha_funcoes.empty()) {
                partes.push_back("função " + pilha_funcoes.back());
            }
            if (!partes.empty()) {
                onde += " (";
                for (size_t i = 0; i < partes.size(); ++i) {
                    if (i > 0) onde += ", ";
                    onde += partes[i];
                }
                onde += ")";
            }
            return onde + ": " + msg;
        }
        return msg;
    }

    void mostrar_erro(const std::string& msg) {
        if (capturas > 0) {
            std::string limpa = (msg.rfind("Erro: ", 0) == 0) ? msg.substr(6) : msg;
            throw ErroCapturado(limpa);
        }
        escrever_linha(com_linha(msg));
        if (linha_atual > 0) {
            contador_erros++;
            if (contador_erros > LIMITE_ERROS) {
                throw ErroPrograma("Programa parado: mais de " + std::to_string(LIMITE_ERROS) + " erros");
            }
        }
    }

      // --- Interpolação de Strings: "Olá {nome}" ---
    // "Olá {nome}" -> como o _interpolar do Python: {{ e }} dão { e }; {expr} sem
    // chavetas lá dentro é avaliado; o resto fica tal como está.
    std::string interpolar_texto(const std::string& raw) {
        std::string out;
        size_t i = 0;
        while (i < raw.size()) {
            if (raw.compare(i, 2, "{{") == 0) { out.push_back('{'); i += 2; continue; }
            if (raw.compare(i, 2, "}}") == 0) { out.push_back('}'); i += 2; continue; }
            if (raw[i] == '{') {
                size_t j = i + 1;
                while (j < raw.size() && raw[j] != '{' && raw[j] != '}') ++j;
                if (j < raw.size() && raw[j] == '}' && j > i + 1) {
                    BrainValor v = eval_seguro(raw.substr(i + 1, j - i - 1));
                    out += normaliza_resultado(v).to_string();
                    i = j + 1;
                    continue;
                }
            }
            out.push_back(raw[i]);
            ++i;
        }
        return out;
    }

    // --- Avaliador de expressões (segue as regras do eval_seguro do Python) ---
    // Modos: normal; "mudo" (lado não avaliado de and/or ou comparação em cadeia:
    // não faz contas mas verifica os nomes, como o Python, que valida todos os
    // nomes antes de avaliar); "verificar" (só sintaxe e nomes, sem chamadas).
    struct ExprParser {
        InterpretadorBrain& vm;
        const std::string& s;
        size_t pos = 0;
        int mudo = 0;
        bool verificar = false;
        bool checar_nomes = true;

        ExprParser(InterpretadorBrain& v, const std::string& str) : vm(v), s(str) {}

        bool ativo() const { return mudo == 0 && !verificar; }
        [[noreturn]] static void sintaxe() { throw ErroSintaxe("expressão inválida"); }
        [[noreturn]] static void tipos() { throw ErroAvaliacao("tipos incompatíveis na operação"); }

        void skip_ws() {
            while (pos < s.size()) {
                unsigned char c = static_cast<unsigned char>(s[pos]);
                if (std::isspace(c)) { ++pos; continue; }
                if (c == '#') { pos = s.size(); break; }   // comentário até ao fim
                break;
            }
        }

        bool ver(const char* t) {
            skip_ws();
            return s.compare(pos, std::strlen(t), t) == 0;
        }

        bool sinal(const char* t) {
            if (ver(t)) { pos += std::strlen(t); return true; }
            return false;
        }

        bool palavra(const char* w) {
            skip_ws();
            size_t n = std::strlen(w);
            if (s.compare(pos, n, w) != 0) return false;
            if (pos + n < s.size() && is_ident_char(s[pos + n])) return false;
            pos += n;
            return true;
        }

        bool palavra_em(const char* w, size_t p) const {
            size_t n = std::strlen(w);
            if (s.compare(p, n, w) != 0) return false;
            return !(p + n < s.size() && is_ident_char(s[p + n]));
        }

        BrainValor parse() {
            BrainValor v = parse_lista_expr();
            skip_ws();
            if (pos < s.size()) sintaxe();
            return v;
        }

        bool fim_de_grupo() {
            skip_ws();
            return pos >= s.size() || s[pos] == ')' || s[pos] == ']' || s[pos] == '}';
        }

        // a  |  a, b  |  a,   (vírgula faz um tuplo, como no Python)
        BrainValor parse_lista_expr() {
            BrainValor primeiro = parse_test();
            skip_ws();
            if (pos >= s.size() || s[pos] != ',') return primeiro;
            auto t = std::make_shared<BrainTupla>();
            t->itens.push_back(primeiro);
            while (sinal(",")) {
                if (fim_de_grupo()) break;
                t->itens.push_back(parse_test());
            }
            if (!ativo()) return BrainValor();
            return BrainValor(TuplaPtr(t));
        }

        BrainValor parse_test() {
            skip_ws();
            if (palavra_em("lambda", pos)) sintaxe();
            BrainValor v = parse_or();
            skip_ws();
            if (palavra_em("if", pos)) sintaxe();      // a if b else c não é permitido
            return v;
        }

        BrainValor parse_or() {
            BrainValor v = parse_and();
            while (palavra("or")) {
                bool curto = ativo() && v.truthy();
                if (curto) ++mudo;
                BrainValor r = parse_and();
                if (curto) --mudo;
                else if (ativo()) v = r;
            }
            return v;
        }

        BrainValor parse_and() {
            BrainValor v = parse_not();
            while (palavra("and")) {
                bool curto = ativo() && !v.truthy();
                if (curto) ++mudo;
                BrainValor r = parse_not();
                if (curto) --mudo;
                else if (ativo()) v = r;
            }
            return v;
        }

        BrainValor parse_not() {
            if (palavra("not")) {
                BrainValor v = parse_not();
                return ativo() ? BrainValor(!v.truthy()) : BrainValor();
            }
            return parse_compare();
        }

        static bool identico(const BrainValor& a, const BrainValor& b) {
            if (a.is_null() || b.is_null()) return a.is_null() && b.is_null();
            if (a.is_bool() || b.is_bool()) return a.is_bool() && b.is_bool() && a.equals(b);
            if (a.is_lista() && b.is_lista()) return std::get<ListaPtr>(a.dado) == std::get<ListaPtr>(b.dado);
            if (a.is_dict() && b.is_dict()) return std::get<DictPtr>(a.dado) == std::get<DictPtr>(b.dado);
            if (a.is_tupla() && b.is_tupla()) return std::get<TuplaPtr>(a.dado) == std::get<TuplaPtr>(b.dado);
            if (a.is_int() && b.is_int()) {
                int64_t x = std::get<int64_t>(a.dado);
                return x == std::get<int64_t>(b.dado) && x >= -5 && x <= 256;   // inteiros pequenos do Python
            }
            if (a.is_str() && b.is_str()) return a.equals(b);
            return false;
        }

        static bool contem(const BrainValor& cont, const BrainValor& item) {
            if (cont.is_str()) {
                if (!item.is_str()) tipos();
                return std::get<std::string>(cont.dado).find(std::get<std::string>(item.dado)) != std::string::npos;
            }
            if (cont.is_sequencia()) {
                for (const auto& x : cont.itens_seq()) if (x.equals(item)) return true;
                return false;
            }
            if (cont.is_dict()) return std::get<DictPtr>(cont.dado)->contains(item);
            tipos();
        }

        static bool comparar(const std::string& op, const BrainValor& a, const BrainValor& b) {
            if (op == "==") return a.equals(b);
            if (op == "!=") return !a.equals(b);
            if (op == "<") return a.less_than(b);
            if (op == ">") return b.less_than(a);
            if (op == "<=") return a.less_than(b) || a.equals(b);
            if (op == ">=") return b.less_than(a) || a.equals(b);
            if (op == "in") return contem(b, a);
            if (op == "not in") return !contem(b, a);
            if (op == "is") return identico(a, b);
            return !identico(a, b);   // is not
        }

        std::string ler_comparador() {
            skip_ws();
            if (pos >= s.size()) return "";
            for (const char* op : {"==", "!=", "<=", ">="}) {
                if (s.compare(pos, 2, op) == 0) { pos += 2; return op; }
            }
            if (s.compare(pos, 2, "<>") == 0) sintaxe();
            if (s[pos] == '<' && s.compare(pos, 2, "<<") != 0) { ++pos; return "<"; }
            if (s[pos] == '>' && s.compare(pos, 2, ">>") != 0) { ++pos; return ">"; }
            if (palavra_em("in", pos)) { pos += 2; return "in"; }
            if (palavra_em("not", pos)) {
                size_t guarda = pos;
                pos += 3;
                if (palavra("in")) return "not in";
                pos = guarda;
                sintaxe();
            }
            if (palavra_em("is", pos)) {
                pos += 2;
                if (palavra("not")) return "is not";
                return "is";
            }
            return "";
        }

        BrainValor parse_compare() {
            BrainValor esq = parse_bitor();
            bool algum = false, resultado = true;
            int mudo_extra = 0;
            while (true) {
                std::string op = ler_comparador();
                if (op.empty()) break;
                algum = true;
                BrainValor dir = parse_bitor();
                if (ativo() && !comparar(op, esq, dir)) {
                    resultado = false;
                    ++mudo;          // 1 > 2 < x: o resto da cadeia já não é avaliado
                    ++mudo_extra;
                }
                esq = dir;
            }
            mudo -= mudo_extra;
            if (!algum) return esq;
            return ativo() ? BrainValor(resultado) : BrainValor();
        }

        static int64_t int_bits(const BrainValor& v) {
            if (v.is_bool()) return std::get<bool>(v.dado) ? 1 : 0;
            if (v.is_int()) return std::get<int64_t>(v.dado);
            tipos();
        }

        static bool inteiro_bits(const BrainValor& v) { return v.is_bool() || v.is_inteiro(); }

        BrainValor bit_op(char op, const BrainValor& a, const BrainValor& b) {
            if (a.is_big() || b.is_big()) {
                if (!inteiro_bits(a) || !inteiro_bits(b)) tipos();
                return valor_inteiro(BrainBigInt::bits_op(op, big_de(a), big_de(b)));
            }
            int64_t x = int_bits(a), y = int_bits(b);
            int64_t r = op == '|' ? (x | y) : op == '^' ? (x ^ y) : (x & y);
            if (a.is_bool() && b.is_bool()) return BrainValor(r != 0);
            return BrainValor(r);
        }

        BrainValor parse_bitor() {
            BrainValor v = parse_bitxor();
            while (true) {
                skip_ws();
                if (pos < s.size() && s[pos] == '|' && s.compare(pos, 2, "||") != 0) {
                    ++pos;
                    BrainValor r = parse_bitxor();
                    if (ativo()) v = bit_op('|', v, r);
                } else break;
            }
            return v;
        }

        BrainValor parse_bitxor() {
            BrainValor v = parse_bitand();
            while (sinal("^")) {
                BrainValor r = parse_bitand();
                if (ativo()) v = bit_op('^', v, r);
            }
            return v;
        }

        BrainValor parse_bitand() {
            BrainValor v = parse_shift();
            while (true) {
                skip_ws();
                if (pos < s.size() && s[pos] == '&' && s.compare(pos, 2, "&&") != 0) {
                    ++pos;
                    BrainValor r = parse_shift();
                    if (ativo()) v = bit_op('&', v, r);
                } else break;
            }
            return v;
        }

        static BrainValor deslocar(bool esquerda, const BrainValor& a, const BrainValor& b) {
            if (!inteiro_bits(a) || !inteiro_bits(b)) tipos();
            if (b.is_big()) {
                if (b.big().neg) throw ErroSintaxe("negative shift count");
                if (!esquerda) return BrainValor(int64_t{(a.is_big() ? a.big().neg : int_bits(a) < 0) ? -1 : 0});
                if (a.is_big() || int_bits(a) != 0) throw ErroAvaliacao("número demasiado grande");
                return BrainValor(int64_t{0});
            }
            int64_t n = int_bits(b);
            if (n < 0) throw ErroSintaxe("negative shift count");
            if (a.is_big()) {
                BrainBigInt x = a.big();
                return valor_inteiro(esquerda ? BrainBigInt::shl(x, static_cast<uint64_t>(n)) : BrainBigInt::shr(x, static_cast<uint64_t>(n)));
            }
            int64_t x = int_bits(a);
            if (!esquerda) {
                if (n >= 63) return BrainValor(int64_t{x < 0 ? -1 : 0});
                return BrainValor(x >> n);
            }
            if (x == 0) return BrainValor(int64_t{0});
            if (n < 63) {
                int64_t r = static_cast<int64_t>(static_cast<uint64_t>(x) << n);
                if ((r >> n) == x) return BrainValor(r);
            }
            return valor_inteiro(BrainBigInt::shl(BrainBigInt::de_i64(x), static_cast<uint64_t>(n)));
        }

        BrainValor parse_shift() {
            BrainValor v = parse_add();
            while (true) {
                if (sinal("<<")) { BrainValor r = parse_add(); if (ativo()) v = deslocar(true, v, r); }
                else if (sinal(">>")) { BrainValor r = parse_add(); if (ativo()) v = deslocar(false, v, r); }
                else break;
            }
            return v;
        }

        BrainValor parse_add() {
            BrainValor v = parse_mul();
            while (true) {
                skip_ws();
                if (pos < s.size() && s[pos] == '+') {
                    ++pos;
                    BrainValor r = parse_mul();
                    if (ativo()) v = op_somar(v, r);
                } else if (pos < s.size() && s[pos] == '-') {
                    ++pos;
                    BrainValor r = parse_mul();
                    if (ativo()) v = op_sub(v, r);
                } else break;
            }
            return v;
        }

        BrainValor parse_mul() {
            BrainValor v = parse_unary();
            while (true) {
                skip_ws();
                if (pos >= s.size()) break;
                if (s.compare(pos, 2, "//") == 0) {
                    pos += 2;
                    BrainValor r = parse_unary();
                    if (ativo()) v = op_div_int(v, r);
                } else if (s[pos] == '*' && s.compare(pos, 2, "**") != 0) {
                    ++pos;
                    BrainValor r = parse_unary();
                    if (ativo()) v = op_mult(v, r);
                } else if (s[pos] == '/') {
                    ++pos;
                    BrainValor r = parse_unary();
                    if (ativo()) v = op_div(v, r);
                } else if (s[pos] == '%') {
                    ++pos;
                    BrainValor r = parse_unary();
                    if (ativo()) v = op_mod(v, r);
                } else if (s[pos] == '@') {
                    ++pos;
                    parse_unary();
                    if (ativo()) tipos();
                } else break;
            }
            return v;
        }

        BrainValor parse_unary() {
            skip_ws();
            if (pos < s.size() && (s[pos] == '-' || s[pos] == '+' || s[pos] == '~')) {
                char op = s[pos++];
                BrainValor v = parse_unary();
                if (!ativo()) return BrainValor();
                if (op == '~') {
                    if (v.is_big()) return valor_inteiro(BrainBigInt::subtrair(v.big().negado(), BrainBigInt::de_i64(1)));
                    return BrainValor(~int_bits(v));
                }
                BrainValor n = num_de_bool(v);
                if (!n.is_num()) tipos();
                if (op == '+') return n;
                if (n.is_int()) {
                    int64_t x = std::get<int64_t>(n.dado);
                    if (x == INT64_MIN) return valor_inteiro(BrainBigInt::de_i64(x).negado());
                    return BrainValor(-x);
                }
                if (n.is_big()) return valor_inteiro(n.big().negado());
                return BrainValor(-std::get<double>(n.dado));
            }
            return parse_power();
        }

        BrainValor parse_power() {
            BrainValor base = parse_postfix();
            if (sinal("**")) {
                BrainValor e = parse_unary();
                if (ativo()) return op_pot(base, e);
                return BrainValor();
            }
            return base;
        }

        // índice de lista/texto: inteiro (ou True/False), como no Python
        static int64_t indice(const BrainValor& v) {
            if (v.is_bool()) return std::get<bool>(v.dado) ? 1 : 0;
            if (v.is_int()) return std::get<int64_t>(v.dado);
            if (v.is_big()) throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
            tipos();
        }

        static int64_t indice_fatia(const BrainValor& v, bool tem, int64_t padrao) {
            if (!tem || v.is_null()) return padrao;
            return indice(v);
        }

        static std::vector<int64_t> posicoes_fatia(int64_t n, bool t1, const BrainValor& v1, bool t2, const BrainValor& v2, bool t3, const BrainValor& v3) {
            int64_t passo = indice_fatia(v3, t3, 1);
            if (passo == 0) throw ErroSintaxe("slice step cannot be zero");
            auto ajustar = [&](bool tem, const BrainValor& v, int64_t padrao) {
                if (!tem || v.is_null()) return padrao;
                int64_t i = indice(v);
                if (i < 0) {
                    i += n;
                    if (i < 0) i = passo < 0 ? -1 : 0;
                } else if (i >= n) {
                    i = passo < 0 ? n - 1 : n;
                }
                return i;
            };
            int64_t ini = ajustar(t1, v1, passo < 0 ? n - 1 : 0);
            int64_t fim = ajustar(t2, v2, passo < 0 ? -1 : n);
            std::vector<int64_t> out;
            if (passo > 0) { for (int64_t i = ini; i < fim; i += passo) out.push_back(i); }
            else { for (int64_t i = ini; i > fim; i += passo) out.push_back(i); }
            return out;
        }

        BrainValor parse_postfix() {
            BrainValor val = parse_primary();
            while (true) {
                skip_ws();
                if (pos >= s.size()) break;
                if (s[pos] == '(' || s[pos] == '.') sintaxe();   // chamadas/atributos do Python não são permitidos
                if (s[pos] != '[') break;
                ++pos;
                bool fatia = false;
                BrainValor partes[3];
                bool tem[3] = {false, false, false};
                int k = 0;
                skip_ws();
                if (pos < s.size() && s[pos] != ':') { partes[0] = parse_lista_expr(); tem[0] = true; }
                while (true) {
                    skip_ws();
                    if (pos < s.size() && s[pos] == ':' && k < 2) {
                        fatia = true;
                        ++pos;
                        ++k;
                        skip_ws();
                        if (pos < s.size() && s[pos] != ':' && s[pos] != ']') { partes[k] = parse_test(); tem[k] = true; }
                        continue;
                    }
                    break;
                }
                if (!sinal("]")) sintaxe();
                if (!fatia && !tem[0]) sintaxe();
                if (!ativo()) { val = BrainValor(); continue; }

                if (fatia) {
                    if (val.is_str()) {
                        const std::u32string str = utf8_para_u32(std::get<std::string>(val.dado));
                        std::u32string out;
                        for (int64_t i : posicoes_fatia(static_cast<int64_t>(str.size()), tem[0], partes[0], tem[1], partes[1], tem[2], partes[2])) out.push_back(str[static_cast<size_t>(i)]);
                        val = BrainValor(u32_para_utf8(out));
                    } else if (val.is_sequencia()) {
                        const auto& l = val.itens_seq();
                        BrainLista out;
                        for (int64_t i : posicoes_fatia(static_cast<int64_t>(l.size()), tem[0], partes[0], tem[1], partes[1], tem[2], partes[2])) out.push_back(l[static_cast<size_t>(i)]);
                        if (val.is_tupla()) {
                            auto t = std::make_shared<BrainTupla>();
                            t->itens = std::move(out);
                            val = BrainValor(TuplaPtr(t));
                        } else {
                            val = BrainValor(std::make_shared<BrainLista>(std::move(out)));
                        }
                    } else {
                        tipos();
                    }
                    continue;
                }
                const BrainValor& idx = partes[0];
                if (val.is_dict()) {
                    const BrainValor* pv = std::get<DictPtr>(val.dado)->get_ptr(idx);
                    if (pv == nullptr) throw ErroAvaliacao("a chave " + idx.to_string(true) + " não existe");
                    val = *pv;
                } else if (val.is_str()) {
                    const std::u32string str = utf8_para_u32(std::get<std::string>(val.dado));
                    int64_t i = indice(idx);
                    if (i < 0) i += static_cast<int64_t>(str.size());
                    if (i < 0 || i >= static_cast<int64_t>(str.size())) throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
                    val = BrainValor(u32_para_utf8(std::u32string(1, str[static_cast<size_t>(i)])));
                } else if (val.is_sequencia()) {
                    const auto& l = val.itens_seq();
                    int64_t i = indice(idx);
                    if (i < 0) i += static_cast<int64_t>(l.size());
                    if (i < 0 || i >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
                    BrainValor copia = l[static_cast<size_t>(i)];
                    val = copia;
                } else {
                    tipos();
                }
            }
            return val;
        }

        static void utf8_push(std::string& out, uint32_t cp) {
            out += u32_para_utf8(std::u32string(1, static_cast<char32_t>(cp)));
        }

        // um literal de texto, com os escapes do Python ("\n", "\t", "\x41", "\u00e9"...)
        std::string ler_texto(bool cru) {
            char aspa = s[pos++];
            std::string out;
            while (true) {
                if (pos >= s.size()) sintaxe();
                char c = s[pos];
                if (c == aspa) { ++pos; break; }
                if (c != '\\') { out.push_back(c); ++pos; continue; }
                if (pos + 1 >= s.size()) sintaxe();
                char nx = s[pos + 1];
                if (cru) { out.push_back('\\'); out.push_back(nx); pos += 2; continue; }
                pos += 2;
                switch (nx) {
                    case 'n': out.push_back('\n'); break;
                    case 't': out.push_back('\t'); break;
                    case 'r': out.push_back('\r'); break;
                    case '\\': out.push_back('\\'); break;
                    case '\'': out.push_back('\''); break;
                    case '"': out.push_back('"'); break;
                    case 'a': out.push_back('\a'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'v': out.push_back('\v'); break;
                    case 'x': case 'u': case 'U': {
                        size_t n = nx == 'x' ? 2 : nx == 'u' ? 4 : 8;
                        if (pos + n > s.size()) sintaxe();
                        uint32_t cp = 0;
                        for (size_t i = 0; i < n; ++i) {
                            char h = s[pos + i];
                            if (!std::isxdigit(static_cast<unsigned char>(h))) sintaxe();
                            cp = cp * 16 + static_cast<uint32_t>(std::isdigit(static_cast<unsigned char>(h)) ? h - '0' : (std::tolower(h) - 'a' + 10));
                        }
                        if (cp > 0x10FFFF) sintaxe();
                        pos += n;
                        utf8_push(out, cp);
                        break;
                    }
                    default:
                        if (nx >= '0' && nx <= '7') {
                            uint32_t cp = static_cast<uint32_t>(nx - '0');
                            for (int i = 0; i < 2 && pos < s.size() && s[pos] >= '0' && s[pos] <= '7'; ++i) cp = cp * 8 + static_cast<uint32_t>(s[pos++] - '0');
                            utf8_push(out, cp);
                        } else {
                            out.push_back('\\');   // escape desconhecido fica tal como está
                            out.push_back(nx);
                        }
                }
            }
            return out;
        }

        // prefixo de texto (r"..", u"..") seguido de aspas?
        bool prefixo_texto(size_t& tam, bool& cru) const {
            size_t i = pos;
            std::string p;
            while (i < s.size() && std::isalpha(static_cast<unsigned char>(s[i])) && p.size() < 3) p.push_back(static_cast<char>(std::tolower(s[i++])));
            if (i >= s.size() || (s[i] != '"' && s[i] != '\'')) return false;
            if (p == "r" || p == "u") { tam = p.size(); cru = p == "r"; return true; }
            if (p == "f" || p == "b" || p == "rb" || p == "br" || p == "fr" || p == "rf") sintaxe();
            return false;
        }

        BrainValor parse_texto() {
            std::string out;
            while (true) {
                skip_ws();
                if (pos >= s.size()) break;
                bool cru = false;
                size_t tam = 0;
                if (s[pos] == '"' || s[pos] == '\'') {
                    out += ler_texto(false);
                } else if (std::isalpha(static_cast<unsigned char>(s[pos])) && prefixo_texto(tam, cru)) {
                    pos += tam;
                    out += ler_texto(cru);
                } else {
                    break;
                }
            }
            if (!ativo()) return BrainValor();
            if (out.find('{') != std::string::npos || out.find('}') != std::string::npos) {
                return BrainValor(vm.interpolar_texto(out));
            }
            return BrainValor(out);
        }

        static int valor_digito(char c) {
            if (std::isdigit(static_cast<unsigned char>(c))) return c - '0';
            if (std::isalpha(static_cast<unsigned char>(c))) return std::tolower(c) - 'a' + 10;
            return 99;
        }

        BrainValor parse_numero() {
            size_t ini = pos;
            if (s[pos] == '0' && pos + 1 < s.size() && std::strchr("xXoObB", s[pos + 1]) != nullptr) {
                int base = std::tolower(s[pos + 1]) == 'x' ? 16 : std::tolower(s[pos + 1]) == 'o' ? 8 : 2;
                pos += 2;
                std::string dig;
                while (pos < s.size()) {
                    char c = s[pos];
                    if (c == '_' && pos + 1 < s.size() && valor_digito(s[pos + 1]) < base) { ++pos; continue; }
                    int d = valor_digito(c);
                    if (d >= base) break;
                    dig.push_back(c);
                    ++pos;
                }
                if (dig.empty() || (pos < s.size() && is_ident_char(s[pos]))) sintaxe();
                BrainBigInt b;
                BrainBigInt::de_texto_base(dig, base, b);
                return valor_inteiro(std::move(b));
            }
            std::string limpo;
            auto ler_digitos = [&]() {
                bool algum = false;
                while (pos < s.size()) {
                    if (std::isdigit(static_cast<unsigned char>(s[pos]))) { limpo.push_back(s[pos++]); algum = true; }
                    else if (s[pos] == '_' && algum && pos + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[pos + 1]))) ++pos;
                    else break;
                }
                return algum;
            };
            bool tem_int = ler_digitos();
            bool decimal = false;
            if (pos < s.size() && s[pos] == '.') {
                decimal = true;
                limpo.push_back('.');
                ++pos;
                bool tem_frac = ler_digitos();
                if (!tem_int && !tem_frac) sintaxe();
            }
            if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
                size_t guarda = pos;
                std::string guarda_l = limpo;
                limpo.push_back('e');
                ++pos;
                if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) limpo.push_back(s[pos++]);
                if (!ler_digitos()) { pos = guarda; limpo = guarda_l; sintaxe(); }
                decimal = true;
            }
            if (pos < s.size() && (s[pos] == 'j' || s[pos] == 'J')) throw ErroAvaliacao("números complexos não são suportados");
            if (pos < s.size() && is_ident_char(s[pos])) sintaxe();
            if (decimal) return BrainValor(std::strtod(limpo.c_str(), nullptr));
            if (limpo.size() > 1 && limpo[0] == '0' && limpo.find_first_not_of('0') != std::string::npos) sintaxe();   // 007
            (void)ini;
            if (limpo.size() <= 18) return BrainValor(static_cast<int64_t>(std::strtoll(limpo.c_str(), nullptr, 10)));
            return valor_inteiro(BrainBigInt::de_decimal(limpo));
        }

        // texto entre parênteses de uma chamada: devolve o interior e avança
        std::string ler_parenteses() {
            size_t p_ini = pos + 1;
            int niv = 1;
            bool asp = false;
            ++pos;
            while (pos < s.size()) {
                char c = s[pos];
                if (c == '"') asp = !asp;
                else if (!asp) {
                    if (c == '(') niv++;
                    else if (c == ')' && --niv == 0) break;
                }
                ++pos;
            }
            if (niv != 0) throw ErroAvaliacao("falta fechar um parêntese");
            std::string inner = s.substr(p_ini, pos - p_ini);
            ++pos;
            return inner;
        }

        static bool texto_simples(const std::string& a) {
            return a.size() >= 2 && a.front() == '"' && a.back() == '"' && a.substr(1, a.size() - 2).find('"') == std::string::npos;
        }

        BrainValor parse_primary() {
            skip_ws();
            if (pos >= s.size()) sintaxe();
            char c = s[pos];

            if (c == '(') {
                ++pos;
                if (sinal(")")) {
                    if (!ativo()) return BrainValor();
                    return BrainValor(TuplaPtr(std::make_shared<BrainTupla>()));
                }
                BrainValor v = parse_lista_expr();
                if (!sinal(")")) sintaxe();
                return v;
            }

            if (c == '[') {
                ++pos;
                auto lista = std::make_shared<BrainLista>();
                while (!fim_de_grupo()) {
                    lista->push_back(parse_test());
                    if (!sinal(",")) break;
                }
                if (!sinal("]")) sintaxe();
                if (!ativo()) return BrainValor();
                return BrainValor(lista);
            }

            if (c == '{') {
                ++pos;
                auto dict = std::make_shared<BrainDict>();
                while (!fim_de_grupo()) {
                    BrainValor k = parse_test();
                    if (!sinal(":")) sintaxe();   // {1, 2} (conjunto) não é permitido
                    BrainValor v = parse_test();
                    if (ativo()) dict->set(k, v);
                    if (!sinal(",")) break;
                }
                if (!sinal("}")) sintaxe();
                if (!ativo()) return BrainValor();
                return BrainValor(dict);
            }

            if (c == '"' || c == '\'') return parse_texto();

            if (std::isdigit(static_cast<unsigned char>(c)) ||
                (c == '.' && pos + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[pos + 1])))) {
                return parse_numero();
            }

            if (is_ident_start(c)) {
                size_t tam = 0;
                bool cru = false;
                if (std::isalpha(static_cast<unsigned char>(c)) && prefixo_texto(tam, cru)) return parse_texto();
                size_t start = pos;
                while (pos < s.size() && is_ident_char(s[pos])) ++pos;
                std::string id = s.substr(start, pos - start);

                if (id == "True") return ativo() ? BrainValor(true) : BrainValor();
                if (id == "False") return ativo() ? BrainValor(false) : BrainValor();
                if (id == "None") return BrainValor();

                static const std::unordered_set<std::string> RESERVADAS = {
                    "and", "or", "not", "in", "is", "if", "else", "elif", "lambda", "for", "while", "def", "class",
                    "return", "import", "from", "as", "with", "yield", "pass", "break", "continue", "del", "global",
                    "nonlocal", "assert", "try", "except", "finally", "raise", "async", "await"};
                if (RESERVADAS.count(id)) sintaxe();

                size_t p_call = pos, fn_start = 0;
                bool e_chamada = false;
                if (id == "call" && p_call < s.size() && std::isspace(static_cast<unsigned char>(s[p_call]))) {
                    while (p_call < s.size() && std::isspace(static_cast<unsigned char>(s[p_call]))) ++p_call;
                    fn_start = p_call;
                    while (p_call < s.size() && is_ident_char(s[p_call])) ++p_call;
                    e_chamada = p_call > fn_start && p_call < s.size() && s[p_call] == '(';
                }
                if (e_chamada) {
                    // call nome(args): como no Python, a chamada é feita mesmo num lado não avaliado
                    size_t p = p_call;
                    std::string fn_nome = s.substr(fn_start, p - fn_start);
                    pos = p;
                    std::string inner = ler_parenteses();
                    if (verificar) return BrainValor();
                    auto res = vm.chamar_funcao(fn_nome + "(" + inner + ")");
                    if (!res.first) throw ErroAvaliacao("", true);
                    if (res.second.is_null()) {
                        vm.mostrar_erro("Erro: A função não devolveu nenhum valor (falta return)");
                        throw ErroAvaliacao("", true);
                    }
                    return res.second;
                }

                static const std::unordered_set<std::string> LIBS = {"lista", "texto", "converter", "aleatorio", "ficheiro", "dicionario"};
                if (LIBS.count(id) && pos < s.size() && s[pos] == '.') {
                    size_t p = pos + 1, sub_start = p;
                    while (p < s.size() && is_ident_char(s[p])) ++p;
                    if (p > sub_start && p < s.size() && s[p] == '(') {
                        std::string sub = s.substr(sub_start, p - sub_start);
                        pos = p;
                        std::string inner = ler_parenteses();
                        if (verificar) return BrainValor();
                        // como texto_biblioteca do Python: lista.add(l, 1 + 1) -> lista.add l (1 + 1)
                        std::string texto = id + "." + sub;
                        for (const auto& a0 : dividir_topo(inner, ',')) {
                            std::string a = trim(a0);
                            texto += " " + ((texto_simples(a) || is_valid_ident(a)) ? a : "(" + a + ")");
                        }
                        auto r = vm.executar_biblioteca_linha(texto);
                        if (!r.ok) throw ErroAvaliacao("", true);
                        if (!r.tem_valor) {
                            vm.mostrar_erro("Erro: este comando não devolve nenhum valor");
                            throw ErroAvaliacao("", true);
                        }
                        return r.valor;
                    }
                }

                {
                    size_t p = pos;
                    while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p;
                    if (p < s.size() && s[p] == '(') sintaxe();   // abs(1): funções do Python não são permitidas
                }
                auto it = vm.variaveis.find(id);
                if (it == vm.variaveis.end()) {
                    if (!checar_nomes) return BrainValor();
                    throw ErroAvaliacao("a variável '" + id + "' não existe");
                }
                if (!ativo()) return BrainValor();
                return it->second;
            }

            sintaxe();
        }
    };

    // int(x) do Python (for i = "3" to 5, for i = 2.9 to 5...)
    static int64_t int_python(const BrainValor& v) {
        if (v.is_bool()) return std::get<bool>(v.dado) ? 1 : 0;
        if (v.is_int()) return std::get<int64_t>(v.dado);
        if (v.is_float()) {
            double d = std::get<double>(v.dado);
            if (std::isnan(d) || std::isinf(d) || std::fabs(d) >= 9.2e18) throw ErroSintaxe("int");
            return static_cast<int64_t>(d);
        }
        if (v.is_str()) {
            int64_t r;
            if (py_int_texto(std::get<std::string>(v.dado), r)) return r;
        }
        throw ErroSintaxe("int");
    }

    BrainValor eval_seguro(const std::string& expr) {
        std::string norm = normalizar_linha(trim(expr));
        ExprParser p(*this, norm);
        try {
            return p.parse();
        } catch (const ErroAvaliacao& e) {
            if (e.mostrada) throw;
            // O Python primeiro valida a sintaxe e os nomes e só depois calcula:
            // se a expressão estiver mal escrita, esse erro tem prioridade.
            ExprParser v(*this, norm);
            v.verificar = true;
            v.checar_nomes = false;
            v.parse();              // 1.º a sintaxe
            ExprParser n(*this, norm);
            n.verificar = true;
            n.parse();              // 2.º os nomes
            throw;
        }
    }

    BrainValor avaliar_expressao(const std::string& expr) {
        try {
            return eval_seguro(expr);
        } catch (const ErroAvaliacao&) {
            throw;
        } catch (const ErroSintaxe&) {
            return BrainValor(trim(expr));
        }
    }

    // --- Atribuições por Posição e Operadores Compostos ---
    struct AlvoAtrib {
        std::string nome;
        std::vector<std::string> idxs;
        bool valido = false;
    };

    AlvoAtrib analisar_alvo(const std::string& t) const {
        AlvoAtrib res;
        size_t i = 0;
        while (i < t.size() && is_ident_char(t[i])) ++i;
        if (i == 0 || !is_ident_start(t[0])) return res;
        res.nome = t.substr(0, i);
        std::string resto = trim(t.substr(i));
        while (!resto.empty()) {
            if (resto[0] != '[') return AlvoAtrib{};
            int nivel = 0;
            bool aspas = false;
            size_t k = std::string::npos;
            for (size_t pos = 0; pos < resto.size(); ++pos) {
                char c = resto[pos];
                if (c == '"' && (pos == 0 || resto[pos - 1] != '\\')) aspas = !aspas;
                else if (!aspas) {
                    if (c == '[') nivel++;
                    else if (c == ']') {
                        nivel--;
                        if (nivel == 0) { k = pos; break; }
                    }
                }
            }
            if (k == std::string::npos) return AlvoAtrib{};
            std::string inner = trim(resto.substr(1, k - 1));
            if (inner.empty()) return AlvoAtrib{};
            res.idxs.push_back(inner);
            resto = trim(resto.substr(k + 1));
        }
        res.valido = true;
        return res;
    }

    struct InfoAtrib {
        std::string alvo;
        std::string op;
        std::string valor;
        bool ok = false;
    };

    InfoAtrib dividir_atribuicao(const std::string& linha) const {
        bool aspas = false;
        int nivel = 0;
        for (size_t i = 0; i < linha.size(); ++i) {
            char c = linha[i];
            if (c == '"' && (i == 0 || linha[i - 1] != '\\')) { aspas = !aspas; continue; }
            if (aspas) continue;
            if (c == '(' || c == '[' || c == '{') nivel++;
            else if (c == ')' || c == ']' || c == '}') nivel--;
            else if (c == '=' && nivel == 0) {
                if ((i + 1 < linha.size() && linha[i + 1] == '=') ||
                    (i > 0 && (linha[i - 1] == '!' || linha[i - 1] == '<' || linha[i - 1] == '>' || linha[i - 1] == '='))) {
                    return {};
                }
                std::string esq = linha.substr(0, i);
                std::string op;
                if (esq.size() >= 2 && (esq.substr(esq.size() - 2) == "//" || esq.substr(esq.size() - 2) == "**")) {
                    op = esq.substr(esq.size() - 2);
                    esq.erase(esq.size() - 2);
                } else if (!esq.empty() && std::string("+-*/%").find(esq.back()) != std::string::npos) {
                    op = std::string(1, esq.back());
                    esq.pop_back();
                }
                std::string alvo = trim(esq);
                std::string valor = trim(linha.substr(i + 1));
                if (valor.empty() || !analisar_alvo(alvo).valido) return {};
                return {alvo, op, valor, true};
            }
        }
        return {};
    }

    void atribuir(const std::string& alvo, const BrainValor& v) {
        AlvoAtrib a = analisar_alvo(alvo);
        if (a.idxs.empty()) {
            variaveis[a.nome] = v;
            return;
        }
        auto it = variaveis.find(a.nome);
        if (it == variaveis.end()) throw ErroAvaliacao("a variável '" + a.nome + "' não existe");
        // como no Python: cont = cont[i] ... ; cont[último] = v
        auto posicao = [](const BrainValor& idx) -> int64_t {
            if (idx.is_bool()) return std::get<bool>(idx.dado) ? 1 : 0;
            if (idx.is_int()) return std::get<int64_t>(idx.dado);
            if (idx.is_big()) throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
            throw ErroAvaliacao("posição inválida");
        };
        auto chave_ok = [](const BrainValor& k) {
            try { (void)chave_hash(k); } catch (const ErroAvaliacao&) { throw ErroAvaliacao("posição inválida"); }
        };
        BrainValor atual = it->second;   // partilha as listas/dicionários (são ponteiros)
        BrainValor* cont = &it->second;
        for (size_t k = 0; k + 1 < a.idxs.size(); ++k) {
            BrainValor idx = eval_seguro(a.idxs[k]);
            if (cont->is_sequencia() && !cont->is_str()) {
                bool lista = cont->is_lista();
                const BrainLista& l = cont->itens_seq();
                int64_t p = posicao(idx);
                if (p < 0) p += static_cast<int64_t>(l.size());
                if (p < 0 || p >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição fora do intervalo da lista");
                if (lista) cont = &std::get<ListaPtr>(cont->dado)->at(static_cast<size_t>(p));
                else { atual = l[static_cast<size_t>(p)]; cont = &atual; }
            } else if (cont->is_str()) {
                const std::u32string str = utf8_para_u32(std::get<std::string>(cont->dado));
                int64_t p = posicao(idx);
                if (p < 0) p += static_cast<int64_t>(str.size());
                if (p < 0 || p >= static_cast<int64_t>(str.size())) throw ErroAvaliacao("posição fora do intervalo da lista");
                atual = BrainValor(u32_para_utf8(std::u32string(1, str[static_cast<size_t>(p)])));
                cont = &atual;
            } else if (cont->is_dict()) {
                chave_ok(idx);
                BrainValor* dv = std::get<DictPtr>(cont->dado)->get_mut(idx);
                if (dv == nullptr) throw ErroAvaliacao("a chave " + idx.to_string(true) + " não existe");
                cont = dv;
            } else {
                throw ErroAvaliacao("posição inválida");
            }
        }
        BrainValor ultimo = eval_seguro(a.idxs.back());
        if (cont->is_str()) throw ErroAvaliacao("um texto não se altera por posição (use texto.trocar)");
        if (cont->is_lista()) {
            auto& l = *std::get<ListaPtr>(cont->dado);
            int64_t p = posicao(ultimo);
            if (p < 0) p += static_cast<int64_t>(l.size());
            if (p < 0 || p >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição fora do intervalo da lista");
            l[static_cast<size_t>(p)] = v;
        } else if (cont->is_dict()) {
            chave_ok(ultimo);
            std::get<DictPtr>(cont->dado)->set(ultimo, v);
        } else {
            throw ErroAvaliacao("'" + a.nome + "' não permite alterar por posição");
        }
    }

    BrainValor operar_composto(const std::string& op, const BrainValor& a, const BrainValor& b) const {
        if (op == "+")  return op_somar(a, b);
        if (op == "-")  return op_sub(a, b);
        if (op == "*")  return op_mult(a, b);
        if (op == "/")  return normaliza_resultado(op_div(a, b));
        if (op == "//") return op_div_int(a, b);
        if (op == "%")  return op_mod(a, b);
        if (op == "**") return op_pot(a, b);
        throw ErroAvaliacao("operador desconhecido: " + op);
    }

    BrainValor valor_argumento(const std::string& token) {
        std::string t = trim(token);
        if (t.size() >= 2 && t.front() == '"' && t.back() == '"') {
            if (e_literal_simples(t) && (t.find('{') != std::string::npos || t.find('}') != std::string::npos)) return eval_seguro(t);
            return BrainValor(t.substr(1, t.size() - 2));
        }
        return avaliar_expressao(t);
    }

    struct ResLibExec {
        bool ok = false;
        BrainValor valor;
        bool tem_valor = false;
        bool mostrar_direto = false;
    };

    // "(a, b)" é um só grupo; "(1) (100)" são dois argumentos separados
    static bool parenteses_unico_grupo(const std::string& t) {
        int niv = 0;
        bool asp = false;
        for (size_t i = 0; i < t.size(); ++i) {
            char c = t[i];
            if (c == '"') asp = !asp;
            else if (!asp) {
                if (c == '(') ++niv;
                else if (c == ')' && --niv == 0) return i + 1 == t.size();
            }
        }
        return false;
    }

    ResLibExec executar_biblioteca_linha(const std::string& texto) {
        std::string s = trim(texto);
        size_t dot = s.find('.');
        if (dot == std::string::npos) return {};
        std::string lib = s.substr(0, dot);
        size_t sp = dot + 1;
        while (sp < s.size() && is_ident_char(s[sp])) ++sp;
        std::string fn = s.substr(dot + 1, sp - (dot + 1));
        std::string resto = (sp < s.size()) ? trim(s.substr(sp)) : "";

        std::vector<std::string> raw_args;
        if (resto.size() >= 2 && resto.front() == '(' && resto.back() == ')' && parenteses_unico_grupo(resto)) {
            raw_args = dividir_topo(resto.substr(1, resto.size() - 2), ',');
        } else {
            raw_args = dividir_topo(resto);
        }

        try {
            static const std::unordered_set<std::string> LISTA_ALTERA = {
                "add", "inserir", "remover", "tirar", "ordenar", "inverter", "limpar"};
            if ((lib == "lista" && LISTA_ALTERA.count(fn)) || (lib == "aleatorio" && fn == "misturar")) {
                if (!raw_args.empty() && is_valid_ident(raw_args[0])) {
                    auto vit = variaveis.find(raw_args[0]);
                    if (vit == variaveis.end() || !vit->second.is_lista()) {
                        throw ErroAvaliacao("'" + raw_args[0] + "' não é uma lista (crie com " + raw_args[0] + " = [])");
                    }
                }
            }
            std::vector<BrainValor> vargs;
            // como no Python, os argumentos passam pelo cálculo de valores (2.0 -> 2)
            for (const auto& a : raw_args) vargs.push_back(valor_argumento(a));
            auto r = rt.chamar_biblioteca(lib, fn, vargs);
            return {true, r.valor, r.tem_valor, r.mostrar_direto};
        } catch (const ErroAvaliacao& e) {
            if (!e.mostrada) mostrar_erro("Erro: " + std::string(e.what()));
            return {false, BrainValor(), false, false};
        }
    }

    std::pair<bool, BrainValor> chamar_funcao(const std::string& texto) {
        std::string s = trim(texto);
        std::string nome;
        std::vector<std::string> args;

        // Forma com parênteses só quando o '(' vem colado ao nome e fecha no fim:
        //   call somar(4, 5)   -> 2 argumentos
        //   call fat (n - 1)   -> 1 argumento: (n - 1)
        //   call somar (1 + 1) x -> 2 argumentos: (1 + 1) e x
        size_t nome_fim = 0;
        while (nome_fim < s.size() && is_ident_char(s[nome_fim])) ++nome_fim;
        bool forma_parenteses = false;
        if (nome_fim > 0 && nome_fim < s.size() && s[nome_fim] == '(' && s.back() == ')') {
            int niv = 0;
            bool asp = false;
            size_t fecho = std::string::npos;
            for (size_t k = nome_fim; k < s.size(); ++k) {
                char ch = s[k];
                if (ch == '"' && (k == 0 || s[k - 1] != '\\')) asp = !asp;
                else if (!asp) {
                    if (ch == '(') niv++;
                    else if (ch == ')' && --niv == 0) { fecho = k; break; }
                }
            }
            forma_parenteses = (fecho == s.size() - 1);
        }
        if (forma_parenteses) {
            nome = s.substr(0, nome_fim);
            args = dividir_topo(s.substr(nome_fim + 1, s.size() - nome_fim - 2), ',');
        } else {
            size_t sp = 0;
            while (sp < s.size() && is_ident_char(s[sp])) ++sp;
            nome = s.substr(0, sp);
            std::string resto = (sp < s.size()) ? trim(s.substr(sp)) : "";
            for (const auto& a : dividir_topo(resto)) {
                if (a != "()") args.push_back(a);
            }
        }

        if (!is_valid_ident(nome)) {
            mostrar_erro("Erro: Use: call nome argumentos");
            return {false, BrainValor()};
        }
        auto it = funcoes.find(nome);
        if (it == funcoes.end()) {
            mostrar_erro("Erro: Função não encontrada: " + nome);
            return {false, BrainValor()};
        }
        const FuncaoDef& fdef = it->second;
        if (args.size() != fdef.params.size()) {
            mostrar_erro("Erro: A função '" + nome + "' espera " + std::to_string(fdef.params.size()) +
                         " argumento(s) e recebeu " + std::to_string(args.size()));
            return {false, BrainValor()};
        }
        if (profundidade_funcoes >= LIMITE_PROFUNDIDADE) {
            mostrar_erro("Erro: A função '" + nome + "' chama-se a si própria sem parar");
            return {false, BrainValor()};
        }

        std::vector<BrainValor> valores;
        for (const auto& a : args) valores.push_back(valor_argumento(a));

        QuadroFuncao quadro;
        quadro.antes = variaveis;
        quadro.params = fdef.params;
        for (size_t k = 0; k < fdef.params.size(); ++k) {
            variaveis[fdef.params[k]] = valores[k];
        }
        quadros.push_back(std::move(quadro));

        int ciclos_antes = profundidade_ciclos;
        profundidade_ciclos = 0;
        int linha_chamada = linha_atual;
        pilha_funcoes.push_back(nome);
        contexto_ficheiro.push_back(fdef.ficheiro);
        profundidade_funcoes++;

        BrainValor resultado;
        auto restaurar = [&]() {
            profundidade_funcoes--;
            pilha_funcoes.pop_back();
            contexto_ficheiro.pop_back();
            linha_atual = linha_chamada;
            profundidade_ciclos = ciclos_antes;
            QuadroFuncao q = std::move(quadros.back());
            quadros.pop_back();

            std::unordered_map<std::string, BrainValor> finais;
            for (const auto& g : q.globais) {
                auto vit = variaveis.find(g);
                if (vit != variaveis.end()) finais[g] = vit->second;
            }
            variaveis = std::move(q.antes);
            for (const auto& [gn, gv] : finais) {
                variaveis[gn] = gv;
                for (auto& qa : quadros) qa.antes[gn] = gv;
            }
        };

        try {
            executar_programa(fdef.corpo, fdef.linha_inicio);
        } catch (const RetornoFuncao& ret) {
            resultado = ret.valor;
        } catch (...) {
            restaurar();
            throw;
        }
        restaurar();
        return {true, resultado};
    }

    // --- Cálculo de Valores, Saída e Importação ---
    bool e_comando_cmaths(const std::string& s, std::string& cmd_out, std::vector<std::string>& args_out) const {
        std::string t = cm_canon(trim(s));
        if (t.rfind("c.maths ", 0) == 0) t = cm_canon(trim(t.substr(8)));
        if ((t == "pi" || t == "e") && variaveis.count(t) == 0) {
            cmd_out = t;
            args_out.clear();
            return true;
        }
        size_t sp = 0;
        while (sp < t.size() && is_ident_char(t[sp])) ++sp;
        if (sp == 0) return false;
        std::string cmd = t.substr(0, sp);
        if (variaveis.count(cmd) > 0) return false;
        static const std::unordered_set<std::string> CM_CMDS = {
            "potencia", "pow", "pot", "raiz", "sqrt", "sin", "cos", "tan", "sen",
            "angulo", "angulo_graus", "log10", "log", "exp", "fatorial", "fact", "abs", "modulo"
        };
        if (CM_CMDS.count(cmd) == 0) return false;
        std::string resto = trim(t.substr(sp));
        if (resto.empty() || resto[0] == '=') return false;
        cmd_out = cmd;
        if ((cmd == "potencia" || cmd == "pow" || cmd == "pot") && (resto.find('^') != std::string::npos || resto.find("**") != std::string::npos)) {
            size_t p = resto.find("**");
            size_t len = 2;
            if (p == std::string::npos) { p = resto.find('^'); len = 1; }
            args_out = {trim(resto.substr(0, p)), trim(resto.substr(p + len))};
        } else {
            args_out = dividir_topo(resto);
        }
        return true;
    }

    // true se for "nome(...)" com o parêntese colado ao nome e a fechar no fim
    static bool chamada_com_parenteses(const std::string& texto) {
        std::string s = trim(texto);
        size_t n = 0;
        while (n < s.size() && is_ident_char(s[n])) ++n;
        if (n == 0 || n >= s.size() || s[n] != '(' || s.back() != ')') return false;
        int niv = 0;
        bool asp = false;
        for (size_t k = n; k < s.size(); ++k) {
            char ch = s[k];
            if (ch == '"' && s[k - 1] != '\\') asp = !asp;
            else if (!asp) {
                if (ch == '(') niv++;
                else if (ch == ')' && --niv == 0) return k == s.size() - 1;
            }
        }
        return false;
    }

    static bool e_literal_simples(const std::string& t) {
        return t.size() >= 2 && t.front() == '"' && t.back() == '"' && t.substr(1, t.size() - 2).find('"') == std::string::npos;
    }

    std::pair<bool, BrainValor> calcular_valor(const std::string& valor_raw) {
        std::string valor = trim(valor_raw);
        if (valor.size() >= 2 && valor.front() == '"' && valor.back() == '"') {
            if (e_literal_simples(valor) && valor.find('{') == std::string::npos && valor.find('}') == std::string::npos) {
                return {true, BrainValor(valor.substr(1, valor.size() - 2))};
            }
            return {true, eval_seguro(valor)};
        }

        size_t dot = valor.find('.');
        if (dot != std::string::npos) {
            std::string lib = valor.substr(0, dot);
            if (lib == "lista" || lib == "texto" || lib == "converter" || lib == "aleatorio" || lib == "ficheiro" || lib == "dicionario") {
                size_t p_open = valor.find('(');
                if (p_open == std::string::npos) {
                    auto r = executar_biblioteca_linha(valor);
                    if (r.ok && !r.tem_valor) {
                        mostrar_erro("Erro: este comando não devolve nenhum valor");
                        return {false, BrainValor()};
                    }
                    return {r.ok, r.valor};
                }
            }
        }

        if (valor.rfind("call ", 0) == 0 && !comeca_com_chamada_colada(valor.substr(5))) {
            auto r = chamar_funcao(valor.substr(5));
            if (r.first && r.second.is_null()) {
                mostrar_erro("Erro: A função não devolveu nenhum valor (falta return)");
                return {false, BrainValor()};
            }
            return r;
        }

        std::string cm_cmd;
        std::vector<std::string> cm_args;
        if (e_comando_cmaths(valor, cm_cmd, cm_args)) {
            try {
                std::vector<BrainValor> vargs;
                for (const auto& a : cm_args) vargs.push_back(avaliar_expressao(a));
                BrainValor r = rt.executar_cmaths_valor(cm_cmd, vargs);
                if (r.is_float()) r = normaliza_resultado(r);
                return {true, r};
            } catch (const ErroAvaliacao& e) {
                mostrar_erro("Erro: " + std::string(e.what()));
                return {false, BrainValor()};
            }
        }

        // Como no Python: x = 10 / 2 guarda 5.0 (só se arredonda ao mostrar)
        return {true, avaliar_expressao(valor)};
    }

    // "nome(" com o parêntese colado: a chamada faz parte de uma expressão
    // (ex.: call dobro(4) + 1) e é tratada pelo avaliador de expressões.
    static bool comeca_com_chamada_colada(const std::string& texto) {
        std::string s = trim(texto);
        size_t n = 0;
        while (n < s.size() && is_ident_char(s[n])) ++n;
        return n > 0 && n < s.size() && s[n] == '(';
    }

    // Deteta dois operandos seguidos sem operador entre eles (erro de sintaxe
    // no Python), por exemplo: Ola mundo   |   "Ele disse "oi""
    static bool tem_operandos_adjacentes(const std::string& t) {
        static const std::unordered_set<std::string> OPS_PALAVRA = {"and", "or", "not", "in", "call"};
        bool anterior_operando = false;
        size_t i = 0;
        while (i < t.size()) {
            char c = t[i];
            if (std::isspace(static_cast<unsigned char>(c))) { ++i; continue; }
            bool operando = false;
            size_t j = i;
            if (c == '"') {
                j = i + 1;
                while (j < t.size() && !(t[j] == '"' && t[j - 1] != '\\')) ++j;
                if (j >= t.size()) return anterior_operando; // aspas por fechar
                ++j;
                operando = true;
            } else if (is_ident_start(c) || std::isdigit(static_cast<unsigned char>(c))) {
                while (j < t.size() && (is_ident_char(t[j]) || t[j] == '.')) ++j;
                std::string w = t.substr(i, j - i);
                if (OPS_PALAVRA.count(w)) { anterior_operando = false; i = j; continue; }
                operando = true;
            } else if (c == '(' || c == '[' || c == '{') {
                // grupo: salta até ao fecho correspondente
                int niv = 0;
                bool asp = false;
                while (j < t.size()) {
                    char ch = t[j];
                    if (ch == '"' && (j == 0 || t[j - 1] != '\\')) asp = !asp;
                    else if (!asp) {
                        if (ch == '(' || ch == '[' || ch == '{') niv++;
                        else if ((ch == ')' || ch == ']' || ch == '}') && --niv == 0) { ++j; break; }
                    }
                    ++j;
                }
                // a( ou a[ logo a seguir a um operando é chamada/índice, não é erro
                if (anterior_operando && (c == '(' || c == '[')) { i = j; continue; }
                operando = true;
            } else {
                anterior_operando = false;
                ++i;
                continue;
            }
            if (operando && anterior_operando) return true;
            anterior_operando = operando;
            i = j;
        }
        return false;
    }

    void imprimir_texto(const std::string& texto_raw) {
        std::string texto = trim(texto_raw);
        if (texto.rfind("call ", 0) == 0 && !comeca_com_chamada_colada(texto.substr(5))) {
            auto r = chamar_funcao(texto.substr(5));
            if (r.first && !r.second.is_null()) {
                escrever_linha(normaliza_resultado(r.second).to_string());
            }
            return;
        }
        size_t dot = texto.find('.');
        if (dot != std::string::npos) {
            std::string lib = texto.substr(0, dot);
            if ((lib == "lista" || lib == "texto" || lib == "converter" || lib == "aleatorio" || lib == "ficheiro" || lib == "dicionario") &&
                texto.find('(') == std::string::npos) {
                auto r = executar_biblioteca_linha(texto);
                if (r.ok && r.tem_valor) escrever_linha(normaliza_resultado(r.valor).to_string());
                return;
            }
        }
        if (e_literal_simples(texto) && texto.find('{') == std::string::npos && texto.find('}') == std::string::npos) {
            escrever_linha(texto.substr(1, texto.size() - 2));
            return;
        }
        auto vit = variaveis.find(texto);
        if (vit != variaveis.end()) {
            escrever_linha(vit->second.to_string());
            return;
        }
        try {
            BrainValor v = eval_seguro(texto);
            escrever_linha(v.to_string());
        } catch (const ErroAvaliacao& e) {
            // Como no Python: se o texto nem sequer é uma expressão válida
            // (ex.: .write.line Ola mundo  ou  "Ele disse "oi""), mostra-o tal como está.
            if (e.mostrada || !tem_operandos_adjacentes(texto)) throw;
            if (texto.size() >= 2 && texto.front() == '"' && texto.back() == '"') {
                escrever_linha(texto.substr(1, texto.size() - 2));
            } else {
                escrever_linha(texto);
            }
        } catch (...) {
            if (texto.size() >= 2 && texto.front() == '"' && texto.back() == '"') {
                escrever_linha(texto.substr(1, texto.size() - 2));
            } else {
                escrever_linha(texto);
            }
        }
    }

    void importar_ficheiro(const std::string& arg_raw) {
        if (profundidade_funcoes > 0 || profundidade_ciclos > 0) {
            throw ErroAvaliacao("importar só pode ser usado fora de funções e de ciclos");
        }
        std::string arg = trim(arg_raw);
        if (arg.size() >= 2 && arg.front() == '"' && arg.back() == '"') {
            arg = trim(arg.substr(1, arg.size() - 2));
        }
        if (arg.empty()) throw ErroAvaliacao("Use: importar \"nome.br\"");
        // SEGURANÇA: só um nome de ficheiro simples dentro da pasta Brain.
        // Recusa caminhos absolutos (/etc/passwd), pastas (a/b, a\b) e "..".
        {
            bool valido = arg.size() <= 80 && arg[0] != '.' && arg.find("..") == std::string::npos;
            for (unsigned char ch : arg) {
                if (!valido) break;
                if (!(std::isalnum(ch) || ch == ' ' || ch == '-' || ch == '_' || ch == '.' || ch >= 0x80)) valido = false;
            }
            if (!valido) {
                throw ErroAvaliacao("nome de ficheiro inválido (sem pastas; só letras, números, espaço, - _ e .)");
            }
        }
        if (arg.find('.') == std::string::npos) arg += ".br";
        {
            std::string ext = arg.substr(arg.find_last_of('.') + 1);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext != "br" && ext != "brain") throw ErroAvaliacao("só se importam ficheiros .br");
        }

        std::vector<std::string> nomes = {arg};
        if (arg.size() > 3 && arg.substr(arg.size() - 3) == ".br") {
            nomes.push_back(arg.substr(0, arg.size() - 3) + ".brain");
        }

        fs::path encontrado;
        for (const auto& n : nomes) {
            std::vector<fs::path> cands = {fs::path(rt.pasta_brain) / n};
            for (const auto& c : cands) {
                if (fs::is_regular_file(c)) { encontrado = c; break; }
            }
            if (!encontrado.empty()) break;
        }
        if (encontrado.empty()) throw ErroAvaliacao("não encontrei o ficheiro '" + arg + "'");

        std::string chave = fs::weakly_canonical(encontrado).string();
        if (modulos_importados.count(chave) > 0) return;
        if (fs::file_size(encontrado) > LIMITE_FICHEIRO) throw ErroAvaliacao("o ficheiro é maior que 1 MB");
        if (profundidade_importacao >= LIMITE_IMPORTACAO) throw ErroAvaliacao("importações demasiado encadeadas");

        std::ifstream f(encontrado);
        std::vector<std::string> linhas;
        std::string l;
        while (std::getline(f, l)) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            std::string nl = normalizar_linha(l);
            std::string t = trim(nl);
            if (t != "IA.programa" && t != ".run") linhas.push_back(nl);
        }

        modulos_importados.insert(chave);
        int linha_chamada = linha_atual;
        contexto_ficheiro.push_back(encontrado.filename().string());
        profundidade_importacao++;
        try {
            executar_programa(linhas, 1);
        } catch (...) {
            profundidade_importacao--;
            contexto_ficheiro.pop_back();
            linha_atual = linha_chamada;
            throw;
        }
        profundidade_importacao--;
        contexto_ficheiro.pop_back();
        linha_atual = linha_chamada;
    }

    void executar_linha(const std::string& linha) {
        try {
            _executar_linha(linha);
        } catch (const ErroAvaliacao& e) {
            if (!e.mostrada) mostrar_erro("Erro: " + std::string(e.what()));
        } catch (const ErroSintaxe&) {
            mostrar_erro("Erro: expressão inválida");
        }
    }

    void _executar_linha(const std::string& linha_raw) {
        std::string linha = trim(normalizar_linha(linha_raw));
        if (linha.empty() || linha[0] == '#' || (linha.size() >= 2 && linha[0] == '/' && linha[1] == '/')) return;

        // c.maths
        if (linha == "c.maths" || linha.rfind("c.maths ", 0) == 0) {
            std::string resto = (linha.size() > 8) ? trim(linha.substr(8)) : "";
            if (!rt.cmaths_carregada || resto.empty()) {
                escrever_linha("Biblioteca c.maths carregada");
            }
            rt.cmaths_carregada = true;
            if (!resto.empty()) {
                std::string cmd;
                std::vector<std::string> args;
                if (e_comando_cmaths(resto, cmd, args)) {
                    std::vector<BrainValor> vargs;
                    for (const auto& a : args) vargs.push_back(avaliar_expressao(a));
                    BrainValor r = rt.executar_cmaths_valor(cmd, vargs);
                    if (cmd == "angulo") {
                        escrever_linha(BrainValor(vargs[0].as_double()).to_string() + " graus = " + r.to_string() + " radianos");
                    } else {
                        escrever_linha(r.to_string());
                    }
                } else {
                    mostrar_erro("Erro: comando c.maths desconhecido");
                }
            }
            return;
        }

        {
            std::string cmd;
            std::vector<std::string> args;
            if (e_comando_cmaths(linha, cmd, args)) {
                try {
                    std::vector<BrainValor> vargs;
                    for (const auto& a : args) vargs.push_back(avaliar_expressao(a));
                    BrainValor r = rt.executar_cmaths_valor(cmd, vargs);
                    if (cmd == "angulo") {
                        escrever_linha(BrainValor(vargs[0].as_double()).to_string() + " graus = " + r.to_string() + " radianos");
                    } else {
                        escrever_linha(r.to_string());
                    }
                } catch (const ErroAvaliacao& e) {
                    mostrar_erro("Erro: " + std::string(e.what()));
                }
                return;
            }
        }

        if (linha == "tempo.inicio") {
            rt.tempo_inicio = std::chrono::steady_clock::now();
            rt.tempo_ativo = true;
            escrever_linha("Tempo a contar...");
            return;
        }

        if (linha == "tempo.fim") {
            if (!rt.tempo_ativo) {
                mostrar_erro("Erro: Use tempo.inicio antes de tempo.fim");
                return;
            }
            auto agora = std::chrono::steady_clock::now();
            double seg = std::chrono::duration<double>(agora - rt.tempo_inicio).count();
            std::ostringstream oss;
            oss << "Demorou: " << std::fixed << std::setprecision(6) << seg << " segundos";
            escrever_linha(oss.str());
            return;
        }

        if (linha.rfind("soma_silencio ", 0) == 0) {
            auto partes = dividir_topo(linha.substr(14));
            if (partes.size() != 2 || !is_valid_ident(partes[0])) {
                mostrar_erro("Erro: Use: soma_silencio nome valor");
                return;
            }
            BrainValor atual(int64_t{0}), n_atual, n_novo;
            auto it = variaveis.find(partes[0]);
            if (it != variaveis.end()) atual = it->second;
            BrainValor novo = avaliar_expressao(partes[1]);
            if (!para_numero(atual, n_atual) || !para_numero(novo, n_novo)) {
                mostrar_erro("Erro: Valores inválidos para soma_silencio");
                return;
            }
            variaveis[partes[0]] = op_somar(n_atual, n_novo);
            return;
        }

        if (linha.rfind("call ", 0) == 0) {
            auto r = chamar_funcao(linha.substr(5));
            if (r.first && !r.second.is_null()) escrever_linha(normaliza_resultado(r.second).to_string());
            return;
        }

        // Bibliotecas padrão como comando
        {
            size_t dot = linha.find('.');
            if (dot != std::string::npos) {
                std::string lib = linha.substr(0, dot);
                if (lib == "lista" || lib == "texto" || lib == "converter" || lib == "aleatorio" || lib == "ficheiro" || lib == "dicionario") {
                    auto r = executar_biblioteca_linha(linha);
                    if (r.ok && r.mostrar_direto && r.tem_valor) {
                        escrever_linha(normaliza_resultado(r.valor).to_string());
                    }
                    return;
                }
            }
        }

        if (linha == "break" || linha == "continue") {
            if (profundidade_ciclos == 0) {
                mostrar_erro("Erro: " + linha + " só pode ser usado dentro de um ciclo (for ou while)");
                return;
            }
            if (linha == "break") throw Interromper();
            throw Continuar();
        }

        if (linha == "global" || linha.rfind("global ", 0) == 0) {
            if (quadros.empty()) {
                mostrar_erro("Erro: global só pode ser usado dentro de uma função");
                return;
            }
            std::string resto = (linha.size() > 7) ? trim(linha.substr(7)) : "";
            auto nomes = dividir_topo(resto);
            if (nomes.empty()) {
                mostrar_erro("Erro: Use: global nome");
                return;
            }
            QuadroFuncao& q = quadros.back();
            for (const auto& n : nomes) {
                if (!is_valid_ident(n)) { mostrar_erro("Erro: Use: global nome"); return; }
                if (std::find(q.params.begin(), q.params.end(), n) != q.params.end()) {
                    mostrar_erro("Erro: '" + n + "' já é parâmetro desta função");
                    return;
                }
                if (q.globais.count(n) > 0) continue;
                q.globais.insert(n);
                auto ait = q.antes.find(n);
                if (ait != q.antes.end()) variaveis[n] = ait->second;
                else variaveis.erase(n);
            }
            return;
        }

        if (linha == "return" || linha.rfind("return ", 0) == 0) {
            if (profundidade_funcoes == 0) {
                mostrar_erro("Erro: return só pode ser usado dentro de uma função");
                return;
            }
            std::string resto = (linha.size() > 7) ? trim(linha.substr(7)) : "";
            if (resto.empty()) throw RetornoFuncao{BrainValor()};
            auto r = calcular_valor(resto);
            throw RetornoFuncao{r.first ? r.second : BrainValor()};
        }

        if (linha == "throw" || linha.rfind("throw ", 0) == 0) {
            if (linha == "throw") {
                mostrar_erro("Erro: Use: throw \"mensagem\"");
            } else {
                auto r = calcular_valor(linha.substr(6));
                if (r.first) mostrar_erro("Erro: " + normaliza_resultado(r.second).to_string());
            }
            return;
        }

        if (linha == "importar" || linha.rfind("importar ", 0) == 0) {
            importar_ficheiro(linha.size() > 9 ? linha.substr(9) : "");
            return;
        }

        // Atribuição (=, +=, -=, *=, /=, //=, %=, **=)
        InfoAtrib atrib = dividir_atribuicao(linha);
        if (atrib.ok) {
            auto r = calcular_valor(atrib.valor);
            if (r.first) {
                BrainValor final_v = r.second;
                if (!atrib.op.empty()) {
                    final_v = operar_composto(atrib.op, eval_seguro(atrib.alvo), final_v);
                }
                atribuir(atrib.alvo, final_v);
            }
            return;
        }

        // Declarações tipadas: int / float / char / bool
        for (const char* tp : {"int ", "float ", "char ", "bool "}) {
            if (linha.rfind(tp, 0) == 0) {
                std::string tipo = trim(tp);
                std::string resto = trim(linha.substr(tipo.size()));
                size_t eq = resto.find('=');
                if (eq == std::string::npos || (eq + 1 < resto.size() && resto[eq + 1] == '=')) {
                    mostrar_erro("Erro: Formato incorreto para declaração de variável. Use: int nome = valor");
                    return;
                }
                std::string nome = trim(resto.substr(0, eq));
                std::string val_s = trim(resto.substr(eq + 1));
                if (!is_valid_ident(nome) || val_s.empty()) {
                    mostrar_erro("Erro: Formato incorreto para declaração de variável. Use: int nome = valor");
                    return;
                }
                // Valores simples escritos à mão (20, 1.75, true, A), como no Python
                std::string bruto = val_s;
                while (!bruto.empty() && bruto.front() == '"') bruto.erase(bruto.begin());
                while (!bruto.empty() && bruto.back() == '"') bruto.pop_back();
                auto so_digitos = [](const std::string& t, size_t i) {
                    if (i >= t.size()) return false;
                    for (; i < t.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(t[i]))) return false;
                    return true;
                };
                size_t s0 = (!bruto.empty() && (bruto[0] == '+' || bruto[0] == '-')) ? 1 : 0;
                bool e_int = so_digitos(bruto, s0);
                bool e_float = e_int;
                if (!e_float) {
                    size_t ponto = bruto.find('.');
                    e_float = ponto != std::string::npos && ponto > s0 &&
                              so_digitos(bruto.substr(0, ponto), s0) && so_digitos(bruto, ponto + 1);
                }
                bool simples =
                    (tipo == "int" && e_int) || (tipo == "float" && e_float) ||
                    (tipo == "char" && utf8_tamanho(bruto) == 1 && !(val_s[0] == '"' && utf8_tamanho(val_s) != 3)) ||
                    (tipo == "bool" && (bruto == "true" || bruto == "True" || bruto == "false" || bruto == "False" || bruto == "0" || bruto == "1"));
                if (simples) {
                    if (tipo == "int") {
                        BrainValor iv;
                        if (py_int_texto_valor(bruto, iv)) variaveis[nome] = iv;
                        else mostrar_erro("Erro: Valor inválido para int");
                    } else if (tipo == "float") {
                        double dv;
                        if (py_float_texto(bruto, dv)) variaveis[nome] = BrainValor(dv);
                        else mostrar_erro("Erro: Valor inválido para float");
                    } else if (tipo == "char") {
                        variaveis[nome] = BrainValor(bruto);
                    } else {
                        variaveis[nome] = BrainValor(bruto == "true" || bruto == "True" || bruto == "1");
                    }
                    return;
                }
                auto r = calcular_valor(val_s);
                if (r.first) {
                    try {
                        variaveis[nome] = converter_tipo_declarado(tipo, r.second);
                    } catch (const ErroAvaliacao& e) {
                        mostrar_erro("Erro: " + std::string(e.what()));
                    }
                }
                return;
            }
        }

        // Conta solta simples (ex.: 2 + 3  ou  a * b), como a regex do Python:
        // ^(\d+\.\d+|\w+)\s*[+-*/]\s*(\d+\.\d+|\w+)$
        {
            auto token = [&](size_t& i) {
                size_t ini = i;
                auto palavra = [&](unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; };
                while (i < linha.size() && palavra(static_cast<unsigned char>(linha[i]))) ++i;
                if (i > ini && i < linha.size() && linha[i] == '.' &&
                    std::all_of(linha.begin() + ini, linha.begin() + i, [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
                    size_t j = i + 1;
                    while (j < linha.size() && std::isdigit(static_cast<unsigned char>(linha[j]))) ++j;
                    if (j > i + 1) i = j;
                }
                return i > ini;
            };
            size_t i = 0;
            if (token(i)) {
                size_t fim_a = i;
                while (i < linha.size() && std::isspace(static_cast<unsigned char>(linha[i]))) ++i;
                if (i < linha.size() && std::strchr("+-*/", linha[i]) != nullptr) {
                    char op = linha[i++];
                    while (i < linha.size() && std::isspace(static_cast<unsigned char>(linha[i]))) ++i;
                    size_t ini_b = i;
                    if (token(i) && i == linha.size() && linha.find_first_of("+-*/", ini_b) == std::string::npos &&
                        linha.find_first_of("+-*/") == linha.find(op, fim_a)) {
                        BrainValor a = avaliar_expressao(trim(linha.substr(0, fim_a)));
                        BrainValor b = avaliar_expressao(trim(linha.substr(ini_b)));
                        BrainValor na, nb;
                        try {
                            if (!para_numero(a, na) || !para_numero(b, nb)) throw ErroAvaliacao("x");
                            if (op == '+') escrever_linha(normaliza_resultado(op_somar(na, nb)).to_string());
                            else if (op == '-') escrever_linha(normaliza_resultado(op_sub(na, nb)).to_string());
                            else if (op == '*') escrever_linha(normaliza_resultado(op_mult(na, nb)).to_string());
                            else if (nb.as_double() == 0.0) mostrar_erro("Erro: Divisão por zero");
                            else escrever_linha(normaliza_resultado(op_div(na, nb)).to_string());
                        } catch (const ErroAvaliacao&) {
                            mostrar_erro("Erro: Valores inválidos para operação");
                        }
                        return;
                    }
                }
            }
        }

              // Operações clássicas: soma / sub / multiplica / div
        for (const char* op_cmd : {"soma ", "sub ", "multiplica ", "div "}) {
            if (linha.rfind(op_cmd, 0) == 0) {
                std::string op = trim(op_cmd);
                std::vector<std::string> partes;
                {
                    std::istringstream iss(linha.substr(op.size()));
                    std::string tok;
                    while (iss >> tok) partes.push_back(tok);
                }
                BrainValor a, b;
                if (partes.size() == 2) {
                    a = avaliar_expressao(partes[0]);
                    b = avaliar_expressao(partes[1]);
                } else if (partes.size() == 3 && (partes[1] == "+" || partes[1] == "-" || partes[1] == "*" || partes[1] == "/")) {
                    a = avaliar_expressao(partes[0]);
                    b = avaliar_expressao(partes[2]);
                } else {
                    mostrar_erro("Erro: Formato incorreto para operação. Use: soma a b ou soma a + a");
                    return;
                }
                BrainValor na, nb;
                if (!para_numero(a, na) || !para_numero(b, nb)) {
                    mostrar_erro("Erro: Valores inválidos para operação");
                    return;
                }
                if (op == "div" && nb.as_double() == 0.0) {
                    mostrar_erro("Erro: Divisão por zero");
                    return;
                }
                if (op == "soma") escrever_linha(normaliza_resultado(op_somar(na, nb)).to_string());
                else if (op == "sub") escrever_linha(normaliza_resultado(op_sub(na, nb)).to_string());
                else if (op == "multiplica") escrever_linha(normaliza_resultado(op_mult(na, nb)).to_string());
                else if (op == "div") escrever_linha(normaliza_resultado(op_div(na, nb)).to_string());
                return;
            }
        }

        if (linha == ".limite_ciclos" || linha.rfind(".limite_ciclos ", 0) == 0) {
            std::string arg = (linha.size() > 15) ? trim(linha.substr(15)) : "";
            if (arg.empty()) {
                escrever_linha("Limite do while: " + std::to_string(limite_ciclos) + " voltas");
            } else {
                try {
                    bool so_digitos = std::all_of(arg.begin(), arg.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
                    if (!so_digitos || arg.size() > 12) throw std::invalid_argument("n");
                    int64_t n = std::stoll(arg);
                    if (n >= 1 && n <= 100000000) {
                        limite_ciclos = n;
                        escrever_linha("Limite do while: " + std::to_string(limite_ciclos) + " voltas");
                    } else {
                        mostrar_erro("Erro: Use: .limite_ciclos n (entre 1 e 100000000)");
                    }
                } catch (...) {
                    mostrar_erro("Erro: Use: .limite_ciclos n (entre 1 e 100000000)");
                }
            }
            return;
        }

        if (linha.rfind(".write.line ", 0) == 0) {
            imprimir_texto(linha.substr(12));
            return;
        }

        if (linha == ".screnclear") {
            escrever_saida("\f");
            return;
        }

        if (linha == ".scanln.Br" || linha == ".scanln." || linha.rfind(".scanln.Br ", 0) == 0 || linha.rfind(".scanln. ", 0) == 0) {
            size_t pref = (linha.rfind(".scanln.Br", 0) == 0) ? 10 : 8;
            std::string resto = trim(linha.substr(pref));
            size_t sp = 0;
            while (sp < resto.size() && !std::isspace(static_cast<unsigned char>(resto[sp]))) ++sp;
            std::string nome = resto.substr(0, sp);
            if (!is_valid_ident(nome)) {
                mostrar_erro("Erro: Use: .scanln.Br nome [\"pergunta\"]  (nome = nome da variável)");
                return;
            }
            std::string pergunta = "Digite " + nome + ": ";
            if (sp < resto.size()) {
                auto p = calcular_valor(resto.substr(sp));
                if (!p.first) return;
                pergunta = normaliza_resultado(p.second).to_string();
            }
            escrever_saida(pergunta);
            std::string entrada;
            if (idx_entrada < opts.entradas.size()) {
                entrada = opts.entradas[idx_entrada++];
            } else if (opts.entrada_fn && opts.entrada_fn(pergunta, entrada)) {
                // lido via callback
            } else {
                mostrar_erro("Erro: não há mais dados de entrada para .scanln.Br");
                return;
            }
            if (opts.eco_entrada) escrever_linha(entrada);
            // Como no Python: com "." tenta float(), senão int(); se falhar fica texto
            try {
                if (entrada.find('.') != std::string::npos) {
                    double dv;
                    variaveis[nome] = py_float_texto(entrada, dv) ? BrainValor(dv) : BrainValor(entrada);
                } else {
                    BrainValor iv;
                    variaveis[nome] = py_int_texto_valor(entrada, iv) ? iv : BrainValor(entrada);
                }
            } catch (...) {
                variaveis[nome] = BrainValor(entrada);
            }
            return;
        }

        if (linha == "show.vars") {
            if (variaveis.empty()) escrever_linha("Nenhuma variável definida");
            else {
                for (const auto& [k, v] : variaveis) escrever_linha(k + " = " + v.to_string());
            }
            return;
        }

        if (linha.rfind(".clear_var ", 0) == 0) {
            std::string nome = trim(linha.substr(11));
            if (variaveis.erase(nome) > 0) escrever_linha("Variável " + nome + " removida");
            else escrever_linha("Variável " + nome + " não encontrada");
            return;
        }

        if (linha == "print" || linha.rfind("print ", 0) == 0) {
            mostrar_erro("Erro: o comando print foi removido. Use: .write.line texto");
            return;
        }

        auto vit = variaveis.find(linha);
        if (vit != variaveis.end()) {
            escrever_linha(vit->second.to_string());
            return;
        }


        mostrar_erro("Comando desconhecido: " + linha);
    }

      // --- Execução de Blocos ---
    enum class FimCorpo { Normal, Interromper, Continuar };

    // Corre o corpo de um ciclo uma vez. A profundidade dos ciclos é sempre
    // reposta (RAII), mesmo com break, continue, return ou erro.
    FimCorpo executar_corpo_ciclo(const std::vector<std::string>& corpo, int inicio_corpo) {
        struct Guarda {
            int& p;
            explicit Guarda(int& x) : p(x) { ++p; }
            ~Guarda() { --p; }
        } guarda(profundidade_ciclos);
        try {
            executar_programa(corpo, inicio_corpo);
        } catch (const Interromper&) {
            return FimCorpo::Interromper;
        } catch (const Continuar&) {
            return FimCorpo::Continuar;
        }
        return FimCorpo::Normal;
    }
    void executar_programa(const std::vector<std::string>& prog, int inicio = 1) {
        verificar_parar();
        size_t i = 0;
        while (i < prog.size()) {
            verificar_parar();
            std::string linha = trim(prog[i]);
            if (linha.empty() || linha[0] == '#' || (linha.size() >= 2 && linha[0] == '/' && linha[1] == '/')) {
                ++i;
                continue;
            }
            linha_atual = inicio + static_cast<int>(i);

            // ---------- FUNC ----------
            if (linha.rfind("func ", 0) == 0) {
                std::string cab = trim(linha.substr(5));
                int nivel = 0;
                size_t pos_end = std::string::npos;
                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l.rfind("func ", 0) == 0) nivel++;
                    else if (l == "endfunc") {
                        if (nivel == 0) { pos_end = j; break; }
                        nivel--;
                    }
                }
                if (pos_end == std::string::npos) {
                    mostrar_erro("Erro: func sem endfunc");
                    ++i;
                    continue;
                }
                size_t sp = 0;
                while (sp < cab.size() && is_ident_char(cab[sp])) ++sp;
                std::string nome = cab.substr(0, sp);
                std::string resto = (sp < cab.size()) ? trim(cab.substr(sp)) : "";
                if (resto.size() >= 2 && resto.front() == '(' && resto.back() == ')') {
                    resto = resto.substr(1, resto.size() - 2);
                }
                std::vector<std::string> params;
                bool valido = is_valid_ident(nome);
                if (valido && !resto.empty()) {
                    for (const auto& p : dividir_topo(resto)) {
                        if (!is_valid_ident(p)) { valido = false; break; }
                        params.push_back(p);
                    }
                }
                if (!valido) {
                    mostrar_erro("Erro: Cabeçalho de função inválido. Use: func nome a b");
                    i = pos_end + 1;
                    continue;
                }
                FuncaoDef fdef;
                fdef.params = params;
                fdef.corpo.assign(prog.begin() + static_cast<ptrdiff_t>(i + 1), prog.begin() + static_cast<ptrdiff_t>(pos_end));
                fdef.linha_inicio = inicio + static_cast<int>(i + 1);
                fdef.ficheiro = contexto_ficheiro.empty() ? "" : contexto_ficheiro.back();
                funcoes[nome] = std::move(fdef);

                if (profundidade_importacao == 0) {
                    if (!params.empty()) {
                        std::string plist;
                        for (size_t k = 0; k < params.size(); ++k) {
                            if (k > 0) plist += ", ";
                            plist += params[k];
                        }
                        escrever_linha("Função '" + nome + "' criada (parâmetros: " + plist + ").");
                    } else {
                        escrever_linha("Função '" + nome + "' criada.");
                    }
                }
                i = pos_end + 1;
                continue;
            }

            if (linha == "endfunc") {
                mostrar_erro("Erro: endfunc sem func");
                ++i;
                continue;
            }

            // ---------- FOR ----------
            if (linha.rfind("for ", 0) == 0) {
                std::string rest = trim(linha.substr(4));
                size_t sp = 0;
                while (sp < rest.size() && is_ident_char(rest[sp])) ++sp;
                std::string var_for = rest.substr(0, sp);
                std::string apos_var = (sp < rest.size()) ? trim(rest.substr(sp)) : "";

                bool is_for_in = (apos_var.rfind("in ", 0) == 0);
                bool is_for_eq = (!apos_var.empty() && apos_var[0] == '=');

                if (is_valid_ident(var_for) && (is_for_in || is_for_eq)) {
                    int nivel = 0;
                    size_t pos_end = std::string::npos;
                    for (size_t j = i + 1; j < prog.size(); ++j) {
                        std::string l = trim(prog[j]);
                        if (l.rfind("for ", 0) == 0) nivel++;
                        else if (l == "endfor") {
                            if (nivel == 0) { pos_end = j; break; }
                            nivel--;
                        }
                    }
                    if (pos_end == std::string::npos) {
                        throw ErroPrograma(com_linha("Erro: for sem endfor"));
                    }
                    std::vector<std::string> corpo(prog.begin() + static_cast<ptrdiff_t>(i + 1), prog.begin() + static_cast<ptrdiff_t>(pos_end));

                    if (is_for_in) {
                        std::vector<BrainValor> valores;
                        try {
                            BrainValor col = eval_seguro(apos_var.substr(3));
                            if (col.is_sequencia()) {
                                valores = col.itens_seq();
                            } else if (col.is_str()) {
                                for (char32_t ch : utf8_para_u32(std::get<std::string>(col.dado))) {
                                    valores.emplace_back(u32_para_utf8(std::u32string(1, ch)));
                                }
                            } else if (col.is_dict()) {
                                for (const auto& kv : std::get<DictPtr>(col.dado)->itens) {
                                    valores.emplace_back(kv.first);
                                }
                            } else {
                                throw ErroAvaliacao("só se percorre uma lista, um dicionário ou um texto");
                            }
                        } catch (const ErroAvaliacao& e) {
                            if (!e.mostrada) mostrar_erro("Erro no for: " + std::string(e.what()));
                            i = pos_end + 1;
                            continue;
                        } catch (const ErroSintaxe&) {
                            mostrar_erro("Erro no for: só se percorre uma lista, um dicionário ou um texto");
                            i = pos_end + 1;
                            continue;
                        }
                        for (const auto& v : valores) {
                            variaveis[var_for] = v;
                            if (executar_corpo_ciclo(corpo, inicio + static_cast<int>(i + 1)) == FimCorpo::Interromper) break;
                        }
                    } else {
                        std::string faixa = trim(apos_var.substr(1));
                        size_t p_to = faixa.find(" to ");
                        if (p_to == std::string::npos) {
                            mostrar_erro("Erro no for: valores inválidos");
                            i = pos_end + 1;
                            continue;
                        }
                        std::string ini_s = trim(faixa.substr(0, p_to));
                        std::string dir = trim(faixa.substr(p_to + 4));
                        std::string fim_s = dir;
                        std::string step_s = "1";
                        size_t p_step = dir.find(" step ");
                        if (p_step != std::string::npos) {
                            fim_s = trim(dir.substr(0, p_step));
                            step_s = trim(dir.substr(p_step + 6));
                        }
                        int64_t ini_v = 0, fim_v = 0, step_v = 1;
                        try {
                            ini_v = int_python(eval_seguro(ini_s));
                            fim_v = int_python(eval_seguro(fim_s));
                            step_v = int_python(eval_seguro(step_s));
                        } catch (const ErroAvaliacao& e) {
                            if (!e.mostrada) mostrar_erro("Erro no for: " + std::string(e.what()));
                            i = pos_end + 1;
                            continue;
                        } catch (const ErroSintaxe&) {
                            mostrar_erro("Erro no for: valores inválidos");
                            i = pos_end + 1;
                            continue;
                        }
                        if (step_v == 0) {
                            mostrar_erro("Erro no for: step não pode ser 0");
                            i = pos_end + 1;
                            continue;
                        }
                        for (int64_t v = ini_v; (step_v > 0) ? (v <= fim_v) : (v >= fim_v); v += step_v) {
                            variaveis[var_for] = BrainValor(v);
                            if (executar_corpo_ciclo(corpo, inicio + static_cast<int>(i + 1)) == FimCorpo::Interromper) break;
                        }
                    }
                    i = pos_end + 1;
                    continue;
                }
            }

            if (linha == "endfor") {
                mostrar_erro("Erro: endfor sem for");
                ++i;
                continue;
            }

                      // ---------- IF / ELIF / ELSE ----------
            if (linha == "if" || linha.rfind("if ", 0) == 0) {
                int nivel = 0;
                struct MarcaIf { size_t pos; std::string tipo; std::string cond; };
                std::vector<MarcaIf> marcas;
                size_t pos_endif = std::string::npos;

                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l == "if" || l.rfind("if ", 0) == 0) nivel++;
                    else if (l == "endif") {
                        if (nivel == 0) { pos_endif = j; break; }
                        nivel--;
                    } else if (nivel == 0 && l == "else") {
                        marcas.push_back({j, "else", ""});
                    } else if (nivel == 0 && (l == "elif" || l.rfind("elif ", 0) == 0)) {
                        marcas.push_back({j, "elif", (l.size() > 5) ? trim(l.substr(5)) : ""});
                    }
                }

                if (pos_endif == std::string::npos) {
                    mostrar_erro("Erro: if sem endif");
                    ++i;
                    continue;
                }

                bool viu_else = false;
                for (const auto& m : marcas) {
                    if (viu_else) {
                        linha_atual = inicio + static_cast<int>(m.pos);
                        if (m.tipo == "else") throw ErroPrograma(com_linha("Erro: else duplicado no mesmo if"));
                        throw ErroPrograma(com_linha("Erro: elif depois do else"));
                    }
                    if (m.tipo == "else") viu_else = true;
                }

                std::vector<std::string> conds = {(linha.size() > 3) ? trim(linha.substr(3)) : ""};
                std::vector<bool> is_else = {false};
                std::vector<size_t> inicios = {i + 1};
                std::vector<size_t> fins;
                for (const auto& m : marcas) {
                    conds.push_back(m.cond);
                    is_else.push_back(m.tipo == "else");
                    inicios.push_back(m.pos + 1);
                    fins.push_back(m.pos);
                }
                fins.push_back(pos_endif);

                for (size_t k = 0; k < conds.size(); ++k) {
                    bool escolhido = false;
                    if (is_else[k]) {
                        escolhido = true;
                    } else {
                        linha_atual = inicio + static_cast<int>(k == 0 ? i : marcas[k - 1].pos);
                        try {
                            escolhido = eval_seguro(conds[k]).truthy();
                        } catch (const ErroAvaliacao& e) {
                            if (!e.mostrada) {
                                mostrar_erro((k == 0 ? "Erro na condição do if: " : "Erro na condição do elif: ") + std::string(e.what()));
                            }
                            break;
                        } catch (const ErroSintaxe&) {
                            mostrar_erro(k == 0 ? "Erro na condição do if" : "Erro na condição do elif");
                            break;
                        }
                    }
                    if (escolhido) {
                        std::vector<std::string> ramo(prog.begin() + static_cast<ptrdiff_t>(inicios[k]), prog.begin() + static_cast<ptrdiff_t>(fins[k]));
                        executar_programa(ramo, inicio + static_cast<int>(inicios[k]));
                        break;
                    }
                }
                i = pos_endif + 1;
                continue;
            }

                      // ---------- TRY / CATCH ----------
            if (linha == "try") {
                int nivel = 0;
                size_t pos_end = std::string::npos;
                size_t pos_catch = std::string::npos;
                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l == "try") nivel++;
                    else if (l == "endtry") {
                        if (nivel == 0) { pos_end = j; break; }
                        nivel--;
                    } else if (nivel == 0 && (l == "catch" || l.rfind("catch ", 0) == 0)) {
                        if (pos_catch != std::string::npos) {
                            linha_atual = inicio + static_cast<int>(j);
                            throw ErroPrograma(com_linha("Erro: catch duplicado no mesmo try"));
                        }
                        pos_catch = j;
                    }
                }
                if (pos_end == std::string::npos) {
                    throw ErroPrograma(com_linha("Erro: try sem endtry"));
                }
                std::string nome_erro;
                if (pos_catch != std::string::npos) {
                    std::string catch_l = trim(prog[pos_catch]);
                    std::string arg = (catch_l.size() > 5) ? trim(catch_l.substr(5)) : "";
                    if (!arg.empty()) {
                        if (!is_valid_ident(arg)) {
                            linha_atual = inicio + static_cast<int>(pos_catch);
                            throw ErroPrograma(com_linha("Erro: Use: catch nome  (o nome da variável que recebe a mensagem)"));
                        }
                        nome_erro = arg;
                    }
                }
                size_t fim_try = (pos_catch != std::string::npos) ? pos_catch : pos_end;
                std::vector<std::string> corpo_try(prog.begin() + static_cast<ptrdiff_t>(i + 1), prog.begin() + static_cast<ptrdiff_t>(fim_try));
                bool falhou = false;
                std::string msg_erro;
                capturas++;
                try {
                    executar_programa(corpo_try, inicio + static_cast<int>(i + 1));
                } catch (const ErroCapturado& e) {
                    falhou = true;
                    msg_erro = e.what();
                } catch (...) {
                    capturas--;
                    throw;
                }
                capturas--;
                if (falhou && pos_catch != std::string::npos) {
                    if (!nome_erro.empty()) variaveis[nome_erro] = BrainValor(msg_erro);
                    std::vector<std::string> corpo_catch(prog.begin() + static_cast<ptrdiff_t>(pos_catch + 1), prog.begin() + static_cast<ptrdiff_t>(pos_end));
                    executar_programa(corpo_catch, inicio + static_cast<int>(pos_catch + 1));
                }
                i = pos_end + 1;
                continue;
            }

            if (linha == "endtry" || linha == "catch" || linha.rfind("catch ", 0) == 0) {
                size_t sp = linha.find(' ');
                std::string pal = (sp == std::string::npos) ? linha : linha.substr(0, sp);
                mostrar_erro("Erro: " + pal + " sem try");
                ++i;
                continue;
            }

            // ---------- SWITCH / CASE / DEFAULT ----------
            if (linha == "switch" || linha.rfind("switch ", 0) == 0) {
                int nivel = 0;
                size_t pos_end = std::string::npos;
                struct MarcaSw { size_t pos; std::string tipo; std::string txt; };
                std::vector<MarcaSw> marcas;
                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l == "switch" || l.rfind("switch ", 0) == 0) nivel++;
                    else if (l == "endswitch") {
                        if (nivel == 0) { pos_end = j; break; }
                        nivel--;
                    } else if (nivel == 0 && (l == "case" || l.rfind("case ", 0) == 0)) {
                        marcas.push_back({j, "case", (l.size() > 5) ? trim(l.substr(5)) : ""});
                    } else if (nivel == 0 && l == "default") {
                        marcas.push_back({j, "default", ""});
                    }
                }
                if (pos_end == std::string::npos) {
                    throw ErroPrograma(com_linha("Erro: switch sem endswitch"));
                }
                int qtd_def = 0;
                for (const auto& m : marcas) {
                    if (m.tipo == "default") {
                        qtd_def++;
                        if (qtd_def > 1) {
                            linha_atual = inicio + static_cast<int>(m.pos);
                            throw ErroPrograma(com_linha("Erro: default duplicado no mesmo switch"));
                        }
                    }
                }
                std::string expr_sw = (linha.size() > 6) ? trim(linha.substr(6)) : "";
                if (expr_sw.empty()) {
                    mostrar_erro("Erro: Use: switch valor");
                    i = pos_end + 1;
                    continue;
                }
                size_t lim_solto = marcas.empty() ? pos_end : marcas[0].pos;
                for (size_t k = i + 1; k < lim_solto; ++k) {
                    std::string l = trim(prog[k]);
                    if (!l.empty() && l[0] != '#' && !(l.size() >= 2 && l[0] == '/' && l[1] == '/')) {
                        linha_atual = inicio + static_cast<int>(k);
                        throw ErroPrograma(com_linha("Erro: dentro de um switch, o código tem de estar dentro de um case"));
                    }
                }
                BrainValor valor_sw;
                try {
                    valor_sw = eval_seguro(expr_sw);
                } catch (const ErroAvaliacao& e) {
                    if (!e.mostrada) mostrar_erro("Erro no switch: " + std::string(e.what()));
                    i = pos_end + 1;
                    continue;
                } catch (const ErroSintaxe&) {
                    mostrar_erro("Erro no switch");
                    i = pos_end + 1;
                    continue;
                }
                int escolhido = -1;
                bool erro_case = false;
                for (size_t k = 0; k < marcas.size(); ++k) {
                    if (marcas[k].tipo != "case") continue;
                    linha_atual = inicio + static_cast<int>(marcas[k].pos);
                    if (marcas[k].txt.empty()) {
                        throw ErroPrograma(com_linha("Erro: Use: case valor  (ou case a, b)"));
                    }
                    try {
                        for (const auto& v_tok : dividir_topo(marcas[k].txt, ',')) {
                            if (eval_seguro(v_tok).equals(valor_sw)) {
                                escolhido = static_cast<int>(k);
                                break;
                            }
                        }
                    } catch (const ErroAvaliacao& e) {
                        if (!e.mostrada) mostrar_erro("Erro no case: " + std::string(e.what()));
                        erro_case = true;
                        break;
                    } catch (const ErroSintaxe&) {
                        mostrar_erro("Erro no case");
                        erro_case = true;
                        break;
                    }
                    if (escolhido != -1) break;
                }
                if (!erro_case) {
                    if (escolhido == -1) {
                        for (size_t k = 0; k < marcas.size(); ++k) {
                            if (marcas[k].tipo == "default") escolhido = static_cast<int>(k);
                        }
                    }
                    if (escolhido >= 0) {
                        size_t ini_c = marcas[static_cast<size_t>(escolhido)].pos + 1;
                        size_t fim_c = (static_cast<size_t>(escolhido + 1) < marcas.size()) ? marcas[static_cast<size_t>(escolhido + 1)].pos : pos_end;
                        std::vector<std::string> corpo_c(prog.begin() + static_cast<ptrdiff_t>(ini_c), prog.begin() + static_cast<ptrdiff_t>(fim_c));
                        executar_programa(corpo_c, inicio + static_cast<int>(ini_c));
                    }
                }
                i = pos_end + 1;
                continue;
            }

            if (linha == "endswitch" || linha == "default" || linha == "case" || linha.rfind("case ", 0) == 0) {
                size_t sp = linha.find(' ');
                std::string pal = (sp == std::string::npos) ? linha : linha.substr(0, sp);
                mostrar_erro("Erro: " + pal + " sem switch");
                ++i;
                continue;
            }


                      // ---------- DO / UNTIL ----------
            if (linha == "do") {
                int nivel = 0;
                size_t pos_end = std::string::npos;
                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l == "do") nivel++;
                    else if (l == "until" || l.rfind("until ", 0) == 0) {
                        if (nivel == 0) { pos_end = j; break; }
                        nivel--;
                    }
                }
                if (pos_end == std::string::npos) {
                    throw ErroPrograma(com_linha("Erro: do sem until"));
                }
                std::string until_l = trim(prog[pos_end]);
                std::string condicao = (until_l.size() > 5) ? trim(until_l.substr(5)) : "";
                if (condicao.empty()) {
                    linha_atual = inicio + static_cast<int>(pos_end);
                    throw ErroPrograma(com_linha("Erro: Use: until condição"));
                }
                std::vector<std::string> corpo_do(prog.begin() + static_cast<ptrdiff_t>(i + 1), prog.begin() + static_cast<ptrdiff_t>(pos_end));
                int64_t contador = 0;
                while (true) {
                    if (executar_corpo_ciclo(corpo_do, inicio + static_cast<int>(i + 1)) == FimCorpo::Interromper) break;

                    linha_atual = inicio + static_cast<int>(pos_end);
                    bool terminou = false;
                    try {
                        terminou = eval_seguro(condicao).truthy();
                    } catch (const ErroAvaliacao& e) {
                        if (!e.mostrada) mostrar_erro("Erro no until: " + std::string(e.what()));
                        break;
                    } catch (const ErroSintaxe&) {
                        mostrar_erro("Erro no until");
                        break;
                    }
                    if (terminou) break;
                    contador++;
                    if (contador >= limite_ciclos) {
                        escrever_linha("Loop interrompido: limite de " + std::to_string(limite_ciclos) + " iterações");
                        break;
                    }
                }
                i = pos_end + 1;
                continue;
            }

            if (linha == "until" || linha.rfind("until ", 0) == 0) {
                mostrar_erro("Erro: until sem do");
                ++i;
                continue;
            }

            // ---------- WHILE ----------
            if (linha == "while" || linha.rfind("while ", 0) == 0) {
                std::string condicao = (linha.size() > 5) ? trim(linha.substr(5)) : "";
                int nivel = 0;
                size_t pos_end = std::string::npos;
                for (size_t j = i + 1; j < prog.size(); ++j) {
                    std::string l = trim(prog[j]);
                    if (l == "while" || l.rfind("while ", 0) == 0) nivel++;
                    else if (l == "endwhile") {
                        if (nivel == 0) { pos_end = j; break; }
                        nivel--;
                    }
                }
                if (pos_end == std::string::npos) {
                    mostrar_erro("Erro: while sem endwhile");
                    ++i;
                    continue;
                }
                std::vector<std::string> corpo_w(prog.begin() + static_cast<ptrdiff_t>(i + 1), prog.begin() + static_cast<ptrdiff_t>(pos_end));
                int64_t contador = 0;
                while (true) {
                    linha_atual = inicio + static_cast<int>(i);
                    bool res = false;
                    try {
                        res = eval_seguro(condicao).truthy();
                    } catch (const ErroAvaliacao& e) {
                        if (!e.mostrada) mostrar_erro("Erro no while: " + std::string(e.what()));
                        break;
                    } catch (const ErroSintaxe&) {
                        mostrar_erro("Erro no while");
                        break;
                    }
                    if (!res) break;
                    if (executar_corpo_ciclo(corpo_w, inicio + static_cast<int>(i + 1)) == FimCorpo::Interromper) break;
                    contador++;
                    if (contador >= limite_ciclos) {
                        escrever_linha("Loop interrompido: limite de " + std::to_string(limite_ciclos) + " iterações");
                        break;
                    }
                }
                i = pos_end + 1;
                continue;
            }

            if (linha == "else" || linha == "endif" || linha == "endwhile" || linha == "elif" || linha.rfind("elif ", 0) == 0) {
                size_t sp = linha.find(' ');
                std::string pal = (sp == std::string::npos) ? linha : linha.substr(0, sp);
                std::string alvo = (pal == "endwhile") ? "while" : "if";
                mostrar_erro("Erro: " + pal + " sem " + alvo);
                ++i;
                continue;
            }

            executar_linha(linha);
            ++i;
        }
    }
};

} // namespace

ResultadoExecucao executar_codigo(const std::string& codigo, const OpcoesExecucao& opcoes) {
    std::lock_guard<std::mutex> lock(g_bloqueio_nucleo);
    auto inicio = std::chrono::steady_clock::now();

    InterpretadorBrain vm(opcoes);
    std::string motivo = "fim";

    auto brutas = split_lines(codigo);
    std::vector<std::string> linhas;
    linhas.reserve(brutas.size());
    for (const auto& l : brutas) {
        linhas.push_back(normalizar_linha(l));
    }

    try {
        vm.executar_programa(linhas, 1);
    } catch (const ErroPrograma& e) {
        vm.escrever_linha(e.what());
    } catch (const ProgramaParado& p) {
        std::string msg = p.what();
        motivo = (msg.find("tempo") != std::string::npos) ? "tempo" : "parado";
        vm.escrever_linha("Programa parado: " + msg);
    } catch (const std::exception& e) {
        vm.escrever_linha("Erro interno: " + std::string(e.what()));
        motivo = "erro_interno";
    } catch (const Interromper&) {
        vm.escrever_linha("Erro: break só pode ser usado dentro de um ciclo (for ou while)");
    } catch (const Continuar&) {
        vm.escrever_linha("Erro: continue só pode ser usado dentro de um ciclo (for ou while)");
    } catch (const RetornoFuncao&) {
        vm.escrever_linha("Erro: return só pode ser usado dentro de uma função");
    } catch (...) {
        vm.escrever_linha("Erro interno desconhecido");
        motivo = "erro_interno";
    }

    vm.fechar_saida();
    double segundos = std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
    std::string texto = vm.saida_buf.str();

    std::vector<std::string> saida_linhas;
    if (!texto.empty()) {
        saida_linhas = split_lines(texto);
        if (!saida_linhas.empty() && saida_linhas.back().empty() && texto.back() == '\n') {
            saida_linhas.pop_back();
        }
    }

    return {texto, saida_linhas, motivo, vm.contador_erros, segundos};
}

} // namespace brain

// ============================================================
// Interface C
// ============================================================
namespace {
char* copiar_para_c(const std::string& t) {
    char* out = static_cast<char*>(std::malloc(t.size() + 1));
    if (out == nullptr) return nullptr;
    std::memcpy(out, t.c_str(), t.size() + 1);
    return out;
}
} // namespace

extern "C" char* brain_executar(const char* codigo, const char* entradas, const char* pasta_base,
                                double limite_seg, int* erros_out) {
    try {
        brain::OpcoesExecucao opts;
        opts.eco_entrada = false;
        opts.limite_segundos = limite_seg;
        if (pasta_base != nullptr && *pasta_base != '\0') opts.pasta_base = pasta_base;
        if (entradas != nullptr) {
            std::istringstream ss(entradas);
            std::string linha;
            while (std::getline(ss, linha)) {
                if (!linha.empty() && linha.back() == '\r') linha.pop_back();
                opts.entradas.push_back(linha);
            }
        }
        auto res = brain::executar_codigo(codigo != nullptr ? codigo : "", opts);
        if (erros_out != nullptr) *erros_out = res.erros;
        return copiar_para_c(res.saida);
    } catch (const std::exception& e) {
        if (erros_out != nullptr) *erros_out = -1;
        return copiar_para_c(std::string("Erro interno: ") + e.what() + "\n");
    } catch (...) {
        if (erros_out != nullptr) *erros_out = -1;
        return copiar_para_c("Erro interno desconhecido\n");
    }
}

extern "C" char* brain_validar(const char* codigo) {
    try {
        std::string out;
        for (const auto& p : brain::validar_codigo(codigo != nullptr ? codigo : "")) {
            out += "Linha " + std::to_string(p.linha) + ": " + p.mensagem + "\n";
        }
        return copiar_para_c(out);
    } catch (...) {
        return copiar_para_c("Erro interno ao validar\n");
    }
}

extern "C" const char* brain_versao(void) { return brain::BRAIN_VERSION; }

extern "C" void brain_libertar(char* texto) { std::free(texto); }
