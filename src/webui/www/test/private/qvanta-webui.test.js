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

import { expect, test } from "vitest";

import "../../private/scripts/qvanta-webui.js";

test("qVanta WebUI exposes Auto plus all 15 built-in themes", () => {
    const ui = window.qBittorrent.QVantaUI;
    expect(ui).toBeDefined();
    expect(ui.presets.length).toBe(16);

    const ids = ui.presets.map((entry) => entry.id);
    expect(ids).toContain("auto");
    expect(ids).toContain("vanta-slate-dark");
    expect(ids).toContain("vanta-slate-light");
    expect(ids).toContain("vanta-oled");
    expect(ids).toContain("macos-tahoe-dark");
    expect(ids).toContain("catppuccin-mocha");
    expect(ids).toContain("gruvbox-light");
});

test("applyTheme updates root attributes, polarity, and localStorage", () => {
    const ui = window.qBittorrent.QVantaUI;
    const root = document.documentElement;

    ui.applyTheme("catppuccin-latte");
    expect(root.dataset.qvantaTheme).toBe("catppuccin-latte");
    expect(root.classList.contains("dark")).toBe(false);
    expect(window.localStorage.getItem("qvanta_webui_theme")).toBe("catppuccin-latte");

    ui.applyTheme("vanta-oled");
    expect(root.dataset.qvantaTheme).toBe("vanta-oled");
    expect(root.classList.contains("dark")).toBe(true);
    expect(window.localStorage.getItem("qvanta_webui_theme")).toBe("vanta-oled");

    ui.applyTheme("auto");
    expect(root.dataset.qvantaTheme).toBeUndefined();
    expect(window.localStorage.getItem("qvanta_webui_theme")).toBe("auto");
});

test("WebUI Command Palette opens, filters themes and support links, and closes", () => {
    const ui = window.qBittorrent.QVantaUI;
    ui.openPalette();

    const backdrop = document.getElementById("qvantaWebPaletteBackdrop");
    const input = document.getElementById("qvantaWebPaletteInput");
    const list = document.getElementById("qvantaWebPaletteList");
    expect(backdrop).not.toBeNull();
    expect(backdrop.classList.contains("is-hidden")).toBe(false);
    expect(list.children.length).toBeGreaterThan(20);

    input.value = "dracula";
    input.dispatchEvent(new Event("input"));
    expect(list.textContent).toContain("Theme: Dracula");

    input.dispatchEvent(new KeyboardEvent("keydown", { key: "Enter", bubbles: true }));
    expect(backdrop.classList.contains("is-hidden")).toBe(true);
    expect(document.documentElement.dataset.qvantaTheme).toBe("dracula");

    ui.openPalette();
    input.value = "sponsors";
    input.dispatchEvent(new Event("input"));
    expect(list.textContent).toContain("GitHub Sponsors");

    ui.closePalette();
    expect(backdrop.classList.contains("is-hidden")).toBe(true);
});
