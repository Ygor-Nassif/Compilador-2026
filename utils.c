/*+-------------------------------------------------------------
 | UNIFAL - Universidade Federal de Alfenas.
 | BACHARELADO EM CIENCIA DA COMPUTACAO.
 | Trabalho..: Funcao com retorno
 | Disciplina: Teoria de Linguagens e Compiladores
 | Professor.: Luiz Eduardo da Silva
 | Aluno.....: Ygor Jianjulio Nassif
 | Data......: 05/12/2026
 +-------------------------------------------------------------*/

/* Rotinas auxiliares: tabela de simbolos, geracao de codigo MVS,
   tratamento de erros e verificacoes semanticas. Este arquivo e
   incluido por sintatico.y. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define TIPO_INT 1
#define TIPO_LOG 2

#define CAT_VARG  1 /* variavel global */
#define CAT_VARL  2 /* variavel local de funcao */
#define CAT_PARAM 3 /* parametro de funcao */
#define CAT_FUNC  4 /* funcao */

#define MAXSIMB  1000
#define MAXPARAM 32
#define MAXNOME  100
#define MAXPILHA 200

extern int yylineno;

typedef struct
{
    char nome[MAXNOME];
    int cat;
    int tipo;            /* tipo da variavel ou tipo de retorno */
    int desloc;          /* deslocamento na pilha da MVS */
    int rotulo;          /* funcao: rotulo de entrada */
    int nparam;          /* funcao: numero de parametros */
    int tparam[MAXPARAM];/* funcao: tipos dos parametros */
} Simbolo;

static Simbolo tabela[MAXSIMB];
static int nsimb = 0;       /* total de entradas na tabela */
static int baseLocal = 0;   /* inicio do escopo local (dentro de funcao) */
static int dentroFuncao = 0;
static int funcAtual = -1;
static int nglobais = 0, nlocais = 0;
static int rotulo = 0;      /* L0 e reservado ao programa principal */
static int temFuncoes = 0;
static int tipoAtual = 0;

/* parametros em coleta (cabecalho da funcao) */
static char ptNome[MAXPARAM][MAXNOME];
static int ptTipo[MAXPARAM];
static int nptmp = 0;

/* pilhas auxiliares */
static int pilhaRot[MAXPILHA], topoRot = 0;
static int pilhaFunc[MAXPILHA], pilhaArg[MAXPILHA], topoCh = 0;

FILE *fmvs = NULL;
char nomeSaida[300] = "";

/*---------------------------------------------------------
 | Erros: mensagem, remove o arquivo de saida e aborta
 *--------------------------------------------------------*/
void erro(const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "Erro na linha %d: ", yylineno);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    if (fmvs)
    {
        fclose(fmvs);
        fmvs = NULL;
        remove(nomeSaida);
    }
    exit(1);
}

void yyerror(const char *s)
{
    erro("%s", s);
}

static const char *nomeTipo(int t)
{
    return t == TIPO_INT ? "inteiro" : "logico";
}

/*---------------------------------------------------------
 | Geracao de codigo MVS
 | Com rotulo:  L<n><TAB>INST    Sem rotulo:  <TAB>INST
 | Com operando: ...<TAB>operando
 *--------------------------------------------------------*/
static void emite(int rot, const char *mne, const char *arg)
{
    if (rot >= 0)
        fprintf(fmvs, "L%d\t%s", rot, mne);
    else
        fprintf(fmvs, "\t%s", mne);
    if (arg)
        fprintf(fmvs, "\t%s", arg);
    fprintf(fmvs, "\n");
}

void gera(const char *mne) { emite(-1, mne, NULL); }

void geraN(const char *mne, int n)
{
    char b[24];
    sprintf(b, "%d", n);
    emite(-1, mne, b);
}

void geraL(const char *mne, int rot)
{
    char b[24];
    sprintf(b, "L%d", rot);
    emite(-1, mne, b);
}

void geraRot(int rot, const char *mne) { emite(rot, mne, NULL); }

int novoRotulo(void) { return ++rotulo; }

void empilhaRot(int r)
{
    if (topoRot >= MAXPILHA)
        erro("estruturas aninhadas demais");
    pilhaRot[topoRot++] = r;
}

int desempilhaRot(void) { return pilhaRot[--topoRot]; }

