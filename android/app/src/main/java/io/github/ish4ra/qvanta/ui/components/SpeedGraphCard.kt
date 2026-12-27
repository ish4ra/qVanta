package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.model.ByteFormatter
import io.github.ish4ra.qvanta.model.SpeedSample
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

/**
 * Anti-aliased monotone Bezier speed graph matching qVanta Desktop's Milestone 4 speed plot.
 */
@Composable
fun SpeedGraphCard(
    downloadSpeedBytes: Long,
    uploadSpeedBytes: Long,
    history: List<SpeedSample>,
    dhtNodes: Long,
    bannedPeersCount: Int,
    isStandalone: Boolean,
    remoteVersion: String?,
    modifier: Modifier = Modifier
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    val dlColor = preset.downloadTint()
    val ulColor = preset.uploadTint()

    Column(
        modifier = modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(16.dp))
            .background(preset.cardColor())
            .border(1.dp, preset.borderColor(), RoundedCornerShape(16.dp))
            .padding(horizontal = 14.dp, vertical = 12.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Row(horizontalArrangement = Arrangement.spacedBy(14.dp), verticalAlignment = Alignment.CenterVertically) {
                SpeedStatChip(
                    dotColor = dlColor,
                    label = "↓ ${ByteFormatter.formatSpeed(downloadSpeedBytes)}",
                    textColor = preset.textPrimaryColor()
                )
                SpeedStatChip(
                    dotColor = ulColor,
                    label = "↑ ${ByteFormatter.formatSpeed(uploadSpeedBytes)}",
                    textColor = preset.textSecondaryColor()
                )
            }
            val metaText = if (isStandalone) {
                if (bannedPeersCount > 0) "DHT $dhtNodes · $bannedPeersCount banned" else "DHT $dhtNodes"
            } else {
                remoteVersion ?: "WebUI v2"
            }
            Text(
                text = metaText,
                color = preset.textMutedColor(),
                fontSize = 11.sp,
                fontWeight = FontWeight.Medium
            )
        }

        Spacer(modifier = Modifier.height(8.dp))

        Canvas(
            modifier = Modifier
                .fillMaxWidth()
                .height(62.dp)
        ) {
            val w = size.width
            val h = size.height
            val gridColor = preset.borderColor().copy(alpha = 0.5f)
            drawLine(gridColor, Offset(0f, h * 0.33f), Offset(w, h * 0.33f), strokeWidth = 1f)
            drawLine(gridColor, Offset(0f, h * 0.66f), Offset(w, h * 0.66f), strokeWidth = 1f)

            if (history.size < 2) return@Canvas
            val maxRate = history.maxOf { maxOf(it.downloadBytesPerSec, it.uploadBytesPerSec) }
                .coerceAtLeast(1024L)
                .toFloat()

            fun drawCurve(color: Color, selector: (SpeedSample) -> Long, fillAlpha: Float) {
                val points = history.mapIndexed { idx, s ->
                    val x = (idx.toFloat() / (history.size - 1).coerceAtLeast(1)) * w
                    val norm = (selector(s).toFloat() / maxRate).coerceIn(0f, 1f)
                    val y = h - 4f - (norm * (h - 10f))
                    Offset(x, y)
                }
                val strokePath = Path().apply {
                    moveTo(points.first().x, points.first().y)
                    for (i in 0 until points.lastIndex) {
                        val p0 = points[i]
                        val p1 = points[i + 1]
                        val midX = (p0.x + p1.x) / 2f
                        cubicTo(midX, p0.y, midX, p1.y, p1.x, p1.y)
                    }
                }
                val fillPath = Path().apply {
                    addPath(strokePath)
                    lineTo(points.last().x, h)
                    lineTo(points.first().x, h)
                    close()
                }
                drawPath(
                    path = fillPath,
                    brush = Brush.verticalGradient(
                        colors = listOf(color.copy(alpha = fillAlpha), color.copy(alpha = 0f))
                    )
                )
                drawPath(
                    path = strokePath,
                    color = color,
                    style = Stroke(width = 3.2f, cap = StrokeCap.Round, join = StrokeJoin.Round)
                )
            }

            drawCurve(ulColor, { it.uploadBytesPerSec }, 0.14f)
            drawCurve(dlColor, { it.downloadBytesPerSec }, 0.24f)
        }
    }
}

@Composable
private fun SpeedStatChip(dotColor: Color, label: String, textColor: Color) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        Spacer(
            modifier = Modifier
                .size(8.dp)
                .clip(CircleShape)
                .background(dotColor)
        )
        Text(
            text = label,
            color = textColor,
            fontSize = 13.sp,
            fontWeight = FontWeight.SemiBold
        )
    }
}
