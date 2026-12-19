//
// Created by Dimitar Anastassov on 28.09.26.
//

#include "frontend/ast.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/errno.h>

/* name -> symbol (helpers for debugging clearance) */

// list with reference name -> symbol (made for debug clearance)
static const char* const OP_NAMES[] = {
    [OP_ADD] = "+",   [OP_SUB] = "-",   [OP_MUL] = "*",
    [OP_DIV] = "/",   [OP_MOD] = "%",
    [OP_SHL] = "<<",  [OP_SHR] = ">>",
    [OP_LT]  = "<",   [OP_GT]  = ">",   [OP_LE] = "<=",  [OP_GE] = ">=",
    [OP_EQ]  = "==",  [OP_NE]  = "!=",
    [OP_BAND] = "&",  [OP_BXOR] = "^",  [OP_BOR] = "|",
    [OP_LAND] = "&&", [OP_LOR]  = "||",
    [OP_ASSIGN] = "=",       [OP_MUL_ASSIGN] = "*=",  [OP_DIV_ASSIGN] = "/=",
    [OP_MOD_ASSIGN] = "%=",  [OP_ADD_ASSIGN] = "+=",  [OP_SUB_ASSIGN] = "-=",
    [OP_SHL_ASSIGN] = "<<=", [OP_SHR_ASSIGN] = ">>=", [OP_AND_ASSIGN] = "&=",
    [OP_XOR_ASSIGN] = "^=",  [OP_OR_ASSIGN]  = "|=",
    [OP_COMMA] = ",",
    [OP_NEG] = "-x",  [OP_POS] = "+x",  [OP_BNOT] = "~",  [OP_LNOT] = "!",
    [OP_ADDR] = "&x", [OP_DEREF] = "*x",
    [OP_PRE_INC] = "++x",  [OP_PRE_DEC] = "--x",
    [OP_POST_INC] = "x++", [OP_POST_DEC] = "x--",
    [OP_SIZEOF] = "sizeof",
};

const char* op_name(Op op) {
    return OP_NAMES[op];
}

static void* new_node(NodeType type, size_t size) {
    Node* n = calloc(1, size);
    if (!n) {
        printf("Allocation failed! Calloc row %d. File %s", __LINE__, __FILE__);
        exit(1);
    }
    n->type = type;

    return n;
}

/* declarations */

Node* new_translation_unit(struct LinkedList* declarations) {
    TranslationUnitNode* n = new_node(NODE_TRANSLATION_UNIT, sizeof *n);
    n->declarations = declarations;

    return &n->base;
}

Node* new_function_definition(struct LinkedList* specifiers, Node* declarator, Node* body) {
    FunctionDefinitionNode* n = new_node(NODE_FUNCTION_DEFINITION, sizeof *n);
    n->specifiers = specifiers;
    n->declarator = declarator;
    n->body = body;

    return &n->base;
}

Node* new_declaration(struct LinkedList* specifiers, struct LinkedList* init_declarators) {
    DeclarationNode* n = new_node(NODE_DECLARATION, sizeof *n);
    n->specifiers = specifiers;
    n->init_declarators = init_declarators;

    return &n->base;
}

Node* new_init_declarator(Node* declarator, Node* initializer) {
    InitDeclaratorNode* n = new_node(NODE_INIT_DECLARATOR, sizeof *n);
    n->declarator = declarator;
    n->initializer = initializer;

    return &n->base;
}

Node* new_initializer_list(struct LinkedList* items) {
    InitializerListNode* n = new_node(NODE_INITIALIZER_LIST, sizeof *n);
    n->items = items;

    return &n->base;
}

Node* new_parameter_declaration(struct LinkedList* specifiers, Node* declarator) {
    ParameterDeclarationNode* n = new_node(NODE_PARAMETER_DECLARATION, sizeof *n);
    n->specifiers = specifiers;
    n->declarator = declarator;

    return &n->base;
}

/* specifiers */

Node* new_type_specifier(TypeKeyword keyword) {
    TypeSpecifierNode* n = new_node(NODE_TYPE_SPECIFIER, sizeof *n);
    n->keyword = keyword;

    return &n->base;
}

