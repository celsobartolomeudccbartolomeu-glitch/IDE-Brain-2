# ============================================================
# Brain Language - (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
# Autor: Celso Bartolomeu (com apoio de um agente de IA)
# Identificação: BRAIN-CB-95F3EFD4F2E14FAA
# Não é permitido remover este aviso, nem copiar, modificar ou
# distribuir este código sem autorização do autor.
# ============================================================

# Brain Language v1.14a
# ADIÇÃO v1.14a: núcleo separado executar_codigo(codigo, entradas, ...) (sem input(), sem pausas, sem limpar ecrã, com limite de tempo e paragem),
#   validar_codigo(codigo) (estrutura dos blocos antes de correr) e o terminal passa a arrancar só quando o ficheiro é executado (python Brain.py). Nenhum comando novo.
# Brain Language v1.13_test-fix11
# ADIÇÃO v1.13_test-fix11: nomes alternativos em inglês e em português para bibliotecas, subcomandos, palavras de controlo,
#   tipos, operações, c.maths e comandos de ponto (os nomes antigos continuam a funcionar). Ex.: lista.add = lista.adicionar = list.add
# Brain Language v1.13_test-fix10_cplt
# ADIÇÃO v1.13_test-fix10_cplt: int/float/char/bool aceitam expressões (int x = a + b, bool ok = n > 3, float m = call f(2)); switch sem case também recusa código solto
# Brain Language v1.13_test-fix10
# ADIÇÃO v1.13_test-fix10: .scanln.Br nome "pergunta" (pergunta personalizada, aceita {variáveis}); nome validado; fim da entrada dá erro
# Brain Language v1.13_test-fix9
# ADIÇÃO v1.13_test-fix9: try / catch nome / endtry (+ throw), switch / case / default / endswitch, do / until
# Brain Language v1.13_test-fix8
# ADIÇÃO v1.13_test-fix8: importar "modulo.br" (usar funções e variáveis de outro ficheiro); erros indicam o ficheiro
# Brain Language v1.13_test-fix7
# ADIÇÃO v1.13_test-fix7: dicionários {"chave": valor}, d["chave"], d["chave"] = v, dicionario.* (tamanho/chaves/valores/existe/obter/remover/limpar), for chave in d, listas e dicionários aninhados
# Brain Language v1.13_test-fix6
# ADIÇÃO v1.13_test-fix6: print removido (só .write.line); erro para variável inexistente; lista.x(...) dentro de contas e condições;
#   lista[i] = v; += -= *= /= //= %= **=; "Olá {nome}" e "Pontos: " + 10; limite do while configurável (.limite_ciclos); Ctrl+C pára o programa
# Brain Language v1.13_test-fix5
# ADIÇÃO v1.13_test-fix5: biblioteca ficheiro.* (escrever/acrescentar/ler/linhas/existe/apagar/listar) na pasta Brain/dados
# Brain Language v1.13_test-fix4
# ADIÇÃO v1.13_test-fix4: bibliotecas converter.* (numero/inteiro/decimal/texto) e aleatorio.* (inteiro/decimal/escolher/misturar/semente)
# Brain Language v1.13_test-fix3
# ADIÇÃO v1.13_test-fix3: bibliotecas lista.* e texto.*, for item in lista, print "a" + "b" corrigido
# Brain Language v1.13_test-fix2
# ADIÇÃO v1.13_test-fix2: break/continue nos ciclos; variáveis locais nas funções (global nome para usar as de fora)
# Brain Language v1.13_test-fix1
# ADIÇÃO v1.13_test-fix1: erros com número de linha (Linha N: ...) e elif
# Brain Language v1.13 - Etapa 2
# ADIÇÃO v1.13: funções com parâmetros e resultado (func nome a b / return / x = call nome 2 3)
# Brain Language v1.11 - Etapa 2
# Desenvolvida por: Celso Bartolomeu e agente de IA
# Novidades Etapa 2: func/endfunc/call, for/endfor, .save/.load/.list (.brain e .txt)
# ADIÇÃO v1.12 (SEM APAGAR NADA DO v1.11):
# - Fix .saveas Opção 1/2/3 (cria pasta antes de salvar + expanduser)
# - 4 operações: soma a b / soma a + a / soma 5 + 5
# - Nova biblioteca c.maths (potencia, raiz, angulo, sin, cos, tan, log...)
# - Novas mensagens usam mensagem_temporaria (desaparecem em 5s)
# - .saveas / .edit / autosave (newfile.brain 24h)

import time
import io
import contextlib
import os
import re
import glob
import math
import ast
import sys
import shutil
import random

__author__ = "Celso Bartolomeu"
BRAIN_ID = "BRAIN-CB-95F3EFD4F2E14FAA"

# --- Modo rápido: inicie com --fast (ou BRAIN_FAST=1) para pular esperas ---
MODO_RAPIDO = "--fast" in sys.argv or os.environ.get("BRAIN_FAST") == "1"

# --- ADIÇÃO v1.12: Autosave ---
PASTA_BRAIN = "Brain"
PASTA_AUTOSAVE = os.path.join(PASTA_BRAIN, "autosave")
AUTOSAVE_FILE = os.path.join(PASTA_AUTOSAVE, "newfile.br")
TEMPO_AUTOSAVE = 24 * 60 * 60
os.makedirs(PASTA_BRAIN, exist_ok=True)
os.makedirs(PASTA_AUTOSAVE, exist_ok=True)

def limpar_autosave_antigo():
    if os.path.exists(AUTOSAVE_FILE):
        idade = time.time() - os.path.getmtime(AUTOSAVE_FILE)
        if idade > TEMPO_AUTOSAVE:
            os.remove(AUTOSAVE_FILE)

def autosave_append(linha):
    if linha.strip().startswith("."):
        return
    if linha.strip() == "":
        return
    try:
        with open(AUTOSAVE_FILE, "a", encoding="utf-8") as f:
            f.write(linha + "\n")
    except Exception:
        pass

def confirmar_autosave(nome_final, pasta_destino):
    # newfile.br deixa de existir e vira o nome escolhido
    if os.path.exists(AUTOSAVE_FILE):
        try:
            os.remove(AUTOSAVE_FILE)
        except Exception:
            pass
    mensagem_temporaria(f"[Autosave] newfile.br renomeado para {nome_final}")

limpar_autosave_antigo()

# --- ADIÇÃO v1.12: Estado do .edit e c.maths ---
modo_edit = False
edit_file = ""
edit_lines = []
cmaths_carregada = False
estado_tempo = {}

class ErroPrograma(Exception):
    """Erro de estrutura que para o programa."""

class Interromper(Exception):
    """Usada pelo 'break'."""

class Continuar(Exception):
    """Usada pelo 'continue'."""

class RetornoFuncao(Exception):
    """Usada pelo 'return' para sair de uma função com um valor."""
    def __init__(self, valor=None):
        self.valor = valor

LIMITE_CICLOS = 1000000    # voltas máximas de um while (protege contra ciclos infinitos)
LIMITE_PROFUNDIDADE = 200   # chamadas de funções umas dentro das outras
profundidade_funcoes = 0
profundidade_ciclos = 0  # ciclos (for/while) abertos na função atual
quadros = []             # variáveis guardadas de cada função em execução
linha_atual = 0          # número da linha do programa que está a ser executada (0 = modo direto)
pilha_funcoes = []       # nomes das funções em execução
contexto_ficheiro = []   # ficheiro .br em execução (None = programa principal)
funcoes_ficheiro = {}    # nome da função -> ficheiro importado onde foi criada
modulos_importados = set()
profundidade_importacao = 0
LIMITE_IMPORTACAO = 10   # importar dentro de importar
funcoes_inicio = {}      # nome da função -> número da primeira linha do corpo

def com_linha(msg):
    """Acrescenta 'Linha N:' (e a função, se houver) à mensagem de erro."""
    if linha_atual and not msg.startswith("Linha "):
        onde = f"Linha {linha_atual}"
        partes = []
        if contexto_ficheiro and contexto_ficheiro[-1]:
            partes.append(contexto_ficheiro[-1])
        if pilha_funcoes:
            partes.append(f"função {pilha_funcoes[-1]}")
        if partes:
            onde += f" ({', '.join(partes)})"
        msg = f"{onde}: {msg}"
    return msg

class ErroCapturado(BaseException):
    """Erro dentro de um try: em vez de ser mostrado, passa para o catch. (BaseException para
    não ser apanhado por 'except Exception' no meio do caminho.)"""
    def __init__(self, msg):
        super().__init__(msg)
        self.msg = msg

capturas = []            # um elemento por try em execução

LIMITE_ERROS = 100       # erros seguidos num programa antes de o parar (evita milhões de mensagens num ciclo)
contador_erros = 0

def mostrar_erro(msg):
    global contador_erros
    if capturas:
        raise ErroCapturado(msg[len("Erro: "):] if msg.startswith("Erro: ") else msg)
    print(com_linha(msg))
    if linha_atual:
        contador_erros += 1
        if contador_erros > LIMITE_ERROS:
            raise ErroPrograma(f"Programa parado: mais de {LIMITE_ERROS} erros")
sys.setrecursionlimit(10000)

# --- v1.14a: ganchos usados pelo núcleo separado (no terminal fazem o que sempre fizeram) ---
class ProgramaParado(BaseException):
    """Paragem pedida de fora (limite de tempo ou botão parar). BaseException para nenhum except Exception a esconder."""

_ler_entrada = input             # o núcleo troca por uma função que lê da lista de entradas
_prazo = None                    # instante (time.monotonic) em que o programa tem de parar
_parar_evento = None             # threading.Event; quando ativo, o programa pára
_motivo_parada = ""

def _limpar_ecra():
    os.system("cls" if os.name == "nt" else "clear")

def _verificar_parar():
    if _prazo is not None and time.monotonic() > _prazo:
        raise ProgramaParado("limite de tempo excedido")
    if _parar_evento is not None and _parar_evento.is_set():
        raise ProgramaParado("pedido de paragem")

def _arranque_terminal():
    print("Brain Script Interpreter iniciado")
    if not MODO_RAPIDO:
        time.sleep(5)
        _limpar_ecra()

variaveis = {}
funcoes = {}  # nome -> lista de linhas do corpo
parametros_funcoes = {}  # nome -> lista de nomes dos parâmetros
modo_programa = False
programa = []

def mensagem_temporaria(texto, segundos=5):
    """Mostra a mensagem, espera 5s e apaga todas as linhas que ela ocupou."""
    print(texto)
    if MODO_RAPIDO:
        return
    time.sleep(segundos)
    try:
        largura = os.get_terminal_size().columns
    except Exception:
        largura = 80
    n_linhas = (len(texto) + largura - 1) // largura
    if n_linhas < 1:
        n_linhas = 1
    for _ in range(n_linhas):
        print("\033[1A\033[2K", end="", flush=True)

def tipo_dado(tipo, nome, valor):
    if tipo == "int":
        try:
            variaveis[nome] = int(valor)
        except ValueError:
            mostrar_erro("Erro: Valor inválido para int")
    elif tipo == "float":
        try:
            variaveis[nome] = float(valor)
        except ValueError:
            mostrar_erro("Erro: Valor inválido para float")
    elif tipo == "char":
        # CORREÇÃO: char aceita exatamente 1 caractere
        if len(str(valor)) == 1:
            variaveis[nome] = str(valor)
        else:
            mostrar_erro("Erro: char aceita apenas 1 caractere")
    elif tipo == "bool":
        if valor in ["true", "True", "1"]:
            variaveis[nome] = True
        elif valor in ["false", "False", "0"]:
            variaveis[nome] = False
        else:
            mostrar_erro("Erro: Valor inválido para bool")
    else:
        mostrar_erro("Erro: Tipo de dado desconhecido")

def converter_tipo(tipo, v):
    """Converte o valor de uma expressão para o tipo declarado; ValueError se não der."""
    if tipo == "int":
        if isinstance(v, bool):
            raise ValueError("Valor inválido para int")
        if isinstance(v, int):
            return v
        if isinstance(v, float) and v == v and v not in (float("inf"), float("-inf")) and v == int(v):
            return int(v)
        if isinstance(v, str) and re.fullmatch(r"\s*[+-]?\d+\s*", v):
            return int(v)
        raise ValueError("Valor inválido para int (precisa de um número inteiro)")
    if tipo == "float":
        if isinstance(v, bool):
            raise ValueError("Valor inválido para float")
        if isinstance(v, (int, float)):
            return float(v)
        if isinstance(v, str):
            try:
                return float(v)
            except ValueError:
                pass
        raise ValueError("Valor inválido para float")
    if tipo == "char":
        if isinstance(v, str) and len(v) == 1:
            return v
        raise ValueError("char aceita apenas 1 caractere")
    if tipo == "bool":
        if isinstance(v, bool):
            return v
        if isinstance(v, int) and v in (0, 1):
            return bool(v)
        if isinstance(v, str) and v in ("true", "True", "false", "False"):
            return v in ("true", "True")
        raise ValueError("Valor inválido para bool (precisa de True/False, 0/1 ou uma comparação)")
    raise ValueError("Tipo de dado desconhecido")

def soma(a, b):
    return a + b

def sub(a, b):
    return a - b

def multiplica(a, b):
    return a * b

def div(a, b):
    if b != 0:
        return a / b
    else:
        mostrar_erro("Erro: Divisão por zero")
        return None

