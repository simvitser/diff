#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <stdarg.h>

#include "tree.h"
#include "log.h"
#include "common.h"

static void    _inPrint(const node_t *root, FILE *stream);
static void   _prePrint(const node_t *root, FILE *stream);
static void  _postPrint(const node_t *root, FILE *stream);
static void _treePprint(const node_t *root, FILE *stream);

static void writeNodeGraph(FILE *file, const node_t *node);
static size_t var2index(char name);

static int    GLOBAL_FILE_LOG_PNG_NUM = 0;
static FILE*  GLOBAL_FILE_LATEX = NULL;
static int    GLOBAL_LATEX_SHIFT = 0;
static int    GLOBAL_PLOT_NUM = 0;
static int    GLOBAL_CASAT_NUM = 0;
double        GLOBAL_VAR_MASSIVE[52] = {};

void fprintTreeElement(FILE *file, const node_t *node) {
    switch (node->type) {
        case NODE_TYPE_CONST:    fprintf(file, "%lg", node->data.value);                                 break;
        case NODE_TYPE_VAR:      fprintf(file, "%zu[%c]", node->data.var, 'A' + node->data.var);               break;
        case NODE_TYPE_OPERATOR: fprintf(file, "%d[%s]", node->data.op, operator2string[node->data.op]); break;
    }
}

void fprintNiceElement(FILE *file, const node_t *node) {
    switch (node->type) {
        case NODE_TYPE_CONST:    fprintf(file, "%lg", node->data.value);              break;
        case NODE_TYPE_VAR:      fprintf(file, "%c",  node->data.var);                break;
        case NODE_TYPE_OPERATOR: fprintf(file, "%s", operator2string[node->data.op]); break;
    }
}

void    inPrint(const node_t *root) {   _inPrint(root, stdout); printf("\n");}
void   prePrint(const node_t *root) {  _prePrint(root, stdout); printf("\n");}
void  postPrint(const node_t *root) { _postPrint(root, stdout); printf("\n");}
void treePprint(const node_t *root) {_treePprint(root, stdout); printf("\n");}

node_t*   readNodeAdd      (char *buffer, int *pos);
node_t*   readNodeMul      (char *buffer, int *pos);
node_t*   readNodePower    (char *buffer, int *pos);
node_t*   readNodeFunc     (char *buffer, int *pos);
node_t*   readNodeBrackets (char *buffer, int *pos);
node_t*   readNodeValue    (char *buffer, int *pos);

static void _inPrint(const node_t *node, FILE *stream) {
    // logInfo("_inPrint(%p)", node);
    assert(stream);

    if (node == NULL) return;

    fprintf(stream, "(");

    if (node->left)  _inPrint(node->left, stream);
    fprintf(stream, "%d ", node->type);
    fprintTreeElement(stream, node);
    if (node->right) _inPrint(node->right, stream);

    fprintf(stream, ")");
}

static void _prePrint(const node_t *node, FILE *stream) {
    // logInfo("_prePrint(%p)", node);
    assert(stream);

    if (node == NULL) return;

    fprintf(stream, "(");

    fprintf(stream, "%d ", node->type);
    fprintTreeElement(stream, node);
    if (node->left)  _prePrint(node->left, stream);
    if (node->right) _prePrint(node->right, stream);

    fprintf(stream, ")");
}

static void _postPrint(const node_t *node, FILE *stream) {
    // logInfo("_postPrint(%p)", node);
    assert(stream);

    if (node == NULL) return;

    fprintf(stream, "(");

    if (node->left)  _postPrint(node->left, stream);
    if (node->right) _postPrint(node->right, stream);
    fprintf(stream, "%d ", node->type);
    fprintTreeElement(stream, node);

    fprintf(stream, ")");
}

