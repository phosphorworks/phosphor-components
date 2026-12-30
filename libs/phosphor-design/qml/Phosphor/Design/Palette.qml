// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A field and the items that match it. Examples are the launcher of the shell, the list of commands
// of an app and a list from which a script lets the user select. The user types, moves with the
// arrow keys and takes the current item with Enter.
//
// `model` is the list of items that match, in the order of their rank. The owner filters it when
// `query` changes. An item is { text, description, icon, detail, keys, group, tone, marks,
// matchRanges }.
// `detail` is a second name at the right, for example the group of a command. `keys` is the
// shortcut, one entry for each key. `tone` colors the text: "muted", "accent", "success",
// "warning" or "danger". Another value, or none, keeps the color of the text. `marks` lists the
// positions (UTF-16 units) of the characters of `text` that matched the query. `matchRanges` lists
// matched ranges as [start, end] pairs or { start, length } objects. By default (`highlightQuery`
// is true), an item with no `marks` or `matchRanges` highlights the characters matching `query`.
// Multi-word queries highlight each whitespace-separated word independently in any order. Matched
// characters show underlined in the accent color.
//
// `group` puts the items in groups while the field is empty, for a user who opens the list with
// the mouse and reads it. Give the items of a group one after the other. A heading with the
// name of the group is above the first item of each group. While the user types, the list is in the
// order of the rank and has no headings.
//
// `bestMatch` is the item that is the current one while the user types, until the arrow keys or the
// pointer select another. The default is the first one. Give another when the list keeps an order of
// its own, so that Enter takes the item that the user means. A number outside the list gives the
// nearest item, so -1 is the first one. An empty field makes the first item the current one. An owner
// that sets the text itself sets `current` after it.
//
// With `marker`, the current item has a bar in the accent color at its left edge, so it shows also
// where the selection color is close to the surface.
//
// `description` tells what an item does, for a name that does not say it. The one of the current
// item is a quiet line below the list, cut with "…" when it is too long. A screen reader gets it
// with the item. The line keeps its place while the user moves over an item with no description, so
// the palette does not change its height. With no description in the list, there is no line.
//
// `footerHints` is an optional list of { keys, label } entries rendered as a quiet key-hint bar
// below the list. When empty, the footer is hidden and adds no height. The list becomes shorter
// while the user types. A search with no result is an icon. With no text, no item and no footer
// hints, the palette is the field only.
//
//   Palette {
//       model: commands.matches(query)
//       onActivated: index => commands.run(model[index])
//   }
Item {
    id: root

    property var model: []
    property alias query: field.text
    property alias placeholderText: field.placeholderText
    property int current: 0
    // The index of the item that is the current one while the user types.
    property int bestMatch: 0
    // The most rows that show. The list scrolls when it has more.
    property int rows: 8
    // A bar in the accent color at the left edge of the current item.
    property bool marker: false
    // Highlight matched query characters in item labels when an item provides no explicit marks.
    property bool highlightQuery: true
    // Optional key-hint bar below the list: array of { keys: [...], label: "..." }.
    property var footerHints: []
    // What a screen reader calls the field. Give it when the placeholder does not say what the list is.
    property string accessibleName: placeholderText

    signal activated(int index)
    signal dismissed

    function takeFocus() {
        field.forceActiveFocus();
    }

    implicitWidth: 520
    readonly property bool _nothing: model.length === 0 && query.trim() !== ""
    readonly property bool _grouped: query.trim() === "" && model.some(item => (item.group ?? "") !== "")
    readonly property int _headings: _grouped ? model.filter((item, index) => _heading(index) !== "").length : 0
    readonly property real _listHeight: Math.min(model.length * Metrics.listRowHeight + _headings * Metrics.navRowHeight, rows * Metrics.listRowHeight)
    readonly property bool _describes: model.some(item => (item.description ?? "") !== "")
    readonly property real _descriptionReserve: _describes ? Metrics.gap + Metrics.lineLabel : 0
    readonly property var _footerHints: footerHints && footerHints.length > 0 ? Array.from(footerHints) : []
    readonly property bool _hasFooter: _footerHints.length > 0
    readonly property real _footerReserve: _hasFooter ? Metrics.gap + footer.implicitHeight : 0
    readonly property var _queryWords: _buildQueryWords(query, highlightQuery)

    function _hintKeys(hint): var {
        const raw = hint?.keys;
        if (!raw)
            return [];
        if (Array.isArray(raw))
            return raw.map(k => String(k)).filter(k => k !== "");
        if (typeof raw === "string")
            return raw === "" ? [] : [raw];
        if (raw.length !== undefined)
            return Array.from(raw).map(k => String(k)).filter(k => k !== "");
        return [];
    }

    // Returns 2 when index `i` starts a valid UTF-16 surrogate pair, otherwise 1.
    function _codePointSize(s: string, i: int): int {
        const hi = s.charCodeAt(i);
        return hi >= 0xD800 && hi <= 0xDBFF && i + 1 < s.length && s.charCodeAt(i + 1) >= 0xDC00 && s.charCodeAt(i + 1) <= 0xDFFF ? 2 : 1;
    }

    function _isCombiningMark(code: int): bool {
        return (code >= 0x0300 && code <= 0x036F) || (code >= 0x1AB0 && code <= 0x1AFF) || (code >= 0x1DC0 && code <= 0x1DFF) || (code >= 0x20D0 && code <= 0x20FF) || (code >= 0xFE20 && code <= 0xFE2F);
    }

    // Case-folds `s` and normalizes Greek final sigma so "ΟΣ" matches "ος".
    function _foldSlice(s: string): string {
        return s.toLowerCase().replace(/\u03C2/g, "\u03C3");
    }

    // Case-folds `text` by code point and maps each folded UTF-16 unit back to its source index.
    function _foldText(text: string): var {
        let lowered = "";
        const indexMap = [];
        for (let i = 0; i < text.length; ) {
            const size = _codePointSize(text, i);
            const folded = _foldSlice(text.slice(i, i + size));
            for (let k = 0; k < folded.length; ++k)
                indexMap.push(i + Math.min(k, size - 1));
            lowered += folded;
            i += size;
        }
        return {
            lowered: lowered,
            indexMap: indexMap
        };
    }

    // Splits `needle` into unique case-folded words once per query change.
    function _buildQueryWords(needle: string, highlight: bool): var {
        if (!highlight)
            return [];
        const trimmed = (needle ?? "").trim();
        if (trimmed === "")
            return [];
        const rawWords = trimmed.split(/\s+/);
        const words = [];
        const unique = new Set();
        for (let i = 0; i < rawWords.length; ++i) {
            const foldedWord = _foldSlice(rawWords[i]);
            if (foldedWord !== "" && !unique.has(foldedWord)) {
                unique.add(foldedWord);
                words.push(foldedWord);
            }
        }
        return words;
    }

    // Collects UTF-16 positions to underline from explicit `marks` or `matchRanges`.
    // When neither is provided, it matches folded query `words` instead.
    function _resolveMarks(text: string, marks: var, matchRanges: var, words: var): var {
        if (marks !== undefined && marks !== null)
            return marks;
        if (matchRanges !== undefined && matchRanges !== null) {
            const positions = [];
            const count = matchRanges.length ?? 0;
            for (let i = 0; i < count; ++i) {
                const range = matchRanges[i];
                if (!range)
                    continue;
                let start = -1;
                let end = -1;
                if (Array.isArray(range) || (typeof range.length === "number" && range.start === undefined)) {
                    if (range.length >= 2 && Number.isInteger(range[0]) && Number.isInteger(range[1])) {
                        start = range[0];
                        end = range[1];
                    }
                } else if (Number.isInteger(range.start)) {
                    start = range.start;
                    if (Number.isInteger(range.length))
                        end = start + range.length;
                    else if (Number.isInteger(range.end))
                        end = range.end;
                }
                if (start < 0)
                    start = 0;
                if (end > text.length)
                    end = text.length;
                for (let pos = start; pos < end; ++pos)
                    positions.push(pos);
            }
            return positions;
        }
        if (!words || words.length === 0 || text === "")
            return null;
        const foldedText = _foldText(text);
        const lowered = foldedText.lowered;
        const indexMap = foldedText.indexMap;
        const matched = new Set();
        for (let i = 0; i < words.length; ++i) {
            const word = words[i];
            const at = lowered.indexOf(word);
            if (at >= 0) {
                for (let j = 0; j < word.length; ++j)
                    matched.add(indexMap[at + j]);
            }
        }
        if (matched.size > 0)
            return Array.from(matched).sort((a, b) => a - b);
        const compact = words.join("");
        const sub = new Set();
        let cursor = 0;
        for (let i = 0; i < lowered.length && cursor < compact.length; ) {
            const tSize = _codePointSize(lowered, i);
            const cSize = _codePointSize(compact, cursor);
            if (tSize === cSize && lowered.slice(i, i + tSize) === compact.slice(cursor, cursor + cSize)) {
                sub.add(indexMap[i]);
                if (tSize === 2 && indexMap[i + 1] !== indexMap[i])
                    sub.add(indexMap[i + 1]);
                cursor += cSize;
            }
            i += tSize;
        }
        return cursor === compact.length ? Array.from(sub) : null;
    }

    // The text of an item as styled text: the characters at `marks` underlined in the accent color,
    // every other character escaped. Without a mark, no text: the item shows its plain text.
    function _marked(text: string, marks: var, accent: color): string {
        // A list from a model reaches the delegate as a sequence, not as an array.
        if (!marks || !(marks.length > 0))
            return "";
        const at = new Set(Array.from(marks).filter(n => Number.isInteger(n) && n >= 0 && n < text.length));
        if (at.size === 0)
            return "";
        // StyledText joins runs of white space. A space or a tab is a non-breaking space, and other white
        // space is a numeric entity: the row is one line and shows its text as the plain path does.
        const escape = c => c === "&" ? "&amp;" : c === "<" ? "&lt;" : c === ">" ? "&gt;" : c === "\"" ? "&quot;" : c === " " || c === "\t" || c === "\u0085" ? "&nbsp;" : /\s/.test(c) ? "&#" + c.charCodeAt(0) + ";" : c;
        let out = "";
        let open = false;
        for (let i = 0; i < text.length; ) {
            // A base code point and any trailing combining marks form one visual unit.
            const size = _codePointSize(text, i);
            let end = i + size;
            while (end < text.length && _isCombiningMark(text.charCodeAt(end)))
                ++end;
            let marked = false;
            for (let k = i; k < end; ++k) {
                if (at.has(k)) {
                    marked = true;
                    break;
                }
            }
            // One run of marks is one underlined range.
            if (marked && !open)
                out += "<u><font color=\"" + accent + "\">";
            else if (!marked && open)
                out += "</font></u>";
            open = marked;
            out += size === 2 ? text.slice(i, i + 2) : escape(text[i]);
            if (end > i + size)
                out += text.slice(i + size, end);
            i = end;
        }
        if (open)
            out += "</font></u>";
        return out;
    }

    // The name of the group that starts at `index`, or no text.
    function _heading(index: int): string {
        if (!_grouped)
            return "";
        const group = model[index].group ?? "";
        return index === 0 || (model[index - 1].group ?? "") !== group ? group : "";
    }

    implicitHeight: field.height + (model.length > 0 ? Metrics.gap + _listHeight : _nothing ? Metrics.gap + Metrics.rowHeight : 0) + _descriptionReserve + _footerReserve

    // The current item is the best match: the user typed, and did not select another item since then.
    property bool _follows: false
    // The pointer did not move since the palette opened or since the last key.
    property bool _keyLast: true
    // The user scrolled the list, and used no key since then.
    property bool _scrolled: false
    // Where the pointer was over a row.
    property point _pointerAt: Qt.point(-1, -1)
    // The pointer selects an item, so the list does not scroll below it.
    property bool _pointing: false

    // The list and the best match change one after the other, and both after the edit of the text.
    onModelChanged: {
        _select(_follows && bestMatch > 0 ? bestMatch : current);
        // A new list starts at its top.
        Qt.callLater(_showCurrent);
    }
    onBestMatchChanged: if (_follows)
        _select(bestMatch)
    onCurrentChanged: if (!_pointing) {
        _scrolled = false;
        Qt.callLater(_showCurrent);
    }
    onVisibleChanged: if (visible)
        _key()

    // The pointer does not select an item until it moves.
    function _key() {
        _keyLast = true;
        _scrolled = false;
    }

    function _select(index: int) {
        current = Math.max(0, Math.min(index, model.length - 1));
    }

    function _move(step: int) {
        _key();
        _follows = false;
        _select(current + step);
    }

    // The pointer is at `at` over the item `index`. It selects the item when it moved, or when the user scrolls
    // the list below it. A row can also come under a pointer at rest, because the list is new or scrolls to the
    // current item. The first position after a key can be such a row, so it does not count.
    function _pointed(index: int, at: point) {
        const moved = at.x !== _pointerAt.x || at.y !== _pointerAt.y;
        const first = _keyLast;
        if (!moved && !_scrolled)
            return;
        _pointerAt = at;
        _keyLast = false;
        if (first && !_scrolled)
            return;
        _follows = false;
        _pointing = true;
        current = index;
        _pointing = false;
    }

    // The user can scroll the list with the pointer outside its rows. The mark then goes to the nearest row that
    // shows, because Enter takes it.
    function _stayInView() {
        const first = list.indexAt(list.width / 2, list.contentY + 1);
        const last = list.indexAt(list.width / 2, list.contentY + list.height - 1);
        if (!_scrolled || first < 0 || last < 0 || (current >= first && current <= last))
            return;
        _follows = false;
        _pointing = true;
        current = Math.max(first, Math.min(current, last));
        _pointing = false;
    }

    function _showCurrent() {
        list.positionViewAtIndex(current, ListView.Contain);
    }

    SearchField {
        id: field

        objectName: "paletteField"
        width: parent.width
        Accessible.name: root.accessibleName
        onTextEdited: {
            root._key();
            root._follows = true;
            root._select(root.bestMatch);
            Qt.callLater(root._showCurrent);
        }
        // The clear button gives no textEdited.
        onTextChanged: if (text === "") {
            root._follows = false;
            root.current = 0;
            Qt.callLater(root._showCurrent);
        }
        Keys.onDownPressed: root._move(1)
        Keys.onUpPressed: root._move(-1)
        Keys.onReturnPressed: event => {
            if (!event.isAutoRepeat && root.model.length > 0)
                root.activated(root.current);
        }
        Keys.onEnterPressed: event => {
            if (!event.isAutoRepeat && root.model.length > 0)
                root.activated(root.current);
        }
        Keys.onEscapePressed: event => {
            if (!event.isAutoRepeat)
                root.dismissed();
        }
    }

    ListView {
        id: list

        y: field.height + Metrics.gap
        width: parent.width
        // A palette that its owner makes lower than its implicit height shows fewer rows, so the list never
        // draws under what the owner puts below it or over the footer.
        height: Math.max(0, Math.min(root._listHeight, root.height - y - root._descriptionReserve - root._footerReserve))
        clip: true
        // Only the rows in view exist, so a row below the list draws nothing.
        cacheBuffer: 0
        boundsBehavior: Flickable.StopAtBounds
        model: root.model
        currentIndex: root.current
        onMovementStarted: root._scrolled = true
        onMovementEnded: root._stayInView()

        // A movement goes on when the user presses a key in the middle of it, so each step counts.
        WheelHandler {
            target: null
            blocking: false
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => {
                const by = event.pixelDelta.y || event.angleDelta.y;
                if (by < 0 ? !list.atYEnd : by > 0 && !list.atYBeginning)
                    root._scrolled = true;
            }
        }
        highlightFollowsCurrentItem: false

        delegate: Column {
            id: entry

            required property int index
            required property var modelData
            readonly property string heading: root._heading(index)

            width: list.width

            // The name of the group that starts here.
            Text {
                objectName: "heading"
                width: parent.width
                height: Metrics.navRowHeight
                visible: entry.heading !== ""
                leftPadding: Metrics.padRow
                verticalAlignment: Text.AlignBottom
                bottomPadding: Metrics.space4
                textFormat: Text.PlainText
                text: entry.heading
                elide: Text.ElideRight
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textCaption
                font.weight: Metrics.weightStrong

                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            T.AbstractButton {
                id: item

                Keys.forwardTo: HeldKeys

                readonly property int index: entry.index
                readonly property var modelData: entry.modelData
                readonly property bool isCurrent: index === root.current

                width: list.width
                height: Metrics.listRowHeight
                hoverEnabled: true
                // A press leaves the focus on the field, for the keys.
                focusPolicy: Qt.TabFocus
                onClicked: root.activated(index)
                // The pointer selects the row that it moves over.
                HoverHandler {
                    onPointChanged: if (hovered)
                        root._pointed(item.index, point.scenePosition)
                }

                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.text ?? ""
                Accessible.description: modelData.description ?? ""
                Accessible.selected: isCurrent

                background: Rectangle {
                    radius: Metrics.radiusControl
                    color: item.isCurrent ? Theme.selected : "transparent"

                    // Inside the round corners of the selection.
                    Rectangle {
                        objectName: "marker"
                        width: Metrics.markerWidth
                        height: Math.max(0, parent.height - 2 * Metrics.radiusControl)
                        anchors.verticalCenter: parent.verticalCenter
                        radius: width / 2
                        visible: root.marker && item.isCurrent
                        color: Theme.accent
                    }
                }

                contentItem: Item {
                    Icon {
                        id: glyph

                        x: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        visible: (item.modelData.icon ?? "") !== ""
                        name: item.modelData.icon ?? ""
                        size: Metrics.iconSize
                        color: item.isCurrent ? Theme.accent : Theme.muted
                    }

                    Text {
                        // The text with its marks, or no text.
                        readonly property string marked: root._marked(item.modelData.text ?? "", root._resolveMarks(item.modelData.text ?? "", item.modelData.marks, item.modelData.matchRanges, root._queryWords), Theme.accent)

                        objectName: "itemText"
                        anchors.left: glyph.visible ? glyph.right : parent.left
                        anchors.leftMargin: glyph.visible ? Metrics.iconGap : Metrics.padRow
                        anchors.right: trail.left
                        anchors.rightMargin: Metrics.space12
                        anchors.verticalCenter: parent.verticalCenter
                        text: marked !== "" ? marked : item.modelData.text ?? ""
                        textFormat: marked !== "" ? Text.StyledText : Text.PlainText
                        elide: Text.ElideRight
                        color: {
                            const tone = item.modelData.tone ?? "";
                            return tone === "muted" ? Theme.muted : tone === "accent" ? Theme.accent : tone === "success" ? Theme.success : tone === "warning" ? Theme.warning : tone === "danger" ? Theme.danger : Theme.text;
                        }
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textRow
                        font.weight: Metrics.weightStrong
                    }

                    Row {
                        id: trail

                        anchors.right: parent.right
                        anchors.rightMargin: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Metrics.space8

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: text !== ""
                            text: item.modelData.detail ?? ""
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Metrics.space4

                            Repeater {
                                model: item.modelData.keys ?? []

                                Keycap {
                                    required property string modelData

                                    text: modelData
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // What the current item does.
    Text {
        objectName: "description"
        x: Metrics.padRow
        y: list.y + list.height + Metrics.gap
        width: Math.max(0, parent.width - 2 * Metrics.padRow)
        height: Metrics.lineLabel
        // With no room for a row, the footer is directly below the field.
        visible: root._describes && list.height > 0
        verticalAlignment: Text.AlignVCenter
        // Qt draws no "…" after a line that ends at a line break.
        text: (root.model[root.current]?.description ?? "").replace(/\s*\n\s*/g, " ")
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        color: Theme.muted
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textLabel
        font.weight: Metrics.weightBody

        // The item has it for a screen reader.
        Accessible.ignored: true
    }

    Icon {
        y: field.height + Metrics.gap + (Metrics.rowHeight - height) / 2
        anchors.horizontalCenter: parent.horizontalCenter
        visible: root._nothing
        name: "search"
        size: Metrics.iconLarge
        color: Theme.muted
        opacity: 0.5
    }

    Item {
        id: footer

        readonly property real _contentBottom: root.model.length > 0 && list.height > 0 ? list.y + list.height + root._descriptionReserve : root._nothing ? field.height + Metrics.gap + Metrics.rowHeight : field.height

        objectName: "paletteFooter"
        y: _contentBottom + Metrics.gap
        width: parent.width
        implicitHeight: root._hasFooter ? Metrics.lineWidth + Metrics.space8 + footerFlow.implicitHeight : 0
        height: implicitHeight
        visible: root._hasFooter

        Rectangle {
            width: parent.width
            height: Metrics.lineWidth
            color: Theme.line
        }

        Flow {
            id: footerFlow

            x: Metrics.padRow
            y: Metrics.lineWidth + Metrics.space8
            width: Math.max(0, parent.width - 2 * Metrics.padRow)
            spacing: Metrics.space16

            Repeater {
                model: root._footerHints

                Row {
                    id: hintRow

                    required property var modelData
                    readonly property var keys: root._hintKeys(modelData)

                    objectName: "paletteFooterHint"
                    spacing: Metrics.space6

                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: hintRow.keys.length > 0
                        spacing: Metrics.space4

                        Repeater {
                            model: hintRow.keys

                            Keycap {
                                required property string modelData

                                text: modelData
                            }
                        }
                    }

                    Text {
                        objectName: "paletteFooterLabel"
                        anchors.verticalCenter: parent.verticalCenter
                        visible: text !== ""
                        text: hintRow.modelData?.label ?? ""
                        textFormat: Text.PlainText
                        color: Theme.muted
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textCaption
                        font.weight: Metrics.weightBody
                    }
                }
            }
        }
    }
}
