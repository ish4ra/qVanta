package io.github.ish4ra.qvanta.ui.components

import android.content.Intent
import android.net.Uri
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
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
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.OpenInNew
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

object QVantaSupportChannels {
    data class Channel(
        val id: String,
        val name: String,
        val subtitle: String,
        val url: String,
        val colorHex: Long
    )

    val all: List<Channel> = listOf(
        Channel(
            id = "github-sponsors",
            name = "GitHub Sponsors",
            subtitle = "Monthly or one-time sponsorship · github.com/sponsors/ish4ra",
            url = "https://github.com/sponsors/ish4ra",
            colorHex = 0xFFEA4AAA
        ),
        Channel(
            id = "ko-fi",
            name = "Ko-fi",
            subtitle = "Quick coffee tip · ko-fi.com/ish4ra",
            url = "https://ko-fi.com/ish4ra",
            colorHex = 0xFF29ABE0
        ),
        Channel(
            id = "patreon",
            name = "Patreon",
            subtitle = "Membership & updates · patreon.com/c/ish4ra",
            url = "https://www.patreon.com/c/ish4ra",
            colorHex = 0xFFFF424D
        )
    )
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun SupportSheet(onDismiss: () -> Unit) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    val context = LocalContext.current

    ModalBottomSheet(
        onDismissRequest = onDismiss,
        containerColor = preset.surfaceColor(),
        contentColor = preset.textPrimaryColor()
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 18.dp, vertical = 8.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Text(
                text = "Support qVanta",
                fontSize = 20.sp,
                fontWeight = FontWeight.Bold,
                color = preset.textPrimaryColor()
            )
            Text(
                text = "qVanta is 100% free, ad-free, and open source (GPL). Your support funds ongoing macOS, Windows, Linux, WebUI, and Android development.",
                fontSize = 13.sp,
                color = preset.textSecondaryColor()
            )

            Spacer(modifier = Modifier.height(4.dp))

            for (ch in QVantaSupportChannels.all) {
                val accent = Color(ch.colorHex)
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .clip(RoundedCornerShape(14.dp))
                        .background(preset.cardColor())
                        .border(1.dp, accent.copy(alpha = 0.45f), RoundedCornerShape(14.dp))
                        .clickable {
                            val intent = Intent(Intent.ACTION_VIEW, Uri.parse(ch.url))
                            runCatching { context.startActivity(intent) }
                        }
                        .padding(horizontal = 14.dp, vertical = 12.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(12.dp)
                ) {
                    Spacer(
                        modifier = Modifier
                            .size(14.dp)
                            .clip(CircleShape)
                            .background(accent)
                    )
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            text = ch.name,
                            color = preset.textPrimaryColor(),
                            fontSize = 14.5.sp,
                            fontWeight = FontWeight.SemiBold
                        )
                        Text(
                            text = ch.subtitle,
                            color = preset.textSecondaryColor(),
                            fontSize = 11.5.sp
                        )
                    }
                    Icon(
                        imageVector = Icons.Rounded.OpenInNew,
                        contentDescription = "Open",
                        tint = accent,
                        modifier = Modifier.size(18.dp)
                    )
                }
            }

            Spacer(modifier = Modifier.height(20.dp))
        }
    }
}
