// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The changes of each release of an app, with the newest release first. Each app of the suite
// shows its release notes with this one view, in a page, a dialog or a panel.
//
// `releases` is a list of { version, date, highlights, notes, unseen }. `date` is a date in ISO
// form. `notes` is an optional list of { kind, title, paragraphs } shown above the highlights: an
// "announcement" draws in a tinted frame with an icon, and a "note" draws as plain paragraphs.
// A release can have a `name`, the name of its app, for a list that has the releases of many apps.
// `unseen` marks a release that is newer than the version that the user had: it shows the badge
// of an item that the user did not see. A highlight is { kind, text, issue } (or `issues`), or a
// string in the form of the release file: "Fixed: The editor keeps its size (#1161)" or
// "Fixed: Several issues (#137, #143)". The view reads the kind and the issue numbers from such a
// string.
//
//   ReleaseNotes {
//       releases: [{ version: "3.5.5", date: "2026-11-04", unseen: true,
//                    highlights: ["New: A slider sets the opacity (#1161)"] }]
//       onIssueActivated: (number, name) => Qt.openUrlExternally(issues + number)
//   }
//
// `issueActivated` gives the number of the issue and the `name` of the release, because each app
// has its issues in a different place.
//
// The kind is at the left of the first highlight of that kind, so a release reads as a short
// list for each kind. The suite has three kinds: New, Changed and Fixed. An app cannot add a kind,
// so the release notes of each app read the same. A change that removes something is "Changed".
// The field searches the text and the versions, and the filter shows one kind. The filter needs a width of
// about 340 in the language with the longest words. A narrower panel sets `filterVisible` to false.
//
// Up, Down, Page Up and Page Down scroll the releases, also from the field, the filter and a link.
// An app that opens the view gives it the focus, and the keys then work at once.
//
// Set `failed` when the app cannot read its release file.
Item {
    id: root

    property var releases: []
    readonly property var kinds: [
        {
            "id": "new",
            "text": qsTr("New")
        },
        {
            "id": "changed",
            "text": qsTr("Changed")
        },
        {
            "id": "fixed",
            "text": qsTr("Fixed")
        }
    ]
    property alias query: field.text
    // The kind that the view shows. No text shows each kind.
    property string kind
    property bool filterVisible: true
    property bool failed: false

    signal issueActivated(string number, string name)

    // The column of the kinds is as wide as the longest word of the language, in each release and with each filter. It has
    // at most a part of the view, so that the text beside it keeps most of the width.
    readonly property real _kindWidth: {
        let longest = 0;
        for (let i = 0; i < kindWords.count; ++i)
            longest = Math.max(longest, (kindWords.itemAt(i) as Text)?.implicitWidth ?? 0);
        return Math.max(76, Math.min(Math.ceil(longest) + Metrics.space12, Math.floor(0.3 * width)));
    }
    readonly property string _needle: query.trim().toLowerCase()
    readonly property bool _filtered: _needle !== "" || kind !== ""
    // The releases and the highlights that the search and the filter leave.
    readonly property var _shown: {
        const out = [];
        const order = kinds.map(entry => entry.id);
        for (const release of releases ?? []) {
            const version = release.version ?? "";
            const title = ((release.name ?? "") + " " + version).toLowerCase();
            const wholeRelease = _needle !== "" && title.includes(_needle);
            const announcements = [];
            const plainNotes = [];
            if (kind === "") {
                for (const rawNote of release.notes ?? []) {
                    const noteKind = rawNote.kind === "announcement" ? "announcement" : "note";
                    const noteTitle = rawNote.title ?? "";
                    const paragraphs = [];
                    for (const p of rawNote.paragraphs ?? []) {
                        if (typeof p === "string" && p.length > 0)
                            paragraphs.push(p);
                    }
                    if (paragraphs.length === 0 && noteTitle === "")
                        continue;
                    if (_needle !== "" && !wholeRelease) {
                        const hitTitle = noteTitle.toLowerCase().includes(_needle);
                        const hitBody = paragraphs.some(p => p.toLowerCase().includes(_needle));
                        if (!hitTitle && !hitBody)
                            continue;
                    }
                    const note = {
                        "kind": noteKind,
                        "title": noteTitle,
                        "paragraphs": paragraphs
                    };
                    if (noteKind === "announcement")
                        announcements.push(note);
                    else
                        plainNotes.push(note);
                }
            }
            const notes = announcements.concat(plainNotes);
            const indexedRows = [];
            for (const raw of release.highlights ?? []) {
                const item = highlight(raw);
                if (kind !== "" && item.kind !== kind)
                    continue;
                if (_needle !== "" && !wholeRelease) {
                    const hitText = item.text.toLowerCase().includes(_needle);
                    const hitIssue = item.issues.some(num => num.toLowerCase().includes(_needle) || ("#" + num).toLowerCase().includes(_needle));
                    if (!hitText && !hitIssue)
                        continue;
                }
                indexedRows.push({
                    "item": item,
                    "order": indexedRows.length
                });
            }
            if (indexedRows.length === 0 && notes.length === 0)
                continue;
            // The highlights of one kind are together, in the order of `kinds`, keeping original
            // order within each kind.
            indexedRows.sort((a, b) => _rank(order, a.item.kind) - _rank(order, b.item.kind) || a.order - b.order);
            const rows = indexedRows.map(entry => entry.item);
            out.push({
                "version": version,
                "name": release.name ?? "",
                "date": release.date ?? "",
                "unseen": release.unseen === true,
                "notes": notes,
                "rows": rows
            });
        }
        return out;
    }

    function _rank(order: var, id: string): int {
        const at = order.indexOf(id);
        return at < 0 ? order.length : at;
    }

    // A highlight as { kind, text, issue, issues }, from an object or from a string of the release
    // file.
    function highlight(raw: var): var {
        if (typeof raw !== "string") {
            if (!raw)
                return {
                    "kind": "",
                    "text": "",
                    "issue": "",
                    "issues": []
                };
            const list = [];
            const rawIssues = raw.issues;
            if (rawIssues && (Array.isArray(rawIssues) || (typeof rawIssues !== "string" && typeof rawIssues.length === "number"))) {
                for (let i = 0; i < rawIssues.length; ++i) {
                    const value = String(rawIssues[i] ?? "").trim().replace(/^#/, "").trim();
                    if (value !== "")
                        list.push(value);
                }
            } else if (raw.issue !== undefined && raw.issue !== null) {
                const value = String(raw.issue).trim().replace(/^#/, "").trim();
                if (value !== "")
                    list.push(value);
            }
            const rawKind = typeof raw.kind === "string" ? raw.kind.toLowerCase() : "";
            return {
                "kind": rawKind,
                "text": raw.text ?? "",
                "issue": list.length > 0 ? list[0] : "",
                "issues": list
            };
        }
        let text = raw;
        let found = "";
        const colon = text.indexOf(": ");
        if (colon > 0) {
            const lead = text.slice(0, colon).toLowerCase();
            const match = kinds.find(entry => entry.id === lead || entry.text.toLowerCase() === lead);
            if (match) {
                found = match.id;
                text = text.slice(colon + 2);
            }
        }
        let issues = [];
        const reference = text.match(/\s*\((#\d+(?:\s*,\s*#\d+)*)\)\s*$/);
        if (reference) {
            issues = reference[1].match(/\d+/g) ?? [];
            text = text.slice(0, reference.index);
        }
        return {
            "kind": found,
            "text": text,
            "issue": issues.length > 0 ? issues[0] : "",
            "issues": issues
        };
    }

    function _kindText(id: string): string {
        const match = kinds.find(entry => entry.id === id);
        return match ? match.text : "";
    }

    // The date in a short form. A date of a different year also shows the year.
    function _dateText(iso: string): string {
        if (iso === "")
            return "";
        // A date with no time is a day of the calendar, in each time zone.
        const parts = iso.match(/^(\d{4})-(\d{2})-(\d{2})$/);
        const date = parts ? new Date(Number(parts[1]), Number(parts[2]) - 1, Number(parts[3])) : new Date(iso);
        if (isNaN(date.getTime()))
            return iso;
        const sameYear = date.getFullYear() === new Date().getFullYear();
        return date.toLocaleDateString(Qt.locale(), sameYear ? "d MMM" : "d MMM yyyy");
    }

    implicitWidth: Metrics.pageWidth
    implicitHeight: 480

    // The words of the kinds, only to measure them. The width of a Text can differ from that of FontMetrics by a pixel, and
    // the word is then cut.
    Repeater {
        id: kindWords

        model: root.kinds

        Text {
            required property var modelData

            visible: false
            text: modelData.text
            textFormat: Text.PlainText
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightStrong
        }
    }

    Keys.onPressed: event => {
        const page = Math.max(Metrics.controlHeight, list.height - Metrics.controlHeight);
        const distance = {
            [Qt.Key_Up]: -Metrics.controlHeight,
            [Qt.Key_Down]: Metrics.controlHeight,
            [Qt.Key_PageUp]: -page,
            [Qt.Key_PageDown]: page
        }[event.key];
        event.accepted = distance !== undefined && (event.modifiers & ~Qt.KeypadModifier) === 0 && list.visible && list.contentHeight > list.height;
        if (event.accepted)
            list._scrollBy(distance);
    }

    // The filter goes below the field where the two do not fit side by side.
    Grid {
        id: bar

        readonly property real _besideFilter: root.width - choice.width - columnSpacing

        objectName: "filterBar"
        visible: root.filterVisible && !root.failed
        height: visible ? implicitHeight : 0
        columns: _besideFilter >= field._narrowest ? 2 : 1
        columnSpacing: Metrics.gap
        rowSpacing: Metrics.gap
        verticalItemAlignment: Grid.AlignVCenter

        SearchField {
            id: field

            readonly property real _narrowest: 140

            objectName: "searchField"
            width: Math.min(240, bar.columns === 2 ? bar._besideFilter : root.width)
            placeholderText: qsTr("Search releases")
        }

        Segmented {
            id: choice

            objectName: "kindFilter"
            label: qsTr("Kind of change")
            options: [
                {
                    "value": "",
                    "text": qsTr("All")
                }
            ].concat(root.kinds.map(entry => ({
                        "value": entry.id,
                        "text": entry.text
                    })))
            onPicked: value => root.kind = value

            Binding {
                target: choice
                property: "value"
                value: root.kind
                restoreMode: Binding.RestoreNone
            }
        }
    }

    InlineMessage {
        objectName: "failedBanner"
        width: parent.width
        visible: root.failed
        kind: "error"
        text: qsTr("The release notes did not load.")
    }

    ListView {
        id: list

        objectName: "releaseList"
        anchors.top: bar.bottom
        anchors.topMargin: bar.visible ? Metrics.space16 : 0
        anchors.bottom: parent.bottom
        width: parent.width
        visible: !root.failed
        clip: true
        spacing: Metrics.gapLoose
        boundsBehavior: Flickable.StopAtBounds
        // The keys scroll. They do not move a current release, because the view shows none.
        keyNavigationEnabled: false
        // Each release stays after the view made it. Tab goes through the releases in the order in which the view made
        // them, so a release that it makes again is in the wrong place, and one that it did not make has no stop.
        cacheBuffer: 1000000
        model: root._shown
        // A new search starts at the top.
        onModelChanged: positionViewAtBeginning()

        function _scrollBy(distance: real): void {
            cancelFlick();
            contentY = Math.max(originY, Math.min(originY + contentHeight - height, contentY + distance));
        }

        // A link that gets the keyboard outside the part that shows comes into it, with its ring.
        function _show(link: Item): void {
            const top = link.mapToItem(contentItem, 0, 0).y - Metrics.focusOffset;
            const bottom = top + link.height + 2 * Metrics.focusOffset;
            if (top < contentY)
                _scrollBy(top - contentY);
            else if (bottom > contentY + height)
                _scrollBy(bottom - height - contentY);
        }

        Accessible.role: Accessible.List
        Accessible.name: qsTr("Release notes")

        T.ScrollBar.vertical: T.ScrollBar {
            id: scrollBar

            objectName: "verticalScrollBar"
            implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
            implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
            padding: Metrics.space2
            visible: scrollBar.policy !== T.ScrollBar.AlwaysOff
            minimumSize: height > 0 ? width / height : 0.1

            contentItem: Rectangle {
                implicitWidth: scrollBar.interactive ? Metrics.space6 : Metrics.space4
                implicitHeight: scrollBar.interactive ? Metrics.space6 : Metrics.space4
                radius: width / 2
                color: scrollBar.pressed ? Theme.text : Theme.muted
                opacity: scrollBar.policy === T.ScrollBar.AlwaysOn || (scrollBar.active && scrollBar.size < 1) ? (scrollBar.hovered || scrollBar.pressed ? 0.8 : 0.45) : 0

                Behavior on opacity {
                    Fade {}
                }
            }
        }

        delegate: Column {
            id: release

            required property int index
            required property var modelData
            // The first release that the user saw before, below the releases that are new.
            readonly property bool firstSeen: !root._filtered && !modelData.unseen && index > 0 && index - 1 < root._shown.length && root._shown[index - 1].unseen

            width: list.width
            spacing: Metrics.gapLoose

            Item {
                width: parent.width
                height: Metrics.lineLabel + Metrics.space8
                visible: release.firstSeen

                Text {
                    x: Metrics.padCard
                    anchors.bottom: parent.bottom
                    text: qsTr("Earlier")
                    textFormat: Text.PlainText
                    color: Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightStrong

                    Accessible.role: Accessible.Heading
                    Accessible.name: text
                }
            }

            Rectangle {
                width: parent.width
                height: body.height + 2 * Metrics.space12
                radius: Metrics.radiusCard
                color: Theme.card

                Accessible.role: Accessible.Grouping
                Accessible.name: release.modelData.name !== "" ? release.modelData.name + " " + release.modelData.version : release.modelData.version

                Column {
                    id: body

                    x: Metrics.padCard
                    y: Metrics.space12
                    width: parent.width - 2 * Metrics.padCard
                    spacing: Metrics.space8

                    Item {
                        id: header

                        width: parent.width
                        height: Metrics.lineHeading

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Metrics.space8

                            Text {
                                id: releaseTitle

                                objectName: "releaseTitle"
                                width: Math.min(implicitWidth, Math.max(0, header.width - (dateLabel.text !== "" ? dateLabel.implicitWidth + Metrics.space8 : 0) - (unseenBadge.visible ? unseenBadge.width + Metrics.space8 : 0)))
                                text: release.modelData.name !== "" ? release.modelData.name + " " + release.modelData.version : release.modelData.version
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                color: Theme.text
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textHeading
                                font.weight: Metrics.weightStrong

                                Accessible.role: Accessible.Heading
                                Accessible.name: text
                            }

                            Badge {
                                id: unseenBadge

                                objectName: "unseenBadge"
                                anchors.verticalCenter: parent.verticalCenter
                                visible: release.modelData.unseen

                                Accessible.role: Accessible.Indicator
                                Accessible.name: qsTr("New for you")
                            }
                        }

                        Text {
                            id: dateLabel

                            objectName: "releaseDate"
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: root._dateText(release.modelData.date)
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }
                    }

                    Repeater {
                        model: release.modelData.notes

                        Rectangle {
                            id: noteCard

                            required property var modelData
                            readonly property bool announcement: modelData.kind === "announcement"

                            width: body.width
                            height: noteCol.implicitHeight + (announcement ? 2 * Metrics.space10 : 0)
                            radius: Metrics.radiusControl
                            color: announcement ? Theme.tint(Theme.accent, 0.14) : "transparent"

                            Icon {
                                id: noteMark

                                visible: noteCard.announcement
                                x: Metrics.space12
                                y: Metrics.space10 + Math.round((Metrics.lineBody - height) / 2)
                                name: "info"
                                size: Metrics.iconSize
                                color: Theme.accent
                            }

                            Column {
                                id: noteCol

                                x: noteCard.announcement ? noteMark.x + noteMark.width + Metrics.iconGap : 0
                                y: noteCard.announcement ? Metrics.space10 : 0
                                width: noteCard.width - x - (noteCard.announcement ? Metrics.space12 : 0)
                                spacing: Metrics.space6

                                Text {
                                    width: parent.width
                                    visible: noteCard.modelData.title !== ""
                                    text: noteCard.modelData.title
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                    color: Theme.text
                                    font.family: Metrics.fontUi
                                    font.pixelSize: Metrics.textBody
                                    font.weight: Metrics.weightStrong
                                    lineHeight: Metrics.lineBody
                                    lineHeightMode: Text.FixedHeight
                                }

                                Repeater {
                                    model: noteCard.modelData.paragraphs

                                    Text {
                                        required property string modelData

                                        width: noteCol.width
                                        text: modelData
                                        textFormat: Text.PlainText
                                        wrapMode: Text.Wrap
                                        color: Theme.text
                                        font.family: Metrics.fontUi
                                        font.pixelSize: Metrics.textBody
                                        font.weight: Metrics.weightBody
                                        lineHeight: Metrics.lineBody
                                        lineHeightMode: Text.FixedHeight
                                    }
                                }
                            }
                        }
                    }

                    Repeater {
                        model: release.modelData.rows

                        Item {
                            id: row

                            required property int index
                            required property var modelData
                            // The name of the kind shows one time, at its first highlight.
                            readonly property bool lead: modelData.kind !== "" && (index === 0 || (index - 1 < release.modelData.rows.length && release.modelData.rows[index - 1].kind !== modelData.kind))
                            readonly property real _refsLineWidth: {
                                let total = 0;
                                for (let i = 0; i < refRepeater.count; ++i) {
                                    const entry = refRepeater.itemAt(i);
                                    if (entry)
                                        total += entry.implicitWidth;
                                }
                                return total;
                            }
                            readonly property bool _stackRefs: references.visible && (width - root._kindWidth - _refsLineWidth - Metrics.space12 < 120)

                            width: body.width
                            height: _stackRefs ? label.height + references.height : Math.max(label.height, references.visible ? references.height : 0)

                            Text {
                                objectName: "kindName"
                                width: root._kindWidth - Metrics.space12
                                visible: row.lead
                                text: root._kindText(row.modelData.kind)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                color: Theme.muted
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textLabel
                                font.weight: Metrics.weightStrong
                                lineHeight: Metrics.lineBody
                                lineHeightMode: Text.FixedHeight
                                verticalAlignment: Text.AlignVCenter
                            }

                            Text {
                                id: label

                                x: root._kindWidth
                                width: Math.max(0, parent.width - x - (references.visible && !row._stackRefs ? row._refsLineWidth + Metrics.space12 : 0))
                                text: row.modelData.text
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                color: Theme.text
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textBody
                                font.weight: Metrics.weightBody
                                lineHeight: Metrics.lineBody
                                lineHeightMode: Text.FixedHeight
                            }

                            // The issues or pull requests of the change. A press opens one.
                            Flow {
                                id: references

                                visible: row.modelData.issues.length > 0
                                width: row._stackRefs ? Math.max(0, row.width - root._kindWidth) : Math.ceil(row._refsLineWidth)
                                x: row._stackRefs ? root._kindWidth : row.width - width
                                y: row._stackRefs ? label.height : 0

                                Repeater {
                                    id: refRepeater

                                    model: row.modelData.issues

                                    Row {
                                        id: issueEntry

                                        required property int index
                                        required property string modelData

                                        T.AbstractButton {
                                            id: reference

                                            Keys.forwardTo: HeldKeys

                                            objectName: "issueLink"
                                            implicitWidth: number.implicitWidth
                                            implicitHeight: Metrics.lineBody
                                            hoverEnabled: true
                                            onClicked: root.issueActivated(issueEntry.modelData, release.modelData.name)
                                            onVisualFocusChanged: if (visualFocus)
                                                list._show(reference)
                                            Keys.onReturnPressed: event => {
                                                event.accepted = true;
                                                root.issueActivated(issueEntry.modelData, release.modelData.name);
                                            }
                                            Keys.onEnterPressed: event => {
                                                event.accepted = true;
                                                root.issueActivated(issueEntry.modelData, release.modelData.name);
                                            }

                                            Accessible.role: Accessible.Link
                                            Accessible.name: qsTr("Issue %1").arg(issueEntry.modelData)

                                            contentItem: Text {
                                                id: number

                                                text: "#" + issueEntry.modelData
                                                textFormat: Text.PlainText
                                                color: reference.hovered || reference.visualFocus ? Theme.accent : Theme.muted
                                                font.family: Metrics.fontMono
                                                font.pixelSize: Metrics.textCaption
                                                font.weight: Metrics.weightBody
                                                verticalAlignment: Text.AlignVCenter

                                                Behavior on color {
                                                    Tint {}
                                                }
                                            }

                                            background: Item {
                                                FocusRing {
                                                    target: reference
                                                    around: Metrics.radiusInner
                                                }
                                            }
                                        }

                                        Text {
                                            visible: issueEntry.index < refRepeater.count - 1
                                            height: Metrics.lineBody
                                            text: ", "
                                            textFormat: Text.PlainText
                                            color: Theme.muted
                                            font.family: Metrics.fontMono
                                            font.pixelSize: Metrics.textCaption
                                            font.weight: Metrics.weightBody
                                            verticalAlignment: Text.AlignVCenter

                                            Accessible.ignored: true
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // No release has a highlight that the search and the filter leave.
    Icon {
        objectName: "emptyState"
        anchors.centerIn: list
        visible: !root.failed && root._shown.length === 0
        name: root._needle !== "" ? "search" : "file"
        size: Metrics.iconLarge
        color: Theme.muted
        opacity: 0.5

        Accessible.role: Accessible.StaticText
        Accessible.name: root._filtered ? qsTr("No matching entries") : qsTr("No release notes")
    }
}
