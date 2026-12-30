.pragma library

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Shared parent-chain walks for the search-reveal registry owned by
// SettingsFlickable.

function pageFor(item) {
    let p = item ? item.parent : null;
    while (p) {
        if (typeof p.registerSearchAnchor === "function")
            return p;
        p = p.parent;
    }
    return null;
}

// Collapsible card or expandable row ancestors, nearest first. Supports both
// legacy SettingsCard (`isSettingsCard === true`) and Phosphor.Design ExpandRow
// (`expandable === true` or `typeof p.expanded === "boolean"` with `toggle`).
function cardChainFor(item) {
    const chain = [];
    let p = item ? item.parent : null;
    while (p) {
        if (p.isSettingsCard === true || (typeof p.expanded === "boolean" && typeof p.collapsed !== "boolean" && p.hasOwnProperty("expanded")))
            chain.push(p);
        p = p.parent;
    }
    return chain;
}

function isCollapsibleCard(card) {
    if (!card)
        return false;
    if (card.isSettingsCard === true)
        return card.collapsible === true;
    return typeof card.expanded === "boolean" && card.hasOwnProperty("expanded");
}

function isCardCollapsed(card) {
    if (!card)
        return false;
    if (card.isSettingsCard === true)
        return card.collapsed === true;
    return card.expanded === false;
}

function setCardCollapsed(card, collapsed) {
    if (!card)
        return;
    if (card.isSettingsCard === true)
        card.collapsed = collapsed;
    else if (typeof card.expanded === "boolean")
        card.expanded = !collapsed;
}

// Activates every ancestor tab container that exposes activateTabForItem(item)
// so a search reveal inside an inactive tab switches to that tab first.
function activateTabsFor(item) {
    let p = item ? item.parent : null;
    while (p) {
        if (typeof p.activateTabForItem === "function")
            p.activateTabForItem(item);
        p = p.parent;
    }
}

// Takes the anchor of an item that goes out of the page that has it. A page that closes too gets no call: its functions
// do not work any more.
function unregisterAnchor(registry, anchorId, item) {
    if (!registry || registry.searchAnchorsClosed === true)
        return;
    if (typeof registry.unregisterSearchAnchor === "function")
        registry.unregisterSearchAnchor(anchorId, item);
}
