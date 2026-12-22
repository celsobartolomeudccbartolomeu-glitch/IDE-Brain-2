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

#endif // BRAIN_INTERP_HPP
