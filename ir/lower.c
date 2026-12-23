#include "ir.h"
#include "lower.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* declarations (lower_program, the translation unit, is in lower.h) */
static void    lower_global(LoweringContext* ctx, const Node* node);
static void    lower_function(LoweringContext* ctx, const Node* node);
static void    lower_parameters(LoweringContext* ctx, const FunctionDeclaratorNode* fdecl);
static void    lower_global_declaration(LoweringContext* ctx, const Node* node);
static void    lower_declaration(LoweringContext* ctx, const Node* node);
static Operand lower_initializer(LoweringContext* ctx, const Node* node);

/* statements */
static void    lower_statement(LoweringContext* ctx, const Node* node);
static void    lower_compound(LoweringContext* ctx, const Node* node);
static void    lower_return(LoweringContext* ctx, const Node* node);
static void    lower_if(LoweringContext* ctx, const Node* node);
static void    lower_cond(LoweringContext* ctx, const Node* e, IrBlock* t, IrBlock* f);
static void    lower_while(LoweringContext* ctx, const Node* node);
static void    lower_for(LoweringContext* ctx, const Node* node);

/* expressions */
static Operand lower_expr(LoweringContext* ctx, const Node* node);
static Operand lower_var(LoweringContext* ctx, const Node* node);
static Operand lower_lvalue(LoweringContext* ctx, const Node* node);
static Operand lower_num(LoweringContext* ctx, const Node* node);
static Operand lower_unary(LoweringContext* ctx, const Node* node);
static Operand lower_binop(LoweringContext* ctx, const Node* node);
static Operand lower_logical(LoweringContext* ctx, const Node* node);
static Operand lower_assign(LoweringContext* ctx, const Node* node);
static Operand lower_call(LoweringContext* ctx, const Node* node);

/* helpers */
static IrType  lower_type(CTypeKind t);
static const CType* ctype_from_specifiers(const LinkedList* specifiers);
static IrType  type_from_specifiers(const LinkedList* specifiers);
static int     has_parameters(const FunctionDeclaratorNode* fdecl);
static IrOp    lower_operator(Op op);
static Op      compound_to_binary(Op op);
static IrBlock* new_block(IrFunc* f, const char* prefix, int n);
static IrFunc* func_lookup(const LoweringContext* ctx, const char* name);

/* symbol table (locals of the current function) */
static Symbol* symbol_lookup(const LoweringContext* ctx, const char* name);
static void    symbol_add(LoweringContext* ctx, const char* name, Operand addr, const CType* type);
static void    symbols_free(LoweringContext* ctx);

/* C types */
static const CType* pointer_to(LoweringContext* ctx, const CType* base);
static void         types_free(LoweringContext* ctx);

/* The C types the keywords name. They point to nothing, so they never differ:
 * one of each is enough, and every int variable shares ty_int.
 * Which one a variable gets is read from its keyword (ctype_from_specifiers). */
static const CType ty_void = { .kind = CT_VOID, .base = NULL };
static const CType ty_int  = { .kind = CT_INT,  .base = NULL };

/* declarations implementation */

IrProgram* lower_program(const Node* root) {
    const TranslationUnitNode* unit = AS(root, TranslationUnitNode, NODE_TRANSLATION_UNIT);

    LoweringContext ctx = {
        .program = ir_program_new(),
        .current_func = NULL,
        .current_block = NULL,
        .locals = NULL,
        .types = NULL
    };

    list_for_each(declaration, unit->declarations) {
        lower_global(&ctx, declaration);
    }

    types_free(&ctx);

    return ctx.program;
}

static void lower_global(LoweringContext* ctx, const Node* node ) {
    if (!node) return;

    switch (node->type) {
        case NODE_FUNCTION_DEFINITION:
            lower_function(ctx, node);
            break;

        case NODE_DECLARATION:
            lower_global_declaration(ctx, node);
            break;

        default:
            fprintf(stderr,
                    "Unsupported global node type: %d\n",
                    node->type);
            exit(EXIT_FAILURE);
    }
}

