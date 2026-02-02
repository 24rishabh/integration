#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* =====================================================
   SYMBOL TABLE (GLOBAL SCOPE)
   ===================================================== */

#define MAX_SYMBOLS 256

typedef struct {
    char name[64];
    int value;
} Symbol;

static Symbol symtab[MAX_SYMBOLS];
static int symcount = 0;

static int find_symbol(const char *name) {
    for (int i = 0; i < symcount; i++) {
        if (strcmp(symtab[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* ONLY used for `var x = ...` */
static void declare_symbol(const char *name, int value) {
    if (find_symbol(name) >= 0) {
        printf("Semantic error: variable '%s' redeclared\n", name);
        exit(1);
    }

    strcpy(symtab[symcount].name, name);
    symtab[symcount].value = value;
    symcount++;
}

/* ONLY used for assignment `x = ...` */
static void assign_symbol(const char *name, int value) {
    int idx = find_symbol(name);
    if (idx < 0) {
        printf("Semantic error: variable '%s' undeclared\n", name);
        exit(1);
    }
    symtab[idx].value = value;
}

/* used when reading variable values */
static int get_symbol(const char *name) {
    int idx = find_symbol(name);
    if (idx < 0) {
        printf("Semantic error: variable '%s' undeclared\n", name);
        exit(1);
    }
    return symtab[idx].value;
}

/* =====================================================
   AST NODE CREATION
   ===================================================== */

static ASTNode *new_node(ASTNodeType type) {
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        perror("malloc");
        exit(1);
    }
    memset(n, 0, sizeof(ASTNode));
    n->type = type;
    n->line = 0;  /* Will be set by parser */
    return n;
}

ASTNode *make_int_node(int value) {
    ASTNode *n = new_node(AST_INT);
    n->int_value = value;
    return n;
}

ASTNode *make_id_node(char *name) {
    ASTNode *n = new_node(AST_ID);
    n->id_name = strdup(name);
    return n;
}

ASTNode *make_binop_node(BinOpType op, ASTNode *l, ASTNode *r) {
    ASTNode *n = new_node(AST_BINOP);
    n->op = op;
    n->left = l;
    n->right = r;
    return n;
}

ASTNode *make_assign_node(ASTNode *id, ASTNode *expr) {
    ASTNode *n = new_node(AST_ASSIGN);
    n->left = id;
    n->right = expr;
    return n;
}

ASTNode *make_var_decl_node(char *name, ASTNode *init) {
    ASTNode *n = new_node(AST_VAR_DECL);
    n->id_name = strdup(name);
    n->left = init;
    return n;
}

ASTNode *make_stmt_list_node(ASTNode *stmt, ASTNode *next) {
    ASTNode *n = new_node(AST_STMT_LIST);
    n->left = stmt;
    n->right = next;
    return n;
}

ASTNode *make_block_node(ASTNode *stmts) {
    ASTNode *n = new_node(AST_BLOCK);
    n->left = stmts;
    return n;
}

ASTNode *make_if_node(ASTNode *cond, ASTNode *then_s, ASTNode *else_s) {
    ASTNode *n = new_node(AST_IF);
    n->left = cond;
    n->right = then_s;
    n->third = else_s;
    return n;
}

ASTNode *make_while_node(ASTNode *cond, ASTNode *body) {
    ASTNode *n = new_node(AST_WHILE);
    n->left = cond;
    n->right = body;
    return n;
}

/* =====================================================
   EXPRESSION EVALUATION
   ===================================================== */

int eval_expr(ASTNode *e) {
    switch (e->type) {

        case AST_INT:
            return e->int_value;

        case AST_ID:
            return get_symbol(e->id_name);

        case AST_BINOP: {
            int l = eval_expr(e->left);
            int r = eval_expr(e->right);

            switch (e->op) {
                case OP_ADD: return l + r;
                case OP_SUB: return l - r;
                case OP_MUL: return l * r;
                case OP_DIV:
                    if (r == 0) {
                        printf("Runtime error: division by zero\n");
                        exit(1);
                    }
                    return l / r;
                case OP_LT: return l < r;
                case OP_GT: return l > r;
                case OP_LE: return l <= r;
                case OP_GE: return l >= r;
                case OP_EQ: return l == r;
                case OP_NE: return l != r;
            }
        }

        default:
            printf("Internal error: invalid expression\n");
            exit(1);
    }
}

/* =====================================================
   STATEMENT EXECUTION (CRITICAL FIX HERE)
   ===================================================== */

void exec_stmt(ASTNode *s) {
    if (!s) return;

    switch (s->type) {

        case AST_STMT_LIST:
            exec_stmt(s->left);
            exec_stmt(s->right);
            break;

        case AST_VAR_DECL:
            declare_symbol(
                s->id_name,
                s->left ? eval_expr(s->left) : 0
            );
            break;

        case AST_ASSIGN:
            /* GUARANTEE: assignment cannot create variables */
            if (s->left->type != AST_ID) {
                printf("Semantic error: invalid assignment target\n");
                exit(1);
            }
            assign_symbol(s->left->id_name, eval_expr(s->right));
            break;

        case AST_BLOCK:
            exec_stmt(s->left);
            break;

        case AST_IF:
            if (eval_expr(s->left))
                exec_stmt(s->right);
            else if (s->third)
                exec_stmt(s->third);
            break;

        case AST_WHILE:
            while (eval_expr(s->left))
                exec_stmt(s->right);
            break;

        default:
            printf("Internal error: invalid statement\n");
            exit(1);
    }
}

/* =====================================================
   AST PRETTY PRINT
   ===================================================== */

static void ast_print_rec(ASTNode *n,
                          const char *prefix,
                          int is_last) {
    if (!n) return;

    printf("%s%s", prefix, is_last ? "└── " : "├── ");

    switch (n->type) {
        case AST_INT:
            printf("INT %d\n", n->int_value);
            return;

        case AST_ID:
            printf("ID %s\n", n->id_name);
            return;

        case AST_BINOP:
            printf("BINOP\n");
            break;

        case AST_ASSIGN:
            printf("ASSIGN\n");
            break;

        case AST_VAR_DECL:
            printf("VAR_DECL %s\n", n->id_name);
            break;

        case AST_STMT_LIST:
            printf("STMT_LIST\n");
            break;

        case AST_BLOCK:
            printf("BLOCK\n");
            break;

        case AST_IF:
            printf("IF\n");
            break;

        case AST_WHILE:
            printf("WHILE\n");
            break;
    }

    char next_prefix[256];
    snprintf(next_prefix, sizeof(next_prefix),
             "%s%s", prefix, is_last ? "    " : "│   ");

    if (n->type == AST_STMT_LIST) {
        ast_print_rec(n->left, next_prefix, n->right == NULL);
        if (n->right)
            ast_print_rec(n->right, next_prefix, 1);
        return;
    }

    if (n->left)
        ast_print_rec(n->left, next_prefix, n->right == NULL);

    if (n->right)
        ast_print_rec(n->right, next_prefix, 1);
}

void print_ast(ASTNode *root, int unused) {
    (void)unused;
    ast_print_rec(root, "", 1);
}

void dump_symbol_table(void) {
    printf("\n========== SYMBOL TABLE ==========\n");
    for (int i = 0; i < symcount; i++) {
        printf("%s = %d\n", symtab[i].name, symtab[i].value);
    }
}