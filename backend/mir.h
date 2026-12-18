//
// Created by Dimitar Anastassov on 21.11.26.
//

#ifndef BOMI_MIR_H
#define BOMI_MIR_H

enum { REG_SP = 31 };   /* 0 .. 30 are w0..w30 / x0..x30 */

typedef enum { MO_REG, MO_IMM, MO_SLOT, MO_MEM, MO_LABEL, MO_SYM } MOpKind;

typedef enum {
    MEM_OFF,        /* [sp, #off]                       */
    MEM_PRE,        /* [sp, #off]!   sp += off before   */
    MEM_POST        /* [sp], #off    sp += off after    */
} MemMode;

typedef struct { int num; int is64; }    MRegData;  /* w9 = {9, 0}   x29 = {29, 1} */
typedef struct { int off; MemMode mode; } MMemData;  /* always relative to sp       */

typedef struct {
    MOpKind kind;
    union {
        MRegData reg;
        long     imm;
        int      slot;  /* [slot N], frame layout turns it into a mem */
        MMemData mem;
        const char* label;
        const char* sym;    /* a function name: printed _name */
    };
} MOperand;

typedef enum {
    /* constants */
    A_MOV, A_MOVZ, A_MOVK,
    /* arithmetic */
    A_ADD, A_SUB, A_MUL, A_SDIV, A_MSUB,
    /* bitwise */
    A_AND, A_ORR, A_EOR, A_LSL, A_ASR,
    /* comparisons: cmp sets the flags, cset reads them */
    A_CMP, A_CSET,
    /* branch */
    A_B, A_CBNZ, A_BL,
    /* memory */
    A_LDR, A_STR, A_STP, A_LDP,
    A_RET,
} AOp;

/* what cset (and later b.cond) checks on the flags of the last cmp.
 * lt gt le ge are the signed ones: C's int is signed, so -1 < 1 */
typedef enum { COND_EQ, COND_NE, COND_LT, COND_GT, COND_LE, COND_GE } Cond;

typedef struct MInstr {
    AOp             op;
    MOperand        ops[4];     /* msub has 4, the most ( for now for simplicity ) */
    int             nops;
    Cond            cond;       /* only for cset */
    struct MInstr*  prev;
    struct MInstr*  next;
} MInstr;

typedef struct MBlock {
    char*           label;
    MInstr*         head, *tail;
    struct MBlock*  next;
} MBlock;

typedef struct MFunc {
    char*           name;
    int             nslots;     /* = IrFunc.next_vreg  */
    int             frame_size; /* set by frame_layout */
    MBlock*         head, *tail;
    struct MFunc*   next;
} MFunc;

typedef struct {
    MFunc*          head, *tail;
} MProgram;

/* lists */

MProgram* m_program_new(void);
MFunc*    m_func_new(MProgram* p, const char* name, int nslots);
MBlock*   m_block_new(MFunc* f, const char* label);

/* operands */

MOperand  m_reg(int num, int is64);    /* m_reg(9, 0) = w9,  m_reg(REG_SP, 1) = sp */
MOperand  m_imm(long value);
MOperand  m_slot(int n);
MOperand  m_mem(int off, MemMode mode);
MOperand  m_label(const char* label);  /* the target of b / cbnz */
MOperand  m_sym(const char* name);     /* the target of bl: m_sym("add") = _add */

/* instructions: these only make one, m_append / m_insert_before put it in a block */

MInstr*   m_mov  (MOperand dst, long imm);      /* imm 0 .. 65535            */
MInstr*   m_movz (MOperand dst, long imm);      /* low 16 bits, rest zeroed  */
MInstr*   m_movk (MOperand dst, long imm);      /* high 16 bits, lsl #16     */

/* add sub mul sdiv and orr eor lsl asr.
 * rhs can be #0 .. 4095 only for add / sub, otherwise a register */
MInstr*   m_binop(AOp op, MOperand dst, MOperand lhs, MOperand rhs);
MInstr*   m_msub (MOperand dst, MOperand n, MOperand m, MOperand a);   /* dst = a - n * m */

/* cmp works out lhs - rhs and keeps only the flags (rhs is a register or #0 .. 4095),
 * then cset dst, cond  sets dst to 1 if cond holds, 0 if not */
MInstr*   m_cmp  (MOperand lhs, MOperand rhs);
MInstr*   m_cset (MOperand dst, Cond cond);

/* addr is m_slot(...) or m_mem(...) */
MInstr*   m_ldr  (MOperand dst, MOperand addr);
MInstr*   m_str  (MOperand src, MOperand addr);
MInstr*   m_stp  (MOperand r1, MOperand r2, MOperand addr);
MInstr*   m_ldp  (MOperand r1, MOperand r2, MOperand addr);
MInstr*   m_ret  (void);

MInstr* m_br    (const char* target);
MInstr* m_cbnz  (MOperand reg, const char* target);
MInstr* m_bl    (const char* callee);

/* placing */
MInstr*   m_append(MBlock* b, MInstr* instr);
MInstr*   m_insert_before(MBlock* b, MInstr* pos, MInstr* instr);  /* pos NULL = append */

void      m_program_free(MProgram* p);

#endif //BOMI_MIR_H