static void lower_function(LoweringContext* ctx, const Node* node) {
    const FunctionDefinitionNode* unit = AS(node, FunctionDefinitionNode, NODE_FUNCTION_DEFINITION);

    IrType ret_type = type_from_specifiers(unit->specifiers);

    const FunctionDeclaratorNode*   fdecl = AS(unit->declarator, FunctionDeclaratorNode, NODE_FUNCTION_DECLARATOR);
    const IdentifierDeclaratorNode* id    = AS(fdecl->inner, IdentifierDeclaratorNode, NODE_IDENTIFIER_DECLARATOR);

    ctx->current_func = ir_func_new(
        ctx->program,
        id->name,
        ret_type
    );

    ctx->current_block = ir_block_new(
        ctx->current_func,
        "entry"
    );

    if (has_parameters(fdecl)) {
        lower_parameters(ctx, fdecl);
    }

    lower_compound(ctx, unit->body);

    if (!ir_block_terminated(ctx->current_block)) {
        ir_ret(ctx->current_block,
               ret_type == IR_VOID ? ir_none() : ir_imm(0));
    }

    symbols_free(ctx);
}

/* int f(int a, int b)  ->  define i32 @f(i32 %v0, i32 %v1)
 *                          %v2 = alloca i32           a's slot
 *                          store i32 %v0, ptr %v2
 *                          %v3 = alloca i32           b's slot
 *                          store i32 %v1, ptr %v3
 * Like clang -O0: each parameter gets a slot and is copied into it, so the body
 * reads and changes a and b exactly like local variables.
 * Two passes, because ir_param needs every %vI before the first alloca. */
static void lower_parameters(LoweringContext* ctx, const FunctionDeclaratorNode* fdecl) {
    IrFunc*  f = ctx->current_func;
    IrBlock* b = ctx->current_block;

    list_for_each(item, fdecl->parameters) {
        const ParameterDeclarationNode* param = AS(item, ParameterDeclarationNode, NODE_PARAMETER_DECLARATION);

        if (!param->declarator) {
            printf("Parameter %d of '%s' needs a name\n", f->nparams + 1, f->name);
            exit(1);
        }

        const IdentifierDeclaratorNode* id = AS(param->declarator, IdentifierDeclaratorNode, NODE_IDENTIFIER_DECLARATOR);

        // for now only int
        IrType type = type_from_specifiers(param->specifiers);
        if (type != IR_I32) {
            printf("Parameter '%s' of '%s' must be an int\n", id->name, f->name);
            exit(1);
        }

        ir_param(f, type, id->name);
    }

    /* The same list again, in the same order: item i is parameter i.
     * f->params[i] has its name and IR type (i32); its C type is only in the AST. */
    int i = 0;

    list_for_each(item, fdecl->parameters) {
        const ParameterDeclarationNode* decl  = AS(item, ParameterDeclarationNode, NODE_PARAMETER_DECLARATION);
        const IrParams*                 param = &f->params[i];

        if (symbol_lookup(ctx, param->name)) {
            printf("Redeclaration of '%s'\n", param->name);
            exit(1);
        }

        Operand slot = ir_alloca(f, b, param->type);
        ir_store(b, ir_vreg(i, param->type), slot);
        symbol_add(ctx, param->name, slot, ctype_from_specifiers(decl->specifiers));

        i++;
    }
}


static void lower_global_declaration(LoweringContext* ctx, const Node* node) {

}

/* int x = init;  ->  %vN = alloca i32
 *                    store i32 <init>, ptr %vN      (only if there is an init) */
static void lower_declaration(LoweringContext* ctx, const Node* node) {
    const DeclarationNode* decl = AS(node, DeclarationNode, NODE_DECLARATION);

    const CType* ctype = ctype_from_specifiers(decl->specifiers);     /* int x  ->  int */

    list_for_each(item, decl->init_declarators) {
        const InitDeclaratorNode* init = AS(item, InitDeclaratorNode, NODE_INIT_DECLARATOR);

        switch (init->declarator->type) {
            case NODE_FUNCTION_DECLARATOR: break;

            case NODE_IDENTIFIER_DECLARATOR:
            case NODE_POINTER_DECLARATOR: {
                const CType* t = ctype;
                const Node*  d = init->declarator;

                while (d->type == NODE_POINTER_DECLARATOR) {
                    t = pointer_to(ctx, t);
                    d = AS(d, PointerDeclaratorNode, NODE_POINTER_DECLARATOR)->inner;
                }

                if (d->type == NODE_FUNCTION_DECLARATOR) break;     /* int *f(void);  a prototype: no slot */

                const IdentifierDeclaratorNode* id = AS(d, IdentifierDeclaratorNode, NODE_IDENTIFIER_DECLARATOR);

                if (t->kind == CT_VOID) {
                    printf("Variable '%s' is declared void\n", id->name);
                    exit(1);
                }

                if (symbol_lookup(ctx, id->name)) {
                    printf("Redeclaration of '%s'\n", id->name);
                    exit(1);
                }

                Operand slot = ir_alloca(ctx->current_func, ctx->current_block, lower_type(t->kind));
                symbol_add(ctx, id->name, slot, t);

                if (init->initializer) {
                    Operand value = lower_initializer(ctx, init->initializer);
                    ir_store(ctx->current_block, value, slot);
                }

                break;
            }

            default:
                fprintf(stderr, "Unsupported declarator: %d\n", init->declarator->type);
                exit(EXIT_FAILURE);
        }
    }
}

