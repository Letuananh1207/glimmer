package io.github.letuananh1207.glimmer_app

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Rect
import android.media.MediaMetadataRetriever
import android.os.Build
import android.os.Handler
import android.os.Looper
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel
import java.io.BufferedOutputStream
import java.io.ByteArrayOutputStream
import java.io.DataOutputStream
import java.io.File
import java.io.FileOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.util.concurrent.ConcurrentHashMap

/**
 * Kho video (design 2026-11-29.17, R-VD-3): a video copied into the app's store is cut into the frames the device's
 * Windows Media Player draws — 10 a second, baseline JPEG 160×120 (letterboxed as XP's player), ≤ 10 KB each — once,
 * when it is added, so playing only reads them (the sound's clock picks the frame: exact sync, no decoding while it
 * plays). Channel `glimmer/video`:
 *   probe {path}                      → {durationMs, width, height} | error "format"
 *   extract {job, src, dir}           → {frames, bytes} | error "format" / "full" / "cancelled"; progress via
 *                                        invokeMethod("progress", {job, pct}) on the main thread
 *   cancel {job}
 *   space                             → bytes free where the app keeps its files
 * Files in [dir]: thumb.jpg (192×144, the frame at 1 s), frames.bin (the JPEGs one after another), frames.idx
 * (uint32 LE: each frame's start, then the file's length).
 */
class VideoExtractor(private val channel: MethodChannel, private val store: File) : MethodChannel.MethodCallHandler {
    private val main = Handler(Looper.getMainLooper())
    private val cancelled = ConcurrentHashMap<String, Boolean>()