static void _treePprint(const node_t *node, FILE *stream) {
    // logInfo("_inPrint(%p)", node);
    assert(stream);

    if (node == NULL) return;

    switch (node->type) {
        case NODE_TYPE_CONST:
        case NODE_TYPE_VAR:
            fprintNiceElement(stream, node);
            return;
        case NODE_TYPE_OPERATOR:
            if (node->left) {
                if (node->left->type == NODE_TYPE_OPERATOR) fprintf(stream, "(");
                _treePprint(node->left, stream);
                if (node->left->type == NODE_TYPE_OPERATOR) fprintf(stream, ")");
            }
            fprintf(stream, "%s", operator2string[node->data.op]);
            if (node->right) {
                if (node->right->type == NODE_TYPE_OPERATOR) fprintf(stream, "(");
                _treePprint(node->right, stream);
                if (node->right->type == NODE_TYPE_OPERATOR) fprintf(stream, ")");
            }
    }
}

void treeDump(node_t *root) {
    assert(root);

    logInfo("--TREE-DUMP--");

    FILE *file = fopen("graph.txt", "w");
    if (file == NULL) return;

    fprintf(file, "digraph {\n");
    fprintf(file, "splines=line\n");
    fprintf(file, "V%p[shape=Mrecord]\n", root);
    writeNodeGraph(file, root);
    fprintf(file, "}");

    fclose(file);

    char filename[20] = {};
    sprintf(filename, "gr%d.png", GLOBAL_FILE_LOG_PNG_NUM);

    char command[60] = {};
    sprintf(command, "dot graph.txt -Tpng -o %s", filename);
    system(command);
    logInfo("<img height=400 src=\"%s\">", filename);

    GLOBAL_FILE_LOG_PNG_NUM++;

    logInfo("--END-TREE-DUMP--");
}

static void writeNodeGraph(FILE *file, const node_t *node) {
    assert(file);
    assert(node);

    if (node == NULL) return;

    fprintf(file, "V%p[label=\"", node);
    fprintNiceElement(file, node);
    fprintf(file, "\"");

    switch (node->type) {
        case NODE_TYPE_OPERATOR:
            fprintf(file, "shape=\"circle\", style=\"filled\", color=\"#808000\", fillcolor=\"#FFFFC0\"]\n");
            break;
        case NODE_TYPE_CONST:
            fprintf(file, "shape=\"octagon\", style=\"filled\", color=\"#008080\", fillcolor=\"#C0FFFF\"]\n");
            break;
        case NODE_TYPE_VAR:
            fprintf(file, "shape=\"Mrecord\", style=\"filled\", color=\"#800080\", fillcolor=\"#FFC0FF\"]\n");
            break;
    }

    if (node->left) {
        fprintf(file, "V%p -> V%p\n", node, node->left);
        writeNodeGraph(file, node->left);
    } else if (node->right) {
        fprintf(file, "V%p -> NULL%p[color=\"white\"]\n", node, node);
        fprintf(file, "NULL%p[color=\"white\", label=\"\"]\n", node);
    }
    if (node->right) {
        fprintf(file, "V%p -> V%p\n", node, node->right);
        writeNodeGraph(file, node->right);
    } else if (node->left) {
        fprintf(file, "V%p -> NULL%p[color=\"white\"]\n", node, node);
        fprintf(file, "NULL%p[color=\"white\", label=\"\"]\n", node);
    }
}

void treeDestroy(node_t *node) {
    assert(node);

    if (node->left) {
        treeDestroy(node->left);
    }
    if (node->right) {
        treeDestroy(node->right);
    }
    free(node);
}

bool treeWrite(const node_t *root, const char *filename) {
    assert(root);
    assert(filename);

    FILE *file = fopen(filename, "wb");
    
    if (!file) return false;
    
    _treePprint(root, file);

    fclose(file);
    
    return true;
}

static size_t var2index(char name) {
    if (name <= 'Z') return name - 'A';
    return name - 'a';
}