/* int x = 5;    ->  the expression
 * int x = {5};  ->  the one item inside the braces: an int takes exactly one.
 * An item can itself be { ... }, so the list case calls this again. */
static Operand lower_initializer(LoweringContext* ctx, const Node* node) {
    switch (node->type) {
        case NODE_INITIALIZER_LIST: {
            const InitializerListNode* braces = AS(node, InitializerListNode, NODE_INITIALIZER_LIST);
            const Node* first = braces->items ? braces->items->head : NULL;

            if (!first || first->next) {
                fprintf(stderr, "An int initializer needs exactly one item\n");
                exit(EXIT_FAILURE);
            }

            return lower_initializer(ctx, first);
        }

        default:
            return lower_expr(ctx, node);
    }
}


/* statements implementation */

static void lower_statement(LoweringContext* ctx, const Node* node) {
    if (!node) return;   /* the empty statement ;  as in  if (x) ; */

    switch (node->type) {

        case NODE_COMPOUND_STATEMENT: {
            lower_compound(ctx, node);
            break;
        }

        case NODE_DECLARATION: {
            lower_declaration(ctx, node);
            break;
        }

        case NODE_RETURN_STATEMENT: {
            lower_return(ctx, node);
            break;
        }

        case NODE_IF_STATEMENT: {
            lower_if(ctx, node);
            break;
        }

        case NODE_WHILE_STATEMENT: {
            lower_while(ctx, node);
            break;
        }

        case NODE_FOR_STATEMENT: {
            lower_for(ctx, node);
            break;
        }

        default:
            (void)lower_expr(ctx, node);
            break;
    }
}

/* { item; item; ... }  ->  lower each item in order, and stop after a ret:
 * a block ends with one terminator, so code after a return is never lowered.
 * Used for the function body and for blocks nested inside it. */
static void lower_compound(LoweringContext* ctx, const Node* node) {
    const CompoundStatementNode* block = AS(node, CompoundStatementNode, NODE_COMPOUND_STATEMENT);

    list_for_each(item, block->items) {
        if (ir_block_terminated(ctx->current_block)) break;
        lower_statement(ctx, item);
    }
}

/* return expr;  ->  ret i32 <expr>
 * return;       ->  ret void
 * for now only for int */
static void lower_return(LoweringContext* ctx, const Node* node) {
    const ReturnStatementNode* ret = AS(node, ReturnStatementNode, NODE_RETURN_STATEMENT);

    IrFunc* f = ctx->current_func;

    if (!ret->value) {
        if (f->type != IR_VOID) {
            printf("Function '%s' must return a value\n", f->name);
            exit(1);
        }

        ir_ret(ctx->current_block, ir_none());
        return;
    }

    if (f->type == IR_VOID) {
        printf("Void function '%s' cannot return a value\n", f->name);
        exit(1);
    }

    Operand value = lower_expr(ctx, ret->value);
    ir_ret(ctx->current_block, value);
}

/* if (c) A          ->  br i1 c, label %if.thenN, label %if.endN
 *                       if.thenN:  A   br label %if.endN
 *                       if.endN:   the code after the if
 *
 * if (c) A else B   ->  br i1 c, label %if.thenN, label %if.elseN
 *                       if.thenN:  A   br label %if.endN
 *                       if.elseN:  B   br label %if.endN
 *                       if.endN:   the code after the if
 *
 * All blocks of one if share the number N. A and B get no br when they
 * already end in a terminator (a return). if.end is left open: the code
 * after the if fills it, and whoever comes last closes it. */
