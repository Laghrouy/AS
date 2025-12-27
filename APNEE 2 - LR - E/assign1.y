%{
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "table_symboles.h"
int yyparse();
int yylex();
int yyerror(char *s);
%}

%union {
  float fval;
  char *sval;
}

%token<fval> FLOTTANT
%token<sval> VAR
%token PLUS MINUS MULT DIV EXPON SEMICOLON LB RB MODULO ASSIGN INTERO COLON

%type<fval> Expression Assignation ExprAdd ExprMul ExprPow ExprUnaire Primaire

%left INTERO COLON
%right ASSIGN
%left PLUS MINUS
%left MULT DIV MODULO
%right EXPON
%right UPLUS UMINUS

%%

Source: ListeInstrOpt { print_symbols(); }
    ;

ListeInstrOpt: ListeInstr
        | /* empty */
        ;

ListeInstr: ListeInstr Instr
        | Instr
        ;

Instr: Expression SEMICOLON
    ;

Expression: Assignation { $$ = $1; }
    ;

Assignation: VAR ASSIGN Assignation { float value = $3; set_value($1, value); free($1); $$ = value; }
       | ExprAdd { $$ = $1; }
       ;

ExprAdd: ExprAdd PLUS ExprMul { $$ = $1 + $3; }
    | ExprAdd MINUS ExprMul { $$ = $1 - $3; }
    | ExprMul { $$ = $1; }
    ;

ExprMul: ExprMul MULT ExprPow { $$ = $1 * $3; }
    | ExprMul DIV ExprPow { $$ = $1 / $3; }
    | ExprMul MODULO ExprPow { $$ = fmodf($1, $3); }
    | ExprPow { $$ = $1; }
    ;

ExprPow: ExprPow EXPON ExprUnaire { $$ = powf($1, $3); }
    | ExprUnaire { $$ = $1; }
    ;

ExprUnaire: MINUS ExprUnaire %prec UMINUS { $$ = -$2; }
      | PLUS ExprUnaire %prec UPLUS { $$ = $2; }
      | Primaire { $$ = $1; }
      ;

Primaire: LB Expression RB { $$ = $2; }
    | FLOTTANT { $$ = $1; }
    | VAR { float value = get_value($1); free($1); $$ = value; }
    ;

%%


int yyerror(char *s) {
    fprintf(stderr, "Erreur: %s\n", s);
    fprintf(stdout, "!!! ERREUR !!!\n");
    return 0;
}

int main(void) {
    yyparse();
    return 0;
}