/* declarators */

Node* new_identifier_declarator(char* name) {
    IdentifierDeclaratorNode* n = new_node(NODE_IDENTIFIER_DECLARATOR, sizeof *n);
    n->name = name;

    return &n->base;
}

Node* new_function_declarator(Node* inner, struct LinkedList* parameters) {
    FunctionDeclaratorNode* n = new_node(NODE_FUNCTION_DECLARATOR, sizeof *n);
    n->inner = inner;
    n->parameters = parameters;

    return &n->base;
}

Node* new_pointer_declarator(int depth, Node* inner) {
    PointerDeclaratorNode* n = new_node(NODE_POINTER_DECLARATOR, sizeof *n);
    n->depth = depth;
    n->inner = inner;

    return &n->base;
}

/* statements */

Node* new_compound_statement(struct LinkedList* items) {
    CompoundStatementNode* n = new_node(NODE_COMPOUND_STATEMENT, sizeof *n);
    n->items = items;

    return &n->base;
}

Node* new_return_statement(Node* value) {
    ReturnStatementNode* n = new_node(NODE_RETURN_STATEMENT, sizeof *n);
    n->value = value;

    return &n->base;
}

Node* new_if_statement(Node* expression, Node* statement, Node* else_statement) {
    IfStatementNode* n = new_node(NODE_IF_STATEMENT, sizeof *n);
    n->expression     = expression;
    n->statement      = statement;
    n->else_statement = else_statement;

    return &n->base;
}

Node* new_while_statement(Node* expression, Node* statement) {
    WhileStatementNode* n = new_node(NODE_WHILE_STATEMENT, sizeof *n);
    n->expression = expression;
    n->statement  = statement;

    return &n->base;
}

/* expressions */

Node* new_identifier_expression(char* name) {
    IdentifierExpressionNode* n = new_node(NODE_IDENTIFIER, sizeof *n);
    n->name = name;

    return &n->base;
}

Node* new_integer_constant(long value) {
    IntegerConstantNode* n = new_node(NODE_INTEGER_CONSTANT, sizeof *n);
    n->value = value;

    return &n->base;
}

Node* new_unary_expression(Op op, Node* operand) {
    UnaryExpressionNode* n = new_node(NODE_UNARY_EXPRESSION, sizeof *n);
    n->op = op;
    n->operand = operand;

    return &n->base;
}

Node* new_binary_expression(Op op, Node* left, Node* right) {
    BinaryExpressionNode* n = new_node(NODE_BINARY_EXPRESSION, sizeof *n);
    n->op = op;
    n->left = left;
    n->right = right;

    return &n->base;
}

Node* new_assignment_expression(Op op, Node* target, Node* value) {
    AssignmentExpressionNode* n = new_node(NODE_ASSIGNMENT_EXPRESSION, sizeof *n);
    n->op = op;
    n->target = target;
    n->value = value;

    return &n->base;
}

Node* new_for_statement(Node* expression_statement_1, Node* expression_statement_2, Node* expression, Node* statement) {
    ForStatementNode* n = new_node(NODE_FOR_STATEMENT, sizeof *n);
    n->expression_statement_1 = expression_statement_1;
    n->expression_statement_2 = expression_statement_2;
    n->expression = expression;
    n->statement = statement;

    return &n->base;
}

Node* new_call_expression(Node* callee, struct LinkedList* arguments) {
    CallExpressionNode* n = new_node(NODE_CALL_EXPRESSION, sizeof *n);
    n->callee = callee;
    n->arguments = arguments;

    return &n->base;
}


/* Function for cleaning memory: frees one node and everything below it, never the nodes after it (next) */

