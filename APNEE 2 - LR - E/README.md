# Instructions

Pour pouvoir compiler le projet sur votre ordinateur, il vous faut installer les librairies flex et bison.

- Sur linux (ubuntu) cela se fait par la commande :
  
  sudo apt-get install flex bison
  
  (ou équivalent sur d'autres distributions)

- Sur mac, ces librairies sont installées en standard. Si ce n'est pas le cas pour vous, cela peut s'installer via homebrew (cf https://brew.sh/index_fr)

  brew install flex bison

- sur windows, je ne sais pas, à vous de chercher.

# Compte rendu

Je vous demande de rédiger votre compte rendu dans ce fichier que vous rendrez avec vos programmes sur caseine. Je vous suggère les éléments suivants:

## Grammaires utilisée pour les différentes étapes

### assign1 (grammaire non ambiguë)

```
Source            -> ListeInstrOpt
ListeInstrOpt     -> ListeInstr | ε
ListeInstr        -> ListeInstr Instr | Instr
Instr             -> Expression SEMICOLON
Expression        -> Assignation
Assignation       -> VAR ASSIGN Assignation | ExprAdd
ExprAdd           -> ExprAdd PLUS ExprMul | ExprAdd MINUS ExprMul | ExprMul
ExprMul           -> ExprMul MULT ExprPow | ExprMul DIV ExprPow | ExprMul MODULO ExprPow | ExprPow
ExprPow           -> ExprPow EXPON ExprUnaire | ExprUnaire
ExprUnaire        -> MINUS ExprUnaire | PLUS ExprUnaire | Primaire
Primaire          -> LB Expression RB | FLOTTANT | VAR
```

La structure est factorisée par niveaux de priorité pour garantir l'absence de conflits et respecter les associativités usuelles (affectation à droite, puissance à droite, +/− à gauche, etc.). Les actions associées évaluent les expressions en flottant et mettent à jour la table des symboles.

### assign2 (grammaire ambiguë + résolution par priorités)

```
Source            -> ListeInstrOpt
ListeInstrOpt     -> ListeInstr | ε
ListeInstr        -> ListeInstr Instr | Instr
Instr             -> Expression SEMICOLON
Expression        -> Expression PLUS Expression
                  | Expression MINUS Expression
                  | Expression MULT Expression
                  | Expression DIV Expression
                  | Expression MODULO Expression
                  | Expression EXPON Expression
                  | VAR ASSIGN Expression
                  | MINUS Expression
                  | PLUS Expression
                  | LB Expression RB
                  | FLOTTANT
                  | VAR
```

Cette grammaire volontairement ambiguë s'appuie sur les directives `%left/%right` de Bison pour résoudre les conflits selon les priorités imposées.

## Difficultés rencontrées

- Gérer les assignations chaînées tout en conservant les bonnes priorités a nécessité de séparer clairement les niveaux (AssignExpr/AddExpr/etc.) et de nettoyer les conflits `%right ASSIGN`.
- Les opérateurs unaires (+/−) combinés aux puissances demandaient un `%prec` dédié pour éviter des interprétations erronées (par exemple `-3^2`).
- La version ambiguë (assign2) oblige à bien déclarer les priorités dans l'ordre attendu par Bison, faute de quoi l'automate LR est inutilisable.

## Remarques éventuelles

- Le projet compile via `make` et les exécutables `assign1`/`assign2` lisent depuis `stdin`, ce qui permet de tester rapidement avec `./assign1 < test.txt`.
- Les tableaux de symboles sont imprimés sur `stdout` uniquement quand l'analyse aboutit ; en cas d'erreur, l'outil renvoie `!!! ERREUR !!!` comme demandé.
