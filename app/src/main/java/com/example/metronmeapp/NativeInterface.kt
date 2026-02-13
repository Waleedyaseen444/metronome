package com.example.metronmeapp

import android.util.Log

object NativeInterface {
    init {
        try {
            System.loadLibrary("metronome_engine")
            Log.i("NativeInterface", "Native engine loaded successfully")
        } catch (e: UnsatisfiedLinkError) {
            Log.e("NativeInterface", "Failed to load native engine: ${e.message}")
        }
    }

    external fun startListening()
    external fun stopEverything()
    external fun getBPM(): Double
    external fun getState(): Int
}
