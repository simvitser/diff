#include <stdio.h>
#include <assert.h>
#include <string.h>

#include "tree.h"
#include "log.h"
#include "common.h"


int main() {
    logInit("log.htm");
    setupDiffLaTex("lat.tex");
    logInfo("<pre>");

    // node_t *root = treeRead("base.tree");

    // node_t *left = _MUL(
    //     _ADD(NEW_CONST(3), _MUL(NEW_CONST(5), NEW_VAR(0))),
    //     _SUB(_MUL(NEW_CONST(4), NEW_VAR(0)), NEW_CONST(10))
    // );
    //
    // node_t *right = _MUL(
    //     _SUB(NEW_CONST(6), _MUL(NEW_CONST(2), NEW_VAR(0))),
    //     NEW_VAR(0)
    // );
    //
    // node_t *root = NEW_OP(OP_ADD, left, right);

    // node_t *root = _POWER(NEW_VAR(0), NEW_CONST(3));
    //
    // node_t *root = _POWER(
    //     _ADD(NEW_CONST(1), NEW_VAR(0)),
    //     _SUB(NEW_CONST(5), NEW_VAR(0))
    // );
    
    node_t *root = _ADD(
        _SIN(
            _ADD(
                _MUL(NEW_CONST(15), _POWER(NEW_VAR(0), NEW_CONST(3))),
                NEW_CONST(9)
            )
        ),
        _POWER(
            _COS(_SUB(_MUL(NEW_CONST(15), NEW_VAR(0)), NEW_CONST(7))),
            NEW_CONST(3)
        )
    );

    treeDump(root);

    treePprint(root);
    printf("\n\n");

    node_t *diff = treeDiff(root);

    treeDump(diff);

    // treeWrite(root, "base.tree");
    treeWrite(diff, "diff.tree"); 
    
    treePprint(diff);
    printf("\n\n");

    diff = treeOptimize(diff);

    treeDump(diff);

    treePprint(diff);
    printf("\n\n");

    diff = treeOptimize(diff);

    treeDump(diff);

    treePprint(diff);
    printf("\n\n");
    
    printf("ans = %lf\n", treeCalculate(root));

    treeDestroy(root);
    treeDestroy(diff);
    
    destroyDiffLaTex();
    logDestroy();
}

