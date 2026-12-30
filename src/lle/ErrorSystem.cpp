#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "FileSystem.h"
#include "TMTimer.h"
#include "TSLocks.h"
#include "TSScheduler.h"
#include "UShutdown.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

enum FilterMode {
    kShowOnlyFiltered,
    kShowAllButFiltered
};

static std::vector<UString *> sFilters;
static FSFileSpec sLogFile;

// The one made here isn't used
struct ErrorSystemLock {        // our name
    ErrorSystemLock()
    {
        ES_VERIFY_AT(ES_SOURCE("Error System\\Error System.cpp"), 56,
                     TSScheduler::CreateCriticalSection(this->mLock) == keseOK);
    }
    ~ErrorSystemLock() { TSScheduler::DestroyCriticalSection(mLock); }

    TSCriticalSection *mLock;
};
static ErrorSystemLock sLock;

static FilterMode sFilterMode = kShowAllButFiltered;
static TSCriticalSection *sCriticalSection;
static FILE *sLog;
static HINSTANCE sInstance;
static U32 sNativeError;
static bool sIsRecording;
static bool sIsVerifying;
static bool sIsInitialized;
bool gErrorSystemFiltersInitialized;
static U32 sLogNumber;

#define LINE_LENGTH 1024                    // of the filter file

static bool IsShown(const char *text);
static void ShutdownErrorSystem(bool);
static void Abort(const char *text);

S32 ESBeginRecording(FSFileSpec &file)
{
    UString name;
    TMTime time;

    sCriticalSection->Enter();
    TMGetTimeOfDay(time);
    sprintf(name, "%d_%s", sLogNumber, "Error.log");
    sLogNumber++;
    if (sLogNumber >= 3)
        sLogNumber = 0;

    sLogFile = file;
    sLogFile.SetFile(name);
    S32 result = sLogFile.Create();
    if (result == keseOK || result == kErrorAlreadyDone) {
        sIsRecording = true;
        if (!sLogFile.GetIsOpen()) {
            if (sLogFile.FOpen("w") != keseOK) {
                ESDebugOut("!::ESReport: error opening error log with write access.\n");
                sIsRecording = false;
            }
            sLog = sLogFile;
        }
        result = keseOK;
    }
    sCriticalSection->Leave();
    return result;
}

void ESDebugOut(const char *format, ...)
{
    char text[1024];
    va_list arguments;

    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
    if (IsShown(text)) {
        char *shown = text;
        if (text[0] == '!')
            shown = text + 1;
        OutputDebugString(shown);
    }
}

void ESDumpStack(U32)
{
}

S32 ESEndRecording()
{
    S32 result = keseOK;

    sCriticalSection->Enter();
    if (sIsRecording) {
        if (sLogFile.GetIsOpen()) {
            result = sLogFile.Close();
            if (result != keseOK)
                ESDebugOut("!::ESReport: error closing error log file.\n");
        }
        sIsRecording = false;
    } else {
        result = kErrorNotRunning;
    }
    sCriticalSection->Leave();
    return result;
}

U32 ESGetNativeError()
{
    return sNativeError;
}

void ESInitialize(HINSTANCE instance)
{
    sIsInitialized = true;
    sInstance = instance;
    URegisterShutdown(ShutdownErrorSystem);
    std::gPointerToAssertFunction = 0;
    S32 theResult = TSScheduler::CreateCriticalSection(sCriticalSection);
    ES_VERIFY_AT(ES_SOURCE("Error System\\Error System.cpp"), 661, theResult == keseOK);
}

// it writes the message, but nowhere: this build's
void ESQuietVerify(const char *file, U32 line, const char *condition)
{
    char text[1024];

    sprintf(text, "%s (%d) : Quiet verification failure (%s)", file, line, condition);
}

U32 ESRecordNativeError(U32 error)
{
    if (error != 0)
        sNativeError = error;
    return error;
}

void ESReportMessage(const char *, ...)
{
}

static bool IsShown(const char *text)
{
    bool shown;
    UString *filter;

    if (!gErrorSystemFiltersInitialized && gStartupVolume.GetLength() > 0 && gStartupDirectory.GetLength() > 0) {
        FSFileSpec *file = new FSFileSpec;
        file->SetVolume(gStartupVolume);
        file->SetDirectory(gStartupDirectory);
        file->SetFile(UString("Filter.txt"));
        sFilters.clear();
        if (file->FOpen("r") == keseOK) {
            char line[LINE_LENGTH + 1];
            FILE *stream = *file;
            while (fgets(line, LINE_LENGTH, stream) != 0) {
                U32 length = strlen(line);
                if (length > 0) {
                    if (line[length - 1] == '\n')
                        line[length - 1] = '\0';
                    filter = new UString(line);
                    if (sFilters.empty()) {
                        if (strcmp(line, "-") == 0) {
                            sFilterMode = kShowAllButFiltered;
                            delete filter;
                        } else if (strcmp(line, "+") == 0) {
                            sFilterMode = kShowOnlyFiltered;
                            delete filter;
                        } else if (filter != 0) {
                            sFilters.push_back(filter);
                        }
                    // the original's mistake: that is an empty string with
                    // room for 59 characters. Lines that start with ; (or are
                    // one) aren't comments
                    } else if (filter != 0 && *filter != ';') {
                        sFilters.push_back(filter);
                    }
                }
            }
        }
        gErrorSystemFiltersInitialized = true;
        delete file;
    }

    if (text[0] == '!') {
        shown = true;
    } else if (sFilters.empty()) {
        shown = sFilterMode == kShowAllButFiltered;
    } else if (sFilterMode == kShowAllButFiltered) {
        shown = true;
        for (U32 i = 0; i < sFilters.size() && shown; i++) {
            filter = sFilters[i];
            if (strstr(text, *filter) != 0)
                shown = false;
        }
    } else {
        shown = false;
        for (U32 i = 0; i < sFilters.size() && !shown; i++) {
            filter = sFilters[i];
            if (strstr(text, *filter) != 0)
                shown = true;
        }
    }
    return shown;
}

static void ShutdownErrorSystem(bool)
{
    TSScheduler::DestroyCriticalSection(sCriticalSection);
    while (sFilters.size() > 0) {
        UString *filter = sFilters.back();
        sFilters.pop_back();
        delete filter;
    }
    if (sLogFile.GetIsOpen()) {
        if (sLogFile.Close() != keseOK)
            ESDebugOut("!::ESReport: error closing error log file.\n");
    }
    sIsInitialized = false;
    sInstance = 0;
    delete (FILE *)sLogFile;    // 0 by then
}

void ESVerify(const char *file, U32 line, const char *condition)
{
    if (!sIsVerifying) {
        char text[1024];
        sIsVerifying = true;
        sprintf(text, "%s (%d) : Verification failure (%s)", file, line, condition);
        Abort(text);
    }
}

#ifdef PORT
static void Abort(const char *text)
{
    fprintf(stderr, "%s\n", text);
    abort();
}
#else
static void Abort(const char *)
{
    abort();
}
#endif
