#ifndef _TREE_H
#define _TREE_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_POWER,
    OP_LN,
    OP_LOG,
    OP_SIN,
    OP_COS,
    OP_TG,
    OP_CTG,
    OP_ARCSIN,
    OP_ARCCOS,
    OP_ARCTG,
    OP_ARCCTG,
    OP_SH,
    OP_CH,
    OP_TH,
    OP_CTH
} operator_t;

static const char* operator2string[] = {
    "+", 
    "-",
    "*",
    "/",
    "^",
    "ln",
    "log",
    "sin",
    "cos",
    "tg",
    "ctg",
    "arcsin",
    "arccos",
    "arctg",
    "arcctg",
    "sh",
    "ch",
    "th",
    "cth"
};

typedef union {
    operator_t op;
    double value;
    char var;
} treeElement_t;

typedef enum {
    NODE_TYPE_OPERATOR,
    NODE_TYPE_CONST,
    NODE_TYPE_VAR
} nodeType_t;

struct _node_t {
    struct _node_t *left;
    struct _node_t *right;

    nodeType_t type;
    treeElement_t data;
};

typedef struct _node_t node_t;

void fprintTreeElement(FILE *file, const node_t *node);
#define printTreeElement(node) fprintTreeElement(stdout, node)

void    inPrint(const node_t *node);
void   prePrint(const node_t *node);
void  postPrint(const node_t *node);
void treePprint(const node_t *node);

void treeDestroy(node_t *node);

bool treeWrite(const node_t *root, const char *filename);

node_t* treeRead(const char *filename);

void treeDump(node_t *root);

double treeCalculate(const node_t *node);

node_t* treeCopy(const node_t *node);

node_t* treeDiff(const node_t *node, char var);
node_t* treeDiffReq(const node_t *node, char var);

void setupDiffLaTex(const char *filename);

void destroyDiffLaTex();

node_t* treeOptimize(node_t *node);
node_t* _treeOptimize(node_t *node);

void treePlot(size_t n, double x1, double x2, ...);

void treePlotCasat(const node_t *node, const node_t *diff, double x0, double x1, double x2);

bool isTreeDiff(const node_t *node, char var);
bool isTreeConst(const node_t *node);


void setVar(char var, double value);
double getVar(char var);

node_t *getMaklor(node_t *root, int n);
node_t *getTaylor(node_t *root, int n, double x0);

node_t *changeVar(node_t *node, char var, node_t *newvar);

node_t* NewNode(nodeType_t type, treeElement_t data, node_t *left, node_t *right);

#define NEW_CONST(v)           NewNode(NODE_TYPE_CONST,    (treeElement_t){.value = (v)},  NULL,    NULL)
#define NEW_VAR(v)             NewNode(NODE_TYPE_VAR,      (treeElement_t){.var   = (v)},  NULL,    NULL)
#define NEW_OP(v, left, right) NewNode(NODE_TYPE_OPERATOR, (treeElement_t){.op    = (v)}, (left),  (right))

#define   _ADD(left, right) NEW_OP(OP_ADD,   (left), (right))
#define   _SUB(left, right) NEW_OP(OP_SUB,   (left), (right))
#define   _MUL(left, right) NEW_OP(OP_MUL,   (left), (right))
#define   _DIV(left, right) NEW_OP(OP_DIV,   (left), (right))
#define _POWER(left, right) NEW_OP(OP_POWER, (left), (right))

#define _LN(v)     NEW_OP(OP_LN, NULL, (v))
#define _LOG(a, b) NEW_OP(OP_LOG, (a), (b))
#define _SIN(v)    NEW_OP(OP_SIN, NULL, (v))
#define _COS(v)    NEW_OP(OP_COS, NULL, (v))
#define _TG(v)     NEW_OP(OP_TG, NULL, (v))
#define _CTG(v)    NEW_OP(OP_CTG, NULL, (v))
#define _ARCSIN(v) NEW_OP(OP_ARCSIN, NULL, (v))
#define _ARCCOS(v) NEW_OP(OP_ARCCOS, NULL, (v))
#define _ARCTG(v)  NEW_OP(OP_ARCTG, NULL, (v))
#define _ARCCTG(v) NEW_OP(OP_ARCCTG, NULL, (v))
#define _SH(v)     NEW_OP(OP_SH, NULL, (v))
#define _CH(v)     NEW_OP(OP_CH, NULL, (v))
#define _TH(v)     NEW_OP(OP_TH, NULL, (v))
#define _CTH(v)    NEW_OP(OP_CTH, NULL, (v))


#define _DL treeDiff(node->left, var)
#define _DR treeDiff(node->right, var)
#define _CL treeCopy(node->left)
#define _CR treeCopy(node->right)

#define _L_CALC treeCalculate(node->left)
#define _R_CALC treeCalculate(node->right)


#define IS_CONST(dir) (node->dir->type == NODE_TYPE_CONST)
#define READ_CMP_AND_NEW_NODE(func, _FUNC) if (!strcmp(name, func)) return _FUNC(readNodeBrackets(buffer, pos));


#endif
