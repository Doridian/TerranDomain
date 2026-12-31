// Films by FFmpeg: the game's are Bink, with a picture and one track of sound.
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

#include <stdio.h>
#include <stdint.h>

#include <deque>
#include <mutex>
#include <vector>

#include "Film.h"
#include "../render/Film.h"
#include "../sound/Mixer.h"

class BinkFilm : public Film, public SoundSource {
public:
    BinkFilm() : mVideo(-1), mAudio(-1), mFile(NULL), mPictures(NULL), mSounds(NULL), mScaler(NULL), mResampler(NULL),
          mPacket(av_packet_alloc()), mFrame(av_frame_alloc()), mTime(0), mIsAtEnd(false), mIsHeard(false) {}
    virtual ~BinkFilm();

    bool Open(const char *file);

    virtual unsigned int GetWidth() const { return (unsigned int)mPictures->width; }
    virtual unsigned int GetHeight() const { return (unsigned int)mPictures->height; }
    virtual bool ReadFrame();
    virtual unsigned int GetFrameTime() const { return mTime; }
    virtual void CopyFrame(unsigned char *to, unsigned int bytesPerRow);
    virtual void StartSound();
    virtual void Rewind();

    virtual void Mix(float *to, unsigned int frames);       // for the output's thread

private:
    AVCodecContext *OpenDecoder(int stream);
    void ReadSound(const AVPacket *packet);

    int mVideo, mAudio;                     // the streams' numbers
    AVFormatContext *mFile;
    AVCodecContext *mPictures;
    AVCodecContext *mSounds;
    SwsContext *mScaler;
    SwrContext *mResampler;
    AVPacket *mPacket;
    AVFrame *mFrame;
    unsigned int mTime;
    bool mIsAtEnd;
    bool mIsHeard;
    std::mutex mLock;                       // for mQueue
    std::deque<float> mQueue;               // sound that was decoded, left and right after each other
};

BinkFilm::~BinkFilm()
{
    if (mIsHeard)
        SoundRemoveSource(this);
    sws_freeContext(mScaler);
    swr_free(&mResampler);
    avcodec_free_context(&mPictures);
    avcodec_free_context(&mSounds);
    avformat_close_input(&mFile);
    av_packet_free(&mPacket);
    av_frame_free(&mFrame);
}

AVCodecContext *BinkFilm::OpenDecoder(int stream)
{
    const AVCodecParameters *parameters = mFile->streams[stream]->codecpar;
    const AVCodec *codec = avcodec_find_decoder(parameters->codec_id);
    AVCodecContext *context = codec != NULL ? avcodec_alloc_context3(codec) : NULL;
    if (context != NULL && (avcodec_parameters_to_context(context, parameters) < 0 || avcodec_open2(context, codec, NULL) < 0))
        avcodec_free_context(&context);
    return context;
}

bool BinkFilm::Open(const char *file)
{
    if (avformat_open_input(&mFile, file, NULL, NULL) < 0 || avformat_find_stream_info(mFile, NULL) < 0)
        return false;
    mVideo = av_find_best_stream(mFile, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    mAudio = av_find_best_stream(mFile, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (mVideo < 0 || (mPictures = OpenDecoder(mVideo)) == NULL || mPictures->width <= 0 || mPictures->height <= 0)
        return false;
    if (mAudio >= 0 && (mSounds = OpenDecoder(mAudio)) != NULL) {
        AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
        if (swr_alloc_set_opts2(&mResampler, &stereo, AV_SAMPLE_FMT_FLT, kSoundRate, &mSounds->ch_layout, mSounds->sample_fmt,
                                mSounds->sample_rate, 0, NULL) < 0
            || swr_init(mResampler) < 0)
            avcodec_free_context(&mSounds);
    }
    return true;
}

void BinkFilm::ReadSound(const AVPacket *packet)
{
    if (avcodec_send_packet(mSounds, packet) < 0)
        return;
    while (avcodec_receive_frame(mSounds, mFrame) >= 0) {
        int room = swr_get_out_samples(mResampler, mFrame->nb_samples);
        std::vector<float> values((size_t)room * 2);
        uint8_t *to = (uint8_t *)values.data();
        int count = swr_convert(mResampler, &to, room, (const uint8_t **)mFrame->extended_data, mFrame->nb_samples);
        std::lock_guard<std::mutex> lock(mLock);
        if (count > 0)
            mQueue.insert(mQueue.end(), values.begin(), values.begin() + (ptrdiff_t)count * 2);
    }
}

bool BinkFilm::ReadFrame()
{
    while (true) {
        int result = avcodec_receive_frame(mPictures, mFrame);
        if (result >= 0) {
            double unit = av_q2d(mFile->streams[mVideo]->time_base);
            mTime = mFrame->best_effort_timestamp > 0 ? (unsigned int)(mFrame->best_effort_timestamp * unit * 1000.0) : 0;
            return true;
        }
        if (result != AVERROR(EAGAIN) || mIsAtEnd)
            return false;
        if (av_read_frame(mFile, mPacket) < 0) {
            mIsAtEnd = true;
            avcodec_send_packet(mPictures, NULL);
            continue;
        }
        if (mPacket->stream_index == mVideo)
            avcodec_send_packet(mPictures, mPacket);
        else if (mPacket->stream_index == mAudio && mSounds != NULL)
            ReadSound(mPacket);
        av_packet_unref(mPacket);
    }
}

void BinkFilm::CopyFrame(unsigned char *to, unsigned int bytesPerRow)
{
    int width = mFrame->width, height = mFrame->height;
    mScaler = sws_getCachedContext(mScaler, width, height, (AVPixelFormat)mFrame->format, width, height, AV_PIX_FMT_BGR0,
                                   SWS_POINT | SWS_ACCURATE_RND, NULL, NULL, NULL);
    int rowSize = (int)bytesPerRow;
    if (mScaler != NULL)
        sws_scale(mScaler, mFrame->data, mFrame->linesize, 0, height, &to, &rowSize);
}

void BinkFilm::StartSound()
{
    if (mSounds != NULL && !mIsHeard)
        SoundAddSource(this);
    mIsHeard = mSounds != NULL;
}

void BinkFilm::Rewind()
{
    av_seek_frame(mFile, mVideo, 0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(mPictures);
    if (mSounds != NULL)
        avcodec_flush_buffers(mSounds);
    std::lock_guard<std::mutex> lock(mLock);
    mQueue.clear();
    mIsAtEnd = false;
}

void BinkFilm::Mix(float *to, unsigned int frames)
{
    std::lock_guard<std::mutex> lock(mLock);
    size_t count = frames * 2 < mQueue.size() ? frames * 2 : mQueue.size();
    for (size_t i = 0; i < count; i++)
        to[i] += mQueue[i];
    mQueue.erase(mQueue.begin(), mQueue.begin() + (ptrdiff_t)count);
}

static Film *Open(const char *file)
{
    BinkFilm *film = new BinkFilm;
    if (film->Open(file))
        return film;
    fprintf(stderr, "film: %s can't be played\n", file);
    delete film;
    return NULL;
}

void FilmRegister()
{
    av_log_set_level(AV_LOG_ERROR);
    gOpenFilm = Open;
}
