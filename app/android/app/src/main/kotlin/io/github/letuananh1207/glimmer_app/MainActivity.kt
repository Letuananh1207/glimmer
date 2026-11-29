package io.github.letuananh1207.glimmer_app

import android.content.Intent
import android.os.Bundle
import android.view.WindowManager
import com.ryanheise.audioservice.AudioServiceActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel

// AudioServiceActivity (audio_service): the player's notification and background playback (design 2026-11-29.17).
class MainActivity : AudioServiceActivity() {
    private var video: VideoExtractor? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // R-DK-12: keep the phone screen on while the app is in the foreground.
        // A window flag only applies while this Activity is visible.
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
    }

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)
        // Kho video (R-VD-3): the frames of a video, cut once when it is added.
        val ch = MethodChannel(flutterEngine.dartExecutor.binaryMessenger, "glimmer/video")
        val v = VideoExtractor(ch, filesDir, this)
        video = v
        ch.setMethodCallHandler(v)
    }

    // Thêm cả thư mục (R-VD-8): the folder picker answers here.
    @Deprecated("Deprecated in Java")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        if (video?.onActivityResult(requestCode, resultCode, data) == true) return
        @Suppress("DEPRECATION")
        super.onActivityResult(requestCode, resultCode, data)
    }
}
