package com.huawei.cleaner

import android.animation.*
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.view.animation.AccelerateDecelerateInterpolator
import android.view.animation.OvershootInterpolator
import android.widget.*
import androidx.appcompat.app.AppCompatActivity
import androidx.cardview.widget.CardView
import com.huawei.cleaner.ui.CircleScoreView
import kotlinx.coroutines.*

class MainActivity : AppCompatActivity() {

    private lateinit var circleScore: CircleScoreView
    private lateinit var tvScoreValue: TextView
    private lateinit var tvScoreStatus: TextView
    private lateinit var tvMemoryPercent: TextView
    private lateinit var tvStoragePercent: TextView
    private lateinit var tvCpuTemp: TextView
    private lateinit var tvProcessCount: TextView
    private lateinit var tvCacheSize: TextView
    private lateinit var tvCoolStatus: TextView
    private lateinit var pbMemory: ProgressBar
    private lateinit var pbStorage: ProgressBar
    private lateinit var btnOptimize: FrameLayout
    private lateinit var btnKillProcesses: TextView
    private lateinit var cardCleanCache: CardView
    private lateinit var cardCoolDown: CardView

    private val engine = CleanerEngine(this)
    private val scope = CoroutineScope(Dispatchers.Main + SupervisorJob())
    private lateinit var buttonPulseAnimator: ValueAnimator
    private var isOptimizing = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        initViews()
        initAnimations()
        scanDevice()
    }

    private fun initViews() {
        circleScore = findViewById(R.id.circleScore)
        tvScoreValue = findViewById(R.id.tvScoreValue)
        tvScoreStatus = findViewById(R.id.tvScoreStatus)
        tvMemoryPercent = findViewById(R.id.tvMemoryPercent)
        tvStoragePercent = findViewById(R.id.tvStoragePercent)
        tvCpuTemp = findViewById(R.id.tvCpuTemp)
        tvProcessCount = findViewById(R.id.tvProcessCount)
        tvCacheSize = findViewById(R.id.tvCacheSize)
        tvCoolStatus = findViewById(R.id.tvCoolStatus)
        pbMemory = findViewById(R.id.pbMemory)
        pbStorage = findViewById(R.id.pbStorage)
        btnOptimize = findViewById(R.id.btnOptimize)
        btnKillProcesses = findViewById(R.id.btnKillProcesses)
        cardCleanCache = findViewById(R.id.cardCleanCache)
        cardCoolDown = findViewById(R.id.cardCoolDown)

        btnOptimize.setOnClickListener { performOneClickOptimize() }
        btnKillProcesses.setOnClickListener { killBackgroundProcesses() }
        cardCleanCache.setOnClickListener { cleanCache() }
        cardCoolDown.setOnClickListener { coolDown() }
    }

    private fun initAnimations() {
        // Pulse animation for optimize button
        buttonPulseAnimator = ValueAnimator.ofFloat(1f, 1.08f, 1f).apply {
            duration = 2000
            repeatCount = ValueAnimator.INFINITE
            repeatMode = ValueAnimator.RESTART
            interpolator = AccelerateDecelerateInterpolator()
            addUpdateListener {
                val scale = it.animatedValue as Float
                btnOptimize.scaleX = scale
                btnOptimize.scaleY = scale
            }
        }
        buttonPulseAnimator.start()
    }

    private fun scanDevice() {
        tvScoreStatus.text = "正在扫描…"
        scope.launch {
            try {
                val stats = engine.scanDevice()
                updateUI(stats)
            } catch (e: Exception) {
                tvScoreStatus.text = "扫描失败"
            }
        }
    }

    private fun updateUI(stats: DeviceStats) {
        val score = engine.calculateScore(stats)

        // Animate score
        circleScore.setScore(score.toFloat(), true)
        animateTextChange(tvScoreValue, "$score")

        when {
            score >= 80 -> {
                tvScoreStatus.text = "手机状态良好"
                tvScoreStatus.setTextColor(Color.parseColor("#3FB950"))
            }
            score >= 60 -> {
                tvScoreStatus.text = "建议优化"
                tvScoreStatus.setTextColor(Color.parseColor("#D29922"))
            }
            else -> {
                tvScoreStatus.text = "需要立即优化"
                tvScoreStatus.setTextColor(Color.parseColor("#F85149"))
            }
        }

        // Memory
        animateTextChange(tvMemoryPercent, "${stats.memoryPercent}%")
        animateProgress(pbMemory, stats.memoryPercent)

        // Storage
        animateTextChange(tvStoragePercent, "${stats.storagePercent}%")
        animateProgress(pbStorage, stats.storagePercent)

        // CPU Temp
        val tempText = String.format("%.1f°C", stats.cpuTemp)
        animateTextChange(tvCpuTemp, tempText)
        when {
            stats.cpuTemp < 40 -> tvCpuTemp.setTextColor(Color.parseColor("#3FB950"))
            stats.cpuTemp < 50 -> tvCpuTemp.setTextColor(Color.parseColor("#D29922"))
            else -> tvCpuTemp.setTextColor(Color.parseColor("#F85149"))
        }

        // Background processes
        tvProcessCount.text = "${stats.backgroundProcesses} 个后台进程运行中"

        // Cache size
        tvCacheSize.text = formatSize(stats.cacheSize)

        // Cool status
        tvCoolStatus.text = if (stats.cpuTemp > 45) "需要降温" else "温度正常"
    }

    private fun performOneClickOptimize() {
        if (isOptimizing) return
        isOptimizing = true

        buttonPulseAnimator.cancel()

        // Rotation animation for optimize button
        btnOptimize.animate()
            .rotation(360f)
            .setDuration(800)
            .setInterpolator(AccelerateDecelerateInterpolator())
            .withEndAction {
                btnOptimize.rotation = 0f
                buttonPulseAnimator.start()
            }
            .start()

        tvScoreStatus.text = "正在优化…"
        tvScoreStatus.setTextColor(Color.parseColor("#4FC3F7"))

        scope.launch {
            try {
                // Step 1: Clean cache
                delay(600)
                val cacheCleaned = engine.cleanCache()
                Toast.makeText(this@MainActivity, "已清理缓存: ${formatSize(cacheCleaned)}", Toast.LENGTH_SHORT).show()

                // Step 2: Kill background processes
                delay(400)
                val killed = engine.killBackgroundProcesses()
                Toast.makeText(this@MainActivity, "已关闭 $killed 个后台进程", Toast.LENGTH_SHORT).show()

                // Step 3: Re-scan
                delay(600)
                val stats = engine.scanDevice()
                updateUI(stats)

                // Done animation
                tvScoreStatus.text = "优化完成"
                tvScoreStatus.setTextColor(Color.parseColor("#3FB950"))

                // Bounce animation on score
                circleScore.animate()
                    .scaleX(1.1f)
                    .scaleY(1.1f)
                    .setDuration(200)
                    .setInterpolator(OvershootInterpolator(2f))
                    .withEndAction {
                        circleScore.animate()
                            .scaleX(1f)
                            .scaleY(1f)
                            .setDuration(300)
                            .start()
                    }
                    .start()

                isOptimizing = false
            } catch (e: Exception) {
                tvScoreStatus.text = "优化失败"
                tvScoreStatus.setTextColor(Color.parseColor("#F85149"))
                isOptimizing = false
            }
        }
    }

    private fun killBackgroundProcesses() {
        tvProcessCount.text = "正在关闭后台进程…"
        scope.launch {
            try {
                val killed = engine.killBackgroundProcesses()
                tvProcessCount.text = "已关闭 $killed 个进程"
                Toast.makeText(this@MainActivity, "已关闭 $killed 个后台进程", Toast.LENGTH_SHORT).show()
                delay(1000)
                scanDevice()
            } catch (e: Exception) {
                tvProcessCount.text = "操作失败"
            }
        }
    }

    private fun cleanCache() {
        tvCacheSize.text = "清理中…"
        scope.launch {
            try {
                val cleaned = engine.cleanCache()
                tvCacheSize.text = "已清理 ${formatSize(cleaned)}"
                Toast.makeText(this@MainActivity, "缓存已清理", Toast.LENGTH_SHORT).show()
                delay(1000)
                scanDevice()
            } catch (e: Exception) {
                tvCacheSize.text = "清理失败"
            }
        }
    }

    private fun coolDown() {
        tvCoolStatus.text = "降温中…"
        scope.launch {
            try {
                val killed = engine.killBackgroundProcesses()
                Toast.makeText(this@MainActivity, "已关闭 $killed 个进程，手机正在降温", Toast.LENGTH_SHORT).show()
                delay(800)
                scanDevice()
                tvCoolStatus.text = "降温完成"
                Handler(Looper.getMainLooper()).postDelayed({
                    scanDevice()
                }, 2000)
            } catch (e: Exception) {
                tvCoolStatus.text = "降温失败"
            }
        }
    }

    private fun animateTextChange(textView: TextView, newText: String) {
        textView.animate()
            .alpha(0f)
            .setDuration(150)
            .withEndAction {
                textView.text = newText
                textView.animate()
                    .alpha(1f)
                    .setDuration(300)
                    .start()
            }
            .start()
    }

    private fun animateProgress(progressBar: ProgressBar, target: Int) {
        ValueAnimator.ofInt(progressBar.progress, target).apply {
            duration = 800
            interpolator = AccelerateDecelerateInterpolator()
            addUpdateListener {
                progressBar.progress = it.animatedValue as Int
            }
            start()
        }
    }

    private fun formatSize(bytes: Long): String {
        return when {
            bytes >= 1024 * 1024 * 1024 -> String.format("%.1f GB", bytes / (1024.0 * 1024 * 1024))
            bytes >= 1024 * 1024 -> String.format("%.1f MB", bytes / (1024.0 * 1024))
            bytes >= 1024 -> String.format("%.1f KB", bytes / 1024.0)
            else -> "$bytes B"
        }
    }

    override fun onDestroy() {
        scope.cancel()
        buttonPulseAnimator.cancel()
        super.onDestroy()
    }
}