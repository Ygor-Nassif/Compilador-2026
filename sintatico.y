%{
/*+-------------------------------------------------------------
 | UNIFAL - Universidade Federal de Alfenas.
 | BACHARELADO EM CIENCIA DA COMPUTACAO.
 | Trabalho..: Funcao com retorno
 | Disciplina: Teoria de Linguagens e Compiladores
 | Professor.: Luiz Eduardo da Silva
 | Aluno.....: Ygor Jianjulio Nassif
 | Data......: 04/12/2026
 +-------------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utils.c"
#include "lexico.c"
%}

%union {
    int ival;
    char str[100];
}

%token T_PROGRAMA T_INICIO T_FIMPROGRAMA
%token T_FN T_FIMFN T_RETORNE
%token T_LEIA T_ESCREVA
%token T_SE T_ENTAO T_SENAO T_FIMSE
%token T_ENQUANTO T_FACA T_FIMENQUANTO
%token T_INTEIRO T_LOGICO T_V T_F
%token T_MAIS T_MENOS T_VEZES T_DIV
%token T_MAIOR T_MENOR T_IGUAL
%token T_E T_OU T_NAO
%token T_ATRIB T_ABRE T_FECHA
%token <str> T_IDENT T_FUNC
%token <ival> T_NUMERO

%type <ival> tipo expr chamada

%start programa

%left T_OU
%left T_E
%right T_NAO
%left T_IGUAL
%left T_MAIOR T_MENOR
%left T_MAIS T_MENOS
%left T_VEZES T_DIV

%%

programa
    : cabecalho declaracoes
        { if (nglobais > 0) geraN("AMEM", nglobais); }
      funcoes T_INICIO
        { if (temFuncoes) geraRot(0, "NADA"); }
      lista_comandos T_FIMPROGRAMA
        {
            if (nglobais > 0) geraN("DMEM", nglobais);
            gera("FIMP");
        }
    ;

cabecalho
    : T_PROGRAMA T_IDENT { gera("INPP"); }
    ;

declaracoes
    : /* vazio */
    | declaracoes declaracao
    ;

declaracao
    : tipo lista_variaveis
    ;

tipo
    : T_INTEIRO { $$ = TIPO_INT; tipoAtual = TIPO_INT; }
    | T_LOGICO  { $$ = TIPO_LOG; tipoAtual = TIPO_LOG; }
    ;

lista_variaveis
    : lista_variaveis T_IDENT { declaraVar($2); }
    | T_IDENT                 { declaraVar($1); }
    ;

funcoes
    : /* vazio */
    | funcoes funcao
    ;

funcao
    : cab_funcao declaracoes
        { iniciaLocais(); }
      T_INICIO lista_comandos T_FIMFN
        { fimFuncao(); }
    ;

cab_funcao
    : T_FN tipo T_FUNC T_ABRE parametros T_FECHA
        { inicioFuncao($3, $2); }
    ;

parametros
    : /* vazio */
    | parametros parametro
    ;

parametro
    : tipo T_IDENT { addParam($2, $1); }
    ;

lista_comandos
    : /* vazio */
    | lista_comandos comando
    ;

comando
    : entrada
    | saida
    | atribuicao
    | condicional
    | repeticao
    | retorno
    ;

entrada
    : T_LEIA T_IDENT { leiaVar($2); }
    ;

saida
    : T_ESCREVA expr { gera("ESCR"); }
    ;

atribuicao
    : T_IDENT T_ATRIB expr { armazenaVar($1, $3); }
    ;

retorno
    : T_RETORNE { verificaRetorneDentroFuncao(); }
      expr      { geraRetorne($3); }
    ;

condicional
    : T_SE expr T_ENTAO
        {
            int l;
            exigeLogico($2, "se");
            l = novoRotulo();
            empilhaRot(l);
            geraL("DSVF", l);
        }
      lista_comandos parte_senao T_FIMSE
    ;

parte_senao
    : /* vazio */
        { geraRot(desempilhaRot(), "NADA"); }
    | T_SENAO
        {
            int l1 = desempilhaRot(), l2 = novoRotulo();
            empilhaRot(l2);
            geraL("DSVS", l2);
            geraRot(l1, "NADA");
        }
      lista_comandos
        { geraRot(desempilhaRot(), "NADA"); }
    ;

repeticao
    : T_ENQUANTO
        {
            int l = novoRotulo();
            empilhaRot(l);
            geraRot(l, "NADA");
        }
      expr T_FACA
        {
            int l;
            exigeLogico($3, "enquanto");
            l = novoRotulo();
            empilhaRot(l);
            geraL("DSVF", l);
        }
      lista_comandos T_FIMENQUANTO
        {
            int l2 = desempilhaRot(), l1 = desempilhaRot();
            geraL("DSVS", l1);
            geraRot(l2, "NADA");
        }
    ;

expr
    : expr T_MAIS expr   { $$ = aritmetica($1, $3, "SOMA"); }
    | expr T_MENOS expr  { $$ = aritmetica($1, $3, "SUBT"); }
    | expr T_VEZES expr  { $$ = aritmetica($1, $3, "MULT"); }
    | expr T_DIV expr    { $$ = aritmetica($1, $3, "DIVI"); }
    | expr T_MAIOR expr  { $$ = relacional($1, $3, "CMMA", 1); }
    | expr T_MENOR expr  { $$ = relacional($1, $3, "CMME", 1); }
    | expr T_IGUAL expr  { $$ = relacional($1, $3, "CMIG", 0); }
    | expr T_E expr      { $$ = logica($1, $3, "CONJ"); }
    | expr T_OU expr     { $$ = logica($1, $3, "DISJ"); }
    | T_NAO expr         { $$ = logica($2, TIPO_LOG, "NEGA"); }
    | T_ABRE expr T_FECHA { $$ = $2; }
    | T_NUMERO           { geraN("CRCT", $1); $$ = TIPO_INT; }
    | T_V                { geraN("CRCT", 1); $$ = TIPO_LOG; }
    | T_F                { geraN("CRCT", 0); $$ = TIPO_LOG; }
    | T_IDENT            { $$ = carregaVar($1); }
    | chamada            { $$ = $1; }
    ;

chamada
    : T_FUNC { iniciaChamada($1); }
      T_ABRE lista_args T_FECHA
        { $$ = fimChamada(); }
    ;

lista_args
    : /* vazio */
    | lista_args expr { argumento($2); }
    ;

%%

int main(int argc, char *argv[])
{
    char nome[256], entrada[300];
    size_t n;

    if (argc < 2)
    {
        printf("Uso: %s nomeprograma[.simples]\n", argv[0]);
        return 1;
    }
    strncpy(nome, argv[1], 255);
    nome[255] = 0;
    n = strlen(nome);
    if (n > 8 && !strcmp(nome + n - 8, ".simples"))
        nome[n - 8] = 0;
    sprintf(entrada, "%s.simples", nome);
    sprintf(nomeSaida, "%s.mvs", nome);
    yyin = fopen(entrada, "r");
    if (!yyin)
        yyin = fopen(argv[1], "r"); /* tenta o nome exatamente como dado */
    if (!yyin)
    {
        fprintf(stderr, "Erro: nao foi possivel abrir '%s'\n", entrada);
        return 1;
    }
    fmvs = fopen(nomeSaida, "w");
    if (!fmvs)
    {
        fprintf(stderr, "Erro: nao foi possivel criar '%s'\n", nomeSaida);
        return 1;
    }
    yyparse();
    fclose(fmvs);
    fclose(yyin);
    printf("Programa ok, arquivo '%s' gerado.\n", nomeSaida);
    return 0;
}
