.pragma library

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Shared Loader.onLoaded helpers for settings shell Loaders that mount pages,
// header or footer slots, and module sections.

function bindItemWidthToLoader(loader) {
    if (loader && loader.item)
        loader.item.width = Qt.binding(function () {
            return loader.width;
        });
}

function injectIfAssignable(item, propName, value) {
    if (!item || !item.hasOwnProperty(propName))
        return;
    try {
        item[propName] = value;
    } catch (e) {
        if (e instanceof TypeError && String(e.message).startsWith("Cannot assign to read-only property"))
            return;
        console.warn("injectIfAssignable: could not set", propName, "on", item, ":", e);
    }
}