/*---------------------------------------------------------
 | Tabela de simbolos
 *--------------------------------------------------------*/
static int buscaEscopo(const char *nome, int ini, int fim)
{
    int i;
    for (i = fim - 1; i >= ini; i--)
        if (!strcmp(tabela[i].nome, nome))
            return i;
    return -1;
}

static int limiteGlobal(void) { return dentroFuncao ? baseLocal : nsimb; }

static int insere(const char *nome, int cat, int tipo, int desloc)
{
    int ini = dentroFuncao ? baseLocal : 0;
    if (buscaEscopo(nome, ini, nsimb) >= 0)
        erro("redefinicao do identificador '%s'", nome);
    if (nsimb >= MAXSIMB)
        erro("tabela de simbolos cheia");
    strncpy(tabela[nsimb].nome, nome, MAXNOME - 1);
    tabela[nsimb].nome[MAXNOME - 1] = 0;
    tabela[nsimb].cat = cat;
    tabela[nsimb].tipo = tipo;
    tabela[nsimb].desloc = desloc;
    tabela[nsimb].rotulo = 0;
    tabela[nsimb].nparam = 0;
    return nsimb++;
}

/* busca variavel: escopo local primeiro, depois global */
static int buscaVar(const char *nome)
{
    int i = -1;
    if (dentroFuncao)
        i = buscaEscopo(nome, baseLocal, nsimb);
    if (i < 0)
        i = buscaEscopo(nome, 0, limiteGlobal());
    return i;
}

static int buscaFuncao(const char *nome)
{
    int i = buscaEscopo(nome, 0, limiteGlobal());
    return (i >= 0 && tabela[i].cat == CAT_FUNC) ? i : -1;
}

/*---------------------------------------------------------
 | Declaracoes de variaveis (globais ou locais)
 *--------------------------------------------------------*/
void declaraVar(const char *nome)
{
    if (dentroFuncao)
        insere(nome, CAT_VARL, tipoAtual, nlocais++);
    else
        insere(nome, CAT_VARG, tipoAtual, nglobais++);
}

/*---------------------------------------------------------
 | Funcoes: parametros, cabecalho, retorno e fim
 *--------------------------------------------------------*/
void addParam(const char *nome, int tipo)
{
    if (nptmp >= MAXPARAM)
        erro("numero excessivo de parametros");
    strncpy(ptNome[nptmp], nome, MAXNOME - 1);
    ptNome[nptmp][MAXNOME - 1] = 0;
    ptTipo[nptmp++] = tipo;
}

void inicioFuncao(const char *nome, int tipo)
{
    int i, idx, n = nptmp;
    idx = insere(nome, CAT_FUNC, tipo, 0); /* escopo global */
    tabela[idx].rotulo = novoRotulo();
    tabela[idx].nparam = n;
    for (i = 0; i < n; i++)
        tabela[idx].tparam[i] = ptTipo[i];
    if (!temFuncoes)
    {
        temFuncoes = 1;
        geraL("DSVS", 0); /* salta as funcoes ate o programa principal */
    }
    baseLocal = nsimb;
    dentroFuncao = 1;
    funcAtual = idx;
    nlocais = 0;
    /* parametros: 1o em -(N+2) ... ultimo em -3 */
    for (i = 0; i < n; i++)
        insere(ptNome[i], CAT_PARAM, ptTipo[i], -(n + 2) + i);
    nptmp = 0;
    geraRot(tabela[idx].rotulo, "ENSP");
}

void iniciaLocais(void)
{
    if (nlocais > 0)
        geraN("AMEM", nlocais);
}

void verificaRetorneDentroFuncao(void)
{
    if (!dentroFuncao)
        erro("comando 'retorne' so pode ser usado dentro de uma funcao");
}

void geraRetorne(int tipoExpr)
{
    int n = tabela[funcAtual].nparam;
    if (tipoExpr != tabela[funcAtual].tipo)
        erro("retorne com tipo %s incompativel com o tipo %s da funcao '%s'",
             nomeTipo(tipoExpr), nomeTipo(tabela[funcAtual].tipo),
             tabela[funcAtual].nome);
    geraN("ARZL", -(n + 3));
    if (nlocais > 0)
        geraN("DMEM", nlocais);
    geraN("RTSP", n);
}

