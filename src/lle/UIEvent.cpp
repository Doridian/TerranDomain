#include "UIEvent.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "UIControlsTable.h"
#include "UIForm.h"
#include "UIManager.h"

// a record of either table; the fields' names are ours
struct UIDbEvent {
    U32 mIndex;
    char mName[100];
    S32 mEventID;
    U32 mOwner;                 // a control's index in its table, or a form's ID
    U32 mTrigger;
};

ASSERT_SIZE(UIDbEvent, 0x74);

S32 UIEvent::CreateControlEvents(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            UIDbEvent record;
            result = file.Read((unsigned char *)&record, sizeof(record), read);
            if (record.mEventID >= 0) {
                UIControlsTable *table = UIControlsTable::GetUIControlsTable(record.mOwner);
                if (table != 0) {
                    UIEventData data;
                    data.mEventID = record.mEventID;
                    data.mTrigger = record.mTrigger;
                    table->AddEvent(data);
                }
            }
        }
    }
    file.Close();
    return result;
}

S32 UIEvent::CreateFormEvents(FSFileSpec &file, UIManager *manager)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            UIDbEvent record;
            result = file.Read((unsigned char *)&record, sizeof(record), read);
            if (record.mEventID >= 0) {
                UIForm *form = manager->GetFormByID(record.mOwner);
                if (form != 0) {
                    UIEventData data;
                    data.mEventID = record.mEventID;
                    data.mTrigger = record.mTrigger;
                    form->AddEvent(data);
                }
            }
        }
    }
    file.Close();
    return result;
}

S32 UIEvent::Initialize()
{
    S32 result = keseOK;
    if (mInitializeCount == 0)
        result = InitializeEvent();
    if (result == keseOK)
        mInitializeCount++;
    return result;
}

S32 UIEvent::Uninitialize()
{
    S32 result = keseOK;
    if (mInitializeCount == 1)
        result = UninitializeEvent();
    if (result == keseOK)
        mInitializeCount--;
    return result;
}
