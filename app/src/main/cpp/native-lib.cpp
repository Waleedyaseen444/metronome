#include <jni.h>
#include "AudioEngine.h"

static AudioEngine engine;

extern "C" JNIEXPORT void JNICALL
Java_com_example_metronmeapp_NativeInterface_startListening(JNIEnv *env, jobject /* this */) {
    engine.toggle();
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_metronmeapp_NativeInterface_stopEverything(JNIEnv *env, jobject /* this */) {
    engine.stop();
}

extern "C" JNIEXPORT jdouble JNICALL
Java_com_example_metronmeapp_NativeInterface_getBPM(JNIEnv *env, jobject /* this */) {
    return engine.getBPM();
}

extern "C" JNIEXPORT jint JNICALL
Java_com_example_metronmeapp_NativeInterface_getState(JNIEnv *env, jobject /* this */) {
    return engine.getState();
}
