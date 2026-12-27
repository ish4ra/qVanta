package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.unit.dp
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

/**
 * Anti-aliased rounded-pill PiecesBar matching qVanta Desktop's Milestone 5 piece map.
 */
@Composable
fun PiecesBar(
    piecesCompleted: List<Boolean>,
    fallbackProgress: Float,
    modifier: Modifier = Modifier
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    val trackBg = preset.surfaceColor()
    val borderCol = preset.borderColor()
    val pieceFill = tokens.accent

    Canvas(
        modifier = modifier
            .fillMaxWidth()
            .height(14.dp)
    ) {
        val radius = CornerRadius(size.height / 2f, size.height / 2f)
        drawRoundRect(color = trackBg, cornerRadius = radius)

        if (piecesCompleted.isEmpty()) {
            val fillW = (size.width * fallbackProgress.coerceIn(0f, 1f))
            if (fillW > 1f) {
                drawRoundRect(
                    color = pieceFill,
                    topLeft = Offset.Zero,
                    size = Size(fillW, size.height),
                    cornerRadius = radius
                )
            }
        } else {
            val count = piecesCompleted.size
            val segW = size.width / count.toFloat()
            var runStart = -1
            for (i in 0..count) {
                val have = i < count && piecesCompleted[i]
                if (have && runStart < 0) {
                    runStart = i
                } else if (!have && runStart >= 0) {
                    val left = runStart * segW
                    val width = (i - runStart) * segW
                    drawRoundRect(
                        color = pieceFill,
                        topLeft = Offset(left, 1f),
                        size = Size(width.coerceAtLeast(1.5f), (size.height - 2f).coerceAtLeast(2f)),
                        cornerRadius = CornerRadius(4f, 4f)
                    )
                    runStart = -1
                }
            }
        }

        drawRoundRect(
            color = borderCol,
            cornerRadius = radius,
            style = androidx.compose.ui.graphics.drawscope.Stroke(width = 1f)
        )
    }
}
