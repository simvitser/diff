#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#include "tree.h"
#include "log.h"
#include "common.h"

static void    _inPrint(const node_t *root, FILE *stream);
static void   _prePrint(const node_t *root, FILE *stream);
static void  _postPrint(const node_t *root, FILE *stream);
static void _treePprint(const node_t *root, FILE *stream);

static void writeNodeGraph(FILE *file, const node_t *node);

static int   GLOBAL_FILE_LOG_PNG_NUM = 0;
static FILE* GLOBAL_FILE_LATEX = NULL;

void fprintTreeElement(FILE *file, const node_t *node) {
    switch (node->type) {
        case NODE_TYPE_CONST:    fprintf(file, "%lg", node->data.value);                                 break;
        case NODE_TYPE_VAR:      fprintf(file, "%zu[%c]", node->data.var, node->data.var + 'x');         break;
        case NODE_TYPE_OPERATOR: fprintf(file, "%d[%s]", node->data.op, operator2string[node->data.op]); break;
    }
}

void fprintNiceElement(FILE *file, const node_t *node) {
    switch (node->type) {
        case NODE_TYPE_CONST:    fprintf(file, "%lg", node->data.value);              break;
        case NODE_TYPE_VAR:      fprintf(file, "%c",  node->data.var + 'x');          break;
        case NODE_TYPE_OPERATOR: fprintf(file, "%s", operator2string[node->data.op]); break;
    }
}

void    inPrint(const node_t *root) {   _inPrint(root, stdout); printf("\n");}
void   prePrint(const node_t *root) {  _prePrint(root, stdout); printf("\n");}
void  postPrint(const node_t *root) { _postPrint(root, stdout); printf("\n");}
void treePprint(const node_t *root) {_treePprint(root, stdout); printf("\n");}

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
            fprintf(stream, "%lg", node->data.value);
            return;
        case NODE_TYPE_VAR:
            fprintf(stream, "%c", 'x' + node->data.var);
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
    
    _prePrint(root, file);

    fclose(file);
    
    return true;
}

static node_t* readNode(char **buffer) {
    assert(buffer);
    assert(*buffer);

    // logInfo("start readNode: symb %c", **buffer);
    // logInfo("buf_now = %.30s", *buffer);
    
    *buffer += 1;

    int shift = 0;

    nodeType_t type = NODE_TYPE_CONST;
    if (sscanf(*buffer, "%d%n", &type, &shift) != 1) {
        logError("strange... can't scanf");
        return NULL;
    }
    *buffer += shift;

    // logInfo("now read node_type = %d", type);
    // logInfo("--------------------\nbuf_now = %.30s\n---------------------\n", *buffer);

    node_t *node = (node_t*)calloc(1, sizeof(node_t));
    if (!node) return NULL;
    
    node->type = type;

    switch (type) {
        case NODE_TYPE_CONST: {
            double data = 0;
            sscanf(*buffer, "%lg%n", &data, &shift);
            *buffer += shift;
            node->data.value = data;
            break;
        }
        case NODE_TYPE_OPERATOR: {
            operator_t data = OP_ADD;
            sscanf(*buffer, "%d%n", &data, &shift);
            *buffer += shift;
            while (**buffer != ']') *buffer += 1;
            *buffer += 1;
            node->data.op = data;
            break;
        }
        case NODE_TYPE_VAR: {
            size_t data = 0;
            sscanf(*buffer, "%zu%n", &data, &shift);
            *buffer += shift;
            while (**buffer != ']') *buffer += 1;
            *buffer += 1;
            node->data.var = data;
            break;
        }
    }

    // logInfo("now after skip ]");
    // logInfo("--------------------\nbuf_now = %.30s\n---------------------\n", *buffer);

    while (isspace(**buffer)) *buffer += 1;

    if (**buffer == '(') node->left  = readNode(buffer);
    if (**buffer == '(') {
        node->right = readNode(buffer);
    } else {
        node->right = node->left;
        node->left = NULL;
    }

    // logInfo("node at %p data = " TREE_ELEMENT_FORMATER " left: %p, right: %p", node, node->data, node->left, node->right);

    *buffer += 1;
    while (isspace(**buffer)) *buffer += 1;

    return node;
}