static void lower_if(LoweringContext* ctx, const Node* node) {
    const IfStatementNode* s = AS(node, IfStatementNode, NODE_IF_STATEMENT);

    IrFunc* f = ctx->current_func;
    int n = f->next_label++;

    IrBlock* then_b = new_block(f, "if.then", n);
    IrBlock* else_b = s->else_statement ? new_block(f, "if.else", n) : NULL;
    IrBlock* end_b  = new_block(f, "if.end", n);

    lower_cond(ctx, s->expression, then_b, else_b ? else_b : end_b);

    ctx->current_block = then_b;
    lower_statement(ctx, s->statement);
    if (!ir_block_terminated(ctx->current_block)) {
        ir_br(ctx->current_block, end_b);
    }

    if (else_b) {
        ctx->current_block = else_b;
        lower_statement(ctx, s->else_statement);
        if (!ir_block_terminated(ctx->current_block)) {
            ir_br(ctx->current_block, end_b);
        }
    }

    ctx->current_block = end_b;
}

/* Jumps to t if e is true (not 0), to f if it is 0:
 *   %c = icmp ne i32 <e>, 0
 *   br i1 %c, label %t, label %f
 *
 * a && b  ->  check a: false goes to f, true goes on to land.rhsN
 *             land.rhsN:  check b, to t or f
 * a || b  ->  check a: true goes to t, false goes on to lor.rhsN
 *             lor.rhsN:   check b, to t or f
 * So b runs only when a does not decide it already (short-circuit).
 * Chains like a && b && c and a || b && c work by calling this again. */
static void lower_cond(LoweringContext* ctx, const Node* e, IrBlock* t, IrBlock* f) {
    if (e->type == NODE_BINARY_EXPRESSION) {
        const BinaryExpressionNode* bin = container_of(e, BinaryExpressionNode, base);
        IrFunc* fn = ctx->current_func;

        if (bin->op == OP_LAND) {
            IrBlock* rhs = new_block(fn, "land.rhs", fn->next_label++);
            lower_cond(ctx, bin->left, rhs, f);
            ctx->current_block = rhs;
            lower_cond(ctx, bin->right, t, f);
            return;
        }

        if (bin->op == OP_LOR) {
            IrBlock* rhs = new_block(fn, "lor.rhs", fn->next_label++);
            lower_cond(ctx, bin->left, t, rhs);
            ctx->current_block = rhs;
            lower_cond(ctx, bin->right, t, f);
            return;
        }
    }

    Operand v = lower_expr(ctx, e);

    /* read the block after lower_expr: it may end in another block */
    IrBlock* b = ctx->current_block;

    Operand c = ir_icmp(ctx->current_func, b, IR_ICMP_NE, v, ir_imm(0));
    ir_condbr(b, c, t, f);
}

/* while (c) A   ->  br label %while.condN
 *                   while.condN:  br i1 c, label %while.bodyN, label %while.endN
 *                   while.bodyN:  A   br label %while.condN
 *                   while.endN:   the code after the loop
 *
 * The condition gets its own block so the jump back runs only the check,
 * not the code before the loop. */
static void lower_while(LoweringContext* ctx, const Node* node) {
    const WhileStatementNode* s = AS(node, WhileStatementNode, NODE_WHILE_STATEMENT);

    IrFunc* f = ctx->current_func;
    int n = f->next_label++;

    IrBlock* cond_b = new_block(f, "while.cond", n);
    IrBlock* body_b = new_block(f, "while.body", n);
    IrBlock* end_b  = new_block(f, "while.end", n);

    ir_br(ctx->current_block, cond_b);

    ctx->current_block = cond_b;
    lower_cond(ctx, s->expression, body_b, end_b);

    ctx->current_block = body_b;
    lower_statement(ctx, s->statement);
    if (!ir_block_terminated(ctx->current_block)) {
        ir_br(ctx->current_block, cond_b);
    }

    ctx->current_block = end_b;
}

/* for (init; c; step) A  ->  init
 *                            br label %for.condN
 *                            for.condN:  br i1 c, label %for.bodyN, label %for.endN
 *                            for.bodyN:  A      br label %for.incN
 *                            for.incN:   step   br label %for.condN
 *                            for.endN:   the code after the loop
 *
 * init, c and step can each be left out. No c means always true:
 * for.cond is then just  br label %for.bodyN,  so for (;;) never reaches for.end.
 * step gets its own block so that continue can jump there later. */
