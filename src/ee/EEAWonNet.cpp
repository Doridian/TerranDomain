#include "EEAWonNet.h"

#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEUICWonNetGamesBox.h"
#include "EEUICWonNetRoomsBox.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

template <> S32 UIListBox<EEUICWNGBLine>::GetCurrentSelection(U32 &index) const;
template <> U32 UIListBox<EEUICWNGBLine>::GetDisplayLine() const;
template <> U32 UIListBox<EEUICWNGBLine>::GetLineCount() const;

const U32 kFormSetUp = 26;
const U32 kFormRooms = 31;
const U32 kFormGames = 32;

EEAWonNet::EEAWonNet(S32 kind, UIListBox<UWideString> *list, const UWideString &text, bool unknown90)
{
    mKind = kind;
    mPrefix = UWideString("");
    mUnknown2c = UWideString("");
    mUnknown40 = UWideString("");
    mList = list;
    mLabel = NULL;
    mText = text;
    mUnknown90 = unknown90;
    mShouldScroll = false;
    mUnknown84 = 0;
    mUnknown54 = UWideString("");
    mUnknown8c = 0;
    mUnknown88 = 0;
    mUnknown92 = false;
    mUnknown93 = false;
}

EEAWonNet::EEAWonNet(S32 kind, const UWideString &text, S32 unknown84, S32 unknown88, bool unknown90, bool unknown93,
                     bool unknown92)
{
    mKind = kind;
    mPrefix = UWideString("");
    mUnknown2c = UWideString("");
    mUnknown40 = UWideString("");
    mList = NULL;
    mLabel = NULL;
    mText = text;
    mUnknown90 = unknown90;
    mShouldScroll = false;
    mUnknown84 = unknown84;
    mUnknown54 = UWideString("");
    mUnknown88 = unknown88;
    mUnknown8c = 0;
    mUnknown92 = unknown92;
    mUnknown93 = unknown93;
}

EEAWonNet::EEAWonNet(S32 kind, UITextLabel *label, const UWideString &prefix, const UWideString &text,
                     bool shouldScroll)
{
    mKind = kind;
    mPrefix = prefix;
    mUnknown2c = UWideString("");
    mUnknown40 = UWideString("");
    mList = NULL;
    mLabel = label;
    mText = text;
    mShouldScroll = shouldScroll;
    mUnknown80 = 0;
    mUnknown54 = UWideString("");
    mUnknown8c = 0;
    mUnknown88 = 0;
    mUnknown92 = false;
    mUnknown93 = false;
}

EEAWonNet::~EEAWonNet() {}

void EEAWonNet::FUN_0040164c()
{
    // of the lists that are filled anew
    static UWideString selectedGame("");
    static UWideString unused("");
    static U32 numGames;
    static U32 selectedIndex;
    static U32 gamesLine;
    static U32 textsLine;

    EEUICWNRBLine room;
    EEUICWNGBLine game;
    UWideString text;
    UWideString format;

    switch (mKind) {
    case kShowCounts:
        if (gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormRooms)) {
            gResource->GetString(7206, format);
            sprintf(text, "%d  (%d ", mUnknown8c, mUnknown88);
            text += format;
            text += UWideString(")");
            ((UITextLabel *)gUIManager->GetFormByID(kFormRooms)->GetControl(14))->SetText(text);
            ((UITextLabel *)gUIManager->GetFormByID(kFormRooms)->GetControl(16))->SetText(mUnknown54);
        }
        break;
    case kAddRoomText:
        if (gUIManager->GetCurrentForm() != gUIManager->GetFormByID(kFormSetUp))
            break;
        mLabel = (UITextLabel *)gUIManager->GetCurrentForm()->GetControl(8);
        // and as the next
    case kAddText: {
        bool isAtEnd;

        if (!mShouldScroll && mLabel->GetScrollBar() != NULL
            && mLabel->GetScrollBar()->GetSlider()->GetMaxRange()
                   != mLabel->GetScrollBar()->GetSlider()->GetCurrentRangeValue())
            isAtEnd = false;
        else
            isAtEnd = true;
        text = mPrefix;
        text += mText;
        mLabel->AppendText(text);
        if (isAtEnd == true && mLabel->GetScrollBar() != NULL)
            mLabel->SetStartingDisplayLine(mLabel->GetScrollBar()->GetSlider()->GetMaxRange());
        break;
    }
    case kAddLine:
        if (gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormGames))
            mList = (UIListBox<UWideString> *)gUIManager->GetCurrentForm()->GetControl(8);
        else
            mList = NULL;
        if (mList != NULL) {
            if (mText == UWideString("@@@@")) {
                textsLine = mList->GetDisplayLine();
                mList->DeleteAllEntries();
            } else if (mText == UWideString("@@@")) {
                if (mList->GetLineCount() > textsLine)
                    mList->SetStartingDisplayLine(textsLine);
            } else
                mList->AppendLine(mText);
        }
        break;
    case kAddGame:
        if (gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormGames)) {
            EEUICWonNetGamesBox *games =
                dynamic_cast<EEUICWonNetGamesBox *>(gUIManager->GetFormByID(kFormGames)->GetControl(13));
            U32 selection;

            if (mText == UWideString("@@@@")) {
                if (games->GetLineCount() > 0) {
                    gamesLine = games->GetDisplayLine();
                    if (games->GetCurrentSelection(selection) == 0)
                        selectedGame = games->GetData(selection).mName;
                    else
                        selectedGame = "";
                    games->DeleteAllEntries();
                } else {
                    gamesLine = 0;
                    selectedGame = "";
                }
                numGames = 0;
            } else if (mText == UWideString("@@@")) {
                if (games->GetLineCount() > gamesLine) {
                    games->SetStartingDisplayLine(gamesLine);
                    games->ChangeSelectionIndex(selectedIndex, true, false);
                }
                numGames = 0;
                selectedIndex = 0;
            } else {
                game.mName = mText;
                game.mUnknown1e = mUnknown92;
                game.mUnknown18 = mUnknown88;
                game.mUnknown14 = mUnknown84;
                game.mUnknown1c = mUnknown90;
                game.mUnknown1d = mUnknown93;
                games->AppendLine(game);
                if (selectedGame != "") {
                    if (selectedGame == mText)
                        selectedIndex = numGames;
                } else
                    games->ChangeSelectionIndex(0, true, false);
                numGames++;
            }
        }
        break;
    case kAddRoom:
        if (gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormRooms)) {
            EEUICWonNetRoomsBox *rooms =
                dynamic_cast<EEUICWonNetRoomsBox *>(gUIManager->GetFormByID(kFormRooms)->GetControl(6));

            if (mUnknown40.GetLength() == 0)
                rooms->DeleteAllEntries();
            else {
                room.mUnknown28 = mUnknown84;
                room.mUnknown14 = mText;
                room.mUnknown0 = mUnknown40;
                room.mUnknown2c = mUnknown8c;
                rooms->AppendLine(room);
            }
        }
        break;
    }
}

// The list box's functions, for the lobby's games

template <> S32 UIListBox<EEUICWNGBLine>::GetCurrentSelection(U32 &index) const
{
    index = mSelectedIndex;
    if (!(mLines.size() > 0) || !mHasSelection)
        return 13;
    return 0;
}

template <> U32 UIListBox<EEUICWNGBLine>::GetDisplayLine() const
{
    if (mScrollBar != 0)
        return mScrollBar->GetSlider()->GetCurrentRangeValue();
    return 0;
}

template <> U32 UIListBox<EEUICWNGBLine>::GetLineCount() const
{
    return mLines.size();
}