node_t* treeRead(const char *filename) {
    assert(filename);
    
    char *real_buffer = NULL;
    if (readFileToBuffer(filename, &real_buffer) == FS_ERROR) return NULL;

    char *buffer = real_buffer;
    node_t *root = readNode(&buffer);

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
        case NODE_TYPE_VAR:      return NAN;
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
                default:       return NAN;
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

static node_t* diffPower(const node_t *node) {
    if (!node) return NULL;

    bool is_left_diff  = isTreeDiff(node->left);
    bool is_right_diff = isTreeDiff(node->right);
    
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

static node_t* diffLog(const node_t *node) {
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

    return treeDiff(&tmp);
}

node_t* treeDiffReq(const node_t *node) {
    if (!node) return NULL;

    switch (node->type) {
        case NODE_TYPE_CONST:  return NEW_CONST(0);
        case NODE_TYPE_VAR:    return NEW_CONST(1);
        case NODE_TYPE_OPERATOR: {
            switch (node->data.op) {
                case OP_ADD:     return _ADD(_DL, _DR);
                case OP_SUB:     return _SUB(_DL, _DR);
                case OP_MUL:     return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
                case OP_DIV:     return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _POWER(_CR, NEW_CONST(2)));
                case OP_POWER:   return diffPower(node);
                case OP_LN:      return _DIV(_DR, _CR);
                case OP_LOG:     return diffLog(node);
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

node_t *treeDiff(const node_t *node) {
    if (!node) return NULL;

    node_t *ans = treeDiffReq(node);

    if (GLOBAL_FILE_LATEX) {
        fprintf(GLOBAL_FILE_LATEX, "\n\n\nstart:\n\n$");
        _treePprint(node, GLOBAL_FILE_LATEX);
        fprintf(GLOBAL_FILE_LATEX, "$\n\n");

        fprintf(GLOBAL_FILE_LATEX, "end:\n\n$");
        _treePprint(ans, GLOBAL_FILE_LATEX);
        fprintf(GLOBAL_FILE_LATEX, "$\n\n");
    }

    return ans;
}

void setupDiffLaTex(const char *filename) {
    assert(filename);

    GLOBAL_FILE_LATEX = fopen(filename, "w");

    fprintf(GLOBAL_FILE_LATEX, "\\usepackage{amsmath}\n");
    fprintf(GLOBAL_FILE_LATEX, "\\begin{document}\n");
}

void destroyDiffLaTex() {
    if (GLOBAL_FILE_LATEX) {
        fprintf(GLOBAL_FILE_LATEX, "\\end{document}\n");
        fclose(GLOBAL_FILE_LATEX);
        GLOBAL_FILE_LATEX = NULL;
    }
}

node_t* treeOptimize(node_t *node) {
    if (!node) return NULL;

    if (node->type != NODE_TYPE_OPERATOR) return node;

    node->left  = treeOptimize(node->left);
    node->right = treeOptimize(node->right);

    switch (node->data.op) {
        case OP_ADD:
            if (node->left->type == NODE_TYPE_CONST && isEqual(node->left->data.value, 0)) {
                node_t *ans = node->right;
                node->right = NULL;
                treeDestroy(node);
                return ans;
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 0)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_SUB: 
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 0)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_MUL:
            if (node->left->type == NODE_TYPE_CONST && isEqual(node->left->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            } 
            if (node->left->type == NODE_TYPE_CONST && isEqual(node->left->data.value, 1)) {
                node_t *ans = node->right;
                node->right = NULL;
                treeDestroy(node);
                return ans;
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_DIV:
            if (node->left->type == NODE_TYPE_CONST && isEqual(node->left->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(0);
            } 
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(INFINITY);
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        case OP_POWER: 
            if (node->left->type == NODE_TYPE_CONST && isEqual(node->left->data.value, 1)) {
                treeDestroy(node);
                return NEW_CONST(1);
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 0)) {
                treeDestroy(node);
                return NEW_CONST(1);
            }
            if (node->right->type == NODE_TYPE_CONST && isEqual(node->right->data.value, 1)) {
                node_t *ans = node->left;
                node->left = NULL;
                treeDestroy(node);
                return ans;
            }
            break;
        default: break;
    }

    if (!isTreeDiff(node)) {
        node_t *ans = NEW_CONST(treeCalculate(node));
        treeDestroy(node);
        return ans;
    }

    return node;
}

bool isTreeDiff(node_t *node) {
    if (!node) return false;
    
    switch (node->type) {
        case NODE_TYPE_CONST:    return false;
        case NODE_TYPE_VAR:      return true;
        case NODE_TYPE_OPERATOR: return (isTreeDiff(node->left) || isTreeDiff(node->right));
    }

    return false;
}
