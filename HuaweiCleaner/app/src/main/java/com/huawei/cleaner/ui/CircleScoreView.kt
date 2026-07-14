package com.huawei.cleaner.ui

import android.animation.ValueAnimator
import android.content.Context
import android.graphics.*
import android.util.AttributeSet
import android.view.View
import android.view.animation.DecelerateInterpolator
import kotlin.math.min

class CircleScoreView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
    defStyleAttr: Int = 0
) : View(context, attrs, defStyleAttr) {

    private var score = 0f
    private var displayScore = 0f
    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 12f
        color = Color.parseColor("#2A2F38")
        strokeCap = Paint.Cap.ROUND
    }
    private val progressPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 12f
        strokeCap = Paint.Cap.ROUND
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textSize = 48f
        textAlign = Paint.Align.CENTER
        isFakeBoldText = true
    }
    private val gradientColors = intArrayOf(
        Color.parseColor("#1A73E8"),
        Color.parseColor("#6C3CFC"),
        Color.parseColor("#4FC3F7")
    )
    private var animator: ValueAnimator? = null

    fun setScore(value: Float, animate: Boolean = true) {
        score = value.coerceIn(0f, 100f)
        if (animate) {
            animateScore()
        } else {
            displayScore = score
            invalidate()
        }
    }

    private fun animateScore() {
        animator?.cancel()
        animator = ValueAnimator.ofFloat(displayScore, score).apply {
            duration = 1200
            interpolator = DecelerateInterpolator(2f)
            addUpdateListener {
                displayScore = it.animatedValue as Float
                invalidate()
            }
            start()
        }
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val centerX = width / 2f
        val centerY = height / 2f
        val radius = min(centerX, centerY) - 16f

        val oval = RectF(centerX - radius, centerY - radius, centerX + radius, centerY + radius)

        // Background arc
        canvas.drawArc(oval, 135f, 270f, false, bgPaint)

        // Progress arc
        val sweepAngle = 270f * (displayScore / 100f)
        progressPaint.shader = SweepGradient(centerX, centerY, gradientColors, null)
        canvas.drawArc(oval, 135f, sweepAngle, false, progressPaint)

        // Score text
        val scoreInt = displayScore.toInt()
        canvas.drawText(scoreInt.toString(), centerX, centerY + 16f, textPaint)
    }

    override fun onDetachedFromWindow() {
        super.onDetachedFromWindow()
        animator?.cancel()
    }
}