static void lower_for(LoweringContext* ctx, const Node* node) {
    const ForStatementNode* s = AS(node, ForStatementNode, NODE_FOR_STATEMENT);

    IrFunc* f = ctx->current_func;
    int n = f->next_label++;

    IrBlock* cond_b = new_block(f, "for.cond", n);
    IrBlock* body_b = new_block(f, "for.body", n);
    IrBlock* inc_b  = new_block(f, "for.inc", n);
    IrBlock* end_b  = new_block(f, "for.end", n);

    /* init runs once, in the block before the loop */
    lower_statement(ctx, s->expression_statement_1);
    ir_br(ctx->current_block, cond_b);

    ctx->current_block = cond_b;
    if (s->expression_statement_2) {
        lower_cond(ctx, s->expression_statement_2, body_b, end_b);
    } else {
        ir_br(cond_b, body_b);
    }

    ctx->current_block = body_b;
    lower_statement(ctx, s->statement);
    if (!ir_block_terminated(ctx->current_block)) {
        ir_br(ctx->current_block, inc_b);
    }

    ctx->current_block = inc_b;
    lower_statement(ctx, s->expression);
    ir_br(ctx->current_block, cond_b);

    ctx->current_block = end_b;
}

/* expressions implementation */

static Operand lower_expr(LoweringContext* ctx, const Node* node) {
    if (!ctx || !ctx->current_func || !ctx->current_block) {
        fprintf(stderr, "Expression outside of a function\n");
        exit(EXIT_FAILURE);
    }

    if (!node) {
        fprintf(stderr, "NULL expression\n");
        exit(EXIT_FAILURE);
    }

    switch (node->type) {
        case NODE_INTEGER_CONSTANT:      return lower_num(ctx, node);
        case NODE_IDENTIFIER:            return lower_var(ctx, node);
        case NODE_UNARY_EXPRESSION:      return lower_unary(ctx, node);
        case NODE_BINARY_EXPRESSION:     return lower_binop(ctx, node);
        case NODE_ASSIGNMENT_EXPRESSION: return lower_assign(ctx, node);
        case NODE_CALL_EXPRESSION:       return lower_call(ctx, node);

        default:
            printf("Unsupported statement or expression type: %d\n", node->type);
            exit(1);
    }
}

/* x  ->  %vN = load i32, ptr <slot of x> */
static Operand lower_var(LoweringContext* ctx, const Node* node) {
    const IdentifierExpressionNode* ie = AS(node, IdentifierExpressionNode, NODE_IDENTIFIER);

    const Symbol* sym = symbol_lookup(ctx, ie->name);
    if (!sym) {
        printf("Use of undeclared variable '%s'\n", ie->name);
        exit(1);
    }

    return ir_load(ctx->current_func, ctx->current_block, sym->addr, IR_I32);
}

/* Where something you can assign to is stored: its ADDRESS, not its value.
 *   x  ->  the slot ir_alloca made for x   (no instruction)
 * x = v, x += v, ++x, x++ ... use it to know where to store.
 * Only variables for now: *p, a[i] and s.f come with pointers, arrays and
 * structs, as more cases here. */
static Operand lower_lvalue(LoweringContext* ctx, const Node* node) {
    if (!node) {
        printf("Expected an lvalue\n");
        exit(1);
    }

    switch (node->type) {
        case NODE_IDENTIFIER: {

            const IdentifierExpressionNode* ie = AS(node, IdentifierExpressionNode, NODE_IDENTIFIER);

            const Symbol* sym = symbol_lookup(ctx, ie->name);
            if (!sym) {
                printf("Use of undeclared variable '%s'\n", ie->name);
                exit(1);
            }
            return sym->addr;
        }

        default:
            printf("Expression is not assignable: it must be a variable\n");
            exit(1);
    }
}

/* 42  ->  the constant itself, no instruction needed */
static Operand lower_num(LoweringContext* ctx, const Node* node) {
    (void)ctx;

    const IntegerConstantNode* c = AS(node, IntegerConstantNode, NODE_INTEGER_CONSTANT);

    if (c->value > INT32_MAX || c->value < INT32_MIN) {
        printf("Integer constant %ld does not fit in an int\n", c->value);
        exit(1);
    }

    return ir_imm(c->value);
}

