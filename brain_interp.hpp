// ============================================================
// Brain Language v1.14b - Interface do Interpretador C++17
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
// ============================================================

#ifndef BRAIN_INTERP_HPP
#define BRAIN_INTERP_HPP

#include "brain_runtime.hpp"

namespace brain {

struct ResultadoExecucao {
    std::string saida;
    std::vector<std::string> linhas;
    std::string motivo; // "fim" | "tempo" | "parado" | "erro_interno"
    int erros = 0;
    double segundos = 0.0;
};

struct ProblemaValidacao {
    int linha = 0;
    std::string mensagem;
};

struct OpcoesExecucao {
    std::vector<std::string> entradas;
    double limite_segundos = 0.0; // 0 = sem limite
    std::atomic<bool>* parar = nullptr;
    std::function<void(const std::string&)> saida_fn = nullptr;
    std::function<bool(const std::string&, std::string&)> entrada_fn = nullptr;
    std::string pasta_base = "Brain";
    bool eco_entrada = true;
};

// Contrato idêntico ao v1.14a em Python
ResultadoExecucao executar_codigo(const std::string& codigo, const OpcoesExecucao& opcoes = {});
std::vector<ProblemaValidacao> validar_codigo(const std::string& codigo);

// Normalizador bilingue PT/EN (exposto para testes e futuro brainc)
std::string normalizar_linha(const std::string& linha);

} // namespace brain

// ============================================================
// Interface C (para Kotlin/JNI, Termux, Python ctypes, etc.)
// Todas as strings são UTF-8. O texto devolvido tem de ser
// libertado com brain_libertar().
// ============================================================
extern "C" {

// Executa um programa Brain e devolve a saída (sem eco das entradas).
//   codigo     - código-fonte Brain
//   entradas   - linhas para .scanln.Br separadas por '\n' (pode ser NULL)
//   pasta_base - pasta Brain (importar e ficheiro.*); NULL = "Brain"
//   limite_seg - limite de tempo em segundos (0 = sem limite)
//   erros_out  - se não for NULL, recebe o número de erros
char* brain_executar(const char* codigo, const char* entradas, const char* pasta_base,
                     double limite_seg, int* erros_out);

// Valida a estrutura dos blocos. Devolve "" se estiver tudo bem, ou uma
// linha por problema no formato "Linha N: mensagem".
char* brain_validar(const char* codigo);

// Versão do motor (não libertar).
const char* brain_versao(void);

// Liberta um texto devolvido por brain_executar / brain_validar.
void brain_libertar(char* texto);

} // extern "C"

#endif // BRAIN_INTERP_HPP
