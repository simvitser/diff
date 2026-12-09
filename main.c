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

    node_t *root = treeRead("base.tree");

    setVar('x', 10);
    setVar('y', 20);

    treeDump(root);

    treePprint(root);
    printf("\n\n");

    node_t *diff = treeDiff(root, 'x');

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
    
    printf("ans = %lf\n\n", treeCalculate(root));

    node_t *taylor = getTaylor(root, 10, 1.0);
    node_t *casat  = getTaylor(root, 1, 1.0);
    treePprint(taylor);
    printf("\n");

    treePlot(3, 0.9, 1.1, root, taylor, casat);

    treePlotCasat(root, diff, 1.0, 0.9, 1.1);
    // treePlotN(root, taylor, casat, 0.9, 1.1); 

    treeDestroy(root);
    treeDestroy(diff);
    treeDestroy(taylor);
    treeDestroy(casat);
    
    destroyDiffLaTex();
    logDestroy();
}