def para_numero(v):
    """CORREÇÃO: converte para int quando possível, senão float; None se inválido."""
    if isinstance(v, bool):
        return None
    if isinstance(v, (int, float)):
        return v
    try:
        return int(str(v))
    except (ValueError, TypeError):
        try:
            return float(str(v))
        except (ValueError, TypeError):
            return None

def normaliza_resultado(r):
    """CORREÇÃO: 7.0 aparece como 7."""
    if isinstance(r, float) and r.is_integer():
        return int(r)
    return r

NOS_PERMITIDOS = (
    ast.Expression, ast.Constant, ast.Name, ast.Load,
    ast.BinOp, ast.UnaryOp, ast.BoolOp, ast.Compare,
    ast.operator, ast.unaryop, ast.boolop, ast.cmpop,
    ast.Tuple, ast.List, ast.Dict, ast.Subscript, ast.Slice,
)

class ErroAvaliacao(Exception):
    """Erro numa expressão. 'mostrada' = a mensagem já foi escrita."""
    def __init__(self, msg=None, mostrada=False):
        super().__init__(msg or "")
        self.mostrada = mostrada

def relatar(e, prefixo=None):
    if getattr(e, "mostrada", False):
        return
    mostrar_erro(f"{prefixo or 'Erro'}: {e}")

def relatar_ou(e, generica):
    if isinstance(e, ErroAvaliacao):
        relatar(e, generica.split(":")[0])
    else:
        mostrar_erro(generica)

NOMES_INTERNOS = ("__soma__", "__interp__", "__pot__", "__mult__")
LIMITE_EXPOENTE = 10000
LIMITE_REPETICAO = 1000000
_contador_tmp = 0

def _num_puro(x):
    return isinstance(x, (int, float)) and not isinstance(x, bool)

def _somar(a, b):
    """+ que também junta texto com número: "Pontos: " + 10."""
    if isinstance(a, str) and _num_puro(b):
        return a + str(normaliza_resultado(b))
    if isinstance(b, str) and _num_puro(a):
        return str(normaliza_resultado(a)) + b
    return a + b

def _pot(a, b):
    if _num_puro(a) and _num_puro(b) and abs(b) > LIMITE_EXPOENTE and abs(a) > 1:
        raise ErroAvaliacao("potência demasiado grande")
    return a ** b

def _mult(a, b):
    for x, y in ((a, b), (b, a)):
        if isinstance(x, (str, list)) and isinstance(y, int) and not isinstance(y, bool) and len(x) * max(y, 0) > LIMITE_REPETICAO:
            raise ErroAvaliacao("resultado demasiado grande")
    return a * b

def _interpolar(texto):
    """"Olá {nome}" -> valor da variável (ou expressão) dentro das chavetas. {{ e }} dão { e }."""
    def troca(m):
        g = m.group(0)
        if g == "{{":
            return "{"
        if g == "}}":
            return "}"
        v = eval_seguro(m.group(1))
        return str(normaliza_resultado(v))
    return re.sub(r"\{\{|\}\}|\{([^{}]+)\}", troca, texto)

class _Transformar(ast.NodeTransformer):
    """Depois de validar a expressão, troca + * ** e textos com {} por funções internas."""
    def _chama(self, nome, args):
        return ast.Call(func=ast.Name(id=nome, ctx=ast.Load()), args=args, keywords=[])
    def visit_BinOp(self, no):
        self.generic_visit(no)
        if isinstance(no.op, ast.Add):
            return self._chama("__soma__", [no.left, no.right])
        if isinstance(no.op, ast.Pow):
            return self._chama("__pot__", [no.left, no.right])
        if isinstance(no.op, ast.Mult):
            return self._chama("__mult__", [no.left, no.right])
        return no
    def visit_Constant(self, no):
        if isinstance(no.value, str) and ("{" in no.value or "}" in no.value):
            return self._chama("__interp__", [no])
        return no

def _mascara_aspas(t):
    dentro, m = False, []
    for c in t:
        if c == '"':
            m.append(True)
            dentro = not dentro
        else:
            m.append(dentro)
    return m

_PADRAO_CHAMADA = re.compile(r'(?<![\w.])(?:(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.(\w+)|call\s+(\w+))\(')

def texto_biblioteca(lib, nome, interior):
    """lista.add(nomes, "x")  ->  'lista.add nomes "x"' (cada argumento fica entre parênteses)."""
    args = dividir_topo(interior, ",")
    partes = [a if (re.fullmatch(r'"[^"]*"', a) or re.fullmatch(r"[^\W\d]\w*", a)) else f"({a})" for a in args]
    return f"{lib}.{nome} " + " ".join(partes) if partes else f"{lib}.{nome}"

def resolver_chamadas(expr):
    """Substitui lista.tamanho(l), texto.maiusculas(t), call f(1, 2)... por variáveis temporárias.
    Devolve (nova_expressão, nomes_temporários)."""
    global _contador_tmp
    temps = []
    while True:
        mascara = _mascara_aspas(expr)
        achou = None
        for m in _PADRAO_CHAMADA.finditer(expr):
            if not mascara[m.start()]:
                achou = m
                break
        if not achou:
            return expr, temps
        m = achou
        nivel, aspas, fecho = 1, False, -1
        for k in range(m.end(), len(expr)):
            c = expr[k]
            if c == '"':
                aspas = not aspas
            elif not aspas:
                if c == "(":
                    nivel += 1
                elif c == ")":
                    nivel -= 1
                    if nivel == 0:
                        fecho = k
                        break
        if fecho == -1:
            for t in temps:
                variaveis.pop(t, None)
            raise ErroAvaliacao("falta fechar um parêntese")
        interior, sub = resolver_chamadas(expr[m.end():fecho])
        temps += sub
        try:
            if m.group(3):
                ok, v = chamar_funcao(f"{m.group(3)}({interior})")
                if ok and v is None:
                    mostrar_erro("Erro: A função não devolveu nenhum valor (falta return)")
                    ok = False
            else:
                ok, v, _ = executar_biblioteca(texto_biblioteca(m.group(1), m.group(2), interior))
                if ok and v is None:
                    mostrar_erro("Erro: este comando não devolve nenhum valor")
                    ok = False
        except BaseException:
            for t in temps:
                variaveis.pop(t, None)
            raise
        if not ok:
            for t in temps:
                variaveis.pop(t, None)
            raise ErroAvaliacao(None, True)
        _contador_tmp += 1
        nome_t = f"__t{_contador_tmp}"
        variaveis[nome_t] = v
        temps.append(nome_t)
        expr = expr[:m.start()] + nome_t + expr[fecho + 1:]

def eval_seguro(expr):
    """Só permite valores, variáveis, contas, comparações e lógica. Chamadas de funções do Python,
    atributos (ex.: .__class__) e outros ficam bloqueados. lista.x(...), texto.x(...), call f(...) são
    comandos da Brain, resolvidos antes."""
    expr, temps = resolver_chamadas(normalizar_expr(expr.strip()))
    try:
        arvore = ast.parse(expr, mode="eval")
        for no in ast.walk(arvore):
            if not isinstance(no, NOS_PERMITIDOS):
                raise ValueError("Expressão não permitida")
        for no in ast.walk(arvore):
            if isinstance(no, ast.Name) and no.id not in variaveis and no.id not in NOMES_INTERNOS:
                raise ErroAvaliacao(f"a variável '{no.id}' não existe")
        arvore = _Transformar().visit(arvore)
        ast.fix_missing_locations(arvore)
        glob = {"__builtins__": {}, "__soma__": _somar, "__interp__": _interpolar, "__pot__": _pot, "__mult__": _mult}
        return eval(compile(arvore, "<brain>", "eval"), glob, variaveis)
    except ErroAvaliacao:
        raise
    except IndexError:
        raise ErroAvaliacao("posição fora do intervalo da lista ou do texto")
    except KeyError as k:
        raise ErroAvaliacao(f"a chave {k} não existe")
    except ZeroDivisionError:
        raise ErroAvaliacao("Divisão por zero")
    except OverflowError:
        raise ErroAvaliacao("número demasiado grande")
    except TypeError:
        raise ErroAvaliacao("tipos incompatíveis na operação")
    finally:
        for t in temps:
            variaveis.pop(t, None)

def avaliar_expressao(expr):
    try:
        return eval_seguro(expr)
    except ErroAvaliacao:
        raise
    except Exception:
        return expr

# --- v1.13_test-fix6: atribuição por posição e operadores compostos ---
def analisar_alvo(t):
    """'nome' ou 'nome[i][j]' -> (nome, [índices]); None se não for um alvo válido."""
    m = re.match(r"^([^\W\d]\w*)", t)
    if not m:
        return None
    nome, resto, idxs = m.group(1), t[m.end():].strip(), []
    while resto:
        if resto[0] != "[":
            return None
        nivel, aspas, k = 0, False, -1
        for pos, c in enumerate(resto):
            if c == '"':
                aspas = not aspas
            elif not aspas:
                if c == "[":
                    nivel += 1
                elif c == "]":
                    nivel -= 1
                    if nivel == 0:
                        k = pos
                        break
        if k == -1 or not resto[1:k].strip():
            return None
        idxs.append(resto[1:k].strip())
        resto = resto[k + 1:].strip()
    return nome, idxs

def dividir_atribuicao(linha):
    """'x = 5' | 'l[0] += 2' -> (alvo, operador, valor); None se não for atribuição."""
    aspas, nivel = False, 0
    for i, c in enumerate(linha):
        if c == '"':
            aspas = not aspas
            continue
        if aspas:
            continue
        if c in "([{":
            nivel += 1
        elif c in ")]}":
            nivel -= 1
        elif c == "=" and nivel == 0:
            if linha[i + 1:i + 2] == "=" or (i and linha[i - 1] in "!<>="):
                return None
            esq, op = linha[:i], ""
            if esq.endswith("//") or esq.endswith("**"):
                op, esq = esq[-2:], esq[:-2]
            elif esq and esq[-1] in "+-*/%":
                op, esq = esq[-1], esq[:-1]
            valor = linha[i + 1:].strip()
            if not valor or analisar_alvo(esq.strip()) is None:
                return None
            return esq.strip(), op, valor
    return None


# --- v1.13_test-fix11: nomes alternativos (inglês e português) ---
# Tudo é traduzido para o nome "canónico" (o que já existia) antes de executar. Os nomes antigos não mudam.
ALIAS_BIB = {"list": "lista", "text": "texto", "convert": "converter", "random": "aleatorio",
             "file": "ficheiro", "dict": "dicionario", "time": "tempo"}
ALIAS_SUB = {
    "lista": {"append": "add", "adicionar": "add", "insert": "inserir", "remove": "remover", "pop": "tirar",
              "take": "tirar", "sort": "ordenar", "reverse": "inverter", "clear": "limpar", "size": "tamanho",
              "length": "tamanho", "len": "tamanho", "find": "procurar", "index": "procurar", "search": "procurar"},
    "texto": {"size": "tamanho", "length": "tamanho", "len": "tamanho", "upper": "maiusculas", "uppercase": "maiusculas",
              "lower": "minusculas", "lowercase": "minusculas", "trim": "aparar", "strip": "aparar", "find": "procurar",
              "search": "procurar", "replace": "trocar", "split": "separar", "join": "juntar"},
    "converter": {"number": "numero", "integer": "inteiro", "int": "inteiro", "float": "decimal", "text": "texto", "string": "texto"},
    "aleatorio": {"int": "inteiro", "integer": "inteiro", "float": "decimal", "choice": "escolher", "choose": "escolher",
                  "pick": "escolher", "shuffle": "misturar", "seed": "semente"},
    "ficheiro": {"write": "escrever", "append": "acrescentar", "read": "ler", "lines": "linhas", "exists": "existe",
                 "exist": "existe", "delete": "apagar", "remove": "apagar", "list": "listar"},
    "dicionario": {"size": "tamanho", "length": "tamanho", "len": "tamanho", "keys": "chaves", "values": "valores",
                   "has": "existe", "exists": "existe", "contains": "existe", "get": "obter", "remove": "remover",
                   "delete": "remover", "clear": "limpar"},
    "tempo": {"start": "inicio", "end": "fim"},
}
BIBLIOTECAS_CANON = ("lista", "texto", "converter", "aleatorio", "ficheiro", "dicionario", "tempo")
LIB_NOMES = "|".join(BIBLIOTECAS_CANON + tuple(ALIAS_BIB))
_PADRAO_BIB = re.compile(r"(?<![\w.])(" + LIB_NOMES + r")\.(\w+)")

# palavras no início da linha -> forma canónica
ALIAS_PALAVRA = {
    "se": "if", "senao_se": "elif", "senao": "else", "fimse": "endif",
    "enquanto": "while", "fimenquanto": "endwhile",
    "para": "for", "fimpara": "endfor",
    "repetir": "do", "ate": "until",
    "funcao": "func", "fimfuncao": "endfunc", "chamar": "call", "retornar": "return",
    "parar": "break", "continuar": "continue",
    "tentar": "try", "capturar": "catch", "fimtentar": "endtry", "lancar": "throw",
    "escolher": "switch", "caso": "case", "padrao": "default", "fimescolher": "endswitch",
    "import": "importar",
    "add": "soma", "sum": "soma", "subtract": "sub", "subtrai": "sub", "multiply": "multiplica",
    "divide": "div", "silent_sum": "soma_silencio",
}
ALIAS_SO_SOZINHAS = {"senao", "fimse", "fimenquanto", "fimpara", "repetir", "fimfuncao", "parar", "continuar", "tentar",
                     "fimtentar", "padrao", "fimescolher"}    # palavras que podem estar sozinhas na linha
