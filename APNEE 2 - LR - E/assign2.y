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

%type<fval> Expression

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

Expression: Expression PLUS Expression { $$ = $1 + $3; }
    | Expression MINUS Expression { $$ = $1 - $3; }
    | Expression MULT Expression { $$ = $1 * $3; }
    | Expression DIV Expression { $$ = $1 / $3; }
    | Expression MODULO Expression { $$ = fmodf($1, $3); }
    | Expression EXPON Expression { $$ = powf($1, $3); }
    | VAR ASSIGN Expression { float value = $3; set_value($1, value); free($1); $$ = value; }
    | MINUS Expression %prec UMINUS { $$ = -$2; }
    | PLUS Expression %prec UPLUS { $$ = $2; }
    | LB Expression RB { $$ = $2; }
    | FLOTTANT { $$ = $1; }
    | VAR { float value = get_value($1); free($1); $$ = value; }
    ;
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