static Operand lower_unary(LoweringContext* ctx, const Node* node) {
    const UnaryExpressionNode* unary = AS(node, UnaryExpressionNode, NODE_UNARY_EXPRESSION);

    IrFunc*  f  = ctx->current_func;
    IrBlock* b  = ctx->current_block;
    Op       op = unary->op;

    /* -, ~ and ! read the block again after lower_expr: the operand
     * may end in another block, as  !(a && b)  does */
    switch (op) {
        case OP_NEG: {
            Operand v = lower_expr(ctx, unary->operand);
            b = ctx->current_block;
            return ir_binop(f, b, IR_SUB, ir_imm(0), v);
        }

        case OP_POS:
            return lower_expr(ctx, unary->operand);
        case OP_BNOT: {
            Operand v = lower_expr(ctx, unary->operand);
            b = ctx->current_block;
            return ir_binop(f, b, IR_XOR, v, ir_imm(-1));
        }
        case OP_PRE_INC:  case OP_PRE_DEC:
        case OP_POST_INC: case OP_POST_DEC: {
            Operand addr    = lower_lvalue(ctx, unary->operand);
            IrOp    add_sub = (op == OP_PRE_INC || op == OP_POST_INC) ? IR_ADD : IR_SUB;

            Operand old_v = ir_load(f, b, addr,IR_I1);
            Operand new_v = ir_binop(f, b, add_sub, old_v, ir_imm(1));
            ir_store(b, new_v, addr);

            return (op == OP_PRE_INC || op == OP_PRE_DEC) ? new_v : old_v;
        }

        case OP_LNOT: {
            Operand v = lower_expr(ctx, unary->operand);
            b = ctx->current_block;
            return ir_zext(f, b, ir_icmp(f, b, IR_ICMP_EQ, v, ir_imm(0)));
        }

        default:            /* OP_ADDR, OP_DEREF, OP_SIZEOF */
            printf("Unsupported unary operator: %s\n", op_name(op));
            exit(1);
    }

}

/* l op r  ->  lower l, lower r, then %vN = op i32 l, r */
static Operand lower_binop(LoweringContext* ctx, const Node* node) {
    const BinaryExpressionNode* binary = AS(node, BinaryExpressionNode, NODE_BINARY_EXPRESSION);

    if (!binary->left || !binary->right) {
        printf("Binary operation is missing an operand\n");
        exit(1);
    }

    /* && and || are jumps, not one instruction */
    if (binary->op == OP_LAND || binary->op == OP_LOR) {
        return lower_logical(ctx, node);
    }

    IrOp op = lower_operator(binary->op);

    Operand l = lower_expr(ctx, binary->left);
    Operand r = lower_expr(ctx, binary->right);

    IrFunc*  f = ctx->current_func;
    IrBlock* b = ctx->current_block;

    if (op >= IR_ICMP_EQ && op <= IR_ICMP_SGE) {
        Operand cmp = ir_icmp(f, b, op, l, r);
        return ir_zext(f, b, cmp);
    }

    return ir_binop(f, b, op, l, r);
}

/* a && b, a || b used as a value (z = a && b;  return a || b;)  ->  1 or 0
 *   %t = alloca i32
 *   the jumps of lower_cond, to logic.trueN or logic.falseN
 *   logic.trueN:   store i32 1, ptr %t   br label %logic.endN
 *   logic.falseN:  store i32 0, ptr %t   br label %logic.endN
 *   logic.endN:    %v = load i32, ptr %t     the value
 * The slot is made in the current block, like the slot of a declared variable:
 * the entry block may already end in a br, and nothing can follow that. */
static Operand lower_logical(LoweringContext* ctx, const Node* node) {
    IrFunc* f = ctx->current_func;
    int n = f->next_label++;

    IrBlock* true_b  = new_block(f, "logic.true", n);
    IrBlock* false_b = new_block(f, "logic.false", n);
    IrBlock* end_b   = new_block(f, "logic.end", n);

    Operand slot = ir_alloca(f, ctx->current_block, IR_I32);

    lower_cond(ctx, node, true_b, false_b);

    ir_store(true_b, ir_imm(1), slot);
    ir_br(true_b, end_b);

    ir_store(false_b, ir_imm(0), slot);
    ir_br(false_b, end_b);

    ctx->current_block = end_b;
    return ir_load(f, end_b, slot, IR_I32);
}

/* x = v   ->  store i32 v, ptr <slot of x>
 * x op= v ->  %a = load x;  %b = op %a, v;  store %b, ptr <slot of x>
 * assign->op is OP_ASSIGN for "=", or OP_ADD_ASSIGN, OP_SUB_ASSIGN, ... for "+=", "-=", ... */
