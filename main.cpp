// ============================================================
// Brain Language v1.14b - CLI, Testes e Benchmark (C++17)
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
// ============================================================

#include "brain_interp.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace brain;

namespace {

std::string ler_ficheiro_texto(const std::string& caminho) {
    std::ifstream f(caminho);
    if (!f) throw std::runtime_error("Não foi possível abrir o ficheiro: " + caminho);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void rodar_benchmark() {
    std::cout << "=== Benchmark Brain Language " << BRAIN_VERSION << " ===\n";
    const std::string codigo = R"(
total = 0
for i = 1 to 100000
    soma_silencio total i
endfor
.write.line total
)";
    OpcoesExecucao opts;
    auto res = executar_codigo(codigo, opts);
    double iter_por_seg = (res.segundos > 0.0) ? (100000.0 / res.segundos) : 0.0;

    std::cout << "Saida: " << trim(res.saida) << "\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Tempo C++17: " << res.segundos << " segundos\n";
    std::cout << std::fixed << std::setprecision(0);
    std::cout << "Velocidade:  " << iter_por_seg << " iteracoes/segundo (vs ~16.000 no Python)\n";
}

int rodar_bateria_testes() {
    int passou = 0;
    int total = 0;

    auto verificar = [&](const std::string& nome, const std::string& codigo, const std::string& esperado,
                         const std::vector<std::string>& entradas = {}) {
        total++;
        OpcoesExecucao opts;
        opts.entradas = entradas;
        opts.eco_entrada = false;
        auto res = executar_codigo(codigo, opts);
        std::string obtido = trim(res.saida);
        std::string esp = trim(esperado);
        if (obtido == esp) {
            passou++;
            std::cout << "[PASSOU] " << nome << "\n";
        } else {
            std::cout << "[FALHOU] " << nome << "\n";
            std::cout << "  Esperado: [" << esp << "]\n";
            std::cout << "  Obtido:   [" << obtido << "]\n";
        }
    };

    // 1. Basico, tipos e interpolacao
    verificar("01_basico_e_interpolacao", R"(
int x = 10 + 5
float y = 3.5 * 2
nome = "Brain"
.write.line "{nome}: {x} e {y}"
)", "Brain: 15 e 7");

    // 2. Bilingue (Portugues + Ingles)
    verificar("02_bilingue_pt_en", R"(
numeros = [3, 1, 2]
list.sort numeros
lista.adicionar numeros 4
se lista.tamanho(numeros) == 4
    .escrever.linha numeros[0]
    .escrever.linha numeros[3]
fimse
)", "1\n4");

    // 3. Funcoes recursivas e escopo
    verificar("03_funcoes_recursao", R"(
func fat n
    if n <= 1
        return 1
    endif
    r = call fat (n - 1)
    return n * r
endfunc
.write.line call fat 6
)", "720");

    // 4. Switch, Do/Until e Try/Catch
    verificar("04_switch_do_try", R"(
x = 1
do
    x += 1
until x == 3
switch x
    case 3
        .write.line "tres"
    default
        .write.line "outro"
endswitch
try
    throw "falha propositada"
catch err
    .write.line "Apanhado: {err}"
endtry
)", "tres\nApanhado: falha propositada");

    // 5. Dicionarios e c.maths
    verificar("05_dicionarios_cmaths", R"(
d = {"nota": 16}
d["extra"] = raiz 16
.write.line d["nota"] + d["extra"]
)", "20");

    // 6. Validador de blocos
    total++;
    auto probs = validar_codigo("try\n  .write.line 1\n");
    if (probs.size() == 1 && probs[0].mensagem == "try sem endtry") {
        passou++;
        std::cout << "[PASSOU] 06_validador_blocos\n";
    } else {
        std::cout << "[FALHOU] 06_validador_blocos\n";
    }

    std::cout << "\nResumo: " << passou << " de " << total << " testes passaram.\n";
    return (passou == total) ? 0 : 1;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Brain Language " << BRAIN_VERSION << " - " << BRAIN_AUTHOR << "\n";
        std::cout << "Uso:\n";
        std::cout << "  " << argv[0] << " <ficheiro.br>           Executa um programa Brain\n";
        std::cout << "  " << argv[0] << " --validar <ficheiro.br> Valida a estrutura dos blocos\n";
        std::cout << "  " << argv[0] << " --test                  Corre a bateria de testes C++17\n";
        std::cout << "  " << argv[0] << " --bench                 Mede a velocidade (100.000 ciclos)\n";
        return 0;
    }

    std::string arg1 = argv[1];
    if (arg1 == "--bench") {
        rodar_benchmark();
        return 0;
    }
    if (arg1 == "--test") {
        return rodar_bateria_testes();
    }
    if (arg1 == "--validar") {
        if (argc < 3) {
            std::cerr << "Indique o ficheiro .br para validar.\n";
            return 1;
        }
        try {
            std::string codigo = ler_ficheiro_texto(argv[2]);
            auto probs = validar_codigo(codigo);
            if (probs.empty()) {
                std::cout << "Estrutura valida (0 problemas).\n";
                return 0;
            }
            for (const auto& p : probs) {
                std::cout << "Linha " << p.linha << ": " << p.mensagem << "\n";
            }
            return 1;
        } catch (const std::exception& e) {
            std::cerr << e.what() << "\n";
            return 1;
        }
    }

    try {
        std::string codigo = ler_ficheiro_texto(arg1);
        OpcoesExecucao opts;
        opts.eco_entrada = true;
        opts.saida_fn = [](const std::string& linha) {
            std::cout << linha << "\n";
        };
        opts.entrada_fn = [](const std::string&, std::string& out) -> bool {
            if (!std::getline(std::cin, out)) return false;
            return true;
        };

        auto res = executar_codigo(codigo, opts);
        return (res.erros == 0 && res.motivo == "fim") ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
