//
// Created by Dimitar Anastassov on 29.09.26.
//

#ifndef BOMI_IR_H
#define BOMI_IR_H

#include <stdio.h>
#include "data_structures/container_of.h"

/* IR types (kept separate from the AST's TypeKeyword and the lowering's CTypeKind) */
typedef enum { IR_VOID, IR_I32, IR_I1, IR_PTR } IrType;
typedef enum { OPD_NONE, OPD_IMM, OPD_VREG } OpdKind;

typedef struct {
    OpdKind kind;
    IrType type;
    union { long imm; int vreg; };
} Operand;

typedef enum {
    /* arithmetic:  dst = a op b */
    IR_ADD, IR_SUB, IR_MUL, IR_SDIV, IR_SREM,
    /* bitwise:     dst = a op b */
    IR_AND, IR_OR, IR_XOR, IR_SHL, IR_SHR,
    /* comparisons: dst = a op b, an i1: 1 if true, 0 if false.
     * They print as LLVM's icmp. The s means signed: C's int is signed, so -1 < 1 */
    IR_ICMP_EQ,      /* a == b    icmp eq  */
    IR_ICMP_NE,      /* a != b    icmp ne  */
    IR_ICMP_SLT,     /* a <  b    icmp slt */
    IR_ICMP_SGT,     /* a >  b    icmp sgt */
    IR_ICMP_SLE,     /* a <= b    icmp sle */
    IR_ICMP_SGE,     /* a >= b    icmp sge */
    /* conversion: an i1 from a comparison becomes the int 0 or 1 that C wants */
    IR_ZEXT,         /* dst = zext i1 a to i32   (zero-extend: the new bits are 0) */
    /* terminators: end a block, no dst */
    IR_RET,          /* ret value    (value may be OPD_NONE) */
    /* memory */
    IR_ALLOCA, IR_LOAD, IR_STORE,
    /* terminators: end of a block */
    IR_BR,    /* br %label %target */
    IR_CONDBR,  /* br i1 cond, label *if_true, *if_false */
    /* calls: not a terminator, the block goes on after it */
    IR_CALL     /* %vN = call i32 @f(i32 a, ...)   or   call void @f(...): no dst */
} IrOp;

typedef struct IrParams { char* name; IrType type; } IrParams;

typedef struct IrInstr{
    IrOp            op;
    IrType          type;
    int             dest;
    struct IrInstr* next;
} IrInstr;

typedef struct IrBlock{
    char*           label;
    IrInstr*        head;
    IrInstr*        tail;
    struct IrBlock* next;
} IrBlock;

typedef struct IrFunc {
    char*           name;
    IrType          type;
    IrBlock*        head;
    IrBlock*        tail;
    IrParams*       params;
    int             nparams;
    int             next_vreg;
    int             next_label;
    struct IrFunc*  next;
} IrFunc;

typedef struct {
    IrFunc* head;
    IrFunc* tail;
} IrProgram;

typedef struct { IrInstr base; Operand lhs, rhs; }     IrBinopInstr;    /* IR_ADD … IR_SHR */
typedef struct { IrInstr base; IrType allocated; }     IrAllocaInstr;   /* a stack slot */
typedef struct { IrInstr base; Operand addr; }         IrLoadInstr;     /* dst = *addr */
typedef struct { IrInstr base; Operand value, addr; }  IrStoreInstr;    /* *addr = value */
typedef struct { IrInstr base; Operand value; }        IrRetInstr;      /* value, or OPD_NONE */
typedef struct { IrInstr base; Operand value; }        IrCastInstr;
typedef struct { IrInstr base; IrBlock* target; }      IrBrInstr;
typedef struct { IrInstr base; Operand cond; IrBlock* if_true, * if_false; }  IrCondBrInstr;
typedef struct { IrInstr base; char* callee; Operand* args; int nargs; }       IrCallInstr;

IrProgram* ir_program_new(void);
IrFunc* ir_func_new(IrProgram* p, const char* name, IrType ret_type);
IrBlock* ir_block_new(IrFunc* f, const char* label);
int ir_block_terminated(const IrBlock* b);

Operand ir_imm(long value);
Operand ir_none(void);
Operand ir_vreg(int vreg_next, IrType type);
Operand ir_param(IrFunc* f, IrType type, const char* name);

Operand ir_binop(IrFunc* f, IrBlock* b, IrOp op, Operand l, Operand r);
void    ir_ret(IrBlock* b, Operand v);
Operand ir_alloca(IrFunc* f, IrBlock* b, IrType type);
Operand ir_load(IrFunc* f, IrBlock* b, Operand addr, IrType type);
void    ir_store(IrBlock* b, Operand value, Operand addr);
Operand ir_icmp(IrFunc* f, IrBlock* b, IrOp op, Operand l, Operand r);
Operand ir_zext(IrFunc* f, IrBlock* b, Operand v);
void ir_br(IrBlock* b, IrBlock* target);
void ir_condbr(IrBlock* b, Operand cond, IrBlock* if_true, IrBlock* if_false);
Operand ir_call(IrFunc* f, IrBlock* b, IrType type, const char* callee, Operand* args, int nargs);

void ir_print(const IrProgram* p, FILE* out);

void ir_program_free(IrProgram* p);

#endif //BOMI_IR_H
