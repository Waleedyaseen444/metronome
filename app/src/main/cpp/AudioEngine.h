#ifndef METRONOME_APP_AUDIOENGINE_H
#define METRONOME_APP_AUDIOENGINE_H

#include <oboe/Oboe.h>
#include <vector>
#include <atomic>

class AudioEngine : public oboe::AudioStreamCallback {
public:
    AudioEngine();
    ~AudioEngine() override;
    void start();
    void stop();
    void toggle();

    int getState() { return static_cast<int>(mState.load()); }
    double getBPM() { return mBPM; }

    oboe::DataCallbackResult onAudioReady(
            oboe::AudioStream *audioStream,
            void *audioData,
            int32_t numFrames) override;

private:
    void openRecordingStream();
    void openPlaybackStream();
    void closeStreams();

    std::shared_ptr<oboe::AudioStream> mRecordingStream;
    std::shared_ptr<oboe::AudioStream> mPlaybackStream;

    enum class EngineState { Idle = 0, Listening = 1, Playing = 2 };
    std::atomic<EngineState> mState{EngineState::Idle};

    // Hit detection state
    const float mThreshold = 0.3f;
    int32_t mMinRefractoryFrames = 0;
    int32_t mFramesSinceLastHit = 0;
    std::vector<int64_t> mHitTimestamps;
    int64_t mRecordingFrameCount = 0;

    // Playback state
    double mBPM = 0.0;
    int64_t mSamplesBetweenBeats = 0;
    int64_t mNextBeatSample = 0;
    int64_t mPlaybackFrameCount = 0;

    // Waveform generation
    const float mFrequency = 880.0f; // A bit higher for a 'beep'
    int32_t mBeepDurationSamples = 0;
};

#endif //METRONOME_APP_AUDIOENGINE_H
