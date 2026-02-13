#include "AudioEngine.h"
#include <android/log.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define LOG_TAG "AudioEngine"

AudioEngine::AudioEngine() {
    mState = EngineState::Idle;
}

AudioEngine::~AudioEngine() {
    stop();
}

void AudioEngine::toggle() {
    if (mState == EngineState::Idle) {
        start();
    } else {
        stop();
    }
}

void AudioEngine::start() {
    closeStreams();

    mHitTimestamps.clear();
    mRecordingFrameCount = 0;
    mPlaybackFrameCount = 0;
    mFramesSinceLastHit = 10000;
    mBPM = 0.0;

    mState = EngineState::Listening;

    openRecordingStream();
    openPlaybackStream();

    if (mRecordingStream) mRecordingStream->requestStart();
    if (mPlaybackStream) mPlaybackStream->requestStart();

    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "Engine started: Listening");
}

void AudioEngine::stop() {
    mState = EngineState::Idle;
    closeStreams();
}

void AudioEngine::openRecordingStream() {
    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Input)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(1)
            ->setCallback(this)
            ->openStream(mRecordingStream);

    if (mRecordingStream) {
        mMinRefractoryFrames = static_cast<int32_t>(mRecordingStream->getSampleRate() * 0.15); // 150ms
    }
}

void AudioEngine::openPlaybackStream() {
    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(1)
            ->setCallback(this)
            ->openStream(mPlaybackStream);

    if (mPlaybackStream) {
        // Professional click duration is short (~20ms)
        mBeepDurationSamples = static_cast<int32_t>(mPlaybackStream->getSampleRate() * 0.05);
    }
}

void AudioEngine::closeStreams() {
    if (mRecordingStream) {
        mRecordingStream->stop();
        mRecordingStream->close();
        mRecordingStream.reset();
    }
    if (mPlaybackStream) {
        mPlaybackStream->stop();
        mPlaybackStream->close();
        mPlaybackStream.reset();
    }
}

oboe::DataCallbackResult AudioEngine::onAudioReady(oboe::AudioStream *audioStream, void *audioData, int32_t numFrames) {
    auto *floatData = static_cast<float *>(audioData);

    if (audioStream->getDirection() == oboe::Direction::Input) {
        if (mState == EngineState::Listening) {
            for (int i = 0; i < numFrames; ++i) {
                mRecordingFrameCount++;
                mFramesSinceLastHit++;

                // Enhanced hit detection: look for sharp transients
                if (floatData[i] > mThreshold && mFramesSinceLastHit > mMinRefractoryFrames) {
                    mFramesSinceLastHit = 0;
                    mHitTimestamps.push_back(mRecordingFrameCount);
                    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "Hit %zu", mHitTimestamps.size());

                    if (mHitTimestamps.size() == 4) {
                        int64_t totalDiff = mHitTimestamps[3] - mHitTimestamps[0];
                        double sampleRate = audioStream->getSampleRate();
                        mSamplesBetweenBeats = totalDiff / 3;

                        mBPM = (sampleRate / static_cast<double>(mSamplesBetweenBeats)) * 60.0;
                        mBPM = std::max(10.0, std::min(300.0, mBPM));
                        mSamplesBetweenBeats = static_cast<int64_t>((sampleRate * 60.0) / mBPM);

                        mPlaybackFrameCount = 0;
                        // Synchronize to the predicted 5th beat
                        mNextBeatSample = mSamplesBetweenBeats - (mRecordingFrameCount - mHitTimestamps.back());

                        mState = EngineState::Playing;
                    }
                }
            }
        }
    } else { // Output stream
        for (int i = 0; i < numFrames; ++i) {
            float output = 0.0f;

            if (mState == EngineState::Playing) {
                mPlaybackFrameCount++;

                if (mPlaybackFrameCount >= mNextBeatSample && mPlaybackFrameCount < mNextBeatSample + mBeepDurationSamples) {
                    auto sampleIndex = static_cast<float>(mPlaybackFrameCount - mNextBeatSample);

                    // Physical modeling of a high-pitched stick click
                    // Fast attack, exponential decay, 2.5kHz frequency
                    float freq = 2500.0f;
                    float decay = 15.0f; // Rapid decay factor
                    float amplitude = std::exp(-decay * sampleIndex / static_cast<float>(mBeepDurationSamples));

                    float wave = std::sin(sampleIndex * 2.0f * static_cast<float>(M_PI) * freq / static_cast<float>(audioStream->getSampleRate()));

                    // Add a tiny bit of white noise for the stick "crack"
                    float noise = ((float)rand() / (float)RAND_MAX) * 0.1f * amplitude;

                    output = (wave + noise) * amplitude * 0.8f;
                }

                if (mPlaybackFrameCount >= mNextBeatSample + mSamplesBetweenBeats) {
                    mNextBeatSample += mSamplesBetweenBeats;
                }
            }
            floatData[i] = output;
        }
    }

    return oboe::DataCallbackResult::Continue;
}
