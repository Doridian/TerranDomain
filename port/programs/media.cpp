// Reads models and textures with the engine's own GEModel and GETexture (tools/port.py compares them with the
// files):
//
//   media models GAME OUTPUT      every .cem of every archive, written again as GEModel::Save does, one after the
//                                 other into the file OUTPUT
//   media textures GAME           every .sst, as the renderer gets it
//
// A line for each, between tabs: the archive, the name, then a model's size in OUTPUT, or a texture's width,
// height and the CRC-32 of each image's pixels in memory (blue, green, red, alpha).
#include "Archives.h"

// for GEModel's and GETexture's constructors, which are their managers'
#define private public
#define protected public
#include "../../src/lle/GEModelManager.h"
#include "../../src/lle/GETextureManager.h"
#undef protected
#undef private

#include "../render/Rasterizer.h"


// GEModel::Save without what it works out anew first (the scale, the bounds, the tag points' order), which would
// change the last bits
static bool SaveAsRead(GEModel *model, FSFileSpec &file)
{
    bool isGood = model->SaveHeaderChunk(file) == keseOK && model->SaveCountsChunk(file) == keseOK
        && model->SaveMiscellaneousChunk(file) == keseOK && model->SavePolygonsChunk(file) == keseOK
        && model->SaveMaterialsChunk(file) == keseOK && model->SaveTagPointsChunk(file) == keseOK
        && model->SaveFrameChunk(file) == keseOK;
    for (U32 i = 0; i < model->mSubModelCount && isGood; i++)
        isGood = SaveAsRead(model->mSubModels[i], file);
    return isGood;
}

static bool ReadModels(const UString &path, FILE *output)
{
    return ReadMembers(path, ".cem", [&](const UString &name, FSMemoryFile &member) {
        GEModelManager manager(NULL);
        GEModel::FrameMap sharedFrames;
        GEModel *model = new GEModel(&manager);
        FSMemoryFile saved(1000, true, 1);
        U32 size = 0;
        U32 read = 0;
        bool isGood = model->Load(member, sharedFrames, true) == keseOK && SaveAsRead(model, saved)
            && saved.GetLength(size) == keseOK && saved.SetPosition(0, 0, false) == keseOK;
        if (isGood) {
            std::vector<unsigned char> bytes(size + 1);
            isGood = saved.Read(&bytes[0], size, read) == keseOK && read == size && fwrite(&bytes[0], 1, size, output) == size;
            printf("%s\t%s\t%u\n", (const char *)path, (const char *)name, size);
        }
        model->UReferenceCounter::Dereference();
        return isGood;
    });
}

static bool ReadTextures(const UString &path, GEScreen *screen)
{
    return ReadMembers(path, ".sst", [&](const UString &name, FSMemoryFile &member) {
        GETextureManager manager(NULL);
        GETexture *texture = new GETexture(&manager);
        GESurfaceDescription description;
        description.mPixelFormat = kPixelFormatA8R8G8B8;
        description.mPixelDepth = 32;
        description.mVolatility = 0;
        description.mIs3DRenderable = false;
        description.mIsTransparencyEnabled = false;
        bool isGood = texture->Load(member, description, screen, false, 0, kFramesAsTextures) == keseOK;
        if (isGood) {
            printf("%s\t%s", (const char *)path, (const char *)name);
            for (U32 i = 0; i < texture->GetFrameCount(); i++) {
                GESurface *surface = texture->GetFrameTexture(i)->GetSurface();
                surface->Lock();
                printf("\t%u %u %08x", surface->GetWidth(), surface->GetHeight(),
                       Checksum(surface->GetMemoryAddress(), surface->GetBytesPerRow() * surface->GetHeight()));
                surface->Unlock();
            }
            printf("\n");
        }
        texture->UReferenceCounter::Dereference();
        return isGood;
    });
}

int main(int count, char **arguments)
{
    bool isModels = count == 4 && strcmp(arguments[1], "models") == 0;
    if (!isModels && !(count == 3 && strcmp(arguments[1], "textures") == 0)) {
        fprintf(stderr, "media models GAME OUTPUT | media textures GAME\n");
        return 2;
    }
    PlatformMount('C', arguments[2], false);
    ESInitialize(NULL);
    FSInitialize("");
    RenderRegister();
    FSFileSpec game;
    if (GEInitialize(game, NULL) != keseOK || GERasterizer::GetRasterizerCount() != 1
        || GERasterizer::GetRasterizer(0)->Activate() != keseOK) {
        fprintf(stderr, "media: no renderer\n");
        return 1;
    }
    std::vector<UString> archives;
    FindArchives(FSFileSpec(), archives);
    bool isGood = !archives.empty();
    FILE *output = isModels ? (fopen)(arguments[3], "wb") : NULL;
    for (size_t i = 0; i < archives.size(); i++)
        isGood = (isModels ? ReadModels(archives[i], output)
                           : ReadTextures(archives[i], GERasterizer::GetActiveRasterizer()->GetScreen(0))) && isGood;
    if (output != NULL)
        isGood = fclose(output) == 0 && isGood;
    return isGood ? 0 : 1;
}
