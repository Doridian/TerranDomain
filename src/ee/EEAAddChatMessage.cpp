#include "EEAAddChatMessage.h"

#include "../lle/UIForm.h"
#include "../lle/UIScrollBar.h"
#include "../lle/UITextLabel.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

const U32 kLobbyForm = 26;                      // the form's ID and its control with the lines (our names)
const U32 kLobbyChatLines = 8;

void EEAAddChatMessage::FUN_0040164c()
{
    if (gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kLobbyForm)) {
        UITextLabel *lines = (UITextLabel *)gUIManager->GetFormByID(kLobbyForm)->GetControl(kLobbyChatLines);
        bool isAtEnd;
        if (!mIsOwn && lines->GetScrollBar() != NULL
            && lines->GetScrollBar()->GetSlider()->GetMaxRange() != lines->GetScrollBar()->GetSlider()->GetCurrentRangeValue())
            isAtEnd = false;
        else
            isAtEnd = true;
        lines->AppendText(mText);
        if (isAtEnd == true && lines->GetScrollBar() != NULL)
            lines->SetStartingDisplayLine(lines->GetScrollBar()->GetSlider()->GetMaxRange());
    }
}
