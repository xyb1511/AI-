package com.huawei.cleaner

import android.app.Service
import android.content.Intent
import android.os.IBinder
import kotlinx.coroutines.*

class CleanerService : Service() {
    private val scope = CoroutineScope(Dispatchers.IO + SupervisorJob())

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        intent?.let {
            when (it.action) {
                ACTION_CLEAN_CACHE -> cleanCache()
                ACTION_KILL_PROCESSES -> killProcesses()
            }
        }
        return START_NOT_STICKY
    }

    private fun cleanCache() {
        scope.launch {
            val engine = CleanerEngine(this@CleanerService)
            engine.cleanCache()
            stopSelf()
        }
    }

    private fun killProcesses() {
        scope.launch {
            val engine = CleanerEngine(this@CleanerService)
            engine.killBackgroundProcesses()
            stopSelf()
        }
    }

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    companion object {
        const val ACTION_CLEAN_CACHE = "com.huawei.cleaner.CLEAN_CACHE"
        const val ACTION_KILL_PROCESSES = "com.huawei.cleaner.KILL_PROCESSES"
    }
}