static Operand lower_assign(LoweringContext* ctx, const Node* node) {
    const AssignmentExpressionNode* assign = AS(node, AssignmentExpressionNode, NODE_ASSIGNMENT_EXPRESSION);

    if (!assign->value) {
        printf("Assignment is missing a value\n");
        exit(1);
    }

    /* where the value goes: the target's slot */
    Operand addr = lower_lvalue(ctx, assign->target);

    Operand value = lower_expr(ctx, assign->value);

    if (assign->op != OP_ASSIGN) {
        IrOp op = lower_operator(compound_to_binary(assign->op));
        Operand current = ir_load(ctx->current_func, ctx->current_block, addr, IR_I32);
        value = ir_binop(ctx->current_func, ctx->current_block, op, current, value);
    }

    ir_store(ctx->current_block, value, addr);

    return value;
}

/* f(a, b)  ->  %vN = call i32 @f(i32 a, i32 b)   or   call void @f(...) */
static Operand lower_call(LoweringContext* ctx, const Node* node) {
    const CallExpressionNode* call = AS(node, CallExpressionNode, NODE_CALL_EXPRESSION);

    // for now only calls by name, no function pointers
    if (call->callee->type != NODE_IDENTIFIER) {
        printf("Only calls by name are supported\n");
        exit(1);
    }

    const IdentifierExpressionNode* id = AS(call->callee, IdentifierExpressionNode, NODE_IDENTIFIER);

    int nargs = 0;
    list_for_each(item, call->arguments) {
        (void)item;
        nargs++;
    }

    /* not found: defined later in the file, so like C89 assume it returns int */
    const IrFunc* fn = func_lookup(ctx, id->name);
    IrType ret_type = fn ? fn->type : IR_I32;

    if (fn && nargs != fn->nparams) {
        printf("'%s' takes %d arguments, but %d were given\n", id->name, fn->nparams, nargs);
        exit(1);
    }

    Operand* args = NULL;
    if (nargs > 0) {
        args = malloc(nargs * sizeof(Operand));
        if (!args) {
            printf("Malloc failed on line: %d in file: %s", __LINE__, __FILE__);
            exit(1);
        }
    }

    int i = 0;
    list_for_each(item, call->arguments) {
        args[i++] = lower_expr(ctx, item);
    }

    /* an argument can end in another block (a && b), so the call goes in the current one */
    Operand result = ir_call(ctx->current_func, ctx->current_block, ret_type, id->name, args, nargs);

    free(args);

    return result;
}

/* helpers implementation */

/* C type -> IR type. Every pointer is just ptr: the IR does not know what it points to */
static IrType lower_type(CTypeKind t) {
    switch (t) {
        case CT_INT:  return IR_I32;
        case CT_VOID: return IR_VOID;
        case CT_PTR:  return IR_PTR;
        default:
            fprintf(stderr, "Unsupported type: %d\n", t);
            exit(EXIT_FAILURE);
    }
}

/* The C type the specifiers (the keywords before a name) give: int x -> int, void f() -> void.
 * For now: exactly one TypeSpecifier (int or void),
 * or none at all, which means int (implicit int, like legacy()). */
static const CType* ctype_from_specifiers(const LinkedList* specifiers) {
    const Node* first = specifiers ? specifiers->head : NULL;

    if (!first) return &ty_int;

    if (first->next) {
        fprintf(stderr, "Only one type specifier is supported\n");
        exit(EXIT_FAILURE);
    }

    const TypeSpecifierNode* spec = AS(first, TypeSpecifierNode, NODE_TYPE_SPECIFIER);

    switch (spec->keyword) {
        case TK_INT:  return &ty_int;
        case TK_VOID: return &ty_void;
        default:
            fprintf(stderr, "Unsupported type: %d\n", spec->keyword);
            exit(EXIT_FAILURE);
    }
}

/* the same, as an IR type: int -> i32, void -> void */
static IrType type_from_specifiers(const LinkedList* specifiers) {
    return lower_type(ctype_from_specifiers(specifiers)->kind);
}

/* f() and f(void) take no parameters; anything else has parameters */
static int has_parameters(const FunctionDeclaratorNode* fdecl) {
    const Node* first = fdecl->parameters ? fdecl->parameters->head : NULL;
    if (!first) return 0;                                            /* f()     */

    const ParameterDeclarationNode* p = AS(first, ParameterDeclarationNode, NODE_PARAMETER_DECLARATION);
    return !(!first->next && !p->declarator
             && type_from_specifiers(p->specifiers) == IR_VOID);    /* f(void) */
}

