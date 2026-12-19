//
// Created by Dimitar Anastassov on 21.11.26.
//

#include "select.h"

#include "data_structures/container_of.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "frontend/ast.h"

/* the first 8 int parameters go in w0 .. w7, and w0 also carries the return value */
#define W0   m_reg(0, 0)     /* 1st parameter, return value */
#define W1   m_reg(1, 0)     /* 2nd parameter            */
#define W2   m_reg(2, 0)     /* 3rd parameter            */
#define W3   m_reg(3, 0)     /* 4th parameter            */
#define W4   m_reg(4, 0)     /* 5th parameter            */
#define W5   m_reg(5, 0)     /* 6th parameter            */
#define W6   m_reg(6, 0)     /* 7th parameter            */
#define W7   m_reg(7, 0)     /* 8th parameter            */

/* nothing stays in these from one IR instruction to the next */
#define W9   m_reg(9, 0)     /* left operand and result  */
#define W10  m_reg(10, 0)    /* right operand            */
#define W11  m_reg(11, 0)    /* quotient for srem        */

#define MAX_REG_PARAMS  8    /* w0 .. w7; more go on the stack, not supported yet */

static void select_func(MProgram* m, const IrFunc* f);
static void select_block(MBlock* mb, const IrBlock* b);
static void select_instr(MBlock* mb, const IrInstr* instr);

static void load_into(MBlock* mb, MOperand reg, Operand o);
static void store_from(MBlock* mb, MOperand reg, int vreg);
static AOp  arm_op(IrOp op);
static Cond arm_cond(IrOp op);


MProgram* select_program(const IrProgram* p) {
    if (!p) {
        printf("select_program: invalid program\n");
        exit(1);
    }

    MProgram* m = m_program_new();

    for (const IrFunc* f = p->head; f; f = f->next) {
        select_func(m, f);
    }

    return m;
}

/* traversal */

/* slot N = %vN, so the function needs one slot per vreg.
 * Parameter I is %vI and arrives in register wI (ARM64 passes the first 8
 * in w0 .. w7), so the entry block starts by storing each one into slot I. */
static void select_func(MProgram* m, const IrFunc* f) {
    if (f->nparams > MAX_REG_PARAMS) {
        printf("select: '%s' has %d parameters, at most %d are supported\n",
               f->name, f->nparams, MAX_REG_PARAMS);
        exit(1);
    }

    MFunc* mf = m_func_new(m, f->name, f->next_vreg);

    for (const IrBlock* b = f->head; b; b = b->next) {
        MBlock* mb = m_block_new(mf, b->label);

        if (b == f->head) {
            for (int i = 0; i < f->nparams; i++) {
                store_from(mb, m_reg(i, 0), i);
            }
        }

        select_block(mb, b);
    }
}

static void select_block(MBlock* mb, const IrBlock* b) {
    for (const IrInstr* instr = b->head; instr; instr = instr->next) {
        select_instr(mb, instr);
    }
}