node_t *readNodeValue(char *buffer, int *pos) {
    if (buffer[*pos] == '-' || isdigit(buffer[*pos])) {
        char *buffer_shift = NULL;
        double ans = strtod(buffer + *pos, &buffer_shift);

        if (buffer_shift - buffer - *pos == 0) {
            printfError("value syntax error\n");
            return NULL;
        }

        *pos = buffer_shift - buffer;

        return NEW_CONST(ans);
    }
    
    if (isalpha(buffer[*pos])) {
        char var = buffer[*pos];
        *pos += 1;

        return NEW_VAR(var);
    }

    return NULL;
}

node_t *readNodeBrackets(char *buffer, int *pos) {
    if (buffer[*pos] == '(') {
        *pos += 1;
        node_t *ans = readNodeAdd(buffer, pos);
        if (buffer[*pos] != ')') {
            printfError("Brackets syntax error\n");
            free(ans);
            return NULL;
        }
        *pos += 1;
        return ans;
    }

    return readNodeValue(buffer, pos);
}

node_t* readNodeFunc(char *buffer, int *pos) {
    if (!isalpha(buffer[*pos])) return readNodeBrackets(buffer, pos);

    char name[10] = {};
    int shift = 0;
    sscanf(buffer + *pos, "%9[^(]%n", name, &shift);
    *pos += shift;
    
    READ_CMP_AND_NEW_NODE("ln",         _LN);
    READ_CMP_AND_NEW_NODE("sin",       _SIN);
    READ_CMP_AND_NEW_NODE("cos",       _COS);
    READ_CMP_AND_NEW_NODE("tg",         _TG);
    READ_CMP_AND_NEW_NODE("ctg",       _CTG);
    READ_CMP_AND_NEW_NODE("arcsin", _ARCSIN);
    READ_CMP_AND_NEW_NODE("arccos", _ARCCOS);
    READ_CMP_AND_NEW_NODE("arctg",   _ARCTG);
    READ_CMP_AND_NEW_NODE("arcctg", _ARCCTG);
    READ_CMP_AND_NEW_NODE("sh",         _SH);
    READ_CMP_AND_NEW_NODE("ch",         _CH);
    READ_CMP_AND_NEW_NODE("th",         _TH);
    READ_CMP_AND_NEW_NODE("cth",       _CTH);

    *pos -= shift;

    return readNodeBrackets(buffer, pos);
}

node_t *readNodePower(char *buffer, int *pos) {
    node_t *node1 = readNodeFunc(buffer, pos);

    while (buffer[*pos] == '^') {
        *pos += 1;
        node_t *node2 = readNodePower(buffer, pos);

        node1 = _POWER(node1, node2);
    }

    return node1;
}

node_t *readNodeMul(char *buffer, int *pos) {
    node_t *node1 = readNodePower(buffer, pos);

    int op = 0;
    while ((op = buffer[*pos]) == '*' || op == '/') {
        *pos += 1;
        node_t *node2 = readNodePower(buffer, pos);

        if (op == '*') {
            node1 = _MUL(node1, node2);
        } else {
            node1 = _DIV(node1, node2);
        }
    }

    return node1;
}

node_t *readNodeAdd(char *buffer, int *pos) {
    node_t *node1 = readNodeMul(buffer, pos);

    int op = 0;
    while ((op = buffer[*pos]) == '+' || op == '-') {
        *pos += 1;
        node_t *node2 = readNodeMul(buffer, pos);

        if (op == '+') {
            node1 = _ADD(node1, node2);
        } else {
            node1 = _SUB(node1, node2);
        }
    }

    return node1;
}

node_t *readNode(char *buffer) {
    int pos = 0;
    node_t *ans = readNodeAdd(buffer, &pos);
    
    if (buffer[pos] != '\n' && buffer[pos] != '\0') {
        printfError("readNode syntax error\n");
        treeDestroy(ans);
        return NULL;
    }

    return ans;
}

