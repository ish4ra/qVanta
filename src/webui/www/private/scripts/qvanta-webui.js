/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

"use strict";

window.qBittorrent ??= {};
window.qBittorrent.QVantaUI ??= (() => {
    const STORAGE_KEY = "qvanta_webui_theme";

    const PRESETS = [
        { id: "auto", name: "Auto System Light / Dark", dark: null, canvas: "#191919", accent: "#52C3AF", desc: "Follow OS or WebUI light/dark preference" },
        { id: "vanta-slate-dark", name: "Vanta Slate Dark", dark: true, canvas: "#121212", accent: "#52C3AF", desc: "Neutral charcoal cards with Horizon teal" },
        { id: "vanta-slate-light", name: "Vanta Slate Light", dark: false, canvas: "#FBFAF8", accent: "#1F766D", desc: "Warm alabaster surfaces with deep teal" },
        { id: "obsidian-pine-dark", name: "Obsidian Pine Dark", dark: true, canvas: "#101715", accent: "#4D92CD", desc: "Deep pine charcoal with sky blue" },
        { id: "warm-parchment-light", name: "Warm Parchment Light", dark: false, canvas: "#F5F1E9", accent: "#2B6EA9", desc: "Warm paper parchment with slate blue" },
        { id: "vanta-oled", name: "Vanta OLED", dark: true, canvas: "#000000", accent: "#22D399", desc: "True black OLED canvas with emerald glow" },
        { id: "vanta-noir", name: "Vanta Noir", dark: true, canvas: "#0C0D10", accent: "#AEB7C4", desc: "Stealth monochrome obsidian surfaces" },
        { id: "macos-tahoe-dark", name: "macOS Tahoe Dark", dark: true, canvas: "#1C1C1E", accent: "#1F8BFF", desc: "Native macOS dark slate with Tahoe blue" },
        { id: "macos-tahoe-light", name: "macOS Tahoe Light", dark: false, canvas: "#FFFFFF", accent: "#007AFF", desc: "Clean macOS light surfaces with Tahoe blue" },
        { id: "catppuccin-mocha", name: "Catppuccin Mocha", dark: true, canvas: "#1E1E2E", accent: "#CBA6F7", desc: "Soothing pastel mocha dark palette" },
        { id: "catppuccin-latte", name: "Catppuccin Latte", dark: false, canvas: "#EFF1F5", accent: "#8839EF", desc: "Crisp pastel latte light palette" },
        { id: "nord", name: "Nord", dark: true, canvas: "#2E3440", accent: "#88C0D0", desc: "Arctic bluish slate with frost cyan" },
        { id: "tokyo-night", name: "Tokyo Night", dark: true, canvas: "#1A1B26", accent: "#7AA2F7", desc: "Midnight indigo with neon periwinkle" },
        { id: "dracula", name: "Dracula", dark: true, canvas: "#282A36", accent: "#BD93F9", desc: "Classic purple-accent vampire dark theme" },
        { id: "gruvbox-dark", name: "Gruvbox Dark", dark: true, canvas: "#282828", accent: "#FABD2F", desc: "Retro groove warm charcoal and amber" },
        { id: "gruvbox-light", name: "Gruvbox Light", dark: false, canvas: "#FBF1C7", accent: "#AF3A03", desc: "Retro groove warm cream and rust" },
    ];

    let backdropEl = null;
    let inputEl = null;
    let listEl = null;
    let countEl = null;
    let themeSelectEl = null;
    let filteredItems = [];
    let selectedIndex = 0;

    const getStoredThemeId = () => {
        try {
            const saved = window.localStorage.getItem(STORAGE_KEY);
            if (saved && PRESETS.some((preset) => (preset.id === saved)))
                return saved;
        }
        catch {
            // Storage may be unavailable in restricted contexts
        }
        return "auto";
    };

    const applyTheme = (themeId) => {
        const preset = PRESETS.find((entry) => (entry.id === themeId)) ?? PRESETS[0];
        const root = document.documentElement;

        if (preset.id === "auto") {
            delete root.dataset.qvantaTheme;
            if (window.qBittorrent?.ColorScheme?.update)
                window.qBittorrent.ColorScheme.update();
        }
        else {
            root.dataset.qvantaTheme = preset.id;
            root.classList.toggle("dark", Boolean(preset.dark));
        }

        try {
            window.localStorage.setItem(STORAGE_KEY, preset.id);
        }
        catch {
            // Ignore storage quota / privacy mode errors
        }

        if (themeSelectEl && (themeSelectEl.value !== preset.id))
            themeSelectEl.value = preset.id;
    };

    const clickIfPresent = (selector) => {
        const el = document.querySelector(selector);
        if (el)
            el.click();
    };

    const buildCommands = () => {
        const commands = [{
                id: "action:add-link",
                title: "Add Magnet / Torrent Link",
                subtitle: "Download from magnet URI or HTTP(S) torrent URL",
                category: "Action",
                keywords: "magnet link url download",
                execute: () => clickIfPresent("#downloadLink"),
            },
            {
                id: "action:start-all",
                title: "Start All Torrents",
                subtitle: "Start every torrent in the list",
                category: "Action",
                keywords: "resume start all",
                execute: () => clickIfPresent("#startAllLink"),
            },
            {
                id: "action:stop-all",
                title: "Stop All Torrents",
                subtitle: "Stop every torrent in the list",
                category: "Action",
                keywords: "pause stop all",
                execute: () => clickIfPresent("#stopAllLink"),
            },
            {
                id: "action:resume-session",
                title: "Resume Session",
                subtitle: "Resume BitTorrent session globally",
                category: "Action",
                keywords: "resume session",
                execute: () => clickIfPresent("#resumeSessionLink"),
            },
            {
                id: "action:pause-session",
                title: "Pause Session",
                subtitle: "Pause BitTorrent session globally",
                category: "Action",
                keywords: "pause session",
                execute: () => clickIfPresent("#pauseSessionLink"),
            },
            {
                id: "action:options",
                title: "Open WebUI Options",
                subtitle: "Configure qVanta settings and preferences",
                category: "Action",
                keywords: "preferences settings config",
                execute: () => clickIfPresent("#preferencesLink"),
            },
            {
                id: "action:statistics",
                title: "Show Transfer Statistics",
                subtitle: "Inspect all-time ratio and session telemetry",
                category: "Action",
                keywords: "stats ratio telemetry",
                execute: () => clickIfPresent("#StatisticsLink"),
            },
            {
                id: "action:creator",
                title: "Create New Torrent",
                subtitle: "Open the Torrent Creator dialog",
                category: "Action",
                keywords: "make build creator",
                execute: () => clickIfPresent("#torrentCreatorLink"),
            },
            {
                id: "action:tab-transfers",
                title: "Switch to Transfers Tab",
                subtitle: "View active torrents and transfer queue",
                category: "View",
                keywords: "transfers list tab",
                execute: () => clickIfPresent("#transfersTabLink a"),
            },
            {
                id: "action:tab-search",
                title: "Switch to Search Tab",
                subtitle: "Search across configured torrent plugins",
                category: "View",
                keywords: "search plugins tab",
                execute: () => clickIfPresent("#searchTabLink a"),
            },
            {
                id: "action:tab-rss",
                title: "Switch to RSS Tab",
                subtitle: "View RSS feeds and auto-download rules",
                category: "View",
                keywords: "rss feeds tab",
                execute: () => clickIfPresent("#rssTabLink a"),
            },
            {
                id: "action:tab-log",
                title: "Switch to Execution Log",
                subtitle: "Inspect live BitTorrent engine logs",
                category: "View",
                keywords: "log execution tab",
                execute: () => clickIfPresent("#logTabLink a"),
            },
            {
                id: "support:github-sponsors",
                title: "Support qVanta on GitHub Sponsors",
                subtitle: "github.com/sponsors/ish4ra",
                category: "Support",
                keywords: "donate sponsor support github",
                canvas: "#EA4AAA",
                accent: "#FFFFFF",
                execute: () => window.open("https://github.com/sponsors/ish4ra", "_blank", "noopener,noreferrer"),
            },
            {
                id: "support:kofi",
                title: "Support qVanta on Ko-fi",
                subtitle: "ko-fi.com/ish4ra",
                category: "Support",
                keywords: "donate coffee tip ko-fi kofi",
                canvas: "#29ABE0",
                accent: "#FFFFFF",
                execute: () => window.open("https://ko-fi.com/ish4ra", "_blank", "noopener,noreferrer"),
            },
            {
                id: "support:patreon",
                title: "Support qVanta on Patreon",
                subtitle: "patreon.com/c/ish4ra",
                category: "Support",
                keywords: "donate patreon membership support",
                canvas: "#FF424D",
                accent: "#FFFFFF",
                execute: () => window.open("https://www.patreon.com/c/ish4ra", "_blank", "noopener,noreferrer"),
            },
        ];

        for (const preset of PRESETS) {
            commands.push({
                id: `theme:${preset.id}`,
                title: `Theme: ${preset.name}`,
                subtitle: preset.desc,
                category: "Theme",
                keywords: `${preset.id} ${preset.dark === false ? "light" : "dark"} color palette`,
                canvas: preset.canvas,
                accent: preset.accent,
                execute: () => applyTheme(preset.id),
            });
        }

        return commands;
    };

    const scoreItem = (query, item) => {
        const trimmed = query.trim().toLowerCase();
        if (!trimmed)
            return 1;

        const tokens = trimmed.split(/\s+/);
        const title = item.title.toLowerCase();
        const haystack = `${title} ${item.subtitle.toLowerCase()} ${item.category.toLowerCase()} ${(item.keywords ?? "").toLowerCase()}`;

        let total = 0;
        for (const token of tokens) {
            if (title.startsWith(token))
                total += 200;
            else if (title.includes(token))
                total += 120;
            else if (haystack.includes(token))
                total += 60;
            else
                return -1;
        }
        return total;
    };

    const closePalette = () => {
        if (backdropEl)
            backdropEl.classList.add("is-hidden");
    };

    const executeSelected = () => {
        const chosen = filteredItems[selectedIndex];
        if (!chosen)
            return;
        closePalette();
        if (typeof chosen.execute === "function")
            chosen.execute();
    };

    const renderList = () => {
        if (!listEl || !countEl)
            return;

        listEl.replaceChildren();
        if (filteredItems.length === 0) {
            const emptyDiv = document.createElement("div");
            emptyDiv.className = "qvanta-palette-empty";
            emptyDiv.textContent = "No matching commands or themes.";
            listEl.appendChild(emptyDiv);
            countEl.textContent = "0 items";
            return;
        }

        for (const [index, item] of filteredItems.entries()) {
            const rowBtn = document.createElement("button");
            rowBtn.type = "button";
            rowBtn.className = (index === selectedIndex) ? "qvanta-palette-row is-selected" : "qvanta-palette-row";

            const swatch = document.createElement("span");
            swatch.className = "qvanta-palette-swatch";
            swatch.style.backgroundColor = item.canvas ?? "var(--color-accent-blue)";
            if (item.accent) {
                const inner = document.createElement("span");
                inner.className = "qvanta-palette-swatch-inner";
                inner.style.backgroundColor = item.accent;
                swatch.appendChild(inner);
            }
            rowBtn.appendChild(swatch);

            const textCol = document.createElement("span");
            textCol.className = "qvanta-palette-text";
            const titleSpan = document.createElement("span");
            titleSpan.className = "qvanta-palette-title";
            titleSpan.textContent = item.title;
            const subSpan = document.createElement("span");
            subSpan.className = "qvanta-palette-sub";
            subSpan.textContent = item.subtitle;
            textCol.appendChild(titleSpan);
            textCol.appendChild(subSpan);
            rowBtn.appendChild(textCol);

            const pill = document.createElement("span");
            pill.className = "qvanta-palette-pill";
            pill.textContent = item.category;
            rowBtn.appendChild(pill);

            rowBtn.addEventListener("click", (_event) => {
                selectedIndex = index;
                executeSelected();
            });
            listEl.appendChild(rowBtn);
        }

        countEl.textContent = `${filteredItems.length} item${filteredItems.length === 1 ? "" : "s"}`;
        const activeEl = listEl.children[selectedIndex];
        if (activeEl && (typeof activeEl.scrollIntoView === "function"))
            activeEl.scrollIntoView({ block: "nearest" });
    };

    const filterCommands = (query) => {
        const all = buildCommands();
        const scored = [];
        for (const item of all) {
            const score = scoreItem(query, item);
            if (score >= 0)
                scored.push({ item, score });
        }
        if (query.trim())
            scored.sort((a, b) => (b.score - a.score));

        filteredItems = scored.map((entry) => entry.item);
        selectedIndex = 0;
        renderList();
    };

    const ensurePaletteDom = () => {
        if (backdropEl)
            return;

        backdropEl = document.createElement("div");
        backdropEl.id = "qvantaWebPaletteBackdrop";
        backdropEl.className = "is-hidden";

        const card = document.createElement("div");
        card.id = "qvantaWebPaletteCard";
        card.setAttribute("role", "dialog");
        card.setAttribute("aria-modal", "true");
        card.setAttribute("aria-label", "qVanta Command Palette");

        const header = document.createElement("div");
        header.className = "qvanta-palette-header";

        inputEl = document.createElement("input");
        inputEl.id = "qvantaWebPaletteInput";
        inputEl.type = "search";
        inputEl.placeholder = "Search commands, 15 live themes, views, or support...";
        inputEl.autocomplete = "off";
        inputEl.addEventListener("input", (_event) => {
            filterCommands(inputEl.value);
        });
        inputEl.addEventListener("keydown", (event) => {
            if (event.key === "ArrowDown") {
                event.preventDefault();
                if (filteredItems.length > 0) {
                    selectedIndex = (selectedIndex + 1) % filteredItems.length;
                    renderList();
                }
            }
            else if (event.key === "ArrowUp") {
                event.preventDefault();
                if (filteredItems.length > 0) {
                    selectedIndex = (selectedIndex - 1 + filteredItems.length) % filteredItems.length;
                    renderList();
                }
            }
            else if (event.key === "Enter") {
                event.preventDefault();
                executeSelected();
            }
            else if (event.key === "Escape") {
                event.preventDefault();
                closePalette();
            }
        });
        header.appendChild(inputEl);

        const escBadge = document.createElement("span");
        escBadge.className = "qvanta-palette-esc";
        escBadge.textContent = "ESC";
        header.appendChild(escBadge);
        card.appendChild(header);

        listEl = document.createElement("div");
        listEl.id = "qvantaWebPaletteList";
        card.appendChild(listEl);

        const footer = document.createElement("div");
        footer.className = "qvanta-palette-footer";
        const hintSpan = document.createElement("span");
        hintSpan.textContent = "↑↓ Navigate · ↵ Run · Esc Close";
        countEl = document.createElement("span");
        footer.appendChild(hintSpan);
        footer.appendChild(countEl);
        card.appendChild(footer);

        backdropEl.appendChild(card);
        backdropEl.addEventListener("click", (event) => {
            if (event.target === backdropEl)
                closePalette();
        });
        document.body.appendChild(backdropEl);
    };

    const openPalette = () => {
        ensurePaletteDom();
        backdropEl.classList.remove("is-hidden");
        inputEl.value = "";
        filterCommands("");
        inputEl.focus();
    };

    const init = () => {
        themeSelectEl = document.getElementById("qvantaThemeSelect");
        if (themeSelectEl) {
            themeSelectEl.replaceChildren();
            for (const preset of PRESETS) {
                const opt = document.createElement("option");
                opt.value = preset.id;
                opt.textContent = preset.name;
                themeSelectEl.appendChild(opt);
            }
            themeSelectEl.addEventListener("change", (event) => {
                applyTheme(event.target.value);
            });
        }

        const cmdBtn = document.getElementById("qvantaCmdBtn");
        if (cmdBtn) {
            const isMac = /mac|iphone|ipad/i.test(navigator.platform ?? "");
            cmdBtn.textContent = isMac ? "⌘K" : "Ctrl+K";
            cmdBtn.addEventListener("click", (_event) => openPalette());
        }

        applyTheme(getStoredThemeId());

        document.addEventListener("keydown", (event) => {
            if ((event.ctrlKey || event.metaKey) && !event.altKey && (event.key.toLowerCase() === "k")) {
                event.preventDefault();
                if (backdropEl && !backdropEl.classList.contains("is-hidden"))
                    closePalette();
                else
                    openPalette();
            }
        });
    };

    if (document.readyState === "loading")
        document.addEventListener("DOMContentLoaded", (_event) => init());
    else
        init();

    const presets = PRESETS;

    return {
        applyTheme,
        openPalette,
        closePalette,
        presets,
    };
})();
Object.freeze(window.qBittorrent.QVantaUI);
