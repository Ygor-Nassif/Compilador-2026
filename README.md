# Compilador Simples com Funções e `retorne`

Compilador da linguagem **Simples** escrito com **Flex**, **Bison** e **C**, que traduz programas para código da **MVS** (Máquina Virtual Simples). Esta versão acrescenta ao compilador **funções no estilo C**, com parâmetros por valor, recursão e **múltiplos pontos de saída** por meio do comando `retorne`.

Trabalho da disciplina de Teoria de Linguagens e Compiladores, Bacharelado em Ciência da Computação, UNIFAL-MG.

---

## Sumário

- [Visão geral](#visão-geral)
- [Exemplo rápido](#exemplo-rápido)
- [Requisitos](#requisitos)
- [Compilação e uso](#compilação-e-uso)
- [A linguagem Simples](#a-linguagem-simples)
- [Funções e `retorne`](#funções-e-retorne)
- [Geração de código para a MVS](#geração-de-código-para-a-mvs)
- [Verificações semânticas](#verificações-semânticas)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Testes](#testes)
- [Decisões de projeto](#decisões-de-projeto)
- [Autor](#autor)

---

## Visão geral

O compilador lê um arquivo `.simples` e gera um arquivo `.mvs` com a tradução. Toda a geração de código acontece durante a análise sintática, em ações semânticas associadas às regras da gramática (tradução dirigida pela sintaxe).

| Componente | Arquivo | Responsabilidade |
|---|---|---|
| Analisador léxico | `lexico.l` | Tokens, palavras reservadas e distinção entre chamada de função e variável |
| Analisador sintático | `sintatico.y` | Gramática, ações de geração de código e função `main` |
| Rotinas de apoio | `utils.c` | Tabela de símbolos, verificação de tipos, escopos e emissão de instruções |
| Automação | `makefile` | Compilação (`make`) e limpeza (`make limpa`) |

## Exemplo rápido

Programa de entrada (`teste1.simples`):

```
programa teste1
fn inteiro maior(inteiro a inteiro b)
inicio
    se a > b
        entao retorne a
        senao retorne b
    fimse
fimfn
inicio
    escreva maior(10 20)
fimprograma
```

Compilação:

```
$ ./simples teste1
Programa ok, arquivo 'teste1.mvs' gerado.
```

Código gerado (`teste1.mvs`), com comentários explicativos:

```
INPP              ; inicia o programa
DSVS  L0          ; salta as definições de função
L1    ENSP        ; entrada da função maior
CRVL  -4          ; empilha a (1º parâmetro)
CRVL  -3          ; empilha b (2º parâmetro)
CMMA              ; a > b
DSVF  L2          ; se falso, vai para o senao
CRVL  -4          ; retorne a
ARZL  -5          ;   grava no espaço de retorno
RTSP  2           ;   sai desempilhando 2 parâmetros
DSVS  L3
L2    NADA
CRVL  -3          ; retorne b
ARZL  -5
RTSP  2
L3    NADA
L0    NADA        ; início do programa principal
AMEM  1           ; reserva espaço para o valor de retorno
CRCT  10          ; argumento 1
CRCT  20          ; argumento 2
SVCP              ; salva o endereço de retorno
DSVS  L1          ; chama maior
ESCR              ; escreve o resultado
FIMP
```

Executando na MVS: `Saida = 20`.

## Requisitos

- `flex`
- `bison`
- `gcc`
- `make`

No Ubuntu/Debian (inclusive no WSL):

```
sudo apt update
sudo apt install flex bison build-essential
```

O simulador `mvs.c`, usado para executar os programas gerados, é fornecido pelo professor da disciplina e não faz parte deste repositório.

## Compilação e uso

```
make                      # gera o executável ./simples
./simples nomeprograma    # com ou sem a extensão .simples
make limpa                # remove os arquivos gerados
```

Se a compilação do programa Simples der certo, é criado `nomeprograma.mvs` ao lado do fonte. Se houver erro léxico, sintático ou semântico, o compilador informa a **linha** e o **motivo**, encerra com código de saída 1 e **não deixa** arquivo `.mvs` parcial.

Para executar o resultado na MVS:

```
gcc mvs.c -o mvs
./mvs nomeprograma        # opções: +m mostra o código, +d modo debug
```

## A linguagem Simples

Estrutura geral de um programa:

```
programa <nome>
<declaracoes globais>
<funcoes>
inicio
    <comandos>
fimprograma
```

| Elemento | Sintaxe |
|---|---|
| Tipos | `inteiro`, `logico` |
| Declaração | `inteiro x y` / `logico c` |
| Atribuição | `x <- expressao` |
| Entrada e saída | `leia x` / `escreva expressao` |
| Condicional | `se expr entao ... senao ... fimse` (o `senao` é opcional) |
| Repetição | `enquanto expr faca ... fimenquanto` |
| Aritméticos | `+`, `-`, `*`, `div` |
| Relacionais | `>`, `<`, `=` |
| Lógicos | `e`, `ou`, `nao`, constantes `V` e `F` |

Palavras reservadas: `programa`, `inicio`, `fimprograma`, `fn`, `fimfn`, `retorne`, `leia`, `escreva`, `se`, `entao`, `senao`, `fimse`, `enquanto`, `faca`, `fimenquanto`, `div`, `e`, `ou`, `nao`, `inteiro`, `logico`, `V`, `F`. Elas não podem ser usadas como nome de variável.

## Funções e `retorne`

```
fn <tipo> <nome>(<parametros>)
<variaveis locais>
inicio
    <comandos>
fimfn
```

Regras da linguagem implementadas:

- Parâmetros são separados **por espaço**, sem vírgulas: `fn inteiro maior(inteiro a inteiro b)`.
- Os argumentos de uma chamada também: `maior(x y)`.
- O nome da função é seguido **imediatamente** pelo `(`, sem espaço. Com espaço, `f (1)` é lido como variável `f` seguida de uma expressão, o que gera erro.
- Todos os parâmetros são passados **por valor**.
- Uma função pode ser chamada em qualquer expressão, inclusive aninhada (`quadrado(quadrado(x))`) e recursiva (`a * fatorial(a - 1)`).
- `retorne <expressao>` pode aparecer em qualquer ponto da função, em quantos pontos forem necessários, e só é permitido dentro de funções.
- Funções podem ter variáveis locais e podem ler variáveis globais.

Exemplo com recursão:

```
programa teste4
inteiro x
fn inteiro fatorial(inteiro a)
inicio
    se a > 0
        entao retorne a * fatorial(a - 1)
        senao retorne 1
    fimse
fimfn
inicio
    leia x
    escreva fatorial(x)
fimprograma
```

## Geração de código para a MVS

### Endereçamento

| Tipo de dado | Instruções | Deslocamento |
|---|---|---|
| Variável global | `CRVG` / `ARZG` | 0, 1, 2, ... |
| Variável local | `CRVL` / `ARZL` | 0, 1, 2, ... |
| Parâmetros | `CRVL` / `ARZL` | de `-(N+2)` a `-3` (primeiro ao último) |
| Valor de retorno | `ARZL` | `-(N+3)` |

`N` é o número de parâmetros. Para `maior(a b)`: `a = -4`, `b = -3` e retorno `= -5`. Para uma função de um parâmetro: `a = -3` e retorno `= -4`.

### Chamada de função

```
AMEM 1        reserva a posição do valor de retorno
<arg1> ... <argN>   avalia e empilha os argumentos, da esquerda para a direita
SVCP          salva o endereço de retorno
DSVS L<f>     desvia para a função
```

Ao voltar, os argumentos já foram desempilhados e o resultado fica no topo da pilha, pronto para ser usado pela expressão que contém a chamada.

### Corpo da função e `retorne`

```
L<f>  ENSP          entrada da função
      AMEM <locais> (somente se houver variáveis locais)
      ...
      <expressao>   cada retorne: calcula o valor,
      ARZL -(N+3)     grava no espaço de retorno,
      DMEM <locais>   libera as variáveis locais (se houver),
      RTSP N          e retorna desempilhando os N parâmetros
```

### Programa principal

```
INPP
AMEM <globais>      (se houver globais)
DSVS L0             (se houver funções; pula as definições)
... funções ...
L0 NADA
... comandos ...
DMEM <globais>      (se houver globais)
FIMP
```

## Verificações semânticas

O compilador aborta com mensagem de erro nos casos abaixo:

| Situação | Exemplo de mensagem |
|---|---|
| `retorne` fora de função | `comando 'retorne' so pode ser usado dentro de uma funcao` |
| Tipo do `retorne` diferente do tipo da função | `retorne com tipo logico incompativel com o tipo inteiro da funcao 'f'` |
| Função não declarada | `funcao 'g' nao declarada` |
| Variável usada como função, ou função como variável | `'x' e uma variavel e nao pode ser chamada como funcao` |
| Número de argumentos diferente do de parâmetros | `funcao 'foo' recebe 1 argumento(s), mas a chamada tem 0` |
| Tipo de argumento incompatível | `argumento 2 de 'foo' deveria ser logico, mas e inteiro` |
| Identificador redefinido no mesmo escopo | `redefinicao do identificador 'a'` |
| Identificador não declarado | `identificador 'x' nao declarado` |
| Atribuição ou operação com tipos incompatíveis | `atribuicao incompativel: 'a' e inteiro mas a expressao e logico` |
| Condição de `se` ou `enquanto` não lógica | `a condicao de 'se' deve ser logica` |

Os escopos funcionam assim: parâmetros e variáveis locais ficam num escopo próprio, que é descartado ao fim de `fimfn`, e podem ocultar variáveis globais de mesmo nome. Funções existem no escopo global e só podem ser chamadas depois de declaradas.

## Estrutura do projeto

```
.
├── lexico.l       analisador léxico (Flex)
├── sintatico.y    analisador sintático e geração de código (Bison)
├── utils.c        tabela de símbolos, verificações e emissão de código
├── makefile       regras de compilação e limpeza
└── README.md
```

O `makefile` executa `flex`, depois `bison` e por fim `gcc sintatico.c`. O arquivo `sintatico.y` inclui `utils.c` e `lexico.c` (gerado pelo Flex), por isso o compilador é gerado a partir de uma única unidade de compilação.

## Testes

O compilador foi validado com 12 programas de teste da disciplina e com programas adicionais.

- Testes `t1` a `t8`: devem compilar e gerar um `.mvs` **idêntico** ao de referência. Cobrem função simples, variáveis locais, chamadas aninhadas, recursão, função sem parâmetros, parâmetros de tipos mistos, funções que retornam `logico` e chamada de função em condição de `enquanto`.
- Testes `t9` a `t12`: devem **abortar** com erro (argumento faltando, argumento sobrando, tipo de argumento incompatível e `retorne` fora de função).
- Programas adicionais executados na MVS, com saída conferida: soma, maior de três com chamada aninhada, Fibonacci recursivo (`fib(10) = 55`), potência com laço, sinal com múltiplos `retorne`, MDC recursivo (`mdc(48, 18) = 6`), uso de variável global dentro de função e função lógica.

Para repetir a verificação de um teste:

```
./simples t1
diff t1.mvs referencia_t1.mvs && echo IDENTICO
```

## Decisões de projeto

- **Chamada versus variável:** o léxico emite um token específico para identificadores seguidos imediatamente de `(`, usando contexto à direita no Flex. Palavras reservadas têm prioridade, de modo que `se(a > b)` continua sendo um `se`.
- **Rótulos:** `L0` é reservado ao programa principal, e os demais são numerados na ordem em que aparecem (funções, `se`, `enquanto`).
- **Chamadas aninhadas:** uma pilha de chamadas guarda a função e a posição do argumento atual, o que permite conferir número e tipo de argumentos mesmo em `f(g(x) h(y))`.
- **Erros:** qualquer erro remove o `.mvs` parcial, para que nunca reste código inválido que pareça válido.
- **Fim de função:** nada é emitido em `fimfn`; a saída de uma função ocorre pelos `retorne`.

## Autor

Ygor Jianjulio Nassif, Ciência da Computação, UNIFAL-MG.