node_t* treeRead(const char *filename) {
    assert(filename);
    
    char *real_buffer = NULL;
    if (readFileToBuffer(filename, &real_buffer) == FS_ERROR) return NULL;

    char *buffer = real_buffer;
    node_t *root = readNode(buffer);

    free(real_buffer);
 
    if (!root) return NULL;

    return root;
}

node_t* NewNode(nodeType_t type, treeElement_t data, node_t *left, node_t *right) {
    node_t *node = (node_t*)calloc(1, sizeof(node_t));
    
    if (node) {
        node->type = type;
        node->data = data;
        node->left = left;
        node->right = right;
    }

    return node;
}

double treeCalculate(const node_t *node) {
    if (!node) return NAN;
    
    switch (node->type) {
        case NODE_TYPE_CONST:    return node->data.value;
        case NODE_TYPE_VAR:      return getVar(node->data.var);
        case NODE_TYPE_OPERATOR: {
            switch (node->data.op) {
                case OP_ADD:     return _L_CALC + _R_CALC;
                case OP_SUB:     return _L_CALC - _R_CALC;
                case OP_MUL:     return _L_CALC * _R_CALC;
                case OP_DIV:     return _L_CALC / _R_CALC;
                case OP_POWER:   return pow(_L_CALC, _R_CALC);
                case OP_LN:      return log(_R_CALC);
                case OP_LOG:     return log(_R_CALC) / log(_L_CALC);
                case OP_SIN:     return sin(_R_CALC);
                case OP_COS:     return cos(_R_CALC);
                case OP_TG:      return tan(_R_CALC);
                case OP_CTG:     return 1/tan(_R_CALC);
                case OP_ARCSIN:  return asin(_R_CALC);
                case OP_ARCCOS:  return acos(_R_CALC);
                case OP_ARCTG:   return atan(_R_CALC);
                case OP_ARCCTG:  return M_PI / 2 - atan(_R_CALC);
                case OP_SH:      return sinh(_R_CALC);
                case OP_CH:      return cosh(_R_CALC);
                case OP_TH:      return tanh(_R_CALC);
                case OP_CTH:     return 1/tanh(_R_CALC);
                default:         return NAN;
            }
        }
    }

    return NAN;
}

node_t* treeCopy(const node_t *node) {
    if (!node) return NULL;

    node_t *new_node = (node_t*)calloc(1, sizeof(node_t));
    if (!new_node) return NULL;

    new_node->type = node->type;
    new_node->data = node->data;

    new_node->left  = treeCopy(node->left);
    new_node->right = treeCopy(node->right);

    return new_node;
}

static node_t* diffPower(const node_t *node, char var) {
    if (!node) return NULL;

    bool is_left_diff  = isTreeDiff(node->left, var);
    bool is_right_diff = isTreeDiff(node->right, var);
    
    if (is_left_diff) {
        if (is_right_diff) {
            return _MUL(
                _POWER(
                    NEW_CONST(exp(1)), 
                    _MUL(_CR, _LN(_CL))
                ),
                _ADD(
                    _MUL(_DR, _LN(_CL)),
                    _MUL(_CR, _DIV(_DL, _CL))
                )
            );
        } else {
            double alpha = _R_CALC;
            return _MUL(
                _MUL(
                    NEW_CONST(alpha),
                    _POWER(_CL, NEW_CONST(alpha - 1))
                ),
                _DL
            );
        }
    } else {
        if (is_right_diff) {
            double a = _L_CALC;
            return _MUL(
                _MUL(
                    _POWER(NEW_CONST(a), _CR),
                    _LN(NEW_CONST(a))
                ),
                _DR
            );
        } else {
            double a = _L_CALC;
            double alpha = _R_CALC;
            return NEW_CONST(pow(a, alpha));
        }
    } 
}