void fimFuncao(void)
{
    nsimb = baseLocal; /* descarta parametros e locais */
    dentroFuncao = 0;
    funcAtual = -1;
    nlocais = 0;
}

/*---------------------------------------------------------
 | Uso de variaveis
 *--------------------------------------------------------*/
static int variavel(const char *nome)
{
    int i = buscaVar(nome);
    if (i < 0)
        erro("identificador '%s' nao declarado", nome);
    if (tabela[i].cat == CAT_FUNC)
        erro("funcao '%s' usada como variavel", nome);
    return i;
}

int carregaVar(const char *nome)
{
    int i = variavel(nome);
    geraN(tabela[i].cat == CAT_VARG ? "CRVG" : "CRVL", tabela[i].desloc);
    return tabela[i].tipo;
}

void armazenaVar(const char *nome, int tipoExpr)
{
    int i = variavel(nome);
    if (tabela[i].tipo != tipoExpr)
        erro("atribuicao incompativel: '%s' e %s mas a expressao e %s",
             nome, nomeTipo(tabela[i].tipo), nomeTipo(tipoExpr));
    geraN(tabela[i].cat == CAT_VARG ? "ARZG" : "ARZL", tabela[i].desloc);
}

void leiaVar(const char *nome)
{
    int i = variavel(nome);
    gera("LEIA");
    geraN(tabela[i].cat == CAT_VARG ? "ARZG" : "ARZL", tabela[i].desloc);
}

/*---------------------------------------------------------
 | Chamada de funcao: AMEM 1, argumentos, SVCP, DSVS
 *--------------------------------------------------------*/
void iniciaChamada(const char *nome)
{
    int i = buscaFuncao(nome);
    if (i < 0)
    {
        if (buscaVar(nome) >= 0)
            erro("'%s' e uma variavel e nao pode ser chamada como funcao", nome);
        erro("funcao '%s' nao declarada", nome);
    }
    if (topoCh >= MAXPILHA)
        erro("chamadas aninhadas demais");
    pilhaFunc[topoCh] = i;
    pilhaArg[topoCh++] = 0;
    geraN("AMEM", 1);
}

void argumento(int tipo)
{
    int f = pilhaFunc[topoCh - 1], n = pilhaArg[topoCh - 1];
    if (n >= tabela[f].nparam)
        erro("funcao '%s' recebe %d argumento(s), mas a chamada tem mais",
             tabela[f].nome, tabela[f].nparam);
    if (tipo != tabela[f].tparam[n])
        erro("argumento %d de '%s' deveria ser %s, mas e %s", n + 1,
             tabela[f].nome, nomeTipo(tabela[f].tparam[n]), nomeTipo(tipo));
    pilhaArg[topoCh - 1]++;
}

int fimChamada(void)
{
    int f, n;
    topoCh--;
    f = pilhaFunc[topoCh];
    n = pilhaArg[topoCh];
    if (n != tabela[f].nparam)
        erro("funcao '%s' recebe %d argumento(s), mas a chamada tem %d",
             tabela[f].nome, tabela[f].nparam, n);
    gera("SVCP");
    geraL("DSVS", tabela[f].rotulo);
    return tabela[f].tipo;
}

/*---------------------------------------------------------
 | Verificacao de tipos em operadores
 *--------------------------------------------------------*/
int aritmetica(int t1, int t2, const char *mne)
{
    if (t1 != TIPO_INT || t2 != TIPO_INT)
        erro("operador aritmetico exige operandos inteiros");
    gera(mne);
    return TIPO_INT;
}

int relacional(int t1, int t2, const char *mne, int soInteiros)
{
    if (t1 != t2 || (soInteiros && t1 != TIPO_INT))
        erro("operandos incompativeis em operador relacional");
    gera(mne);
    return TIPO_LOG;
}

int logica(int t1, int t2, const char *mne)
{
    if (t1 != TIPO_LOG || t2 != TIPO_LOG)
        erro("operador logico exige operandos logicos");
    gera(mne);
    return TIPO_LOG;
}

void exigeLogico(int t, const char *onde)
{
    if (t != TIPO_LOG)
        erro("a condicao de '%s' deve ser logica", onde);
}
