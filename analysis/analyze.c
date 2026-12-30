#include "analysis/analyze.h"

#include "frontend/ast.h"
#include <stdlib.h>

typedef struct {
    Scope*  scope;      /* the top of the scope stack: the innermost scope right now */
    Symbol* symbols;    /* every Symbol made, linked through next, to free them at the end */
} Analysis;

static void analyze(Analysis* a, Node* node);
static void analyze_list(Analysis* a, LinkedList* list);
static void analyze_function(Analysis* a, Node* node);
static void analyze_declaration(Analysis* a, Node* node);
static void declare(Analysis* a, const CType* t, Node* declarator);

Symbol* analyze_program(Node* root) {
    Analysis a = { .scope = NULL, .symbols = NULL };

    a.scope = scope_push(a.scope);      /* the file scope */
    analyze(&a, root);
    a.scope = scope_pop(a.scope);

    return a.symbols;
}

void free_symbols(Symbol* symbols) {
    while (symbols) {
        Symbol* next = symbols->next;
        free(symbols);
        symbols = next;
    }
}

 static void analyze(Analysis* a, Node* node) {
      if (!node) return;

      switch (node->type) {
          case NODE_TRANSLATION_UNIT:
              analyze_list(a, AS(node, TranslationUnitNode, NODE_TRANSLATION_UNIT)->declarations);
              break;

          case NODE_FUNCTION_DEFINITION:
              analyze_function(a, node);
              break;

          case NODE_DECLARATION:
              analyze_declaration(a, node);
              break;

          case NODE_INITIALIZER_LIST:
              analyze_list(a, AS(node, InitializerListNode, NODE_INITIALIZER_LIST)->items);
              break;

          case NODE_COMPOUND_STATEMENT:
              a->scope = scope_push(a->scope);
              analyze_list(a, AS(node, CompoundStatementNode, NODE_COMPOUND_STATEMENT)->items);
              a->scope = scope_pop(a->scope);
              break;

          case NODE_RETURN_STATEMENT:
              analyze(a, AS(node, ReturnStatementNode, NODE_RETURN_STATEMENT)->value);
              break;

          case NODE_IF_STATEMENT: {
              IfStatementNode* s = AS(node, IfStatementNode, NODE_IF_STATEMENT);
              analyze(a, s->expression);
              analyze(a, s->statement);
              analyze(a, s->else_statement);
              break;
          }

          case NODE_WHILE_STATEMENT: {
              WhileStatementNode* s = AS(node, WhileStatementNode, NODE_WHILE_STATEMENT);
              analyze(a, s->expression);
              analyze(a, s->statement);
              break;
          }

          case NODE_FOR_STATEMENT: {
              ForStatementNode* s = AS(node, ForStatementNode, NODE_FOR_STATEMENT);
              analyze(a, s->expression_statement_1);
              analyze(a, s->expression_statement_2);
              analyze(a, s->expression);
              analyze(a, s->statement);
              break;
          }

          case NODE_IDENTIFIER: {
              IdentifierExpressionNode* ie = AS(node, IdentifierExpressionNode, NODE_IDENTIFIER);
              ie->sym = scope_lookup(a->scope, ie->name);
              if (!ie->sym) {
                  printf("Use of undeclared variable '%s'\n", ie->name);
                  exit(1);
              }
              break;
          }

          case NODE_INTEGER_CONSTANT:
              break;

          case NODE_UNARY_EXPRESSION:
              analyze(a, AS(node, UnaryExpressionNode, NODE_UNARY_EXPRESSION)->operand);
              break;

          case NODE_BINARY_EXPRESSION: {
              BinaryExpressionNode* e = AS(node, BinaryExpressionNode, NODE_BINARY_EXPRESSION);
              analyze(a, e->left);
              analyze(a, e->right);
              break;
          }

          case NODE_ASSIGNMENT_EXPRESSION: {
              AssignmentExpressionNode* e = AS(node, AssignmentExpressionNode, NODE_ASSIGNMENT_EXPRESSION);
              analyze(a, e->target);
              analyze(a, e->value);
              break;
          }

          case NODE_CALL_EXPRESSION: {
              CallExpressionNode* call = AS(node, CallExpressionNode, NODE_CALL_EXPRESSION);
              if (call->callee->type != NODE_IDENTIFIER)
                  analyze(a, call->callee);
              analyze_list(a, call->arguments);
              break;
          }

          default:
              fprintf(stderr, "Unexpected node in the analysis: %d\n", node->type);
              exit(EXIT_FAILURE);
      }
  }

static void analyze_list(Analysis* a, LinkedList* list) {
    list_for_each(item, list) {
        analyze(a, item);
    }
}

/* the parameters and the body share one scope: int f(int a) { int a; } is a redeclaration */
static void analyze_function(Analysis* a, Node* node) {
    FunctionDefinitionNode* fn    = AS(node, FunctionDefinitionNode, NODE_FUNCTION_DEFINITION);
    FunctionDeclaratorNode* fdecl = AS(fn->declarator, FunctionDeclaratorNode, NODE_FUNCTION_DECLARATOR);
    CompoundStatementNode*  body  = AS(fn->body, CompoundStatementNode, NODE_COMPOUND_STATEMENT);

    a->scope = scope_push(a->scope);

    list_for_each(item, fdecl->parameters) {
        ParameterDeclarationNode* param = AS(item, ParameterDeclarationNode, NODE_PARAMETER_DECLARATION);
        if (param->declarator)
            declare(a, ctype_from_specifiers(param->specifiers), param->declarator);
    }

    analyze_list(a, body->items);
    a->scope = scope_pop(a->scope);
}

static void analyze_declaration(Analysis* a, Node* node) {
    DeclarationNode* decl = AS(node, DeclarationNode, NODE_DECLARATION);
    const CType*     base = ctype_from_specifiers(decl->specifiers);

    list_for_each(item, decl->init_declarators) {
        InitDeclaratorNode* init = AS(item, InitDeclaratorNode, NODE_INIT_DECLARATOR);
        declare(a, base, init->declarator);
        analyze(a, init->initializer);
    }
}

/* int **p: base int, then one pointer_to for each '*' */
static void declare(Analysis* a, const CType* t, Node* declarator) {
    Node* d = declarator;
    while (d->type == NODE_POINTER_DECLARATOR) {
        t = pointer_to(t);
        d = AS(d, PointerDeclaratorNode, NODE_POINTER_DECLARATOR)->inner;
    }

    if (d->type == NODE_FUNCTION_DECLARATOR) return;

    IdentifierDeclaratorNode* id = AS(d, IdentifierDeclaratorNode, NODE_IDENTIFIER_DECLARATOR);

    if (t->kind == CT_VOID) {
        printf("Variable '%s' is declared void\n", id->name);
        exit(1);
    }

    Symbol* sym = calloc(1, sizeof(Symbol));
    if (!sym) {
        printf("Out of memory\n");
        exit(1);
    }
    sym->name  = id->name;
    sym->type  = t;
    sym->next  = a->symbols;
    a->symbols = sym;

    if (scope_add(a->scope, sym)) {
        printf("Redeclaration of '%s'\n", id->name);
        exit(1);
    }

    id->sym = sym;
}