static IrOp lower_operator(Op op) {
    switch (op) {
        case OP_ADD:  return IR_ADD;
        case OP_SUB:  return IR_SUB;
        case OP_MUL:  return IR_MUL;
        case OP_DIV:  return IR_SDIV;
        case OP_MOD:  return IR_SREM;

        case OP_BAND: return IR_AND;
        case OP_BOR:  return IR_OR;
        case OP_BXOR: return IR_XOR;
        case OP_SHL:  return IR_SHL;
        case OP_SHR:  return IR_SHR;

        case OP_LT:   return IR_ICMP_SLT;
        case OP_GT:   return IR_ICMP_SGT;
        case OP_LE:   return IR_ICMP_SLE;
        case OP_GE:   return IR_ICMP_SGE;
        case OP_EQ:   return IR_ICMP_EQ;
        case OP_NE:   return IR_ICMP_NE;

        default:
            printf("Unsupported operator: %d\n", op);
            exit(1);
    }
}

/* x += v  is  x = x + v :  OP_ADD_ASSIGN -> OP_ADD, and so on */
static Op compound_to_binary(Op op) {
    switch (op) {
        case OP_ADD_ASSIGN: return OP_ADD;
        case OP_SUB_ASSIGN: return OP_SUB;
        case OP_MUL_ASSIGN: return OP_MUL;
        case OP_DIV_ASSIGN: return OP_DIV;
        case OP_MOD_ASSIGN: return OP_MOD;
        case OP_SHL_ASSIGN: return OP_SHL;
        case OP_SHR_ASSIGN: return OP_SHR;
        case OP_AND_ASSIGN: return OP_BAND;
        case OP_XOR_ASSIGN: return OP_BXOR;
        case OP_OR_ASSIGN:  return OP_BOR;

        default:
            printf("Not a compound assignment operator: %d\n", op);
            exit(1);
    }
}

/* "if.then", 3  ->  a new block if.then3 at the end of f */
static IrBlock* new_block(IrFunc* f, const char* prefix, int n) {
    char label[32];
    snprintf(label, sizeof label, "%s%d", prefix, n);

    return ir_block_new(f, label);
}

/* a function lowered so far, or NULL: the current one is there too, so recursion finds it */
static IrFunc* func_lookup(const LoweringContext* ctx, const char* name) {
    for (IrFunc* f = ctx->program->head; f; f = f->next) {
        if (strcmp(f->name, name) == 0) return f;
    }

    return NULL;
}

/* symbol table implementation */

static Symbol* symbol_lookup(const LoweringContext* ctx, const char* name) {
    for (Symbol* s = ctx->locals; s; s = s->next) {
        if (strcmp(s->name, name) == 0) return s;
    }

    return NULL;
}

static void symbol_add(LoweringContext* ctx, const char* name, Operand addr, const CType* type) {
    Symbol* s = calloc(1, sizeof(Symbol));
    if (!s) {
        printf("Calloc failed on line: %d in file: %s", __LINE__, __FILE__);
        exit(1);
    }

    s->name = name;
    s->addr = addr;
    s->type = type;     /* borrowed: not freed with the symbol */
    s->next = ctx->locals;
    ctx->locals = s;
}

static void symbols_free(LoweringContext* ctx) {
    Symbol* s = ctx->locals;

    while (s) {
        Symbol* next = s->next;
        free(s);
        s = next;
    }

    ctx->locals = NULL;
}

/* C types implementation */

/* a new box: a pointer to base.   int *p:  pointer_to(int) -> [pointer] -> [int] */
static const CType* pointer_to(LoweringContext* ctx, const CType* base) {
    CType* t = calloc(1, sizeof(CType));
    if (!t) {
        printf("Calloc failed on line: %d in file: %s", __LINE__, __FILE__);
        exit(1);
    }

    t->kind = CT_PTR;
    t->base = base;              /* what it points to */
    t->next = ctx->types;        /* remember it, so types_free can free it */
    ctx->types = t;

    return t;
}

/* Frees every box pointer_to made. Only at the end of lower_program, not with the
 * symbols of each function: other types may point to a box (the type of &p points to p's). */
static void types_free(LoweringContext* ctx) {
    CType* t = ctx->types;

    while (t) {
        CType* next = t->next;
        free(t);
        t = next;
    }

    ctx->types = NULL;
}