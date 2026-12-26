// EEAIAStarFastStorage: an EEAIAStarStorage that has the node of each tile in a grid,
// so that finding one needs no hash. Its closed nodes are in a single list.
//
// The functions that hide the base's have the base's names: the search
// (EEAIAStarMachine) calls them by the kind of storage it's made for.
#ifndef EE_EEAIASTARFASTSTORAGE_H
#define EE_EEAIASTARFASTSTORAGE_H

#include "EEAIAStarStorage.h"

class EEAIAStarFastStorage : public EEAIAStarStorage {
public:
    EEAIAStarFastStorage();
    virtual ~EEAIAStarFastStorage();
    virtual void FUN_00414cae(S32 width, S32 height);

    void FUN_0041f80b(EEAIAStarNode *node);         // adds a closed node
    void FUN_004201e8(EEAIAStarNode *node);         // takes a closed node out

    EEAIAStarNode *FUN_0041f92c(S32 x, S32 y)       // the closed node of a tile, or NULL
    {
        return (*GetState(x, y) & kTileClosed) != 0 ? mNodes[mWidth * x + y] : NULL;
    }
    EEAIAStarNode *FUN_0041f981(S32 x, S32 y)       // the open one
    {
        return (*GetState(x, y) & kTileOpen) != 0 ? mNodes[mWidth * x + y] : NULL;
    }
    void FUN_0041f876(EEAIAStarNode *node)          // adds an open one
    {
        EEAIAStarStorage::FUN_0041f876(node);
        mNodes[mWidth * node->mX + node->mY] = node;
    }
    EEAIAStarNode *FUN_00420030()                   // takes the cheapest open node, or NULL
    {
        EEAIAStarNode *node = EEAIAStarStorage::FUN_00420030();
        if (node != NULL)
            mNodes[mWidth * node->mX + node->mY] = NULL;
        return node;
    }

protected:
    EEAIAStarNode **mNodes;                         // 4c  of each tile, or NULL
};

ASSERT_SIZE(EEAIAStarFastStorage, 0x50);

#endif
