// SEScore: a segment of music, with those a style has as its motifs (lle's
// exports).
#ifndef LLE_SESCORE_H
#define LLE_SESCORE_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "UString.h"

#include <vector>

struct IDirectMusicSegment;

class LLE_API SEScore {
public:
    bool GetIsSecondaryScore() const { return mIsSecondary; }
    U32 GetRepeatCount();
    SEScore *GetSecondaryScore(U32 index) const { return mSecondaryScores[index]; }
    U32 GetSecondaryScoreCount() const { return mSecondaryScores.size(); }
    void SetRepeatCount(U32 count);

private:
    friend class SEConductor;

    SEScore(IDirectMusicSegment *segment, bool isSecondary)
    {
        mSegment = segment;
        mIsSecondary = isSecondary;
        CreateSecondaryScores();
    }
    virtual ~SEScore();

    void CreateSecondaryScores();
    IDirectMusicSegment *GetSegment() const { return mSegment; }

    std::vector<SEScore *> mSecondaryScores;
    IDirectMusicSegment *mSegment;
    bool mIsSecondary;
};

ASSERT_SIZE(SEScore, 0x1c);

#endif