void free_tree(Node* node) {
    if (!node) return;

    switch (node->type) {
        case NODE_TRANSLATION_UNIT:
            list_free(container_of(node, TranslationUnitNode, base)->declarations);
            break;
        case NODE_FUNCTION_DEFINITION: {
            FunctionDefinitionNode* n = container_of(node, FunctionDefinitionNode, base);
            list_free(n->specifiers);
            free_tree(n->declarator);
            free_tree(n->body);
            break;
        }
        case NODE_DECLARATION: {
            DeclarationNode* n = container_of(node, DeclarationNode, base);
            list_free(n->specifiers);
            list_free(n->init_declarators);
            break;
        }
        case NODE_INIT_DECLARATOR: {
            InitDeclaratorNode* n = container_of(node, InitDeclaratorNode, base);
            free_tree(n->declarator);
            free_tree(n->initializer);
            break;
        }
        case NODE_INITIALIZER_LIST:
            list_free(container_of(node, InitializerListNode, base)->items);
            break;
        case NODE_PARAMETER_DECLARATION: {
            ParameterDeclarationNode* n = container_of(node, ParameterDeclarationNode, base);
            list_free(n->specifiers);
            free_tree(n->declarator);
            break;
        }
        case NODE_TYPE_SPECIFIER:
            break;
        case NODE_IDENTIFIER_DECLARATOR:
            free(container_of(node, IdentifierDeclaratorNode, base)->name);
            break;
        case NODE_FUNCTION_DECLARATOR: {
            FunctionDeclaratorNode* n = container_of(node, FunctionDeclaratorNode, base);
            free_tree(n->inner);
            list_free(n->parameters);
            break;
        }
        case NODE_COMPOUND_STATEMENT:
            list_free(container_of(node, CompoundStatementNode, base)->items);
            break;
        case NODE_RETURN_STATEMENT:
            free_tree(container_of(node, ReturnStatementNode, base)->value);
            break;
        case NODE_IDENTIFIER:
            free(container_of(node, IdentifierExpressionNode, base)->name);
            break;
        case NODE_INTEGER_CONSTANT:
            break;
        case NODE_UNARY_EXPRESSION:
            free_tree(container_of(node, UnaryExpressionNode, base)->operand);
            break;
        case NODE_BINARY_EXPRESSION: {
            BinaryExpressionNode* n = container_of(node, BinaryExpressionNode, base);
            free_tree(n->left);
            free_tree(n->right);
            break;
        }
        case NODE_ASSIGNMENT_EXPRESSION: {
            AssignmentExpressionNode* n = container_of(node, AssignmentExpressionNode, base);
            free_tree(n->target);
            free_tree(n->value);
            break;
        }

        case NODE_IF_STATEMENT: {
            IfStatementNode* n = container_of(node, IfStatementNode, base);
            free_tree(n->expression);
            free_tree(n->statement);
            free_tree(n->else_statement);
            break;
        }

        case NODE_WHILE_STATEMENT: {
            WhileStatementNode* n = container_of(node, WhileStatementNode, base);
            free_tree(n->expression);
            free_tree(n->statement);
            break;
        }

        case NODE_FOR_STATEMENT: {
            ForStatementNode* n = container_of(node, ForStatementNode, base);
            free_tree(n->expression_statement_1);
            free_tree(n->expression_statement_2);
            free_tree(n->expression);
            free_tree(n->statement);
            break;
        }

        case NODE_CALL_EXPRESSION: {
            CallExpressionNode* n = container_of(node, CallExpressionNode, base);
            free_tree(n->callee);
            list_free(n->arguments);
            break;
        }

        case NODE_POINTER_DECLARATOR:
            free_tree(container_of(node, PointerDeclaratorNode, base)->inner);
            break;

    }

    free(node);
}

/* Functions for debug clearance for printing */

// list with reference keyword -> name (made for debug clearance)
static const char* const TYPE_KEYWORD_NAMES[] = {
    [TK_VOID] = "void", [TK_INT] = "int",
};

// one child of a node: a single node, or a list of them, with the field name it sits in
typedef struct {
    const char*              label;
    const Node*              node;
    const struct LinkedList* list;
} Child;

static void print_rec(const Node* node, const char* label, const char* prefix, int last, FILE* out);