ALIAS_TIPO = {"inteiro": "int", "decimal": "float", "caractere": "char", "logico": "bool"}
ALIAS_PONTO = {".exit_prog": ".sair_prog", ".exit_edit": ".sair_edit", ".author": ".autor",
               ".screenclear": ".screnclear", ".clearscreen": ".screnclear", ".limpar_ecra": ".screnclear",
               ".loop_limit": ".limite_ciclos", ".apagar_var": ".clear_var", ".delete_var": ".clear_var",
               ".escrever.linha": ".write.line", ".ler.linha": ".scanln.Br", "ver.linhas": "see.lines",
               "mostrar.vars": "show.vars", ".executar": ".run", ".guardar": ".save", ".guardar_como": ".saveas",
               ".carregar": ".load", ".editar": ".edit", ".listar": ".list", ".ajuda": ".help", ".versao": ".version",
               ".apagar_linha": ".del", ".adicionar": ".add", "IA.program": "IA.programa"}
ALIAS_CMATHS = {"power": "potencia", "root": "raiz", "factorial": "fatorial", "angle": "angulo",
                "angle_degrees": "angulo_graus", "mod": "modulo", "seno": "sin", "cosseno": "cos", "tangente": "tan"}

def _fora_de_aspas(texto, funcao):
    partes = re.split(r'("[^"]*")', texto)
    for k in range(0, len(partes), 2):
        partes[k] = funcao(partes[k])
    return "".join(partes)

def normalizar_expr(texto):
    """list.size(x) -> lista.tamanho(x); chamar f(1) -> call f(1)  (fora de aspas)."""
    def _bib(t):
        def troca(m):
            lib = ALIAS_BIB.get(m.group(1), m.group(1))
            sub = ALIAS_SUB.get(lib, {}).get(m.group(2), m.group(2))
            return f"{lib}.{sub}"
        t = _PADRAO_BIB.sub(troca, t)
        return re.sub(r"(?<![\w.])chamar(?=\s+[^\W\d])", "call", t)
    return _fora_de_aspas(texto, _bib)

def cm_canon(texto):
    """Traduz o nome de um comando c.maths em inglês (power 2 3 -> potencia 2 3), se não for uma variável."""
    m = re.match(r"^(\w+)(\s+.*)?$", texto.strip())
    if m and m.group(1) in ALIAS_CMATHS and m.group(1) not in variaveis:
        return ALIAS_CMATHS[m.group(1)] + (m.group(2) or "")
    return texto

def normalizar_ponto(linha):
    """Só os comandos de ponto (.executar, .guardar, ver.linhas...)."""
    p = linha.split(None, 1)
    if p and p[0] in ALIAS_PONTO:
        return ALIAS_PONTO[p[0]] + (" " + p[1] if len(p) == 2 else "")
    return linha

def normalizar_linha(linha):
    """Traduz uma linha escrita com nomes alternativos para a forma canónica. Linhas já canónicas ficam iguais."""
    s = linha.strip()
    if not s or s.startswith("#") or s.startswith("//"):
        return linha
    s = normalizar_ponto(s)
    p = s.split(None, 1)
    primeira, resto = p[0], (p[1] if len(p) == 2 else "")
    atribuicao = dividir_atribuicao(s) is not None
    if not atribuicao:
        if primeira in ALIAS_TIPO and re.match(r"^[^\W\d]\w*\s*=(?!=)", resto):
            s = ALIAS_TIPO[primeira] + " " + resto
        elif primeira in ALIAS_PALAVRA and not (primeira in variaveis and not resto):
            novo = ALIAS_PALAVRA[primeira]
            if resto or primeira in ALIAS_SO_SOZINHAS or novo in ("else", "endif"):
                s = novo + (" " + resto if resto else "")
                if novo == "for":
                    s = _fora_de_aspas(s, lambda t: re.sub(r"\bpasso\b", "step", re.sub(r"\bem\b", "in", re.sub(r"\bate\b", "to", t))))
        elif primeira in ("c.maths",):
            s = "c.maths " + cm_canon(resto)
        elif primeira in ("time.start", "time.end", "tempo.start", "tempo.end"):
            s = "tempo." + ("inicio" if primeira.endswith("start") else "fim")
    return normalizar_expr(s)

def atribuir(alvo, v):
    nome, idxs = analisar_alvo(alvo)
    if not idxs:
        variaveis[nome] = v
        return
    if nome not in variaveis:
        raise ErroAvaliacao(f"a variável '{nome}' não existe")
    cont = variaveis[nome]
    try:
        for ix in idxs[:-1]:
            cont = cont[eval_seguro(ix)]
        ultimo = eval_seguro(idxs[-1])
        if isinstance(cont, str):
            raise ErroAvaliacao("um texto não se altera por posição (use texto.trocar)")
        if not isinstance(cont, (list, dict)):
            raise ErroAvaliacao(f"'{nome}' não permite alterar por posição")
        cont[ultimo] = v
    except IndexError:
        raise ErroAvaliacao("posição fora do intervalo da lista")
    except KeyError as k:
        raise ErroAvaliacao(f"a chave {k} não existe")
    except TypeError:
        raise ErroAvaliacao("posição inválida")

def operar(op, a, b):
    try:
        if op == "+":
            return _somar(a, b)
        if op == "-":
            return a - b
        if op == "*":
            return _mult(a, b)
        if op == "/":
            return normaliza_resultado(a / b)
        if op == "//":
            return a // b
        if op == "%":
            return a % b
        if op == "**":
            return _pot(a, b)
    except ZeroDivisionError:
        raise ErroAvaliacao("Divisão por zero")
    except TypeError:
        raise ErroAvaliacao("tipos incompatíveis na operação")
    raise ErroAvaliacao(f"operador desconhecido: {op}")

# --- ADIÇÃO v1.12: Funções auxiliares c.maths ---
def _num(x):
    v = avaliar_expressao(str(x).strip())
    return float(v)

