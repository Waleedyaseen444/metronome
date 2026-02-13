package com.example.metronmeapp

import android.Manifest
import android.animation.AnimatorSet
import android.animation.ObjectAnimator
import android.animation.ValueAnimator
import android.content.pm.PackageManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.view.animation.AccelerateDecelerateInterpolator
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import com.google.android.material.button.MaterialButton

class MainActivity : AppCompatActivity() {

    private lateinit var mainButton: MaterialButton
    private lateinit var statusText: TextView
    private lateinit var bpmText: TextView
    private lateinit var pulseViews: List<View>
    private var pulseAnimator: AnimatorSet? = null
    
    private val handler = Handler(Looper.getMainLooper())
    private var lastState = 0 // IDLE

    private val pollTask = object : Runnable {
        override fun run() {
            updateUI()
            handler.postDelayed(this, 50)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        mainButton = findViewById(R.id.main_button)
        statusText = findViewById(R.id.status_text)
        bpmText = findViewById(R.id.bpm_text)
        pulseViews = listOf(
            findViewById(R.id.pulse_1),
            findViewById(R.id.pulse_2),
            findViewById(R.id.pulse_3)
        )

        mainButton.setOnClickListener {
            if (checkPermissions()) {
                NativeInterface.startListening()
            } else {
                requestPermissions()
            }
        }
        
        handler.post(pollTask)
    }

    private fun updateUI() {
        val currentState = NativeInterface.getState()
        val currentBPM = NativeInterface.getBPM()

        if (currentState != lastState) {
            when (currentState) {
                0 -> { // IDLE
                    stopPulseAnimation()
                    mainButton.text = "START"
                    mainButton.backgroundTintList = ContextCompat.getColorStateList(this, android.R.color.holo_green_light)
                    statusText.text = "TAP TO START LISTENING"
                    bpmText.visibility = View.INVISIBLE
                }
                1 -> { // LISTENING
                    startPulseAnimation(1200) // Fluid organic pulse
                    mainButton.text = "STOP"
                    mainButton.backgroundTintList = ContextCompat.getColorStateList(this, android.R.color.holo_red_light)
                    statusText.text = "LISTENING FOR HITS (4)..."
                    bpmText.visibility = View.INVISIBLE
                }
                2 -> { // PLAYING
                    startPulseAnimation(600) // Snappy rhythmic pulse
                    mainButton.text = "STOP"
                    mainButton.backgroundTintList = ContextCompat.getColorStateList(this, android.R.color.holo_red_light)
                    statusText.text = "PLAYING METRONOME"
                    bpmText.visibility = View.VISIBLE
                }
            }
            lastState = currentState
        }

        if (currentState == 2) {
            bpmText.text = "%.0f".format(currentBPM)
        }
    }

    private fun startPulseAnimation(durationMs: Long) {
        pulseAnimator?.cancel()
        
        val animators = pulseViews.mapIndexed { index, view ->
            view.scaleX = 1f
            view.scaleY = 1f
            view.alpha = 0f

            val scaleX = ObjectAnimator.ofFloat(view, "scaleX", 1f, 2.0f)
            val scaleY = ObjectAnimator.ofFloat(view, "scaleY", 1f, 2.0f)
            val alpha = ObjectAnimator.ofFloat(view, "alpha", 0.6f, 0f)

            scaleX.repeatCount = ValueAnimator.INFINITE
            scaleY.repeatCount = ValueAnimator.INFINITE
            alpha.repeatCount = ValueAnimator.INFINITE
            
            // Stagger the starts for a "bubble" effect
            scaleX.startDelay = index * (durationMs / 3)
            scaleY.startDelay = index * (durationMs / 3)
            alpha.startDelay = index * (durationMs / 3)

            listOf(scaleX, scaleY, alpha)
        }.flatten()

        pulseAnimator = AnimatorSet().apply {
            playTogether(animators)
            duration = durationMs
            interpolator = AccelerateDecelerateInterpolator()
            start()
        }
    }

    private fun stopPulseAnimation() {
        pulseAnimator?.cancel()
        pulseViews.forEach { it.alpha = 0f }
    }

    private fun checkPermissions(): Boolean {
        return ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED
    }

    private fun requestPermissions() {
        ActivityCompat.requestPermissions(this, arrayOf(Manifest.permission.RECORD_AUDIO), 100)
    }

    override fun onDestroy() {
        super.onDestroy()
        handler.removeCallbacks(pollTask)
        NativeInterface.stopEverything()
    }
}