    override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
        when (call.method) {
            "probe" -> Thread {
                val r = try { probe(call.argument<String>("path")!!) } catch (e: Exception) { null }
                main.post { if (r == null) result.error("format", null, null) else result.success(r) }
            }.start()
            "extract" -> {
                val job = call.argument<String>("job")!!
                cancelled.remove(job)
                Thread {
                    val (ok, value) = try {
                        Pair(true, extract(job, call.argument<String>("src")!!, File(call.argument<String>("dir")!!)))
                    } catch (e: Cancelled) {
                        Pair(false, "cancelled")
                    } catch (e: java.io.IOException) {
                        Pair(false, if ((e.message ?: "").contains("ENOSPC") || (e.message ?: "").contains("space")) "full" else "format")
                    } catch (e: Exception) {
                        Pair(false, "format")
                    }
                    cancelled.remove(job)
                    main.post { if (ok) result.success(value) else result.error(value as String, null, null) }
                }.start()
            }
            "cancel" -> { cancelled[call.argument<String>("job")!!] = true; result.success(null) }
            // The phone's free space where the store is (Kho video's "Điện thoại còn trống …").
            "space" -> result.success(android.os.StatFs(store.path).availableBytes)
            else -> result.notImplemented()
        }
    }

    private class Cancelled : Exception()

    private fun open(path: String): MediaMetadataRetriever {
        val r = MediaMetadataRetriever()
        r.setDataSource(path)
        if (r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_HAS_VIDEO) != "yes") {
            r.release()
            throw IllegalArgumentException("no video track")
        }
        return r
    }

    private fun probe(path: String): Map<String, Int> {
        val r = open(path)
        try {
            val dur = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)?.toIntOrNull() ?: 0
            val w = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_WIDTH)?.toIntOrNull() ?: 0
            val h = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_HEIGHT)?.toIntOrNull() ?: 0
            if (dur <= 0 || w <= 0 || h <= 0) throw IllegalArgumentException("no duration")
            return mapOf("durationMs" to dur, "width" to w, "height" to h)
        } finally {
            r.release()
        }
    }

    // A frame fitted into w×h on black (XP's player letterboxes), with a smoothing filter.
    private val paint = Paint(Paint.FILTER_BITMAP_FLAG or Paint.ANTI_ALIAS_FLAG or Paint.DITHER_FLAG)
    private fun fit(src: Bitmap, w: Int, h: Int): Bitmap {
        val out = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val c = Canvas(out)
        c.drawColor(Color.BLACK)
        val k = minOf(w.toFloat() / src.width, h.toFloat() / src.height)
        val dw = (src.width * k).toInt().coerceAtLeast(1)
        val dh = (src.height * k).toInt().coerceAtLeast(1)
        val dx = (w - dw) / 2
        val dy = (h - dh) / 2
        // Two steps when the source is much bigger: one filtered step alone aliases (shimmering edges at 160 px).
        val step = if (src.width > dw * 3) Bitmap.createScaledBitmap(src, dw * 2, dh * 2, true) else src
        c.drawBitmap(step, Rect(0, 0, step.width, step.height), Rect(dx, dy, dx + dw, dy + dh), paint)
        if (step !== src) step.recycle()
        return out
    }

    // The device decodes baseline JPEG ≤ 10 KB fastest when small: quality 72, lowered until it is ≤ 4 KB (rarely).
    private val jpeg = ByteArrayOutputStream(8192)
    private fun encode(b: Bitmap): ByteArray {
        var q = 72
        while (true) {
            jpeg.reset()
            b.compress(Bitmap.CompressFormat.JPEG, q, jpeg)
            if (jpeg.size() <= 4096 || q <= 40) return jpeg.toByteArray()
            q -= 8
        }
    }

    private fun extract(job: String, srcPath: String, dir: File): Map<String, Long> {
        val r = open(srcPath)
        dir.mkdirs()
        try {
            val dur = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)?.toLongOrNull() ?: 0L
            if (dur <= 0) throw IllegalArgumentException("no duration")
            val n = ((dur + 99) / 100).toInt()                    // 10 a second (R-VD-3)
            // Thumbnail: the frame at 1 s (or the first), 192×144.
            (r.getFrameAtTime(minOf(1_000_000L, dur * 500L), MediaMetadataRetriever.OPTION_CLOSEST_SYNC)
                ?: r.frameAtTime)?.let { f ->
                val t = fit(f, 192, 144)
                FileOutputStream(File(dir, "thumb.jpg")).use { t.compress(Bitmap.CompressFormat.JPEG, 85, it) }
                t.recycle()
                f.recycle()
            }
            val bin = DataOutputStream(BufferedOutputStream(FileOutputStream(File(dir, "frames.bin")), 64 * 1024))
            val idx = ByteBuffer.allocate(4 * (n + 1)).order(ByteOrder.LITTLE_ENDIAN)
            var at = 0L
            var lastPct = -1
            val total = if (Build.VERSION.SDK_INT >= 28)
                r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_FRAME_COUNT)?.toIntOrNull() ?: 0 else 0
            fun put(f: Bitmap?, k: Int) {
                val small = if (f != null) fit(f, 160, 120) else Bitmap.createBitmap(160, 120, Bitmap.Config.ARGB_8888)
                val data = encode(small)
                small.recycle()
                idx.putInt(at.toInt())
                bin.write(data)
                at += data.size
                val pct = (k + 1) * 100 / n
                if (pct != lastPct) {
                    lastPct = pct
                    main.post { channel.invokeMethod("progress", mapOf("job" to job, "pct" to pct)) }
                }
                if (cancelled[job] == true) throw Cancelled()
            }
            if (Build.VERSION.SDK_INT >= 28 && total > 0) {
                // Sequential decode: each source frame once (fast); output frame k = source frame at k × 100 ms.
                val srcFps = total * 1000.0 / dur
                val params = MediaMetadataRetriever.BitmapParams().apply { preferredConfig = Bitmap.Config.RGB_565 }
                var k = 0
                var next = 0
                while (k < n) {
                    val want = minOf((k * 0.1 * srcFps).toInt(), total - 1)
                    // A batch of source frames up to the next few wanted ones (≤ 12 bitmaps alive).
                    val end = minOf(total - 1, want + 11)
                    if (want >= next) {
                        val batch = r.getFramesAtIndex(want, end - want + 1, params)
                        var kk = k
                        while (kk < n) {
                            val w = minOf((kk * 0.1 * srcFps).toInt(), total - 1)
                            if (w > end) break
                            put(batch[w - want], kk)
                            kk++
                        }
                        for (b in batch) b.recycle()
                        next = end + 1
                        k = kk
                    } else {
                        put(r.getFrameAtTime(k * 100_000L, MediaMetadataRetriever.OPTION_CLOSEST), k)
                        k++
                    }
                }
            } else {
                for (k in 0 until n) {
                    val f = r.getFrameAtTime(k * 100_000L, MediaMetadataRetriever.OPTION_CLOSEST)
                    put(f, k)
                    f?.recycle()
                }
            }
            bin.close()
            idx.putInt(at.toInt())
            FileOutputStream(File(dir, "frames.idx")).use { it.write(idx.array()) }
            return mapOf("frames" to n.toLong(), "bytes" to at)
        } finally {
            r.release()
        }
    }
}