static void select_instr(MBlock* mb, const IrInstr* instr) {
    switch (instr->op) {
        case IR_ADD: case IR_SUB: case IR_MUL: case IR_SDIV:
        case IR_AND: case IR_OR:  case IR_XOR: case IR_SHL: case IR_SHR: {
            const IrBinopInstr* binop = container_of(instr, IrBinopInstr, base);
            load_into(mb, W9, binop->lhs);
            load_into(mb, W10, binop->rhs);
            m_append(mb, m_binop(arm_op(instr->op), W9, W9, W10));
            store_from(mb, W9, instr->dest);
            break;
        }

        /* ARM has no remainder instruction:  a % b = a - (a / b) * b */
        case IR_SREM: {
            const IrBinopInstr* binop = container_of(instr, IrBinopInstr, base);
            load_into(mb, W9, binop->lhs);
            load_into(mb, W10, binop->rhs);
            m_append(mb, m_binop(A_SDIV, W11, W9, W10));
            m_append(mb, m_msub(W9, W11, W10, W9));
            store_from(mb, W9, instr->dest);
            break;
        }

        /* %vN = icmp slt a, b   ->   cmp w9, w10;  cset w9, lt
         * a constant 0 .. 4095 on the right fits in the cmp itself: cmp w9, #0 */
        case IR_ICMP_EQ:  case IR_ICMP_NE:
        case IR_ICMP_SLT: case IR_ICMP_SGT: case IR_ICMP_SLE: case IR_ICMP_SGE: {
            const IrBinopInstr* icmp = container_of(instr, IrBinopInstr, base);
            load_into(mb, W9, icmp->lhs);

            if (icmp->rhs.kind == OPD_IMM && icmp->rhs.imm >= 0 && icmp->rhs.imm <= 4095) {
                m_append(mb, m_cmp(W9, m_imm(icmp->rhs.imm)));
            } else {
                load_into(mb, W10, icmp->rhs);
                m_append(mb, m_cmp(W9, W10));
            }

            m_append(mb, m_cset(W9, arm_cond(instr->op)));
            store_from(mb, W9, instr->dest);
            break;
        }

        /* cset already wrote the whole register as 0 or 1, so the i1's slot
         * holds the int too: zext is just a copy to the new slot */
        case IR_ZEXT: {
            const IrCastInstr* zext = container_of(instr, IrCastInstr, base);
            load_into(mb, W9, zext->value);
            store_from(mb, W9, instr->dest);
            break;
        }

        /* %vN = alloca reserves memory, but the frame already has slot N for it,
         * so slot N IS the variable and nothing needs to happen at runtime */
        case IR_ALLOCA:
            break;

        case IR_LOAD: {
            const IrLoadInstr* load = container_of(instr, IrLoadInstr, base);
            m_append(mb, m_ldr(W9, m_slot(load->addr.vreg)));
            store_from(mb, W9, instr->dest);
            break;
        }

        case IR_STORE: {
            const IrStoreInstr* store = container_of(instr, IrStoreInstr, base);
            load_into(mb, W9, store->value);
            m_append(mb, m_str(W9, m_slot(store->addr.vreg)));
            break;
        }

        case IR_RET: {
            const IrRetInstr* ret = container_of(instr, IrRetInstr, base);
            if (ret->value.kind != OPD_NONE) {
                load_into(mb, W0, ret->value);
            }

            m_append(mb, m_ret());
            break;
        }

        case IR_BR: {
            const IrBrInstr* br = container_of(instr, IrBrInstr, base);
            m_append(mb, m_br(br->target->label));
            break;
        }

        case IR_CONDBR: {
            const IrCondBrInstr* cb = container_of(instr, IrCondBrInstr, base);
            load_into(mb, W9, cb->cond);
            m_append(mb, m_cbnz(W9, cb->if_true->label));
            m_append(mb, m_br(cb->if_false->label));
            break;
        }

        case IR_CALL: {
            const IrCallInstr* call = container_of(instr, IrCallInstr, base);

            if (call->nargs > MAX_REG_PARAMS) {
                printf("select: '%s' has %d arguments, at most %d are supported\n",
                       call->callee, call->nargs, MAX_REG_PARAMS);
                exit(1);
            }

            for (int i = 0; i < call->nargs; i++) {
                load_into(mb, m_reg(i, 0), call->args[i]);
            }

            m_append(mb,m_bl(call->callee));

            if (instr->dest != -1) {
                store_from(mb, W0, instr->dest);
            }

            break;

        }

        default:
            printf("select: unsupported IR instruction %d\n", instr->op);
            exit(1);
    }
}

/* helpers */

/* vreg -> ldr from its slot,  constant -> mov, or movz + movk when it needs more than 16 bits */
static void load_into(MBlock* mb, MOperand reg, Operand o) {
    switch (o.kind) {
        case OPD_VREG:
            m_append(mb, m_ldr(reg, m_slot(o.vreg)));
            break;

        case OPD_IMM: {
            uint32_t u = (uint32_t)o.imm;   /* -5 -> 0xFFFFFFFB */

            if (u <= 0xFFFF) {
                m_append(mb, m_mov(reg, u));
            } else {
                m_append(mb, m_movz(reg, u & 0xFFFF));
                m_append(mb, m_movk(reg, u >> 16));
            }
            break;
        }

        case OPD_NONE:
            printf("select: operand is missing\n");
            exit(1);
    }
}

/* the result of an instruction goes to the slot of its vreg */
static void store_from(MBlock* mb, MOperand reg, int vreg) {
    m_append(mb, m_str(reg, m_slot(vreg)));
}

static AOp arm_op(IrOp op) {
    switch (op) {
        case IR_ADD:  return A_ADD;
        case IR_SUB:  return A_SUB;
        case IR_MUL:  return A_MUL;
        case IR_SDIV: return A_SDIV;
        case IR_AND:  return A_AND;
        case IR_OR:   return A_ORR;
        case IR_XOR:  return A_EOR;
        case IR_SHL:  return A_LSL;
        case IR_SHR:  return A_ASR;   /* the IR's shr is ashr: keeps the sign */

        default:
            printf("select: IR op %d is not a binop\n", op);
            exit(1);
    }
}

static Cond arm_cond(IrOp op) {
    switch (op) {
        case IR_ICMP_EQ:  return COND_EQ;
        case IR_ICMP_NE:  return COND_NE;
        case IR_ICMP_SLT: return COND_LT;
        case IR_ICMP_SGT: return COND_GT;
        case IR_ICMP_SLE: return COND_LE;
        case IR_ICMP_SGE: return COND_GE;

        default:
            printf("select: IR op %d is not a comparison\n", op);
            exit(1);
    }
}