static node_t* diffLog(const node_t *node, char var) {
    if (!node) return NULL;

    node_t lnA = {
        .left  = NULL,
        .right = node->left,
        .type  = NODE_TYPE_OPERATOR,
        .data  = (treeElement_t){.op = OP_LN},
    };

    node_t lnB = {
        .left  = NULL,
        .right = node->right,
        .type  = NODE_TYPE_OPERATOR,
        .data  = (treeElement_t){.op = OP_LN} 
    };

    node_t tmp = {
        .left  = &lnB,
        .right = &lnA,
        .type  = NODE_TYPE_OPERATOR,
        .data  = (treeElement_t){.op = OP_DIV} 
    };

    return treeDiff(&tmp, var);
}

node_t* treeDiffReq(const node_t *node, char var) {
    if (!node) return NULL;

    switch (node->type) {
        case NODE_TYPE_CONST:  return NEW_CONST(0);
        case NODE_TYPE_VAR:    
            if (node->data.var == var) {
                return NEW_CONST(1); 
            }
            return NEW_CONST(0);
        case NODE_TYPE_OPERATOR: {
            switch (node->data.op) {
                case OP_ADD:     return _ADD(_DL, _DR);
                case OP_SUB:     return _SUB(_DL, _DR);
                case OP_MUL:     return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
                case OP_DIV:     return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _POWER(_CR, NEW_CONST(2)));
                case OP_POWER:   return diffPower(node, var);
                case OP_LN:      return _DIV(_DR, _CR);
                case OP_LOG:     return diffLog(node, var);
                case OP_SIN:     return _MUL(_COS(_CR), _DR);
                case OP_COS:     return _SUB(NEW_CONST(0), _MUL(_SIN(_CR), _DR));
                case OP_TG:      return _DIV(_DR, 
                                             _POWER(_COS(_CR), NEW_CONST(2)));
                case OP_CTG:     return _SUB(NEW_CONST(0), 
                                             _DIV(_DR, 
                                                  _POWER(_SIN(_CR), NEW_CONST(2))));
                case OP_ARCSIN:  return _DIV(_DR,
                                             _POWER(
                                                _SUB(NEW_CONST(1), _POWER(_CR, NEW_CONST(2))),\
                                                NEW_CONST(0.5))
                                             );
                case OP_ARCCOS:  return _SUB(NEW_CONST(0),
                                            _DIV(_DR,
                                                 _POWER(
                                                    _SUB(NEW_CONST(1), _POWER(_CR, NEW_CONST(2))),\
                                                    NEW_CONST(0.5))
                                             )
                                        );
                case OP_ARCTG:   return _DIV(_DR, _ADD(NEW_CONST(1), _POWER(_CR, NEW_CONST(2))));
                case OP_ARCCTG:  return _SUB(NEW_CONST(0),
                                            _DIV(_DR, 
                                                 _ADD(NEW_CONST(1), _POWER(_CR, NEW_CONST(2)))
                                            )
                                        );
                case OP_SH:      return _MUL(_CH(_CR), _DR);
                case OP_CH:      return _MUL(_SH(_CR), _DR);
                case OP_TH:      return _DIV(_DR, 
                                             _POWER(_CH(_CR), NEW_CONST(2)));
                case OP_CTH:     return  _SUB(NEW_CONST(0), 
                                             _DIV(_DR, 
                                                  _POWER(_SH(_CR), NEW_CONST(2))));

                default:       return NULL;
            }
        }
    }

    return NULL;
}

node_t *treeDiff(const node_t *node, char var) {
    if (!node) return NULL;

    if (GLOBAL_FILE_LATEX) {
        for (int i = 0; i < GLOBAL_LATEX_SHIFT; i++) fprintf(GLOBAL_FILE_LATEX, "\\qquad ");
        fprintf(GLOBAL_FILE_LATEX, "\\vspace{1mm} Возьмем производную от: $");
        _treePprint(node, GLOBAL_FILE_LATEX);
        fprintf(GLOBAL_FILE_LATEX, "$\n\n");
    }
    
    GLOBAL_LATEX_SHIFT++;
    node_t *ans = treeDiffReq(node, var);
    GLOBAL_LATEX_SHIFT--;

    if (GLOBAL_FILE_LATEX) {
        for (int i = 0; i < GLOBAL_LATEX_SHIFT; i++) fprintf(GLOBAL_FILE_LATEX, "\\qquad ");
        fprintf(GLOBAL_FILE_LATEX, "Получили: $");
        _treePprint(ans, GLOBAL_FILE_LATEX);
        fprintf(GLOBAL_FILE_LATEX, "$\n\n");
    }

    return ans;
}

