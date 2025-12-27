//
// Created by Gilles Sérasset on 09/10/2019.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tokens.h"
#include "lookahead_lexer.h"
#include "uthash.h"

#include "assignations.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


/*********** Managing Symbol Table with UTHash Hash table ***************/

struct Symbol {
    float value;
    char var[100];     /* we'll use this field as the key */
    UT_hash_handle hh; /* makes this structure hashable */
};

struct Symbol *symbols = NULL;

void set_value(char var[], float val) {
    struct Symbol* symbol;
    HASH_FIND_STR( symbols, var, symbol );
    if (symbol == NULL) {
        // the symbol does not exist yet
        symbol = calloc(1, sizeof(struct Symbol));
        strcpy(symbol->var, var);
        HASH_ADD_STR( symbols, var, symbol );
    }
    symbol->value = val;
}

float get_value(char var[]) {
    struct Symbol* symbol;
    HASH_FIND_STR( symbols, var, symbol );
    if (symbol == NULL) {
        return 0.;
    } else {
        return symbol->value;
    }
}

void print_symbols() {
    struct Symbol *s;

    for(s=symbols; s != NULL; s=s->hh.next) {
        // Affichage avec 6 décimales comme attendu par les tests
        fprintf(stdout, "%s = %.6f\n", s->var, s->value);
    }
}

/************** Grammaire *****************/

// Déclarations avancées des fonctions du parseur/évaluateur
static void parse_program();
static void parse_statement();
static float parse_assign();
static float parse_expr();
static float parse_term();
static float parse_power();
static float parse_unary();
static float parse_primary();

static void syntax_error() {
    // Affiche le message d'erreur requis sur stdout puis termine le programme
    fprintf(stdout, "!!! ERREUR !!!\n");
    exit(1);
}

static int token_is(int type) {
    Token *t = currentToken();
    return t != NULL && t->type == type;
}

static int lookup_is(int n, int type) {
    Token *t = lookup(n);
    return t != NULL && t->type == type;
}

// program := { statement ';' } EOF
// parse_program : boucle principale sur une séquence d'instructions terminées par ';'
// Tant qu'il reste des tokens (pas EOF), on parse une instruction puis on exige un point-virgule.
// Si le ';' manque, on déclenche une erreur syntaxique.
static void parse_program() {
    while (currentToken() != NULL) {
        parse_statement();
        if (!token_is(SEMICOLON)) {
            // Point-virgule manquant entre deux instructions
            syntax_error();
        }
        consume(SEMICOLON);
        // On continue jusqu'à la fin du flux (EOF)
    }
}

// statement := assign
// Une instruction est simplement une assignation (éventuellement chaînée) ou une expression.
static void parse_statement() {
    (void)parse_assign();
}

// assign := VAR '=' assign | expr
// Utilise un regard avant LL(2) pour distinguer une assignation d'une simple expression débutant par un identifiant
// Règle d'assignation chaînée à droite: on regarde deux tokens d'avance pour voir si le motif VAR ... '=' existe.
// Exemple: x = y = 3 ;
// On évalue d'abord la partie droite puis on affecte la valeur à chaque variable en remontant.
static float parse_assign() {
    if (token_is(VAR) && lookup_is(2, ASSIGN)) {
        // C'est une chaîne d'assignations : VAR '=' assign
        char *name = get_text(currentToken());
        consume(VAR);
        consume(ASSIGN);
        float val = parse_assign();
        set_value(name, val);
        free(name);
        return val;
    }
    // Sinon c'est une expression
    return parse_expr();
}

// expr := term { ('+' | '-') term }*
// Gestion du niveau d'opérateurs + et - (associativité gauche)
// On accumule successivement pour respecter l'ordre de gauche à droite.
static float parse_expr() {
    float acc = parse_term();
    while (token_is(PLUS) || token_is(MINUS)) {
        int op = currentToken()->type;
        consume(op);
        float rhs = parse_term();
        if (op == PLUS) acc = acc + rhs;
        else acc = acc - rhs;
    }
    return acc;
}

// term := power { ('*' | '/' | '%') power }*
// Niveau * / % (associativité gauche). Le modulo est calculé via fmodf.
static float parse_term() {
    float acc = parse_power();
    while (token_is(MULT) || token_is(DIV) || token_is(MODULO)) {
        int op = currentToken()->type;
        consume(op);
        float rhs = parse_power();
        if (op == MULT) acc = acc * rhs;
        else if (op == DIV) acc = acc / rhs;
        else /* MODULO */ acc = fmodf(acc, rhs);
    }
    return acc;
}

// power := unary [ '^' power ]   // right-associative
// Puissance '^' définie comme associative à droite (ex: a ^ b ^ c = a ^ (b ^ c)).
// On traite la récursivité à droite en appelant parse_power à nouveau après avoir consommé '^'.
static float parse_power() {
    float base = parse_unary();
    if (token_is(POWER)) {
        consume(POWER);
        float exp = parse_power();
        return powf(base, exp);
    }
    return base;
}

// unary := { ('+' | '-') } primary
// Gestion des opérateurs unaires répétés (+ + - - ...) en cumulant le signe.
// Chaque '-' inverse le signe courant. Les '+' n'ont pas d'effet.
static float parse_unary() {
    int sign = 1;
    while (token_is(PLUS) || token_is(MINUS)) {
        if (token_is(MINUS)) sign = -sign;
        consume(currentToken()->type);
    }
    float v = parse_primary();
    return sign * v;
}

// primary := IMMEDIATE | VAR | PI | '(' assign ')'  // allow nested assignment in parens
// Terminaux de base:
// - IMMEDIATE : nombre (entier ou flottant) déjà converti par le lexer.
// - VAR : variable -> on récupère sa valeur actuelle (0 si non définie auparavant).
// - PI : constante π.
// - '(' assign ')' : parenthèses pour regrouper, autorisant une assignation imbriquée.
// Toute autre situation -> erreur syntaxique.
static float parse_primary() {
    if (token_is(IMMEDIATE)) {
        float v = currentToken()->value;
        consume(IMMEDIATE);
        return v;
    } else if (token_is(VAR)) {
        char *name = get_text(currentToken());
        consume(VAR);
        float v = get_value(name);
        free(name);
        return v;
    } else if (token_is(PI)) {
        consume(PI);
        return (float)M_PI;
    } else if (token_is(OPAR)) {
        consume(OPAR);
        float v = parse_assign();
        if (!token_is(FPAR)) syntax_error();
        consume(FPAR);
        return v;
    }
    // Jeton inattendu dans un primaire
    syntax_error();
    return 0.0f; // Ne devrait jamais être atteint, satisfaisant simplement le compilateur
}

/*********** PROGRAMME PRINCIPAL ************/
int main(int argc, char *argv[]) {
    // fprintf(stderr, "Lexing from %s.\n", argv[1]);
    initLexer(argv[1]);
    // APPEL A LA SOURCE DE LA GRAMMAIRE
    parse_program();

    // ON VERIFIE QUE LA GRAMMAIRE A BIEN TERMINE SON TRAVAIL A LA FIN DU MOT A ANALYSER
    if (currentToken() != NULL) {
        fprintf(stderr, "Unexpected input after assignation.\n");
        fprintf(stdout, "!!! ERREUR !!!\n");
        return 1;
    }
    // ET ON AFFICHE LA TABLE DES SYMBOLES
    print_symbols();
    return 0;
}


