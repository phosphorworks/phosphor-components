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
// of an item that the user did not see. A highlight is { kind, text, issue }, or a string in the
// form of the release file: "Fixed: The editor keeps its size (#1161)". The view reads the kind
// and the issue from such a string.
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
// The field searches the text and the versions, and the filter shows one kind.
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

    readonly property real _kindWidth: 76
    readonly property string _needle: query.trim().toLowerCase()
    readonly property bool _filtered: _needle !== "" || kind !== ""
    // The releases and the highlights that the search and the filter leave.
    readonly property var _shown: {
        const out = [];
        for (const release of releases) {
            const title = ((release.name ?? "") + " " + release.version).toLowerCase();
            const wholeRelease = _needle !== "" && title.includes(_needle);
            const notes = [];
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
                    notes.push({
                        "kind": noteKind,
                        "title": noteTitle,
                        "paragraphs": paragraphs
                    });
                }
                notes.sort((a, b) => (a.kind === "announcement" ? 0 : 1) - (b.kind === "announcement" ? 0 : 1));
            }
            const rows = [];
            for (const raw of release.highlights ?? []) {
                const item = highlight(raw);
                if (kind !== "" && item.kind !== kind)
                    continue;
                if (_needle !== "" && !wholeRelease && !item.text.toLowerCase().includes(_needle))
                    continue;
                rows.push(item);
            }
            if (rows.length === 0 && notes.length === 0)
                continue;
            // The highlights of one kind are together, in the order of `kinds`.
            const order = kinds.map(entry => entry.id);
            rows.sort((a, b) => _rank(order, a.kind) - _rank(order, b.kind));
            out.push({
                "version": release.version,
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

    // A highlight as { kind, text, issue }, from an object or from a string of the release file.
    function highlight(raw: var): var {
        if (typeof raw !== "string")
            return {
                "kind": raw.kind ?? "",
                "text": raw.text ?? "",
                "issue": raw.issue !== undefined ? String(raw.issue) : ""
            };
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
        let issue = "";
        const reference = text.match(/\s*\(#(\d+)\)\s*$/);
        if (reference) {
            issue = reference[1];
            text = text.slice(0, reference.index);
        }
        return {
            "kind": found,
            "text": text,
            "issue": issue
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

    Row {
        id: bar

        visible: root.filterVisible && !root.failed
        height: visible ? implicitHeight : 0
        spacing: Metrics.gap

        SearchField {
            id: field

            width: Math.max(140, Math.min(240, root.width - choice.width - bar.spacing))
        }

        Segmented {
            id: choice

            anchors.verticalCenter: parent.verticalCenter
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
            value: root.kind
            onPicked: value => root.kind = value
        }
    }

    InlineMessage {
        width: parent.width
        visible: root.failed
        kind: "error"
        text: qsTr("The release notes did not load.")
    }

    ListView {
        id: list

        anchors.top: bar.bottom
        anchors.topMargin: bar.visible ? Metrics.space16 : 0
        anchors.bottom: parent.bottom
        width: parent.width
        visible: !root.failed
        clip: true
        spacing: Metrics.gapLoose
        boundsBehavior: Flickable.StopAtBounds
        model: root._shown
        // A new search starts at the top.
        onModelChanged: positionViewAtBeginning()

        delegate: Column {
            id: release

            required property int index
            required property var modelData
            // The first release that the user saw before, below the releases that are new.
            readonly property bool firstSeen: !root._filtered && !modelData.unseen && index > 0 && root._shown[index - 1].unseen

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
                        width: parent.width
                        height: Metrics.lineHeading

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Metrics.space8

                            Text {
                                text: release.modelData.name !== "" ? release.modelData.name + " " + release.modelData.version : release.modelData.version
                                textFormat: Text.PlainText
                                color: Theme.text
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textHeading
                                font.weight: Metrics.weightStrong

                                Accessible.role: Accessible.Heading
                                Accessible.name: text
                            }

                            Badge {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: release.modelData.unseen

                                Accessible.name: qsTr("New for you")
                            }
                        }

                        Text {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: root._dateText(release.modelData.date)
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
                            readonly property bool lead: modelData.kind !== "" && (index === 0 || release.modelData.rows[index - 1].kind !== modelData.kind)

                            width: body.width
                            height: label.height

                            Text {
                                width: root._kindWidth - Metrics.space12
                                visible: row.lead
                                text: root._kindText(row.modelData.kind)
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
                                width: parent.width - x - (reference.visible ? reference.width + Metrics.space12 : 0)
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

                            // The issue or the pull request of the change. A press opens it.
                            T.AbstractButton {
                                id: reference

                                anchors.right: parent.right
                                visible: row.modelData.issue !== ""
                                implicitWidth: number.implicitWidth
                                implicitHeight: Metrics.lineBody
                                hoverEnabled: true
                                onClicked: root.issueActivated(row.modelData.issue, release.modelData.name)

                                Accessible.role: Accessible.Link
                                Accessible.name: qsTr("Issue %1").arg(row.modelData.issue)

                                contentItem: Text {
                                    id: number

                                    text: "#" + row.modelData.issue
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
                        }
                    }
                }
            }
        }
    }

    // No release has a highlight that the search and the filter leave.
    Icon {
        anchors.centerIn: list
        visible: !root.failed && root._shown.length === 0
        name: root._needle !== "" ? "search" : "file"
        size: Metrics.iconLarge
        color: Theme.muted
        opacity: 0.5
    }
}