void setupDiffLaTex(const char *filename) {
    assert(filename);

    GLOBAL_FILE_LATEX = fopen(filename, "w");

    fprintf(GLOBAL_FILE_LATEX, "\\documentclass{article}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\usepackage{fontspec}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\usepackage[russian]{babel}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\babelfont[russian]{rm}{Liberation Serif}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\usepackage{amsmath}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\usepackage{graphicx}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\begin{document}\n");

    fprintf(GLOBAL_FILE_LATEX, "31 августа 2026 г. на нк\n\n");

    fprintf(GLOBAL_FILE_LATEX, "\\vspace{1cm}\n");
    fprintf(GLOBAL_FILE_LATEX, "Конечно, вот ваша производная!\n");
    fprintf(GLOBAL_FILE_LATEX, "\\newpage\n");
}

void destroyDiffLaTex() {
    if (GLOBAL_FILE_LATEX) {
        fprintf(GLOBAL_FILE_LATEX, "\\end{document}\n\n");
        fclose(GLOBAL_FILE_LATEX);
        GLOBAL_FILE_LATEX = NULL;
        system("xelatex -interaction=nonstopmode lat.tex > /dev/null");
    }
}

node_t* _treeOptimize(node_t *node) {
    if (!node) return NULL;

    if (node->type != NODE_TYPE_OPERATOR) return node;

    node->left  = _treeOptimize(node->left);
    node->right = _treeOptimize(node->right);

    switch (node->data.op) {
        case OP_ADD:
            if (IS_CONST(left) && isEqual(node->left->data.value, 0)) {
                node_t *ans = node->right;
                node->right = NULL;
                treeDestroy(node);
                return ans;
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 0)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_SUB: 
            if (IS_CONST(right) && isEqual(node->right->data.value, 0)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_MUL:
            if (IS_CONST(left) && isEqual(node->left->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            } 
            if (IS_CONST(left) && isEqual(node->left->data.value, 1)) {
                node_t *ans = node->right;
                node->right = NULL;
                treeDestroy(node);
                return ans;
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_DIV:
            if (IS_CONST(left) && isEqual(node->left->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            } 
            if (IS_CONST(right) && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(INFINITY);
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_POWER: 
            if (IS_CONST(left) && isEqual(node->left->data.value, 1)) {
                treeDestroy(node);
                return NEW_CONST(1);
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(1);
            }
            if (IS_CONST(right) && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        default: break;
    }

    if (isTreeConst(node)) {
        node_t *ans = NEW_CONST(treeCalculate(node));
        treeDestroy(node);
        return ans;
    }

    return node;
}

node_t* treeOptimize(node_t *node) {
    if (!node) return NULL;

    if (!GLOBAL_FILE_LATEX) return _treeOptimize(node);

    fprintf(GLOBAL_FILE_LATEX, "\\vspace{1cm} Оптимизируем выражение: $");
    _treePprint(node, GLOBAL_FILE_LATEX);
    fprintf(GLOBAL_FILE_LATEX, "$\n\n");

    node_t *ans = _treeOptimize(node);

    fprintf(GLOBAL_FILE_LATEX, "Получили: $");
    _treePprint(ans, GLOBAL_FILE_LATEX);
    fprintf(GLOBAL_FILE_LATEX, "$\n\n");

    return ans;
}

bool isTreeDiff(const node_t *node, char var) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_TYPE_CONST:    return false;
        case NODE_TYPE_VAR:
        if (node->data.var == var) {
            return true; 
        }
        return false;
        case NODE_TYPE_OPERATOR: return (isTreeDiff(node->left, var) || isTreeDiff(node->right, var));
    }

    return false;
}

bool isTreeConst(const node_t *node) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_TYPE_CONST:    return true;
        case NODE_TYPE_VAR:      return false;
        case NODE_TYPE_OPERATOR: return (isTreeConst(node->left) && isTreeConst(node->right));
    }

    return false;
}

void treePlot(size_t n, double x1, double x2, ...) {
    if (n == 0 || n > 10) return;

    const node_t *nodes[10] = {};
    va_list ap;
    va_start(ap, x2);
    for (size_t k = 0; k < n; k++) {
        nodes[k] = va_arg(ap, const node_t*);
        assert(nodes[k]);
    }
    va_end(ap);

    int id = GLOBAL_PLOT_NUM;
    GLOBAL_PLOT_NUM++;
    char png_file[64];
    sprintf(png_file, "plot%d.png", id);

    char data_files[10][64];

    double oldx = getVar('x');

    for (size_t k = 0; k < n; k++) {
        sprintf(data_files[k], "plot%d_%zu.txt", id, k);

        FILE *f = fopen(data_files[k], "w");
        if (!f) continue;

        for (double i = x1; i < x2; i += 0.001) {
            setVar('x', i);
            double ans = treeCalculate(nodes[k]);
            if (fabs(ans) < 50 * fabs(x1 - x2)) {
                fprintf(f, "%lg %lg\n", i, ans);
            }
        }
        fclose(f);
    }
    setVar('x', oldx);

    static char cmd[8192];
    int len = sprintf(cmd, "gnuplot -e 'set terminal pngcairo size 1200,700; set output \"%s\"; set grid; plot ", png_file);

    for (size_t k = 0; k < n; k++) {
        if (k > 0) {
            len += sprintf(cmd + len, ", ");
        }
        len += sprintf(cmd + len, "\"%s\" with lines lw 3", data_files[k]);
    }
    sprintf(cmd + len, "'");

    system(cmd);

    if (GLOBAL_FILE_LATEX) {
        fprintf(GLOBAL_FILE_LATEX, "\\vspace{5mm} График%s $", n > 1 ? "и" : "");
        for (size_t k = 0; k < n; k++) {
            _treePprint(nodes[k], GLOBAL_FILE_LATEX);
            if (k + 1 < n) fprintf(GLOBAL_FILE_LATEX, "$, $");
        }
        fprintf(GLOBAL_FILE_LATEX, "$ от $%lg$ до $%lg$:\n\n", x1, x2);

        fprintf(GLOBAL_FILE_LATEX, "\\begin{center}\n");
        fprintf(GLOBAL_FILE_LATEX, "\\includegraphics[width=0.9\\textwidth]{%s}\n", png_file);
        fprintf(GLOBAL_FILE_LATEX, "\\end{center}\n\n");
    }
}

void setVar(char var, double value) {
    GLOBAL_VAR_MASSIVE[var2index(var)] = value;
}

double getVar(char var) {
    return GLOBAL_VAR_MASSIVE[var2index(var)];
}

void treePlotCasat(const node_t *node, const node_t *diff, double x0, double x1, double x2) {
    assert(node);
    assert(diff);

    char plot_file[32], casat_file[32], point_file[32], png_file[32];
    sprintf(plot_file,  "casat_plot%d.txt", GLOBAL_CASAT_NUM);
    sprintf(casat_file, "casat_line%d.txt", GLOBAL_CASAT_NUM);
    sprintf(point_file, "casat_pt%d.txt",   GLOBAL_CASAT_NUM);
    sprintf(png_file,   "casat%d.png",      GLOBAL_CASAT_NUM);
    GLOBAL_CASAT_NUM++;

    FILE *file_plot  = fopen(plot_file,  "w");
    FILE *file_casat = fopen(casat_file, "w");
    FILE *file_point = fopen(point_file, "w");
    if (!file_plot || !file_casat || !file_point) return;

    double oldx = getVar('x');

    setVar('x', x0);
    double f0  = treeCalculate(node);
    double df0 = treeCalculate(diff);

    fprintf(file_point, "%lg %lg\n", x0, f0);

    for (double i = x1; i < x2; i += 0.001) {
        setVar('x', i);
        double y = treeCalculate(node);
        double casat = f0 + df0 * (i - x0);

        if (fabs(y)     < 50 * fabs(x1 - x2)) fprintf(file_plot,  "%lg %lg\n", i, y);
        if (fabs(casat) < 50 * fabs(x1 - x2)) fprintf(file_casat, "%lg %lg\n", i, casat);
    }

    setVar('x', oldx);
    fclose(file_plot);
    fclose(file_casat);
    fclose(file_point);

    char cmd[512];
    sprintf(cmd,
        "gnuplot -e 'set terminal pngcairo size 1200,700; "
        "set output \"%s\"; set grid;"
        "plot \"%s\" with lines lw 3,"
        "     \"%s\" with lines lw 2,"
        "     \"%s\" with points pt 7'",
        png_file, plot_file, casat_file, point_file);
    system(cmd);

    if (GLOBAL_FILE_LATEX) {
        fprintf(GLOBAL_FILE_LATEX, "График и касательная в точке $x_0 = %lg$:\n\n", x0);
        fprintf(GLOBAL_FILE_LATEX, "\\begin{center}\n");
        fprintf(GLOBAL_FILE_LATEX, "\\includegraphics[width=0.9\\textwidth]{%s}\n", png_file);
        fprintf(GLOBAL_FILE_LATEX, "\\end{center}\n\n");
    }
}

node_t *getMaklor(node_t *node, int n) {
    assert(node);

    FILE *saved = GLOBAL_FILE_LATEX;
    GLOBAL_FILE_LATEX = NULL;

    double oldx = getVar('x');
    setVar('x', 0);

    node_t *ans = NEW_CONST(treeCalculate(node));

    double kfact = 1;

    node_t *node2 = treeDiff(node, 'x');

    for (int k = 1; k <= n; k++) {
        kfact *= k;
        ans = _ADD(ans, _DIV(
            _MUL(
                NEW_CONST(treeCalculate(node2)),
                _POWER(
                    NEW_VAR('x'), 
                    NEW_CONST(k)
                )
            ), 
            NEW_CONST(kfact)
        ));
        node_t *node3 = treeDiff(node2, 'x');
        treeDestroy(node2);
        node2 = treeOptimize(node3);
    }

    treeDestroy(node2);

    setVar('x', oldx);
    GLOBAL_FILE_LATEX = saved;

    return treeOptimize(ans);
}

node_t *changeVar(node_t *node, char var, node_t *newvar) {
    if (!node) return NULL;
    if (node->type == NODE_TYPE_VAR && node->data.var == var) {
        free(node);
        return treeCopy(newvar);
    }
    node->left  = changeVar(node->left,  var, newvar);
    node->right = changeVar(node->right, var, newvar);
    return node;
}

node_t *getTaylor(node_t *node, int n, double x0) {
    assert(node);

    node_t *node_copy = treeCopy(node);

    node_t *new_var = _ADD(NEW_VAR('x'), NEW_CONST(x0));
    node_copy = changeVar(node_copy, 'x', new_var);
    treeDestroy(new_var);

    node_t *ans = getMaklor(node_copy, n);
    new_var = _SUB(NEW_VAR('x'), NEW_CONST(x0));
    ans = changeVar(ans, 'x', new_var);
    treeDestroy(new_var);

    treeDestroy(node_copy);

    return ans;
}
