#include "SEScore.h"

#include "DirectMusic.h"
#include "SEMixer.h"

SEScore::~SEScore()
{
    for (U32 i = 0; i < mSecondaryScores.size(); i++)
        delete mSecondaryScores[i];
    mSegment->SetParam(GUID_Unload, 0xffffffff, 0, 0, SEMixer::GetActiveMixer()->GetConductor().GetPerformance());
    if (!mIsSecondary)
        mSegment->Release();
}

void SEScore::CreateSecondaryScores()
{
    U32 index = 0;
    bool isDone = false;
    IDirectMusicStyle *style;

    if (!mIsSecondary && SUCCEEDED(mSegment->GetParam(GUID_IDirectMusicStyle, 0xffffffff, 0, 0, 0, &style))) {
        while (!isDone) {
            WCHAR name[MAX_PATH];
            if (style->EnumMotif(index, name) == S_OK) {
                IDirectMusicSegment *segment;
                if (style->GetMotif(name, &segment) == S_OK)
                    mSecondaryScores.push_back(new SEScore(segment, true));
            } else
                isDone = true;
            index++;
        }
    }
}

U32 SEScore::GetRepeatCount()
{
    DWORD count;
    if (FAILED(mSegment->GetRepeats(&count)))
        count = 0;
    return count;
}

void SEScore::SetRepeatCount(U32 count)
{
    mSegment->SetRepeats(count);
}
