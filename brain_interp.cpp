// ============================================================
// Brain Language v1.14b - Motor Interpretador C++17
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
// ============================================================

#include "brain_interp.hpp"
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

bool is_ident_start(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool is_ident_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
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

    if (!parece_atribuicao(s)) {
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
    std::unordered_map<std::string, BrainValor> antes;
    std::unordered_set<std::string> globais;
    std::vector<std::string> params;
};

struct InterpretadorBrain {
    RuntimeContext rt;
    OpcoesExecucao opts;
    std::ostringstream saida_buf;
    std::string pendente_linha;
    size_t idx_entrada = 0;

    std::unordered_map<std::string, BrainValor> variaveis;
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
    std::string interpolar_texto(const std::string& raw) {
        std::string out;
        size_t i = 0;
        while (i < raw.size()) {
            if (raw[i] == '{') {
                if (i + 1 < raw.size() && raw[i + 1] == '{') {
                    out.push_back('{');
                    i += 2;
                    continue;
                }
                size_t j = i + 1;
                int nivel = 1;
                while (j < raw.size() && nivel > 0) {
                    if (raw[j] == '{') nivel++;
                    else if (raw[j] == '}') nivel--;
                    ++j;
                }
                if (nivel != 0) throw ErroAvaliacao("chaveta '{' não fechada no texto");
                std::string expr = raw.substr(i + 1, j - i - 2);
                BrainValor v = eval_seguro(expr);
                out += v.to_string();
                i = j;
                continue;
            }
            if (raw[i] == '}' && i + 1 < raw.size() && raw[i + 1] == '}') {
                out.push_back('}');
                i += 2;
                continue;
            }
            out.push_back(raw[i]);
            ++i;
        }
        return out;
    }

    // --- Parser Recursivo Descendente de Expressões ---
    struct ExprParser {
        InterpretadorBrain& vm;
        const std::string& s;
        size_t pos = 0;

        ExprParser(InterpretadorBrain& v, const std::string& str) : vm(v), s(str) {}

        void skip_ws() {
            while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
        }

        bool match_str(const std::string& tok) {
            skip_ws();
            if (s.compare(pos, tok.size(), tok) == 0) {
                if (!tok.empty() && is_ident_char(tok.back()) && pos + tok.size() < s.size() && is_ident_char(s[pos + tok.size()])) {
                    return false;
                }
                pos += tok.size();
                return true;
            }
            return false;
        }

        BrainValor parse() {
            BrainValor v = parse_or();
            skip_ws();
            if (pos < s.size()) throw ErroAvaliacao("expressão inválida perto de '" + s.substr(pos) + "'");
            return v;
        }

        BrainValor parse_or() {
            BrainValor left = parse_and();
            while (match_str("or")) {
                BrainValor right = parse_and();
                left = BrainValor(left.truthy() || right.truthy());
            }
            return left;
        }

        BrainValor parse_and() {
            BrainValor left = parse_not();
            while (match_str("and")) {
                BrainValor right = parse_not();
                left = BrainValor(left.truthy() && right.truthy());
            }
            return left;
        }

        BrainValor parse_not() {
            if (match_str("not")) {
                return BrainValor(!parse_not().truthy());
            }
            return parse_compare();
        }

        BrainValor parse_compare() {
            BrainValor left = parse_bitor();
            while (true) {
                skip_ws();
                if (match_str("==")) {
                    left = BrainValor(left.equals(parse_bitor()));
                } else if (match_str("!=")) {
                    left = BrainValor(!left.equals(parse_bitor()));
                } else if (match_str("<=")) {
                    BrainValor r = parse_bitor();
                    left = BrainValor(left.less_than(r) || left.equals(r));
                } else if (match_str(">=")) {
                    BrainValor r = parse_bitor();
                    left = BrainValor(!left.less_than(r));
                } else if (match_str("<")) {
                    left = BrainValor(left.less_than(parse_bitor()));
                } else if (match_str(">")) {
                    BrainValor r = parse_bitor();
                    left = BrainValor(r.less_than(left));
                } else if (match_str("in")) {
                    BrainValor cont = parse_bitor();
                    if (cont.is_str() && left.is_str()) {
                        const auto& cs = std::get<std::string>(cont.dado);
                        const auto& ls = std::get<std::string>(left.dado);
                        left = BrainValor(cs.find(ls) != std::string::npos);
                    } else if (cont.is_lista()) {
                        const auto& l = *std::get<ListaPtr>(cont.dado);
                        bool achou = false;
                        for (const auto& item : l) {
                            if (item.equals(left)) { achou = true; break; }
                        }
                        left = BrainValor(achou);
                    } else if (cont.is_dict()) {
                        const auto& d = *std::get<DictPtr>(cont.dado);
                        left = BrainValor(d.count(left.to_string()) > 0);
                    } else {
                        throw ErroAvaliacao("tipos incompatíveis na operação");
                    }
                } else {
                    break;
                }
            }
            return left;
        }

        BrainValor parse_bitor() {
            BrainValor left = parse_bitxor();
            while (match_str("|")) {
                BrainValor r = parse_bitxor();
                left = BrainValor(left.as_int() | r.as_int());
            }
            return left;
        }

        BrainValor parse_bitxor() {
            BrainValor left = parse_bitand();
            while (match_str("^")) {
                BrainValor r = parse_bitand();
                left = BrainValor(left.as_int() ^ r.as_int());
            }
            return left;
        }

        BrainValor parse_bitand() {
            BrainValor left = parse_add();
            while (match_str("&")) {
                BrainValor r = parse_add();
                left = BrainValor(left.as_int() & r.as_int());
            }
            return left;
        }

        BrainValor parse_add() {
            BrainValor left = parse_mul();
            while (true) {
                skip_ws();
                if (pos < s.size() && s[pos] == '+' && s.compare(pos, 2, "+=") != 0) {
                    ++pos;
                    left = op_somar(left, parse_mul());
                } else if (pos < s.size() && s[pos] == '-' && s.compare(pos, 2, "-=") != 0) {
                    ++pos;
                    left = op_sub(left, parse_mul());
                } else {
                    break;
                }
            }
            return left;
        }
        BrainValor parse_mul() {
            BrainValor left = parse_unary();
            while (true) {
                skip_ws();
                if (pos + 1 < s.size() && s[pos] == '/' && s[pos + 1] == '/') {
                    pos += 2;
                    left = op_div_int(left, parse_unary());
                } else if (pos < s.size() && s[pos] == '*' && s.compare(pos, 2, "**") != 0) {
                    ++pos;
                    left = op_mult(left, parse_unary());
                } else if (pos < s.size() && s[pos] == '/') {
                    ++pos;
                    left = op_div(left, parse_unary());
                } else if (pos < s.size() && s[pos] == '%') {
                    ++pos;
                    left = op_mod(left, parse_unary());
                } else {
                    break;
                }
            }
            return left;
        }

        BrainValor parse_unary() {
            skip_ws();
            if (pos < s.size() && s[pos] == '-') {
                ++pos;
                BrainValor v = parse_unary();
                if (v.is_int()) return BrainValor(-std::get<int64_t>(v.dado));
                return BrainValor(-v.as_double());
            }
            if (pos < s.size() && s[pos] == '+') {
                ++pos;
                return parse_unary();
            }
            return parse_power();
        }

        BrainValor parse_power() {
            BrainValor base = parse_postfix();
            skip_ws();
            if (pos + 1 < s.size() && s[pos] == '*' && s[pos + 1] == '*') {
                pos += 2;
                return op_pot(base, parse_unary());
            }
            return base;
        }

        BrainValor parse_postfix() {
            BrainValor val = parse_primary();
            while (true) {
                skip_ws();
                if (pos < s.size() && s[pos] == '[') {
                    ++pos;
                    skip_ws();
                    bool tem_slice = false;
                    BrainValor idx1(int64_t{0});
                    bool tem_idx1 = false;
                    if (pos < s.size() && s[pos] != ':') {
                        idx1 = parse_or();
                        tem_idx1 = true;
                    }
                    skip_ws();
                    BrainValor idx2(int64_t{0});
                    bool tem_idx2 = false;
                    if (pos < s.size() && s[pos] == ':') {
                        tem_slice = true;
                        ++pos;
                        skip_ws();
                        if (pos < s.size() && s[pos] != ']') {
                            idx2 = parse_or();
                            tem_idx2 = true;
                        }
                    }
                    skip_ws();
                    if (pos >= s.size() || s[pos] != ']') throw ErroAvaliacao("falta fechar ']'");
                    ++pos;

                    if (tem_slice) {
                        if (val.is_str()) {
                            const auto& str = std::get<std::string>(val.dado);
                            int64_t sz = static_cast<int64_t>(str.size());
                            int64_t a = tem_idx1 ? idx1.as_int() : 0;
                            int64_t b = tem_idx2 ? idx2.as_int() : sz;
                            if (a < 0) a = std::max<int64_t>(0, sz + a);
                            if (b < 0) b = std::max<int64_t>(0, sz + b);
                            a = std::min<int64_t>(sz, std::max<int64_t>(0, a));
                            b = std::min<int64_t>(sz, std::max<int64_t>(a, b));
                            val = BrainValor(str.substr(static_cast<size_t>(a), static_cast<size_t>(b - a)));
                        } else if (val.is_lista()) {
                            const auto& l = *std::get<ListaPtr>(val.dado);
                            int64_t sz = static_cast<int64_t>(l.size());
                            int64_t a = tem_idx1 ? idx1.as_int() : 0;
                            int64_t b = tem_idx2 ? idx2.as_int() : sz;
                            if (a < 0) a = std::max<int64_t>(0, sz + a);
                            if (b < 0) b = std::max<int64_t>(0, sz + b);
                            a = std::min<int64_t>(sz, std::max<int64_t>(0, a));
                            b = std::min<int64_t>(sz, std::max<int64_t>(a, b));
                            auto sub = std::make_shared<BrainLista>(l.begin() + a, l.begin() + b);
                            val = BrainValor(sub);
                        } else {
                            throw ErroAvaliacao("tipos incompatíveis na operação");
                        }
                    } else {
                        if (!tem_idx1) throw ErroAvaliacao("índice vazio");
                        if (val.is_lista()) {
                            const auto& l = *std::get<ListaPtr>(val.dado);
                            int64_t idx = idx1.as_int();
                            if (idx < 0) idx += static_cast<int64_t>(l.size());
                            if (idx < 0 || idx >= static_cast<int64_t>(l.size())) {
                                throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
                            }
                            val = l[static_cast<size_t>(idx)];
                        } else if (val.is_str()) {
                            const auto& str = std::get<std::string>(val.dado);
                            int64_t idx = idx1.as_int();
                            if (idx < 0) idx += static_cast<int64_t>(str.size());
                            if (idx < 0 || idx >= static_cast<int64_t>(str.size())) {
                                throw ErroAvaliacao("posição fora do intervalo da lista ou do texto");
                            }
                            val = BrainValor(std::string(1, str[static_cast<size_t>(idx)]));
                        } else if (val.is_dict()) {
                            const auto& d = *std::get<DictPtr>(val.dado);
                            std::string k = idx1.to_string();
                            auto it = d.find(k);
                            if (it == d.end()) throw ErroAvaliacao("a chave '" + k + "' não existe");
                            val = it->second;
                        } else {
                            throw ErroAvaliacao("tipos incompatíveis na operação");
                        }
                    }
                } else {
                    break;
                }
            }
            return val;
        }

        BrainValor parse_primary() {
            skip_ws();
            if (pos >= s.size()) throw ErroAvaliacao("expressão incompleta");
            char c = s[pos];

            if (c == '(') {
                ++pos;
                BrainValor v = parse_or();
                skip_ws();
                if (pos >= s.size() || s[pos] != ')') throw ErroAvaliacao("falta fechar um parêntese");
                ++pos;
                return v;
            }

            if (c == '[') {
                ++pos;
                auto lista = std::make_shared<BrainLista>();
                skip_ws();
                if (pos < s.size() && s[pos] != ']') {
                    while (true) {
                        lista->push_back(parse_or());
                        skip_ws();
                        if (pos < s.size() && s[pos] == ',') { ++pos; skip_ws(); continue; }
                        break;
                    }
                }
                if (pos >= s.size() || s[pos] != ']') throw ErroAvaliacao("falta fechar ']'");
                ++pos;
                return BrainValor(lista);
            }

            if (c == '{') {
                ++pos;
                auto dict = std::make_shared<BrainDict>();
                skip_ws();
                if (pos < s.size() && s[pos] != '}') {
                    while (true) {
                        BrainValor k = parse_or();
                        skip_ws();
                        if (pos >= s.size() || s[pos] != ':') throw ErroAvaliacao("esperado ':' no dicionário");
                        ++pos;
                        BrainValor v = parse_or();
                        (*dict)[k.to_string()] = v;
                        skip_ws();
                        if (pos < s.size() && s[pos] == ',') { ++pos; skip_ws(); continue; }
                        break;
                    }
                }
                if (pos >= s.size() || s[pos] != '}') throw ErroAvaliacao("falta fechar '}'");
                ++pos;
                return BrainValor(dict);
            }

            if (c == '"') {
                ++pos;
                std::string raw;
                while (pos < s.size() && s[pos] != '"') {
                    if (s[pos] == '\\' && pos + 1 < s.size()) {
                        char nx = s[pos + 1];
                        if (nx == 'n') raw.push_back('\n');
                        else if (nx == 't') raw.push_back('\t');
                        else raw.push_back(nx);
                        pos += 2;
                    } else {
                        raw.push_back(s[pos++]);
                    }
                }
                if (pos >= s.size() || s[pos] != '"') throw ErroAvaliacao("aspas não fechadas");
                ++pos;
                if (raw.find('{') != std::string::npos || raw.find('}') != std::string::npos) {
                    return BrainValor(vm.interpolar_texto(raw));
                }
                return BrainValor(raw);
            }

            if (std::isdigit(static_cast<unsigned char>(c))) {
                size_t start = pos;
                bool tem_ponto = false;
                while (pos < s.size() && (std::isdigit(static_cast<unsigned char>(s[pos])) || (!tem_ponto && s[pos] == '.'))) {
                    if (s[pos] == '.') tem_ponto = true;
                    ++pos;
                }
                std::string num_s = s.substr(start, pos - start);
                if (tem_ponto) return BrainValor(std::stod(num_s));
                return BrainValor(static_cast<int64_t>(std::stoll(num_s)));
            }

            if (is_ident_start(c)) {
                size_t start = pos;
                while (pos < s.size() && is_ident_char(s[pos])) ++pos;
                std::string id = s.substr(start, pos - start);

                if (id == "True" || id == "true") return BrainValor(true);
                if (id == "False" || id == "false") return BrainValor(false);
                if (id == "None") return BrainValor(nullptr);

                if (id == "call") {
                    skip_ws();
                    size_t fn_start = pos;
                    while (pos < s.size() && is_ident_char(s[pos])) ++pos;
                    std::string fn_nome = s.substr(fn_start, pos - fn_start);
                    skip_ws();
                    if (pos < s.size() && s[pos] == '(') {
                        size_t p_ini = pos + 1;
                        int niv = 1;
                        bool asp = false;
                        ++pos;
                        while (pos < s.size() && niv > 0) {
                            if (s[pos] == '"' && s[pos - 1] != '\\') asp = !asp;
                            else if (!asp) {
                                if (s[pos] == '(') niv++;
                                else if (s[pos] == ')') niv--;
                            }
                            ++pos;
                        }
                        if (niv != 0) throw ErroAvaliacao("falta fechar um parêntese");
                        std::string inner = s.substr(p_ini, pos - p_ini - 1);
                        auto res = vm.chamar_funcao(fn_nome + "(" + inner + ")");
                        if (!res.first) throw ErroAvaliacao("", true);
                        if (res.second.is_null()) {
                            vm.mostrar_erro("Erro: A função não devolveu nenhum valor (falta return)");
                            throw ErroAvaliacao("", true);
                        }
                        return res.second;
                    }
                }

                skip_ws();
                if (pos < s.size() && s[pos] == '.') {
                    ++pos;
                    size_t sub_start = pos;
                    while (pos < s.size() && is_ident_char(s[pos])) ++pos;
                    std::string sub = s.substr(sub_start, pos - sub_start);
                    skip_ws();
                    if (pos < s.size() && s[pos] == '(') {
                        size_t p_ini = pos + 1;
                        int niv = 1;
                        bool asp = false;
                        ++pos;
                        while (pos < s.size() && niv > 0) {
                            if (s[pos] == '"' && s[pos - 1] != '\\') asp = !asp;
                            else if (!asp) {
                                if (s[pos] == '(') niv++;
                                else if (s[pos] == ')') niv--;
                            }
                            ++pos;
                        }
                        if (niv != 0) throw ErroAvaliacao("falta fechar um parêntese");
                        std::string inner = s.substr(p_ini, pos - p_ini - 1);
                        auto raw_args = dividir_topo(inner, ',');
                        std::vector<BrainValor> vargs;
                        for (const auto& a : raw_args) vargs.push_back(vm.eval_seguro(a));
                        auto r = vm.rt.chamar_biblioteca(id, sub, vargs);
                        if (!r.tem_valor) {
                            vm.mostrar_erro("Erro: este comando não devolve nenhum valor");
                            throw ErroAvaliacao("", true);
                        }
                        return r.valor;
                    }
                }

                auto it = vm.variaveis.find(id);
                if (it == vm.variaveis.end()) {
                    throw ErroAvaliacao("a variável '" + id + "' não existe");
                }
                return it->second;
            }

            throw ErroAvaliacao("caractere inesperado na expressão: '" + std::string(1, c) + "'");
        }
    };

    BrainValor eval_seguro(const std::string& expr) {
        std::string norm = normalizar_linha(expr);
        ExprParser p(*this, norm);
        return p.parse();
    }

    BrainValor avaliar_expressao(const std::string& expr) {
        try {
            return eval_seguro(expr);
        } catch (const ErroAvaliacao&) {
            throw;
        } catch (...) {
            return BrainValor(expr);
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
        BrainValor* cont = &it->second;
        for (size_t k = 0; k + 1 < a.idxs.size(); ++k) {
            BrainValor idx = eval_seguro(a.idxs[k]);
            if (cont->is_lista()) {
                auto& l = *std::get<ListaPtr>(cont->dado);
                int64_t p = idx.as_int();
                if (p < 0) p += static_cast<int64_t>(l.size());
                if (p < 0 || p >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição fora do intervalo da lista");
                cont = &l[static_cast<size_t>(p)];
            } else if (cont->is_dict()) {
                auto& d = *std::get<DictPtr>(cont->dado);
                std::string key = idx.to_string();
                auto dit = d.find(key);
                if (dit == d.end()) throw ErroAvaliacao("a chave '" + key + "' não existe");
                cont = &dit->second;
            } else {
                throw ErroAvaliacao("'" + a.nome + "' não permite alterar por posição");
            }
        }
        BrainValor ultimo = eval_seguro(a.idxs.back());
        if (cont->is_str()) throw ErroAvaliacao("um texto não se altera por posição (use texto.trocar)");
        if (cont->is_lista()) {
            auto& l = *std::get<ListaPtr>(cont->dado);
            int64_t p = ultimo.as_int();
            if (p < 0) p += static_cast<int64_t>(l.size());
            if (p < 0 || p >= static_cast<int64_t>(l.size())) throw ErroAvaliacao("posição fora do intervalo da lista");
            l[static_cast<size_t>(p)] = v;
        } else if (cont->is_dict()) {
            auto& d = *std::get<DictPtr>(cont->dado);
            d[ultimo.to_string()] = v;
        } else {
            throw ErroAvaliacao("'" + a.nome + "' não permite alterar por posição");
        }
    }

    BrainValor operar_composto(const std::string& op, const BrainValor& a, const BrainValor& b) const {
        if (op == "+")  return op_somar(a, b);
        if (op == "-")  return op_sub(a, b);
        if (op == "*")  return op_mult(a, b);
        if (op == "/")  return op_div(a, b);
        if (op == "//") return op_div_int(a, b);
        if (op == "%")  return op_mod(a, b);
        if (op == "**") return op_pot(a, b);
        throw ErroAvaliacao("operador desconhecido: " + op);
    }

    BrainValor valor_argumento(const std::string& token) {
        std::string t = trim(token);
        if (t.size() >= 2 && t.front() == '"' && t.back() == '"') {
            return eval_seguro(t);
        }
        return avaliar_expressao(t);
    }

    struct ResLibExec {
        bool ok = false;
        BrainValor valor;
        bool tem_valor = false;
        bool mostrar_direto = false;
    };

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
        if (resto.size() >= 2 && resto.front() == '(' && resto.back() == ')') {
            raw_args = dividir_topo(resto.substr(1, resto.size() - 2), ',');
        } else {
            raw_args = dividir_topo(resto);
        }

        try {
            std::vector<BrainValor> vargs;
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

        size_t p_open = s.find('(');
        if (p_open != std::string::npos && s.back() == ')') {
            nome = trim(s.substr(0, p_open));
            args = dividir_topo(s.substr(p_open + 1, s.size() - p_open - 2), ',');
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

    std::pair<bool, BrainValor> calcular_valor(const std::string& valor_raw) {
        std::string valor = trim(valor_raw);
        if (valor.size() >= 2 && valor.front() == '"' && valor.back() == '"') {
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

        if (valor.rfind("call ", 0) == 0 && valor.find('(') == std::string::npos) {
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
                if (r.is_float()) r = normalizar_numero(std::get<double>(r.dado));
                return {true, r};
            } catch (const ErroAvaliacao& e) {
                mostrar_erro("Erro: " + std::string(e.what()));
                return {false, BrainValor()};
            }
        }

        return {true, avaliar_expressao(valor)};
    }

    void imprimir_texto(const std::string& texto_raw) {
        std::string texto = trim(texto_raw);
        if (texto.rfind("call ", 0) == 0 && texto.find('(') == std::string::npos) {
            auto r = chamar_funcao(texto.substr(5));
            if (r.first && !r.second.is_null()) escrever_linha(r.second.to_string());
            return;
        }
        size_t dot = texto.find('.');
        if (dot != std::string::npos) {
            std::string lib = texto.substr(0, dot);
            if ((lib == "lista" || lib == "texto" || lib == "converter" || lib == "aleatorio" || lib == "ficheiro" || lib == "dicionario") &&
                texto.find('(') == std::string::npos) {
                auto r = executar_biblioteca_linha(texto);
                if (r.ok && r.tem_valor) escrever_linha(r.valor.to_string());
                return;
            }
        }
        auto vit = variaveis.find(texto);
        if (vit != variaveis.end()) {
            escrever_linha(vit->second.to_string());
            return;
        }
        try {
            BrainValor v = eval_seguro(texto);
            escrever_linha(v.to_string());
        } catch (const ErroAvaliacao&) {
            throw;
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
        if (arg[0] == '.' || arg.find("..") != std::string::npos) {
            throw ErroAvaliacao("nome de ficheiro inválido (sem pastas; só letras, números, espaço, - _ e .)");
        }
        if (arg.find('.') == std::string::npos) arg += ".br";

        std::vector<std::string> nomes = {arg};
        if (arg.size() > 3 && arg.substr(arg.size() - 3) == ".br") {
            nomes.push_back(arg.substr(0, arg.size() - 3) + ".brain");
        }

        fs::path encontrado;
        for (const auto& n : nomes) {
            std::vector<fs::path> cands = {fs::path(rt.pasta_brain) / n, fs::path(n)};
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
                        escrever_linha(args[0] + " graus = " + r.to_string() + " radianos");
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
                        escrever_linha(args[0] + " graus = " + r.to_string() + " radianos");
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
            BrainValor atual(int64_t{0});
            auto it = variaveis.find(partes[0]);
            if (it != variaveis.end()) atual = it->second;
            BrainValor novo = avaliar_expressao(partes[1]);
            variaveis[partes[0]] = op_somar(atual, novo);
            return;
        }

        if (linha.rfind("call ", 0) == 0) {
            auto r = chamar_funcao(linha.substr(5));
            if (r.first && !r.second.is_null()) escrever_linha(r.second.to_string());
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
                        escrever_linha(r.valor.to_string());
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
                if (r.first) mostrar_erro("Erro: " + r.second.to_string());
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
                if (tipo == "char" && val_s.size() == 1 && val_s[0] != '"' && variaveis.count(val_s) == 0) {
                    variaveis[nome] = BrainValor(val_s);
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

              // Operações clássicas: soma / sub / multiplica / div
        for (const char* op_cmd : {"soma ", "sub ", "multiplica ", "div "}) {
            if (linha.rfind(op_cmd, 0) == 0) {
                std::string op = trim(op_cmd);
                auto partes = dividir_topo(linha.substr(op.size()));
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
                if (op == "soma") escrever_linha(op_somar(a, b).to_string());
                else if (op == "sub") escrever_linha(op_sub(a, b).to_string());
                else if (op == "multiplica") escrever_linha(op_mult(a, b).to_string());
                else if (op == "div") escrever_linha(op_div(a, b).to_string());
                return;
            }
        }

        if (linha == ".limite_ciclos" || linha.rfind(".limite_ciclos ", 0) == 0) {
            std::string arg = (linha.size() > 15) ? trim(linha.substr(15)) : "";
            if (arg.empty()) {
                escrever_linha("Limite do while: " + std::to_string(limite_ciclos) + " voltas");
            } else {
                try {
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
                pergunta = p.second.to_string();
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
            try {
                variaveis[nome] = parse_numero_texto(entrada);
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
                            if (col.is_lista()) {
                                valores = *std::get<ListaPtr>(col.dado);
                            } else if (col.is_str()) {
                                for (char ch : std::get<std::string>(col.dado)) {
                                    valores.emplace_back(std::string(1, ch));
                                }
                            } else if (col.is_dict()) {
                                for (const auto& [k, _] : *std::get<DictPtr>(col.dado)) {
                                    valores.emplace_back(k);
                                }
                            } else {
                                throw ErroAvaliacao("Erro no for: só se percorre uma lista, um dicionário ou um texto");
                            }
                        } catch (const ErroAvaliacao& e) {
                            if (!e.mostrada) mostrar_erro("Erro no for: " + std::string(e.what()));
                            i = pos_end + 1;
                            continue;
                        }
                        for (const auto& v : valores) {
                            variaveis[var_for] = v;
                            profundidade_ciclos++;
                            try {
                                executar_programa(corpo, inicio + static_cast<int>(i + 1));
                            } catch (const Interromper&) {
                                profundidade_ciclos--;
                                break;
                            } catch (const Continuar&) {
                                profundidade_ciclos--;
                                continue;
                            } catch (...) {
                                profundidade_ciclos--;
                                throw;
                            }
                            profundidade_ciclos--;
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
                            ini_v = eval_seguro(ini_s).as_int();
                            fim_v = eval_seguro(fim_s).as_int();
                            step_v = eval_seguro(step_s).as_int();
                        } catch (const ErroAvaliacao& e) {
                            if (!e.mostrada) mostrar_erro("Erro no for: " + std::string(e.what()));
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
                            profundidade_ciclos++;
                            try {
                                executar_programa(corpo, inicio + static_cast<int>(i + 1));
                            } catch (const Interromper&) {
                                profundidade_ciclos--;
                                break;
                            } catch (const Continuar&) {
                                profundidade_ciclos--;
                                continue;
                            } catch (...) {
                                profundidade_ciclos--;
                                throw;
                            }
                            profundidade_ciclos--;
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
                    profundidade_ciclos++;
                    try {
                        executar_programa(corpo_do, inicio + static_cast<int>(i + 1));
                    } catch (const Interromper&) {
                        profundidade_ciclos--;
                        break;
                    } catch (const Continuar&) {
                        profundidade_ciclos--;
                    } catch (...) {
                        profundidade_ciclos--;
                        throw;
                    }
                    profundidade_ciclos--;

                    linha_atual = inicio + static_cast<int>(pos_end);
                    bool terminou = false;
                    try {
                        terminou = eval_seguro(condicao).truthy();
                    } catch (const ErroAvaliacao& e) {
                        if (!e.mostrada) mostrar_erro("Erro no until: " + std::string(e.what()));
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
                    }
                    if (!res) break;
                    profundidade_ciclos++;
                    try {
                        executar_programa(corpo_w, inicio + static_cast<int>(i + 1));
                    } catch (const Interromper&) {
                        profundidade_ciclos--;
                        break;
                    } catch (const Continuar&) {
                        profundidade_ciclos--;
                    } catch (...) {
                        profundidade_ciclos--;
                        throw;
                    }
                    profundidade_ciclos--;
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
