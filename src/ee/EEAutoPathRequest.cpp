#include "EEAutoPathRequest.h"

EEAutoPathRequest::EEAutoPathRequest(S32 id, U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                     const Passable_0061e60c &passable)
    : mPassable(passable), mFrom(from), mTo(to), mUnknown48(0), mPlayer(player), mIsDone(false), mID(id)
{
}

EEAutoPathRequest::~EEAutoPathRequest()
{
}