def executar_cmaths(linha):
    # linha já sem prefixo "c.maths" se houver
    global cmaths_carregada
    linha = cm_canon(linha.strip())
    if not linha:
        return False
    # raiz / sqrt: raiz 25 | raiz a | sqrt a | c.maths raiz 25
    m = re.match(r"^(raiz|sqrt)\s+(.+)$", linha)
    if m:
        try:
            print(math.sqrt(_num(m.group(2))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    # potencia: potencia 2 3 | potencia a ^ b | potencia 2 ^ 3 | pow 2 3
    m = re.match(r"^(potencia|pow|pot)\s+(.+)$", linha)
    if m:
        resto = m.group(2).strip()
        # forma com ^
        if "^" in resto or "**" in resto:
            partes = re.split(r"\^|\*\*", resto)
            if len(partes) == 2:
                try:
                    print(math.pow(_num(partes[0]), _num(partes[1])))
                except Exception as e:
                    mostrar_erro(f"Erro: {e}")
                return True
        partes = resto.split()
        if len(partes) == 2:
            try:
                print(math.pow(_num(partes[0]), _num(partes[1])))
            except Exception as e:
                mostrar_erro(f"Erro: {e}")
            return True
        mostrar_erro("Erro: Use: potencia 2 3 ou potencia 2 ^ 3")
        return True
    # angulo / trig: sin 90 | cos 0 | tan 45 | sin_graus, etc. Valores em graus
    m = re.match(r"^(sin|cos|tan|sen)\s+(.+)$", linha)
    if m:
        try:
            ang = math.radians(_num(m.group(2)))
            if m.group(1) in ("sin", "sen"):
                print(math.sin(ang))
            elif m.group(1) == "cos":
                print(math.cos(ang))
            else:
                print(math.tan(ang))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    # angulo: angulo 90 -> radianos, ou angulo_rad 1.57 -> graus
    m = re.match(r"^angulo\s+(.+)$", linha)
    if m:
        try:
            print(f"{_num(m.group(1))} graus = {math.radians(_num(m.group(1)))} radianos")
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    m = re.match(r"^angulo_graus\s+(.+)$", linha)
    if m:
        try:
            print(math.degrees(_num(m.group(1))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    # log / ln / log10 / exp / abs / fatorial / pi / e
    m = re.match(r"^log\s+(.+)$", linha)
    if m:
        try:
            print(math.log(_num(m.group(1))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    m = re.match(r"^log10\s+(.+)$", linha)
    if m:
        try:
            print(math.log10(_num(m.group(1))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    m = re.match(r"^exp\s+(.+)$", linha)
    if m:
        try:
            print(math.exp(_num(m.group(1))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    m = re.match(r"^(abs|modulo)\s+(.+)$", linha)
    if m:
        try:
            print(abs(_num(m.group(2))))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    m = re.match(r"^(fatorial|fact)\s+(.+)$", linha)
    if m:
        try:
            n = _num(m.group(2))
            if not n.is_integer():
                raise ValueError("fatorial precisa de um número inteiro")
            print(math.factorial(int(n)))
        except Exception as e:
            mostrar_erro(f"Erro: {e}")
        return True
    if linha == "pi":
        print(math.pi)
        return True
    if linha == "e":
        print(math.e)
        return True
    if linha == "help":
        mensagem_temporaria("c.maths: potencia 2 3 | potencia 2 ^ 3 | raiz 25 | sqrt a | sin 90 | cos 0 | tan 45 | angulo 90 | angulo_graus 1.57 | log 10 | log10 100 | exp 1 | abs -5 | fatorial 5 | pi | e")
        return True
    return False

def e_calculo_cmaths(valor):
    """True se o valor de uma atribuição é um cálculo c.maths (ex.: x = raiz 25)."""
    valor = cm_canon(re.sub(r"^c\.maths\s+", "", valor))
    if valor in ("pi", "e"):
        return valor not in variaveis
    m = re.match(r"^(potencia|pow|pot|raiz|sqrt|sin|cos|tan|sen|angulo_graus|log10|log|exp|fatorial|fact|abs|modulo)\s+(.+)$", valor)
    return bool(m) and m.group(1) not in variaveis

# --- ADIÇÃO v1.12: .saveas corrigido ---
def salvar_programa_novo(nome, linhas, pasta_destino):
    if "." not in nome:
        nome += ".br"
    pasta_destino = os.path.expanduser(pasta_destino)
    # FIX: criar pasta ANTES de abrir o ficheiro
    os.makedirs(pasta_destino, exist_ok=True)
    destino = os.path.join(pasta_destino, nome)
    with open(destino, "w", encoding="utf-8") as f:
        for l in linhas:
            f.write(l + "\n")
    confirmar_autosave(nome, pasta_destino)
    mensagem_temporaria(f"Programa guardado em: {destino}")
    return destino

def comando_saveas(linhas):
    mensagem_temporaria("Onde deseja salvar? 1-Local 2-Brain 3-Outro caminho")
    print("1 - Armazenamento local")
    print("2 - Pasta do Brain")
    print("3 - Outro caminho")
    escolha = input("Escolha: ").strip()
    nome = input("Nome do ficheiro (ex: programa): ").strip()
    if escolha == "1":
        pasta = os.path.join(os.path.expanduser("~"), "Brain_saves")
    elif escolha == "3":
        pasta = input("Digite o caminho completo: ").strip()
        pasta = os.path.expanduser(pasta)
    else:
        pasta = PASTA_BRAIN
    # CORREÇÃO: nome/caminho vazio ou inválido já não cria ".brain" nem fecha o programa
    if not nome or not pasta:
        mostrar_erro("Erro: Nome e caminho não podem estar vazios")
        return None
    try:
        return salvar_programa_novo(nome, linhas, pasta)
    except OSError as e:
        mostrar_erro(f"Erro ao guardar: {e}")
        return None

# --- ADIÇÃO v1.13: funções com parâmetros e resultado ---
def dividir_topo(texto, separador=None):
    """Divide em argumentos fora de aspas e parênteses.
    separador=None: espaços ou vírgulas; separador=",": só vírgulas."""
    partes, atual, nivel, aspas = [], "", 0, False
    for c in texto:
        if c == '"':
            aspas = not aspas
        elif not aspas:
            if c in "([{":
                nivel += 1
            elif c in ")]}":
                nivel -= 1
        corta = False
        if not aspas and nivel == 0 and c != '"':
            corta = (c == separador) if separador else (c.isspace() or c == ",")
        if corta:
            if atual.strip():
                partes.append(atual.strip())
            atual = ""
        else:
            atual += c
    if atual.strip():
        partes.append(atual.strip())
    return partes

def e_literal_simples(t):
    """Texto entre aspas sem mais aspas lá dentro (ex.: "olá")."""
    return len(t) >= 2 and t.startswith('"') and t.endswith('"') and '"' not in t[1:-1]

def _exigir(args, minimo, maximo, uso):
    if not (minimo <= len(args) <= maximo):
        raise ValueError(f"Use: {uso}")

def _nome_lista(args):
    nome = args[0]
    if re.fullmatch(r"[^\W\d]\w*", nome):
        v = variaveis.get(nome)
    else:
        v = valor_argumento(nome)   # ex.: lista.add(m[0], 5)
    if not isinstance(v, list):
        raise ValueError(f"'{nome}' não é uma lista (crie com {nome} = [])")
    return v

def _dic(token, uso_nome=False):
    v = valor_argumento(token)
    if not isinstance(v, dict):
        raise ValueError("o valor indicado não é um dicionário (crie com nome = {\"chave\": valor})")
    return v

def _valor_lista(token):
    v = valor_argumento(token)
    if not isinstance(v, (list, tuple)):
        raise ValueError("o valor indicado não é uma lista")
    return v

def _texto_de(token):
    v = valor_argumento(token)
    return v if isinstance(v, str) else str(v)

def _inteiro(token):
    v = valor_argumento(token)
    if isinstance(v, bool) or not isinstance(v, int):
        raise ValueError("a posição tem de ser um número inteiro")
    return v

PASTA_DADOS = os.path.join(PASTA_BRAIN, "dados")
LIMITE_FICHEIRO = 1024 * 1024  # 1 MB

def _caminho_dados(token):
    """Só nomes simples (sem pastas, sem ..). Sem extensão, acrescenta .txt."""
    nome = valor_argumento(token)
    if not isinstance(nome, str) or not nome.strip():
        raise ValueError("o nome do ficheiro tem de ser um texto")
    nome = nome.strip()
    if not re.fullmatch(r"[\w\-. ]+", nome) or nome.startswith(".") or ".." in nome:
        raise ValueError("nome de ficheiro inválido (só letras, números, espaço, - _ e .; sem pastas)")
    if len(nome) > 80:
        raise ValueError("nome de ficheiro demasiado longo")
    if "." not in nome:
        nome += ".txt"
    if nome.rsplit(".", 1)[1].lower() not in ("txt", "csv", "dat"):
        raise ValueError("só são permitidos ficheiros .txt, .csv e .dat")
    return os.path.join(PASTA_DADOS, nome)

def executar_biblioteca(texto):
    """Comandos lista.* e texto.*. Devolve (ok, valor, mostrar_no_modo_direto)."""
    m = re.match(r"^(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.(\w+)(?:\s+(.*))?$", texto.strip())
    lib, nome_f, resto = m.group(1), m.group(2), m.group(3) or ""
    lib = ALIAS_BIB.get(lib, lib)                       # list -> lista, text -> texto ...
    nome_f = ALIAS_SUB.get(lib, {}).get(nome_f, nome_f)  # append -> add, size -> tamanho ...
    args = dividir_topo(resto)
    try:
        if lib == "lista":
            if nome_f == "add":
                _exigir(args, 2, 2, "lista.add nome valor")
                _nome_lista(args).append(valor_argumento(args[1]))
                return True, None, False
            if nome_f == "inserir":
                _exigir(args, 3, 3, "lista.inserir nome posição valor")
                _nome_lista(args).insert(_inteiro(args[1]), valor_argumento(args[2]))
                return True, None, False
            if nome_f == "remover":
                _exigir(args, 2, 2, "lista.remover nome valor")
                l = _nome_lista(args)
                v = valor_argumento(args[1])
                if v not in l:
                    raise ValueError("o valor não está na lista")
                l.remove(v)
                return True, None, False
            if nome_f == "tirar":
                _exigir(args, 1, 2, "lista.tirar nome [posição]")
                l = _nome_lista(args)
                pos = _inteiro(args[1]) if len(args) == 2 else -1
                try:
                    return True, l.pop(pos), False
                except IndexError:
                    raise ValueError("posição inválida ou lista vazia")
            if nome_f in ("ordenar", "inverter", "limpar"):
                _exigir(args, 1, 1, f"lista.{nome_f} nome")
                l = _nome_lista(args)
                if nome_f == "ordenar":
                    try:
                        l.sort()
                    except TypeError:
                        raise ValueError("não dá para ordenar valores de tipos diferentes")
                elif nome_f == "inverter":
                    l.reverse()
                else:
                    l.clear()
                return True, None, False
            if nome_f == "tamanho":
                _exigir(args, 1, 1, "lista.tamanho nome")
                return True, len(_valor_lista(args[0])), True
            if nome_f == "procurar":
                _exigir(args, 2, 2, "lista.procurar nome valor")
                l = list(_valor_lista(args[0]))
                v = valor_argumento(args[1])
                return True, (l.index(v) if v in l else -1), True
        elif lib == "converter":
            if nome_f not in ("numero", "inteiro", "decimal", "texto"):
                raise ValueError(f"comando desconhecido: converter.{nome_f}")
            _exigir(args, 1, 1, f"converter.{nome_f} valor")
            v = valor_argumento(args[0])
            if nome_f == "texto":
                if isinstance(v, bool):
                    return True, str(v), True
                return True, str(normaliza_resultado(v)), True
            if isinstance(v, (list, tuple)):
                raise ValueError("não dá para converter uma lista em número")
            n = para_numero(v.strip() if isinstance(v, str) else v)
            if n is None:
                raise ValueError(f"não consegui converter {v!r} em número")
            if nome_f == "inteiro":
                if isinstance(n, float):
                    if n != n or n in (float("inf"), float("-inf")):
                        raise ValueError("número inválido")
                    n = int(n)            # corta a parte decimal (3.9 -> 3)
                return True, n, True
            if nome_f == "decimal":
                return True, float(n), True
            return True, n, True
        elif lib == "ficheiro":
            try:
                if nome_f in ("escrever", "acrescentar"):
                    _exigir(args, 2, 2, f"ficheiro.{nome_f} nome texto")
                    c = _caminho_dados(args[0])
                    conteudo = _texto_de(args[1])
                    if len(conteudo.encode("utf-8")) > LIMITE_FICHEIRO or (nome_f == "acrescentar" and os.path.exists(c) and os.path.getsize(c) + len(conteudo.encode("utf-8")) > LIMITE_FICHEIRO):
                        raise ValueError("o ficheiro ficaria maior que 1 MB")
                    os.makedirs(PASTA_DADOS, exist_ok=True)
                    with open(c, "w" if nome_f == "escrever" else "a", encoding="utf-8", newline="\n") as f:
                        f.write(conteudo + "\n")
                    return True, None, False
                if nome_f in ("ler", "linhas"):
                    _exigir(args, 1, 1, f"ficheiro.{nome_f} nome")
                    c = _caminho_dados(args[0])
                    if not os.path.isfile(c):
                        raise ValueError("o ficheiro não existe")
                    if os.path.getsize(c) > LIMITE_FICHEIRO:
                        raise ValueError("o ficheiro é maior que 1 MB")
                    with open(c, "r", encoding="utf-8", errors="replace") as f:
                        t = f.read()
                    if nome_f == "ler":
                        return True, t.rstrip("\n"), True
                    return True, t.splitlines(), True
                if nome_f == "existe":
                    _exigir(args, 1, 1, "ficheiro.existe nome")
                    return True, os.path.isfile(_caminho_dados(args[0])), True
                if nome_f == "apagar":
                    _exigir(args, 1, 1, "ficheiro.apagar nome")
                    c = _caminho_dados(args[0])
                    if not os.path.isfile(c):
                        raise ValueError("o ficheiro não existe")
                    os.remove(c)
                    return True, None, False
                if nome_f == "listar":
                    _exigir(args, 0, 0, "ficheiro.listar")
                    nomes = sorted(os.listdir(PASTA_DADOS)) if os.path.isdir(PASTA_DADOS) else []
                    return True, [n for n in nomes if os.path.isfile(os.path.join(PASTA_DADOS, n))], True
            except OSError as e:
                raise ValueError(f"erro no ficheiro: {e.strerror or e}")
            raise ValueError(f"comando desconhecido: ficheiro.{nome_f}")
        elif lib == "dicionario":
            if nome_f in ("tamanho", "chaves", "valores", "limpar"):
                _exigir(args, 1, 1, f"dicionario.{nome_f} nome")
                d = _dic(args[0])
                if nome_f == "tamanho":
                    return True, len(d), True
                if nome_f == "chaves":
                    return True, list(d.keys()), True
                if nome_f == "valores":
                    return True, list(d.values()), True
                d.clear()
                return True, None, False
            if nome_f == "existe":
                _exigir(args, 2, 2, "dicionario.existe nome chave")
                return True, valor_argumento(args[1]) in _dic(args[0]), True
            if nome_f == "obter":
                _exigir(args, 2, 3, "dicionario.obter nome chave [valor_se_faltar]")
                d = _dic(args[0])
                k = valor_argumento(args[1])
                if k in d:
                    return True, d[k], True
                if len(args) == 3:
                    return True, valor_argumento(args[2]), True
                raise ValueError(f"a chave {k!r} não existe")
            if nome_f == "remover":
                _exigir(args, 2, 2, "dicionario.remover nome chave")
                d = _dic(args[0])
                k = valor_argumento(args[1])
                if k not in d:
                    raise ValueError(f"a chave {k!r} não existe")
                del d[k]
                return True, None, False
            raise ValueError(f"comando desconhecido: dicionario.{nome_f}")
        elif lib == "aleatorio":
            if nome_f == "inteiro":
                _exigir(args, 2, 2, "aleatorio.inteiro minimo maximo")
                a, b = _inteiro(args[0]), _inteiro(args[1])
                if a > b:
                    raise ValueError("o mínimo não pode ser maior que o máximo")
                return True, random.randint(a, b), True
            if nome_f == "decimal":
                _exigir(args, 0, 0, "aleatorio.decimal")
                return True, round(random.random(), 6), True
            if nome_f == "escolher":
                _exigir(args, 1, 1, "aleatorio.escolher lista")
                l = list(_valor_lista(args[0]))
                if not l:
                    raise ValueError("a lista está vazia")
                return True, random.choice(l), True
            if nome_f == "misturar":
                _exigir(args, 1, 1, "aleatorio.misturar nome")
                random.shuffle(_nome_lista(args))
                return True, None, False
            if nome_f == "semente":
                _exigir(args, 1, 1, "aleatorio.semente numero")
                random.seed(_inteiro(args[0]))
                return True, None, False
        else:
            if nome_f == "tamanho":
                _exigir(args, 1, 1, "texto.tamanho texto")
                return True, len(_texto_de(args[0])), True
            if nome_f in ("maiusculas", "minusculas", "aparar"):
                _exigir(args, 1, 1, f"texto.{nome_f} texto")
                t = _texto_de(args[0])
                return True, (t.upper() if nome_f == "maiusculas" else t.lower() if nome_f == "minusculas" else t.strip()), True
            if nome_f == "procurar":
                _exigir(args, 2, 2, "texto.procurar texto trecho")
                return True, _texto_de(args[0]).find(_texto_de(args[1])), True
            if nome_f == "trocar":
                _exigir(args, 3, 3, "texto.trocar texto velho novo")
                return True, _texto_de(args[0]).replace(_texto_de(args[1]), _texto_de(args[2])), True
            if nome_f == "separar":
                _exigir(args, 1, 2, "texto.separar texto [separador]")
                t = _texto_de(args[0])
                return True, (t.split(_texto_de(args[1])) if len(args) == 2 else t.split()), True
            if nome_f == "juntar":
                _exigir(args, 1, 2, "texto.juntar lista [separador]")
                sep = _texto_de(args[1]) if len(args) == 2 else " "
                return True, sep.join(str(x) for x in _valor_lista(args[0])), True
        raise ValueError(f"comando desconhecido: {lib}.{nome_f}")
    except ValueError as e:
        mostrar_erro(f"Erro: {e}")
        return False, None, False

def valor_argumento(token):
    if len(token) >= 2 and token.startswith('"') and token.endswith('"'):
        if e_literal_simples(token) and ("{" in token or "}" in token):
            return eval_seguro(token)
        return token[1:-1]
    return avaliar_expressao(token)

def chamar_funcao(texto):
    """Executa 'nome arg1 arg2' ou 'nome(arg1, arg2)'. Devolve (ok, valor)."""
    global profundidade_funcoes, linha_atual, profundidade_ciclos
    texto = texto.strip()
    m = re.match(r"^(\w+)\((.*)\)$", texto)
    if m:
        nome = m.group(1)
        args = dividir_topo(m.group(2), ",")
    else:
        m = re.match(r"^(\w+)(?:\s+(.*))?$", texto)
        if not m:
            mostrar_erro("Erro: Use: call nome argumentos")
            return False, None
        nome = m.group(1)
        args = [a for a in dividir_topo(m.group(2) or "") if a != "()"]
    if nome not in funcoes:
        mostrar_erro(f"Erro: Função não encontrada: {nome}")
        return False, None
    params = parametros_funcoes.get(nome, [])
    if len(args) != len(params):
        mostrar_erro(f"Erro: A função '{nome}' espera {len(params)} argumento(s) e recebeu {len(args)}")
        return False, None
    if profundidade_funcoes >= LIMITE_PROFUNDIDADE:
        mostrar_erro(f"Erro: A função '{nome}' chama-se a si própria sem parar")
        return False, None
    valores = [valor_argumento(a) for a in args]
    antes = dict(variaveis)   # estado de fora: volta no fim da função
    for p, v in zip(params, valores):
        variaveis[p] = v
    quadro = {"antes": antes, "globais": set(), "params": params}
    quadros.append(quadro)
    ciclos_antes = profundidade_ciclos
    profundidade_ciclos = 0
    linha_chamada = linha_atual
    pilha_funcoes.append(nome)
    contexto_ficheiro.append(funcoes_ficheiro.get(nome))
    profundidade_funcoes += 1
    resultado = None
    try:
        executar_programa(funcoes[nome], funcoes_inicio.get(nome, 1))
    except RetornoFuncao as ret:
        resultado = ret.valor
    except RecursionError:
        mostrar_erro(f"Erro: A função '{nome}' chama-se a si própria sem parar")
        return False, None
    finally:
        profundidade_funcoes -= 1
        pilha_funcoes.pop()
        contexto_ficheiro.pop()
        linha_atual = linha_chamada
        profundidade_ciclos = ciclos_antes
        quadros.pop()
        finais = {n: variaveis[n] for n in quadro["globais"] if n in variaveis}
        variaveis.clear()
        variaveis.update(antes)
        for n, v in finais.items():
            variaveis[n] = v
            for q in quadros:
                q["antes"][n] = v
    return True, resultado

def calcular_valor(valor):
    """Valor de texto, call, c.maths ou conta. Devolve (ok, valor)."""
    valor = valor.strip()
    if len(valor) >= 2 and valor.startswith('"') and valor.endswith('"'):
        if e_literal_simples(valor) and "{" not in valor and "}" not in valor:
            return True, valor[1:-1]
        try:
            return True, eval_seguro(valor)   # ex.: "a" + "b"  ou  "Olá {nome}"
        except ErroAvaliacao:
            raise
        except Exception:
            return True, valor[1:-1]
    if re.match(r"^(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.\w+(?:\s|$)", valor):
        ok, v, _ = executar_biblioteca(valor)
        if ok and v is None:
            mostrar_erro("Erro: este comando não devolve nenhum valor")
            return False, None
        return ok, v
    if valor.startswith("call ") and not re.match(r"^call\s+\w+\(", valor):
        ok, v = chamar_funcao(valor[5:])
        if ok and v is None:
            mostrar_erro(f"Erro: A função não devolveu nenhum valor (falta return)")
            return False, None
        return ok, v
    if e_calculo_cmaths(valor):
        saida = io.StringIO()
        with contextlib.redirect_stdout(saida):
            executar_cmaths(re.sub(r"^c\.maths\s+", "", valor))
        texto = saida.getvalue().strip()
        if para_numero(texto) is None:
            mostrar_erro(texto)
            return False, None
        return True, normaliza_resultado(para_numero(texto))
    return True, avaliar_expressao(valor)

def imprimir_texto(texto):
    """Usada por print e .write.line."""
    if texto.startswith("call ") and not re.match(r"^call\s+\w+\(", texto):
        ok, v = chamar_funcao(texto[5:])
        if ok and v is not None:
            print(normaliza_resultado(v))
    elif re.match(r"^(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.\w+(?:\s|$)", texto):
        ok, v, _ = executar_biblioteca(texto)
        if ok and v is not None:
            print(normaliza_resultado(v))
    elif e_literal_simples(texto) and "{" not in texto and "}" not in texto:
        print(texto[1:-1])
    elif texto in variaveis:
        print(variaveis[texto])
    else:
        try:
            print(eval_seguro(texto))
        except ErroAvaliacao:
            raise
        except Exception:
            if len(texto) >= 2 and texto.startswith('"') and texto.endswith('"'):
                print(texto[1:-1])
            else:
                print(texto)

def variantes_nome(nome):
    """nome.br e, se acabar em .br, também nome.brain (ficheiros antigos)."""
    v = [nome]
    if nome.endswith(".br"):
        v.append(nome[:-3] + ".brain")
    return v

def importar_ficheiro(arg):
    """importar "modulo.br": corre o ficheiro uma vez; as suas funções e variáveis ficam disponíveis."""
    global linha_atual, profundidade_importacao
    arg = arg.strip()
    if profundidade_funcoes > 0 or profundidade_ciclos > 0:
        raise ErroAvaliacao("importar só pode ser usado fora de funções e de ciclos")
    if len(arg) >= 2 and arg.startswith('"') and arg.endswith('"'):
        nome = arg[1:-1].strip()
    else:
        nome = arg
    if not nome:
        raise ErroAvaliacao('Use: importar "nome.br"')
    if not re.fullmatch(r"[\w\-. ]+", nome) or nome.startswith(".") or ".." in nome:
        raise ErroAvaliacao("nome de ficheiro inválido (sem pastas; só letras, números, espaço, - _ e .)")
    if "." not in nome:
        nome += ".br"
    if not (nome.endswith(".br") or nome.endswith(".brain")):
        raise ErroAvaliacao("só se importam ficheiros .br")
    caminho = None
    for n in variantes_nome(nome):
        for c in (os.path.join(PASTA_BRAIN, n), n, os.path.join(os.path.expanduser("~"), "Brain_saves", n)):
            if os.path.isfile(c):
                caminho = c
                break
        if caminho:
            break
    if not caminho:
        raise ErroAvaliacao(f"não encontrei o ficheiro '{nome}'")
    chave = os.path.realpath(caminho)
    if linha_atual == 0 and not contexto_ficheiro:
        modulos_importados.discard(chave)   # no modo direto, importar volta a ler o ficheiro
    if chave in modulos_importados:
        return                               # já importado (ou importação circular)
    if os.path.getsize(caminho) > 1024 * 1024:
        raise ErroAvaliacao("o ficheiro é maior que 1 MB")
    if profundidade_importacao >= LIMITE_IMPORTACAO:
        raise ErroAvaliacao("importações demasiado encadeadas")
    with open(caminho, "r", encoding="utf-8", errors="replace") as f:
        linhas = [l.rstrip("\n") for l in f.readlines()]
    linhas = [normalizar_linha(l) for l in linhas]
    linhas = [l for l in linhas if l.strip() not in ("IA.programa", ".run")]
    modulos_importados.add(chave)
    linha_chamada = linha_atual
    contexto_ficheiro.append(os.path.basename(caminho))
    profundidade_importacao += 1
    try:
        executar_programa(linhas, 1)
    finally:
        profundidade_importacao -= 1
        contexto_ficheiro.pop()
        linha_atual = linha_chamada

def executar_linha(linha):
    try:
        _executar_linha(linha)
    except ErroAvaliacao as e:
        relatar(e)

def _executar_linha(linha):
    global modo_programa, programa, modo_edit, edit_file, edit_lines, cmaths_carregada, LIMITE_CICLOS
    linha = normalizar_linha(linha)
    linha = linha.strip()

    if not linha or linha.startswith("#") or linha.startswith("//"):
        return

    # ---------- ADIÇÃO v1.12: c.maths ----------
    if linha == "c.maths" or linha.startswith("c.maths "):
        resto = linha[len("c.maths"):].strip()
        # A mensagem aparece só na primeira vez (para não atrasar os ciclos)
        if not cmaths_carregada or not resto:
            mensagem_temporaria("Biblioteca c.maths carregada")
        cmaths_carregada = True
        resto = linha[len("c.maths"):].strip()
        if resto:
            executar_cmaths(resto)
        return
    # Comandos c.maths diretos (funcionam mesmo sem carregar antes)
    if re.match(r"^(potencia|pow|pot|raiz|sqrt|sin|cos|tan|sen|angulo|angulo_graus|log10|log|exp|fatorial|fact)\s+(?!=).+", cm_canon(linha)) or (linha in ("pi", "e") and linha not in variaveis):
        if executar_cmaths(linha):
            return
    m = re.match(r"^(abs|modulo)\s+(?!=).+", linha)
    if m and m.group(1) not in variaveis:
        executar_cmaths(linha)
        return
          
    if linha == "tempo.inicio":
        estado_tempo["inicio"] = time.perf_counter()
        print("Tempo a contar...")
        return

    if linha == "tempo.fim":
        if "inicio" not in estado_tempo:
            mostrar_erro("Erro: Use tempo.inicio antes de tempo.fim")
            return
        print(f"Demorou: {time.perf_counter() - estado_tempo['inicio']:.6f} segundos")
        return

    if linha.startswith("soma_silencio "):
        partes = linha.split()
        if len(partes) != 3:
            mostrar_erro("Erro: Use: soma_silencio nome valor")
            return
        atual = para_numero(variaveis.get(partes[1], 0))
        novo = para_numero(avaliar_expressao(partes[2]))
        if atual is None or novo is None:
            mostrar_erro("Erro: Valores inválidos para soma_silencio")
            return
        variaveis[partes[1]] = atual + novo
        return

    # ---------- ADIÇÃO v1.12: .saveas ----------
    if linha == ".saveas":
        linhas = programa if programa else []
        # Se estiver em modo edit, o loop principal trata; aqui guarda programa
        if modo_edit:
            comando_saveas(edit_lines)
        else:
            if not linhas:
                mensagem_temporaria("Nada para guardar.")
                return
            comando_saveas(linhas)
            modo_programa = False
        return

    # ---------- ADIÇÃO v1.12: .edit ----------
    if linha.startswith(".edit "):
        nome = linha[len(".edit "):].strip()
        if "." not in nome:
            nome += ".br"
        # Procura em Brain/, atual e Brain_saves/
        candidatos = [p for n in variantes_nome(nome) for p in (os.path.join(PASTA_BRAIN, n), n, os.path.join(os.path.expanduser("~"), "Brain_saves", n))]
        caminho = None
        for c in candidatos:
            if os.path.exists(c):
                caminho = c
                break
        if caminho:
            with open(caminho, "r", encoding="utf-8") as f:
                edit_lines = [l.rstrip("\n") for l in f.readlines()]
            edit_file = caminho  # CORREÇÃO: guardar no mesmo ficheiro aberto
            modo_edit = True
            mensagem_temporaria(f"A editar {nome} - {len(edit_lines)} linhas. Usa see.lines, .edit, .del, .add, .save, .run, .sair_edit")
        else:
            mostrar_erro(f"Erro: Ficheiro não encontrado: {nome}")
        return

    # ---------- ETAPA 2: SAVE / LOAD / LIST ----------
    if linha.startswith(".save "):
        nome = linha[len(".save "):].strip()
        if "." not in nome:
            nome += ".br"
        try:
            # ADIÇÃO v1.12: se nome tem pasta, cria pasta antes
            pasta = os.path.dirname(nome)
            if pasta:
                os.makedirs(pasta, exist_ok=True)
            linhas_a_guardar = edit_lines if modo_edit else programa
            with open(nome, "w", encoding="utf-8") as f:
                for l in linhas_a_guardar:
                    f.write(l + "\n")
            print(f"Programa guardado em: {nome}")
            # Se era autosave, renomeia
            if os.path.exists(AUTOSAVE_FILE):
                try:
                    os.remove(AUTOSAVE_FILE)
                except Exception:
                    pass
        except Exception as e:
            mostrar_erro(f"Erro ao guardar: {e}")
        return

    if linha.startswith(".load "):
        nome = linha[len(".load "):].strip()
        if "." not in nome:
            nome += ".br"
        # CORREÇÃO: procura também onde o .saveas guarda
        for c in [p for n in variantes_nome(nome) for p in (n, os.path.join(PASTA_BRAIN, n), os.path.join(os.path.expanduser("~"), "Brain_saves", n))]:
            if os.path.exists(c):
                nome = c
                break
        try:
            with open(nome, "r", encoding="utf-8") as f:
                programa.clear()
                for l in f:
                    programa.append(l.rstrip("\n"))
            print(f"Programa carregado de: {nome} ({len(programa)} linhas)")
            print("Digite '.run' para executar ou 'see.lines' para ver.")
        except FileNotFoundError:
            mostrar_erro(f"Erro: Ficheiro não encontrado: {nome}")
        except Exception as e:
            mostrar_erro(f"Erro ao carregar: {e}")
        return

    if linha == ".list":
        ficheiros = sorted(glob.glob("*.br") + glob.glob("*.brain") + glob.glob("*.txt") + glob.glob("Brain/*.br") + glob.glob("Brain/*.brain") + glob.glob("Brain/*.txt") + glob.glob(os.path.join(os.path.expanduser("~"), "Brain_saves", "*.br")) + glob.glob(os.path.join(os.path.expanduser("~"), "Brain_saves", "*.brain")) + glob.glob(os.path.join(os.path.expanduser("~"), "Brain_saves", "*.txt")))
        if ficheiros:
            print("Ficheiros guardados:")
            for f in ficheiros:
                print(f" - {f}")
        else:
            print("Nenhum ficheiro .br ou .txt encontrado")
        return

    # ---------- ETAPA 2: CALL FUNÇÃO ----------
    # call nome | call nome()  | call nome 2 3 | call nome(2, 3)
    if linha.startswith("call "):
        ok, v = chamar_funcao(linha[len("call "):])
        if ok and v is not None:
            print(normaliza_resultado(v))
        return

    if re.match(r"^(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.\w+(?:\s|$)", linha):
        ok, v, mostrar = executar_biblioteca(linha)
        if ok and mostrar and v is not None:
            print(normaliza_resultado(v))
        return

    if linha == "break" or linha == "continue":
        if profundidade_ciclos == 0:
            mostrar_erro(f"Erro: {linha} só pode ser usado dentro de um ciclo (for ou while)")
            return
        raise Interromper() if linha == "break" else Continuar()

    if linha == "global" or linha.startswith("global "):
        if not quadros:
            mostrar_erro("Erro: global só pode ser usado dentro de uma função")
            return
        nomes = [n for n in re.split(r"[\s,]+", linha[len("global"):].strip()) if n]
        if not nomes or not all(re.fullmatch(r"[A-Za-z_]\w*", n) for n in nomes):
            mostrar_erro("Erro: Use: global nome")
            return
        quadro = quadros[-1]
        for n in nomes:
            if n in quadro["params"]:
                mostrar_erro(f"Erro: '{n}' já é parâmetro desta função")
                return
            if n in quadro["globais"]:
                continue
            quadro["globais"].add(n)
            if n in quadro["antes"]:
                variaveis[n] = quadro["antes"][n]
            else:
                variaveis.pop(n, None)
        return

    if linha == "return" or linha.startswith("return "):
        if profundidade_funcoes == 0:
            mostrar_erro("Erro: return só pode ser usado dentro de uma função")
            return
        resto = linha[len("return"):].strip()
        if not resto:
            raise RetornoFuncao(None)
        ok, v = calcular_valor(resto)
        raise RetornoFuncao(v if ok else None)

    if linha == "throw" or linha.startswith("throw "):
        if linha == "throw":
            mostrar_erro('Erro: Use: throw "mensagem"')
        else:
            ok, v = calcular_valor(linha[6:].strip())
            if ok:
                mostrar_erro(f"Erro: {normaliza_resultado(v)}")
        return

    if linha == "importar" or linha.startswith("importar "):
        importar_ficheiro(linha[len("importar"):])
        return

    atrib = dividir_atribuicao(linha)
    if atrib:
        alvo, op, valor = atrib
        ok, v = calcular_valor(valor)
        if ok:
            if op:
                v = operar(op, eval_seguro(alvo), v)
            atribuir(alvo, v)
        return

    # lista.add(nomes, "x") como comando
    m_par = re.match(r"^(lista|texto|converter|aleatorio|ficheiro|dicionario|list|text|convert|random|file|dict)\.(\w+)\((.*)\)$", linha)
    if m_par:
        ok, v, mostrar = executar_biblioteca(texto_biblioteca(m_par.group(1), m_par.group(2), m_par.group(3)))
        if ok and mostrar and v is not None:
            print(normaliza_resultado(v))
        return

    if linha.startswith("Brain.data_types"):
        print("Biblioteca Brain.data_types carregada")
        return

    if linha.startswith(("int ", "float ", "char ", "bool ")):
        m_t = re.match(r"^(int|float|char|bool)\s+([^\W\d]\w*)\s*=(?!=)\s*(.+)$", linha)
        if not m_t:
            mostrar_erro("Erro: Formato incorreto para declaração de variável. Use: int nome = valor")
            return
        tipo, nome, valor = m_t.group(1), m_t.group(2), m_t.group(3).strip()
        bruto = valor.strip('"')
        # valores simples escritos à mão (20, 1.75, true, A) continuam como sempre
        if (tipo == "int" and re.fullmatch(r"[+-]?\d+", bruto)) or \
           (tipo == "float" and re.fullmatch(r"[+-]?\d+(\.\d+)?", bruto)) or \
           (tipo == "char" and len(bruto) == 1 and not (valor.startswith('"') and len(valor) != 3)) or \
           (tipo == "bool" and bruto in ("true", "True", "false", "False", "0", "1")):
            tipo_dado(tipo, nome, bruto)
            return
        # senão é uma expressão: int x = a + b, bool ok = n > 3, float m = call media(1, 2)
        ok, v = calcular_valor(valor)
        if ok:
            try:
                variaveis[nome] = converter_tipo(tipo, v)
            except ValueError as e_:
                mostrar_erro(f"Erro: {e_}")
        return

    if linha.startswith("soma ") or linha.startswith("sub ") or linha.startswith("multiplica ") or linha.startswith("div "):
        partes = linha.split()
        # ADIÇÃO v1.12: soma a + a | soma 5 + 5 | sub a - b | multiplica a * b | div a / b
        if len(partes) == 4 and partes[2] in ("+", "-", "*", "/"):
            op = partes[0]
            a = avaliar_expressao(partes[1])
            b = avaliar_expressao(partes[3])
            try:
                a = para_numero(a)
                b = para_numero(b)
                if a is None or b is None:
                    raise ValueError
            except Exception:
                mostrar_erro("Erro: Valores inválidos para operação")
                return
            if op == "soma":
                print(normaliza_resultado(soma(a, b)))
            elif op == "sub":
                print(normaliza_resultado(sub(a, b)))
            elif op == "multiplica":
                print(normaliza_resultado(multiplica(a, b)))
            elif op == "div":
                resultado = div(a, b)
                if resultado is not None:
                    print(normaliza_resultado(resultado))
            return
        if len(partes) == 3:
            op = partes[0]
            a = avaliar_expressao(partes[1])
            b = avaliar_expressao(partes[2])
            try:
                a = para_numero(a)
                b = para_numero(b)
                if a is None or b is None:
                    raise ValueError
            except Exception:
                mostrar_erro("Erro: Valores inválidos para operação")
                return
            if op == "soma":
                print(normaliza_resultado(soma(a, b)))
            elif op == "sub":
                print(normaliza_resultado(sub(a, b)))
            elif op == "multiplica":
                print(normaliza_resultado(multiplica(a, b)))
            elif op == "div":
                resultado = div(a, b)
                if resultado is not None:
                    print(normaliza_resultado(resultado))
        else:
            mostrar_erro("Erro: Formato incorreto para operação. Use: soma a b ou soma a + a")
        return

    if re.match(r"^(\d+\.\d+|\w+)\s*[\+\-\*\/]\s*(\d+\.\d+|\w+)$", linha):
        partes = re.split(r"(\+|\-|\*|/)", linha)
        if len(partes) == 3:
            a = avaliar_expressao(partes[0].strip())
            op = partes[1]
            b = avaliar_expressao(partes[2].strip())
            try:
                a = para_numero(a)
                b = para_numero(b)
                if a is None or b is None:
                    raise ValueError
                if op == "+":
                    print(normaliza_resultado(a + b))
                elif op == "-":
                    print(normaliza_resultado(a - b))
                elif op == "*":
                    print(normaliza_resultado(a * b))
                elif op == "/":
                    resultado = div(a, b)
                    if resultado is not None:
                        print(normaliza_resultado(resultado))
            except Exception:
                mostrar_erro("Erro: Valores inválidos para operação")
        return

    if linha == "if" or linha.startswith("if "):
        condicao = linha[2:].strip()
        try:
            resultado = eval_seguro(condicao)
            if resultado:
                print("Condição verdadeira")
            else:
                print("Condição falsa")
        except Exception as e_:
            relatar_ou(e_, "Erro: Condição inválida")
        return

    if linha == "elif" or linha.startswith("elif "):
        print("Bloco elif (use dentro de IA.programa com endif)")
        return

    if linha == "else" or linha == "else:":
        print("Bloco else executado (use dentro de IA.programa com endif)")
        return

    if linha == "while" or linha.startswith("while "):
        condicao = linha[5:].strip()
        contador = 0
        while True:
            try:
                resultado = eval_seguro(condicao)
                if resultado:
                    print("Loop ativo")
                else:
                    break
            except Exception as e_:
                relatar_ou(e_, "Erro: Condição inválida no while")
                break
            contador += 1
            if contador > 50:
                print("Loop interrompido: limite de 50 iterações")
                break
        return

    if linha == "IA.programa":
        modo_programa = True
        programa.clear()
        mensagem_temporaria("Modo programa iniciado. Digite '.run'")
        return

    if linha == ".sair_prog":
        modo_programa = False
        programa.clear()
        print("Modo programa cancelado.")
        return

    if linha == ".run":
        mensagem_temporaria("Executando programa...")
        executar_ate_ao_fim(programa)
        modo_programa = False
        return

    if linha == "see.lines":
        for i, l in enumerate(programa, 1):
            print(f"{i}: {l}")
        return

    if linha.startswith(".del "):
        try:
            num = int(linha.split()[1])
            if 1 <= num <= len(programa):
                removida = programa.pop(num - 1)
                print(f"Linha {num} removida: {removida}")
            else:
                mostrar_erro("Erro: Número da linha inválido")
        except Exception:
            mostrar_erro("Erro: Use .del <numero>")
        return

    if linha == ".autor":
        print(f"Brain Language - criada por {__author__}")
        print(f"Identificação: {BRAIN_ID}")
        return

    if linha == ".version":
        print("Brain Language v1.14a")
        return

    if linha == ".help":
        print("Comandos disponíveis:")
        print("(Todos os comandos têm nome em português e em inglês: lista.add = lista.adicionar = list.add; se/if; enquanto/while ...)")
        print("IA.programa - Inicia o modo programa")
        print(".run - Executa o programa")
        print("see.lines - Mostra as linhas do programa")
        print(".del <numero> - Remove uma linha do programa")
        print(".sair_prog - Cancela o modo programa")
        print(".version - Mostra a versão")
        print(".help - Mostra ajuda")
        print(".autor - Mostra o autor e a identificação")
        print(".write.line <texto> - Mostra um texto")
        print(".screnclear - Limpa a tela")
        print(".scanln.Br <variavel> [\"pergunta\"] - Lê entrada do usuário (número ou texto)")
        print("show.vars - Mostra variáveis")
        print(".clear_var <variavel> - Apaga uma variável")
        print("Brain.data_types - Carrega tipos de dados")
        print("int/float/char/bool nome = valor - Declara variável")
        print("soma/sub/multiplica/div a b - Operações")
        print("soma a + a - Operações com sinal")
        print("if condicao / elif condicao / else / endif - Condição com blocos")
        print("while condicao / endwhile - Loop com bloco")
        print("for i = 1 to 5 / endfor - Loop for")
        print("func nome / endfunc - Cria função | call nome - Chama função")
        print("func nome a b / return valor - Função com parâmetros e resultado")
        print("for item in lista / endfor - Percorre uma lista ou um texto")
        print("lista.add/inserir/remover/tirar/ordenar/inverter/limpar/tamanho/procurar - Listas (posições começam em 0)")
        print("ficheiro.escrever/acrescentar/ler/linhas/existe/apagar/listar - Ficheiros de dados (pasta Brain/dados)")
        print("dicionario.tamanho/chaves/valores/existe/obter/remover/limpar - Dicionários (d = {\"chave\": valor}; d[\"chave\"])")
        print("converter.numero/inteiro/decimal/texto - Conversões (ex.: n = converter.numero \"42\")")
        print("aleatorio.inteiro/decimal/escolher/misturar/semente - Números aleatórios")
        print("texto.tamanho/maiusculas/minusculas/aparar/procurar/trocar/separar/juntar - Textos")
        print("break / continue - Sai do ciclo / passa à volta seguinte (for e while)")
        print("global nome - Dentro de uma função, usa a variável de fora (as outras são locais)")
        print("x = call nome 2 3 | .write.line call nome 2 3 | call nome(2, 3)")
        print(".save nome.br - Guarda programa")
        print(".saveas - Guarda escolhendo local (1-Local 2-Brain 3-Outro)")
        print(".edit nome.br - Edita ficheiro guardado")
        print(".load nome.br - Carrega programa")
        print(".list - Lista ficheiros .br e .txt")
        print(".write.line <texto> - Mostra um texto")
        print("try / catch nome / endtry - Apanha erros; throw \"msg\" cria um erro")
        print("switch valor / case a, b / default / endswitch - Escolher por valor")
        print("do ... until condição - Repete até a condição ser verdadeira (corre pelo menos uma vez)")
        print("importar \"modulo.br\" - Usa as funções e variáveis de outro ficheiro .br")
        print(".limite_ciclos [n] - Ver/mudar o limite de voltas do while (por defeito 1000000)")
        print("c.maths - Carrega biblioteca matemática")
        print("tempo.inicio / tempo.fim - Mede o tempo")
        print("soma_silencio nome valor - Soma sem mostrar")
        print("--fast (ao iniciar) - Pula animações e esperas")
        print("c.maths potencia 2 3 | c.maths raiz 25 | c.maths sin 90 | c.maths angulo 90")
        return

    if linha == ".limite_ciclos" or linha.startswith(".limite_ciclos "):
        arg = linha[len(".limite_ciclos"):].strip()
        if not arg:
            print(f"Limite do while: {LIMITE_CICLOS} voltas")
        elif arg.isdigit() and 1 <= int(arg) <= 100000000:
            LIMITE_CICLOS = int(arg)
            print(f"Limite do while: {LIMITE_CICLOS} voltas")
        else:
            mostrar_erro("Erro: Use: .limite_ciclos n (entre 1 e 100000000)")
        return

    if linha.startswith(".write.line "):
        imprimir_texto(linha[len(".write.line "):].strip())
        return

    if linha == ".screnclear":
        _limpar_ecra()
        return

    if linha in (".scanln.Br", ".scanln.") or linha.startswith(".scanln.Br ") or linha.startswith(".scanln. "):
        prefixo = ".scanln.Br" if linha.startswith(".scanln.Br") else ".scanln."
        resto = linha[len(prefixo):].strip()
        partes = resto.split(None, 1)
        nome = partes[0] if partes else ""
        if not re.fullmatch(r"[^\W\d]\w*", nome):
            mostrar_erro('Erro: Use: .scanln.Br nome ["pergunta"]  (nome = nome da variável)')
            return
        pergunta = f"Digite {nome}: "
        if len(partes) == 2:
            ok, p = calcular_valor(partes[1].strip())
            if not ok:
                return
            pergunta = str(normaliza_resultado(p))
        try:
            valor = _ler_entrada(pergunta)
        except EOFError:
            mostrar_erro("Erro: não há mais dados de entrada para .scanln.Br")
            return
        try:
            if "." in valor:
                variaveis[nome] = float(valor)
            else:
                variaveis[nome] = int(valor)
        except Exception:
            variaveis[nome] = valor
        return

    if linha == "show.vars":
        if variaveis:
            for nome, valor in variaveis.items():
                print(f"{nome} = {valor}")
        else:
            print("Nenhuma variável definida")
        return

    if linha.startswith(".clear_var "):
        nome = linha[len(".clear_var "):].strip()
        if nome in variaveis:
            del variaveis[nome]
            print(f"Variável {nome} removida")
        else:
            print(f"Variável {nome} não encontrada")
        return

    if linha == "print" or linha.startswith("print "):
        mostrar_erro("Erro: o comando print foi removido. Use: .write.line texto")
        return

    if linha in variaveis:
        print(variaveis[linha])
        return

    mostrar_erro(f"Comando desconhecido: {linha}")

def executar_ate_ao_fim(linhas):
    global linha_atual, profundidade_ciclos, contador_erros, profundidade_importacao
    contador_erros = 0
    modulos_importados.clear()
    contexto_ficheiro.clear()
    capturas.clear()
    profundidade_importacao = 0
    linhas = [normalizar_linha(l) for l in linhas]
    try:
        executar_programa(linhas)
    except ErroPrograma as erro:
        print(erro)
    except ProgramaParado as parado:
        global _motivo_parada
        _motivo_parada = str(parado)
        print(f"Programa parado: {parado}")
    except KeyboardInterrupt:
        print("\nPrograma interrompido (Ctrl+C)")
    finally:
        linha_atual = 0
        pilha_funcoes.clear()
        profundidade_ciclos = 0

def executar_programa(programa, inicio=1):
    """inicio = número (1, 2, 3...) da primeira linha de 'programa' no programa original."""
    global linha_atual, profundidade_ciclos
    _verificar_parar()
    i = 0
    while i < len(programa):
        _verificar_parar()
        linha = programa[i].strip()

        if not linha or linha.startswith("#") or linha.startswith("//"):
            i += 1
            continue

        linha_atual = inicio + i

        # ---------- FUNC ----------
        if linha.startswith("func "):
            cabecalho = linha[len("func "):].strip()
            nivel = 0
            pos_end = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l.startswith("func "):
                    nivel += 1
                elif l == "endfunc":
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                j += 1
            if pos_end == -1:
                mostrar_erro("Erro: func sem endfunc")
                i += 1
                continue
            m_f = re.match(r"^(\w+)\s*(.*)$", cabecalho)
            params = []
            valido = bool(m_f)
            if valido:
                nome = m_f.group(1)
                resto = m_f.group(2).strip()
                if resto.startswith("(") and resto.endswith(")"):
                    resto = resto[1:-1]
                params = [p for p in re.split(r"[\s,]+", resto) if p]
                valido = all(re.fullmatch(r"[A-Za-z_]\w*", p) for p in params)
            if not valido:
                mostrar_erro("Erro: Cabeçalho de função inválido. Use: func nome a b")
                i = pos_end + 1
                continue
            funcoes[nome] = programa[i+1:pos_end]
            funcoes_inicio[nome] = inicio + i + 1
            funcoes_ficheiro[nome] = contexto_ficheiro[-1] if contexto_ficheiro else None
            parametros_funcoes[nome] = params
            if profundidade_importacao == 0:
                if params:
                    print(f"Função '{nome}' criada (parâmetros: {', '.join(params)}).")
                else:
                    print(f"Função '{nome}' criada.")
            i = pos_end + 1
            continue

        if linha == "endfunc":
            mostrar_erro("Erro: endfunc sem func")
            i += 1
            continue

        # ---------- FOR ----------
        # Sintaxe: for i = 1 to 5  |  for i = 1 to 10 step 2
        m = re.match(r"for\s+(\w+)\s*=\s*(.+?)\s+to\s+(.+?)(?:\s+step\s+(.+))?$", linha)
        m_in = None if m else re.match(r"^for\s+(\w+)\s+in\s+(.+)$", linha)
        if m or m_in:
            var_for = (m or m_in).group(1)
            # Achar endfor
            nivel = 0
            pos_end = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if re.match(r"for\s+\w+\s*(=|\s+in\s)", l):
                    nivel += 1
                elif l == "endfor":
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                j += 1
            if pos_end == -1:
                raise ErroPrograma(com_linha("Erro: for sem endfor"))
            corpo = programa[i+1:pos_end]
            if m_in:
                try:
                    colecao = eval_seguro(m_in.group(2).strip())
                    if not isinstance(colecao, (list, tuple, str, dict)):
                        raise ValueError
                    valores = list(colecao)
                except Exception as e_:
                    relatar_ou(e_, "Erro no for: só se percorre uma lista, um dicionário ou um texto")
                    i = pos_end + 1
                    continue
            else:
                valor_ini = m.group(2).strip()
                fim = m.group(3).strip()
                passo = m.group(4).strip() if m.group(4) else "1"
                try:
                    inicio_v = int(eval_seguro(str(valor_ini)))
                    fim_v = int(eval_seguro(str(fim)))
                    passo_v = int(eval_seguro(str(passo)))
                except Exception as e_:
                    relatar_ou(e_, "Erro no for: valores inválidos")
                    i = pos_end + 1
                    continue
                # CORREÇÃO: step 0 fazia o interpretador fechar
                if passo_v == 0:
                    mostrar_erro("Erro no for: step não pode ser 0")
                    i = pos_end + 1
                    continue
                # Executa o loop
                if passo_v > 0:
                    valores = range(inicio_v, fim_v + 1, passo_v)
                else:
                    valores = range(inicio_v, fim_v - 1, passo_v)
            for v in valores:
                variaveis[var_for] = v
                profundidade_ciclos += 1
                try:
                    executar_programa(corpo, inicio + i + 1)
                except Interromper:
                    break
                except Continuar:
                    pass
                finally:
                    profundidade_ciclos -= 1
            i = pos_end + 1
            continue

        if linha == "endfor":
            mostrar_erro("Erro: endfor sem for")
            i += 1
            continue

        # ---------- IF / ELIF / ELSE ----------
        if linha == "if" or linha.startswith("if "):
            nivel = 0
            marcas = []   # (posição, tipo, condição)
            pos_endif = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l == "if" or l.startswith("if "):
                    nivel += 1
                elif l == "endif":
                    if nivel == 0:
                        pos_endif = j
                        break
                    nivel -= 1
                elif nivel == 0 and l == "else":
                    marcas.append((j, "else", ""))
                elif nivel == 0 and (l == "elif" or l.startswith("elif ")):
                    marcas.append((j, "elif", l[4:].strip()))
                j += 1

            if pos_endif == -1:
                mostrar_erro("Erro: if sem endif")
                i += 1
                continue

            viu_else = False
            for (pos, tipo, _) in marcas:
                if viu_else:
                    linha_atual = inicio + pos
                    if tipo == "else":
                        raise ErroPrograma(com_linha("Erro: else duplicado no mesmo if"))
                    raise ErroPrograma(com_linha("Erro: elif depois do else"))
                if tipo == "else":
                    viu_else = True

            conds = [linha[2:].strip()] + [c if t == "elif" else None for (_, t, c) in marcas]
            inicios = [i + 1] + [p + 1 for (p, _, _) in marcas]
            fins = [p for (p, _, _) in marcas] + [pos_endif]
            for k in range(len(conds)):
                if conds[k] is None:
                    escolhido = True
                else:
                    linha_atual = inicio + (i if k == 0 else marcas[k - 1][0])
                    try:
                        escolhido = bool(eval_seguro(conds[k]))
                    except Exception as e_:
                        relatar_ou(e_, "Erro na condição do if" if k == 0 else "Erro na condição do elif")
                        break
                if escolhido:
                    executar_programa(programa[inicios[k]:fins[k]], inicio + inicios[k])
                    break

            i = pos_endif + 1
            continue

        # ---------- TRY / CATCH ----------
        if linha == "try":
            nivel = 0
            pos_end = -1
            pos_catch = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l == "try":
                    nivel += 1
                elif l == "endtry":
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                elif nivel == 0 and (l == "catch" or l.startswith("catch ")):
                    if pos_catch != -1:
                        linha_atual = inicio + j
                        raise ErroPrograma(com_linha("Erro: catch duplicado no mesmo try"))
                    pos_catch = j
                j += 1
            if pos_end == -1:
                raise ErroPrograma(com_linha("Erro: try sem endtry"))
            nome_erro = None
            if pos_catch != -1:
                arg = programa[pos_catch].strip()[5:].strip()
                if arg:
                    if not re.fullmatch(r"[^\W\d]\w*", arg):
                        linha_atual = inicio + pos_catch
                        raise ErroPrograma(com_linha("Erro: Use: catch nome  (o nome da variável que recebe a mensagem)"))
                    nome_erro = arg
            fim_try = pos_catch if pos_catch != -1 else pos_end
            mensagem = None
            capturas.append(1)
            try:
                executar_programa(programa[i+1:fim_try], inicio + i + 1)
            except ErroCapturado as e_:
                mensagem = e_.msg
            finally:
                capturas.pop()
            if mensagem is not None and pos_catch != -1:
                if nome_erro:
                    variaveis[nome_erro] = mensagem
                executar_programa(programa[pos_catch+1:pos_end], inicio + pos_catch + 1)
            i = pos_end + 1
            continue

        if linha in ("endtry", "catch") or linha.startswith("catch "):
            mostrar_erro(f"Erro: {linha.split()[0]} sem try")
            i += 1
            continue

        # ---------- SWITCH / CASE / DEFAULT ----------
        if linha == "switch" or linha.startswith("switch "):
            nivel = 0
            pos_end = -1
            marcas = []   # (posição, tipo, texto)
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l == "switch" or l.startswith("switch "):
                    nivel += 1
                elif l == "endswitch":
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                elif nivel == 0 and (l == "case" or l.startswith("case ")):
                    marcas.append((j, "case", l[4:].strip()))
                elif nivel == 0 and l == "default":
                    marcas.append((j, "default", ""))
                j += 1
            if pos_end == -1:
                raise ErroPrograma(com_linha("Erro: switch sem endswitch"))
            if sum(1 for m_ in marcas if m_[1] == "default") > 1:
                linha_atual = inicio + [m_[0] for m_ in marcas if m_[1] == "default"][1]
                raise ErroPrograma(com_linha("Erro: default duplicado no mesmo switch"))
            expr_sw = linha[6:].strip()
            if not expr_sw:
                mostrar_erro("Erro: Use: switch valor")
                i = pos_end + 1
                continue
            if any(l.strip() and not l.strip().startswith(("#", "//")) for l in programa[i+1:(marcas[0][0] if marcas else pos_end)]):
                linha_atual = inicio + i + 1
                raise ErroPrograma(com_linha("Erro: dentro de um switch, o código tem de estar dentro de um case"))
            try:
                valor_sw = eval_seguro(expr_sw)
            except Exception as e_:
                relatar_ou(e_, "Erro no switch")
                i = pos_end + 1
                continue
            escolhido = None
            for k, (pos, tipo, txt) in enumerate(marcas):
                if tipo != "case":
                    continue
                linha_atual = inicio + pos
                if not txt:
                    raise ErroPrograma(com_linha("Erro: Use: case valor  (ou case a, b)"))
                try:
                    achou = any(eval_seguro(v) == valor_sw for v in dividir_topo(txt, ","))
                except Exception as e_:
                    relatar_ou(e_, "Erro no case")
                    escolhido = -2
                    break
                if achou:
                    escolhido = k
                    break
            if escolhido is None:
                for k, (pos, tipo, txt) in enumerate(marcas):
                    if tipo == "default":
                        escolhido = k
            if escolhido is not None and escolhido >= 0:
                ini_c = marcas[escolhido][0] + 1
                fim_c = marcas[escolhido + 1][0] if escolhido + 1 < len(marcas) else pos_end
                executar_programa(programa[ini_c:fim_c], inicio + ini_c)
            i = pos_end + 1
            continue

        if linha in ("endswitch", "default") or linha == "case" or linha.startswith("case "):
            mostrar_erro(f"Erro: {linha.split()[0]} sem switch")
            i += 1
            continue

        # ---------- DO / UNTIL ----------
        if linha == "do":
            nivel = 0
            pos_end = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l == "do":
                    nivel += 1
                elif l == "until" or l.startswith("until "):
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                j += 1
            if pos_end == -1:
                raise ErroPrograma(com_linha("Erro: do sem until"))
            condicao = programa[pos_end].strip()[5:].strip()
            if not condicao:
                linha_atual = inicio + pos_end
                raise ErroPrograma(com_linha("Erro: Use: until condição"))
            contador = 0
            while True:
                profundidade_ciclos += 1
                try:
                    executar_programa(programa[i+1:pos_end], inicio + i + 1)
                except Interromper:
                    break
                except Continuar:
                    pass
                finally:
                    profundidade_ciclos -= 1
                linha_atual = inicio + pos_end
                try:
                    terminou = bool(eval_seguro(condicao))
                except Exception as e_:
                    relatar_ou(e_, "Erro no until")
                    break
                if terminou:
                    break
                contador += 1
                if contador >= LIMITE_CICLOS:
                    print(f"Loop interrompido: limite de {LIMITE_CICLOS} iterações")
                    break
            i = pos_end + 1
            continue

        if linha == "until" or linha.startswith("until "):
            mostrar_erro("Erro: until sem do")
            i += 1
            continue

        # ---------- WHILE ----------
        if linha == "while" or linha.startswith("while "):
            condicao = linha[5:].strip()
            nivel = 0
            pos_end = -1
            j = i + 1
            while j < len(programa):
                l = programa[j].strip()
                if l == "while" or l.startswith("while "):
                    nivel += 1
                elif l == "endwhile":
                    if nivel == 0:
                        pos_end = j
                        break
                    nivel -= 1
                j += 1

            if pos_end == -1:
                mostrar_erro("Erro: while sem endwhile")
                i += 1
                continue

            contador = 0
            while True:
                linha_atual = inicio + i
                try:
                    resultado = eval_seguro(condicao)
                except Exception as e_:
                    relatar_ou(e_, "Erro no while")
                    break
                if not resultado:
                    break
                profundidade_ciclos += 1
                try:
                    executar_programa(programa[i+1:pos_end], inicio + i + 1)
                except Interromper:
                    break
                except Continuar:
                    pass
                finally:
                    profundidade_ciclos -= 1
                contador += 1
                if contador >= LIMITE_CICLOS:
                    print(f"Loop interrompido: limite de {LIMITE_CICLOS} iterações")
                    break

            i = pos_end + 1
            continue

        if linha in ("else", "endif", "endwhile") or linha == "elif" or linha.startswith("elif "):
            palavra = linha.split()[0]
            mostrar_erro(f"Erro: {palavra} sem {'while' if palavra == 'endwhile' else 'if'}")
            i += 1
            continue

        executar_linha(linha)
        i += 1


# ======================================================================================================
# v1.14a: NÚCLEO SEPARADO
#   executar_codigo(...)  corre um programa .br e devolve a saída (sem input(), sem pausas, sem limpar o ecrã)
#   validar_codigo(...)   verifica a estrutura dos blocos sem executar nada
# O terminal (abaixo, em __main__) é só uma camada fina por cima. Estas funções não são reentrantes:
# um programa de cada vez (há um bloqueio interno).
# ======================================================================================================
import threading
_bloqueio_nucleo = threading.Lock()

class _SaidaNucleo(io.TextIOBase):
    """Recolhe tudo o que o programa escreve; se houver saida_fn, entrega cada linha assim que está completa."""
    def __init__(self, saida_fn=None):
        self.partes = []
        self.saida_fn = saida_fn
        self._pendente = ""
    def writable(self):
        return True
    def write(self, texto):
        self.partes.append(texto)
        if self.saida_fn:
            self._pendente += texto
            while "\n" in self._pendente:
                linha, self._pendente = self._pendente.split("\n", 1)
                self.saida_fn(linha)
        return len(texto)
    def fechar(self):
        if self.saida_fn and self._pendente:
            self.saida_fn(self._pendente)
            self._pendente = ""
    def texto(self):
        return "".join(self.partes)

def _repor_estado():
    """Estado limpo, como num terminal acabado de abrir."""
    global linha_atual, profundidade_funcoes, profundidade_ciclos, profundidade_importacao
    global contador_erros, cmaths_carregada, modo_programa, modo_edit, LIMITE_CICLOS, _contador_tmp, _motivo_parada
    for d in (variaveis, funcoes, parametros_funcoes, funcoes_inicio, funcoes_ficheiro, estado_tempo):
        d.clear()
    for l in (quadros, pilha_funcoes, capturas, contexto_ficheiro, programa, edit_lines):
        l.clear()
    modulos_importados.clear()
    linha_atual = profundidade_funcoes = profundidade_ciclos = profundidade_importacao = contador_erros = 0
    cmaths_carregada = modo_programa = modo_edit = False
    LIMITE_CICLOS = 1000000
    _contador_tmp = 0
    _motivo_parada = ""

def executar_codigo(codigo, entradas=None, limite_segundos=None, parar=None, saida_fn=None,
                    entrada_fn=None, pasta_base=None, eco_entrada=True):
    """Executa um programa Brain (texto ou lista de linhas) e devolve um dicionário:
         saida     texto completo que o programa escreveu
         linhas    a mesma saída, linha a linha
         motivo    "fim" | "tempo" | "parado" | "erro_interno"
         erros     quantos erros o programa mostrou
         segundos  tempo de execução
    entradas        lista de respostas para .scanln.Br (uma por pedido)
    limite_segundos o programa pára depois deste tempo (None = sem limite)
    parar           threading.Event; quando ativado de outra thread, o programa pára (botão Parar)
    saida_fn(linha) chamada a cada linha escrita (para mostrar na consola enquanto corre)
    entrada_fn(pergunta) chamada quando faltam entradas na lista (devolve o texto, ou None = fim dos dados)
    pasta_base      pasta onde ficam os ficheiros de dados (pasta_base/dados) e os módulos de importar
    eco_entrada     True: a resposta dada é escrita a seguir à pergunta, como num registo de terminal
    A paragem é verificada em cada linha executada; uma só conta muito demorada não é interrompida a meio."""
    global MODO_RAPIDO, _ler_entrada, _prazo, _parar_evento, PASTA_BRAIN, PASTA_DADOS, _limpar_ecra
    linhas = codigo.split("\n") if isinstance(codigo, str) else list(codigo)
    linhas = [l.rstrip("\r") for l in linhas]
    fila = [str(e) for e in (entradas or [])]
    saida = _SaidaNucleo(saida_fn)

    def ler(pergunta=""):
        print(pergunta, end="")
        if fila:
            valor = fila.pop(0)
        elif entrada_fn is not None:
            valor = entrada_fn(pergunta)
            if valor is None:
                raise EOFError
            valor = str(valor)
        else:
            raise EOFError
        if eco_entrada:
            print(valor)
        return valor

    def limpar():
        print("\f", end="")      # sinal de "limpar consola" para quem mostra a saída

    with _bloqueio_nucleo:
        antigos = (MODO_RAPIDO, _ler_entrada, _prazo, _parar_evento, PASTA_BRAIN, PASTA_DADOS, _limpar_ecra)
        _repor_estado()
        MODO_RAPIDO = True
        _ler_entrada = ler
        _limpar_ecra = limpar
        _parar_evento = parar
        inicio = time.monotonic()
        _prazo = inicio + limite_segundos if limite_segundos else None
        if pasta_base:
            PASTA_BRAIN = pasta_base
            PASTA_DADOS = os.path.join(pasta_base, "dados")
        motivo = "fim"
        try:
            with contextlib.redirect_stdout(saida):
                try:
                    executar_ate_ao_fim(linhas)
                except Exception as e:      # defesa: o núcleo nunca rebenta para quem o chama
                    print(f"Erro interno: {e}")
                    motivo = "erro_interno"
        finally:
            saida.fechar()
            segundos = time.monotonic() - inicio
            if _motivo_parada:
                motivo = "tempo" if "tempo" in _motivo_parada else "parado"
            erros = contador_erros
            (MODO_RAPIDO, _ler_entrada, _prazo, _parar_evento, PASTA_BRAIN, PASTA_DADOS, _limpar_ecra) = antigos
            _repor_estado()
    texto = saida.texto()
    return {"saida": texto, "linhas": texto.split("\n")[:-1] if texto.endswith("\n") else texto.split("\n") if texto else [],
            "motivo": motivo, "erros": erros, "segundos": segundos}

def validar_codigo(codigo):
    """Verifica a estrutura dos blocos (func/for/while/if/try/switch/do) sem executar nada.
    Devolve uma lista de (número_da_linha, mensagem); lista vazia = estrutura correta."""
    linhas = codigo.split("\n") if isinstance(codigo, str) else list(codigo)
    problemas = []
    pilha = []            # (tipo, linha)
    fecho = {"endfunc": "func", "endfor": "for", "endwhile": "while", "endif": "if",
             "endtry": "try", "endswitch": "switch"}
    for n, bruta in enumerate(linhas, 1):
        l = normalizar_linha(bruta.rstrip("\r")).strip()
        if not l or l.startswith("#") or l.startswith("//"):
            continue
        palavra = l.split()[0]
        topo = pilha[-1][0] if pilha else None
        if palavra == "func" and len(l) > 4:
            pilha.append(("func", n))
        elif palavra == "for" and len(l) > 3:
            pilha.append(("for", n))
        elif palavra == "while" and len(l) > 5:
            pilha.append(("while", n))
        elif palavra == "if" and len(l) > 2:
            pilha.append(("if", n))
        elif l == "try":
            pilha.append(("try", n))
        elif palavra == "switch" and len(l) > 6:
            pilha.append(("switch", n))
        elif l == "do":
            pilha.append(("do", n))
        elif palavra == "until":
            if topo == "do":
                pilha.pop()
            else:
                problemas.append((n, "until sem do"))
        elif palavra in ("elif", "else"):
            if topo != "if":
                problemas.append((n, f"{palavra} sem if"))
        elif palavra == "catch":
            if topo != "try":
                problemas.append((n, "catch sem try"))
        elif palavra in ("case", "default"):
            if topo != "switch":
                problemas.append((n, f"{palavra} sem switch"))
        elif l in fecho:
            esperado = fecho[l]
            if topo == esperado:
                pilha.pop()
            elif not pilha:
                problemas.append((n, f"{l} sem {esperado}"))
            else:
                problemas.append((n, f"{l} não corresponde ao {topo} aberto na linha {pilha[-1][1]}"))
                # tenta recuperar: fecha o bloco certo se existir mais abaixo na pilha
                for k in range(len(pilha) - 1, -1, -1):
                    if pilha[k][0] == esperado:
                        del pilha[k:]
                        break
    for tipo, n in pilha:
        problemas.append((n, f"{tipo} sem {('until' if tipo == 'do' else 'end' + tipo)}"))
    return sorted(problemas)

if __name__ == "__main__":
    _arranque_terminal()
    print("Bem-vindo ao Brain Language v1.14a")
    mensagem_temporaria("Digite '.help' para ajuda")

    while True:
        try:
            entrada = input(">>> ")
        except (EOFError, KeyboardInterrupt):
            print("\nSaindo...")
            break

        entrada = entrada.strip()
        if not entrada:
            continue
        entrada = normalizar_ponto(entrada)
        if entrada.lower() in ("sair", "exit", "quit"):
            print("Saindo do Brain Language. Até logo!")
            break

        # ---------- ADIÇÃO v1.12: Modo .edit ----------
        if modo_edit:
            if entrada in (".sair_edit", "sair_edit"):
                modo_edit = False
                mensagem_temporaria(f"Saiu da edição de {edit_file}")
                continue
            if entrada == "see.lines":
                for i, l in enumerate(edit_lines, 1):
                    print(f"{i}: {l}")
                continue
            if entrada.startswith(".edit "):
                try:
                    partes = entrada[6:].split(" ", 1)
                    idx = int(partes[0]) - 1
                    if idx < 0:
                        raise IndexError("Número da linha inválido")
                    edit_lines[idx] = partes[1]
                    mensagem_temporaria(f"Linha {idx+1} atualizada.")
                except Exception as e:
                    mostrar_erro(f"Erro: {e}")
                continue
            if entrada.startswith(".del "):
                try:
                    idx = int(entrada[5:].strip()) - 1
                    if idx < 0:
                        raise IndexError
                    del edit_lines[idx]
                    mensagem_temporaria("Linha apagada.")
                except Exception:
                    mostrar_erro("Erro ao apagar.")
                continue
            if entrada.startswith(".add "):
                edit_lines.append(entrada[5:].strip())
                mensagem_temporaria("Linha adicionada.")
                continue
            if entrada == ".save":
                # Guarda edit_lines no mesmo ficheiro
                try:
                    with open(edit_file, "w", encoding="utf-8") as f:
                        for l in edit_lines:
                            f.write(l + "\n")
                    mensagem_temporaria(f"Salvo em: {edit_file}")
                except Exception as e:
                    mostrar_erro(f"Erro: {e}")
                continue
            if entrada == ".saveas":
                comando_saveas(edit_lines)
                continue
            if entrada == ".run":
                executar_ate_ao_fim(edit_lines)
                continue
            if entrada == ".list":
                executar_linha(entrada)
                continue
            mensagem_temporaria("Comandos edit: see.lines | .edit <n> <nova> | .del <n> | .add <linha> | .save | .saveas | .run | .sair_edit")
            continue

        # Autosave nos 2 modos (ADIÇÃO v1.12)
        autosave_append(entrada)

        if modo_programa:
            if entrada == ".run":
                executar_linha(entrada)
            elif entrada == "see.lines":
                executar_linha(entrada)
            elif entrada.startswith(".del "):
                executar_linha(entrada)
            elif entrada == ".sair_prog":
                executar_linha(entrada)
            elif entrada.startswith(".save "):
                executar_linha(entrada)
            elif entrada == ".saveas":
                executar_linha(entrada)
            elif entrada.startswith(".load "):
                executar_linha(entrada)
            elif entrada == ".list":
                executar_linha(entrada)
            elif entrada.startswith(".edit "):
                executar_linha(entrada)
            elif entrada in (".help", ".version", ".autor", ".screnclear"):
                executar_linha(entrada)
            else:
                programa.append(entrada)
        else:
            try:
                executar_linha(entrada)
            except ErroPrograma as erro:
                print(erro)