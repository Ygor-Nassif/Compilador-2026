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
#include <string.h>
#include <stdlib.h>
#include "sintatico.h"

void yyerror(const char *);
int classifica(int funcao);
%}

%option noyywrap
%option yylineno

identificador  [a-zA-Z][a-zA-Z0-9]*
numero         [0-9]+
espaco         [ \t\r\n]+

%%

{espaco}        { /* ignora */ }

"<-"            { return T_ATRIB; }
"+"             { return T_MAIS; }
"-"             { return T_MENOS; }
"*"             { return T_VEZES; }
">"             { return T_MAIOR; }
"<"             { return T_MENOR; }
"="             { return T_IGUAL; }
"("             { return T_ABRE; }
")"             { return T_FECHA; }

 /* Identificador seguido IMEDIATAMENTE de '(' (sem espaco): nome de
    funcao. O '(' nao e consumido aqui. Palavras reservadas tem
    prioridade (ex.: "se(a > b)"). */
{identificador}/"("   { return classifica(1); }
{identificador}       { return classifica(0); }

{numero}        { yylval.ival = atoi(yytext); return T_NUMERO; }

.               { yyerror("simbolo nao reconhecido"); }

%%

static struct { const char *nome; int tok; } reservadas[] = {
    {"programa", T_PROGRAMA},   {"inicio", T_INICIO},
    {"fimprograma", T_FIMPROGRAMA},
    {"fn", T_FN},               {"fimfn", T_FIMFN},
    {"retorne", T_RETORNE},
    {"leia", T_LEIA},           {"escreva", T_ESCREVA},
    {"se", T_SE},               {"entao", T_ENTAO},
    {"senao", T_SENAO},         {"fimse", T_FIMSE},
    {"enquanto", T_ENQUANTO},   {"faca", T_FACA},
    {"fimenquanto", T_FIMENQUANTO},
    {"div", T_DIV},             {"e", T_E},
    {"ou", T_OU},               {"nao", T_NAO},
    {"inteiro", T_INTEIRO},     {"logico", T_LOGICO},
    {"V", T_V},                 {"F", T_F}
};

int classifica(int funcao)
{
    unsigned i;
    for (i = 0; i < sizeof(reservadas) / sizeof(reservadas[0]); i++)
        if (!strcmp(yytext, reservadas[i].nome))
            return reservadas[i].tok;
    strncpy(yylval.str, yytext, 99);
    yylval.str[99] = 0;
    return funcao ? T_FUNC : T_IDENT;
}