static void print_list(const char* label, const struct LinkedList* list, const char* prefix, int last, FILE* out) {
    fprintf(out, "%s%s%s\n", prefix, last ? "└── " : "├── ", label);

    char child[256];
    snprintf(child, sizeof child, "%s%s", prefix, last ? "    " : "│   ");
    list_for_each(item, list) print_rec(item, NULL, child, item->next == NULL, out);
}

// prints the children that are there: NULL fields and empty lists are skipped
static void print_children(const Child* children, int count, const char* prefix, FILE* out) {
    int shown[4];
    int total = 0;
    for (int i = 0; i < count; i++)
        if (children[i].node || (children[i].list && children[i].list->head)) shown[total++] = i;

    for (int k = 0; k < total; k++) {
        const Child* c = &children[shown[k]];
        if (c->node) print_rec(c->node, c->label, prefix, k == total - 1, out);
        else         print_list(c->label, c->list, prefix, k == total - 1, out);
    }
}

static void print_rec(const Node* node, const char* label, const char* prefix, int last, FILE* out) {
    fprintf(out, "%s%s", prefix, last ? "└── " : "├── ");
    if (label) fprintf(out, "%s: ", label);

    Child children[4];
    int count = 0;

    switch (node->type) {
        case NODE_TRANSLATION_UNIT: {
            const TranslationUnitNode* n = container_of(node, TranslationUnitNode, base);
            fprintf(out, "TranslationUnit\n");
            children[count++] = (Child){ "declarations", NULL, n->declarations };
            break;
        }
        case NODE_FUNCTION_DEFINITION: {
            const FunctionDefinitionNode* n = container_of(node, FunctionDefinitionNode, base);
            fprintf(out, "FunctionDefinition\n");
            children[count++] = (Child){ "specifiers", NULL, n->specifiers };
            children[count++] = (Child){ "declarator", n->declarator, NULL };
            children[count++] = (Child){ "body", n->body, NULL };
            break;
        }
        case NODE_DECLARATION: {
            const DeclarationNode* n = container_of(node, DeclarationNode, base);
            fprintf(out, "Declaration\n");
            children[count++] = (Child){ "specifiers", NULL, n->specifiers };
            children[count++] = (Child){ "init_declarators", NULL, n->init_declarators };
            break;
        }
        case NODE_INIT_DECLARATOR: {
            const InitDeclaratorNode* n = container_of(node, InitDeclaratorNode, base);
            fprintf(out, "InitDeclarator\n");
            children[count++] = (Child){ "declarator", n->declarator, NULL };
            children[count++] = (Child){ "initializer", n->initializer, NULL };
            break;
        }
        case NODE_INITIALIZER_LIST: {
            const InitializerListNode* n = container_of(node, InitializerListNode, base);
            fprintf(out, "InitializerList\n");
            children[count++] = (Child){ "items", NULL, n->items };
            break;
        }
        case NODE_PARAMETER_DECLARATION: {
            const ParameterDeclarationNode* n = container_of(node, ParameterDeclarationNode, base);
            fprintf(out, "ParameterDeclaration\n");
            children[count++] = (Child){ "specifiers", NULL, n->specifiers };
            children[count++] = (Child){ "declarator", n->declarator, NULL };
            break;
        }
        case NODE_TYPE_SPECIFIER:
            fprintf(out, "TypeSpecifier %s\n", TYPE_KEYWORD_NAMES[container_of(node, TypeSpecifierNode, base)->keyword]);
            break;
        case NODE_IDENTIFIER_DECLARATOR:
            fprintf(out, "IdentifierDeclarator %s\n", container_of(node, IdentifierDeclaratorNode, base)->name);
            break;
        case NODE_FUNCTION_DECLARATOR: {
            const FunctionDeclaratorNode* n = container_of(node, FunctionDeclaratorNode, base);
            fprintf(out, "FunctionDeclarator\n");
            children[count++] = (Child){ "inner", n->inner, NULL };
            children[count++] = (Child){ "parameters", NULL, n->parameters };
            break;
        }
        case NODE_COMPOUND_STATEMENT: {
            const CompoundStatementNode* n = container_of(node, CompoundStatementNode, base);
            fprintf(out, "CompoundStatement\n");
            children[count++] = (Child){ "items", NULL, n->items };
            break;
        }
        case NODE_RETURN_STATEMENT: {
            const ReturnStatementNode* n = container_of(node, ReturnStatementNode, base);
            fprintf(out, "ReturnStatement\n");
            children[count++] = (Child){ "value", n->value, NULL };
            break;
        }
        case NODE_IDENTIFIER:
            fprintf(out, "IdentifierExpression %s\n", container_of(node, IdentifierExpressionNode, base)->name);
            break;
        case NODE_INTEGER_CONSTANT:
            fprintf(out, "IntegerConstant %ld\n", container_of(node, IntegerConstantNode, base)->value);
            break;
        case NODE_UNARY_EXPRESSION: {
            const UnaryExpressionNode* n = container_of(node, UnaryExpressionNode, base);
            fprintf(out, "UnaryExpression %s\n", op_name(n->op));
            children[count++] = (Child){ "operand", n->operand, NULL };
            break;
        }
        case NODE_BINARY_EXPRESSION: {
            const BinaryExpressionNode* n = container_of(node, BinaryExpressionNode, base);
            fprintf(out, "BinaryExpression %s\n", op_name(n->op));
            children[count++] = (Child){ "left", n->left, NULL };
            children[count++] = (Child){ "right", n->right, NULL };
            break;
        }
        case NODE_ASSIGNMENT_EXPRESSION: {
            const AssignmentExpressionNode* n = container_of(node, AssignmentExpressionNode, base);
            fprintf(out, "AssignmentExpression %s\n", op_name(n->op));
            children[count++] = (Child){ "target", n->target, NULL };
            children[count++] = (Child){ "value", n->value, NULL };
            break;
        }

        case NODE_IF_STATEMENT: {
            const IfStatementNode* n = container_of(node, IfStatementNode, base);
            fprintf(out, "IfStatement\n");
            children[count++] = (Child){ "expression",     n->expression,NULL };
            children[count++] = (Child){ "statement",      n->statement,NULL };
            children[count++] = (Child){ "else_statement", n->else_statement,NULL };
            break;
        }

        case NODE_WHILE_STATEMENT: {
            const WhileStatementNode* n = container_of(node, WhileStatementNode, base);
            fprintf(out, "WhileStatement\n");
            children[count++] = (Child){ "expression", n->expression, NULL };
            children[count++] = (Child){ "statement",  n->statement,  NULL };
            break;
        }

        case NODE_FOR_STATEMENT: {
            const ForStatementNode* n = container_of(node, ForStatementNode, base);
            fprintf(out, "ForStatement\n");
            children[count++] = (Child){ "expression_statement_1", n->expression_statement_1, NULL };
            children[count++] = (Child){ "expression_statement_2", n->expression_statement_2, NULL };
            children[count++] = (Child){ "expression",             n->expression,             NULL };
            children[count++] = (Child){ "statement",              n->statement,              NULL };
            break;
        }

        case NODE_CALL_EXPRESSION: {
            const CallExpressionNode* n = container_of(node, CallExpressionNode, base);
            fprintf(out, "CallExpression\n");
            children[count++] = (Child){ "callee",    n->callee, NULL };
            children[count++] = (Child){ "arguments", NULL,      n->arguments };
            break;
        }

        case NODE_POINTER_DECLARATOR: {
            const PointerDeclaratorNode* n = container_of(node, PointerDeclaratorNode, base);
            fprintf(out, "PointerDeclarator depth %d\n", n->depth);
            children[count++] = (Child){ "inner", n->inner, NULL };
            break;
        }

    }

    char child[256];
    snprintf(child, sizeof child, "%s%s", prefix, last ? "    " : "│   ");
    print_children(children, count, child, out);
}

void print_tree(const Node* node, FILE* out) {
    if (!node) {
        fprintf(out, "  (empty)\n");
        return;
    }
    print_rec(node, NULL, "  ", 1, out);
}